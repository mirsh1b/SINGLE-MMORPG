package main

import (
	"context"
	"crypto/rand"
	"embed"
	"encoding/hex"
	"encoding/json"
	"errors"
	"flag"
	"fmt"
	"io"
	"io/fs"
	"net"
	"net/http"
	"os"
	"os/signal"
	"path/filepath"
	"strings"
	"sync"
	"syscall"
	"time"
)

//go:embed ui/*
var ui embed.FS

func handler(a *App, prefix, host string) http.Handler {
	files, _ := fs.Sub(ui, "ui")
	static := http.StripPrefix(prefix, http.FileServer(http.FS(files)))
	return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.Host != host || !strings.HasPrefix(r.URL.Path, prefix) {
			http.NotFound(w, r)
			return
		}
		w.Header().Set("Cache-Control", "no-store")
		w.Header().Set("X-Content-Type-Options", "nosniff")
		w.Header().Set("Referrer-Policy", "no-referrer")
		w.Header().Set("Content-Security-Policy", "default-src 'self'; style-src 'self'; script-src 'self'; img-src 'self' data:; connect-src 'self'; base-uri 'none'; frame-ancestors 'none'; form-action 'none'")
		route := strings.TrimPrefix(r.URL.Path, prefix)
		if route == "api/state" && r.Method == "GET" {
			w.Header().Set("Content-Type", "application/json")
			_ = json.NewEncoder(w).Encode(a.state())
			return
		}
		if strings.HasPrefix(route, "api/") {
			if r.Method != "POST" || r.Header.Get("Origin") != "http://"+host || r.Header.Get("Content-Type") != "application/json" {
				http.Error(w, "forbidden", http.StatusForbidden)
				return
			}
			if a.state().Closing && route != "api/quit" && route != "api/window/close" {
				http.Error(w, "launcher closing", http.StatusConflict)
				return
			}
			var e error
			switch route {
			case "api/check":
				e = a.check()
			case "api/install":
				e = a.gameUpdate()
			case "api/verify":
				e = a.verify()
			case "api/play":
				e = a.play()
			case "api/self":
				e = a.selfUpdate()
			case "api/cancel":
				a.stop()
			case "api/folder":
				e = openExternal(a.game.Root)
			case "api/window/ping", "api/window/close":
				var page struct {
					ID string `json:"id"`
				}
				decoder := json.NewDecoder(http.MaxBytesReader(w, r.Body, 512))
				if decoder.Decode(&page) != nil || !validPageID(page.ID) {
					http.Error(w, "bad page lease", http.StatusBadRequest)
					return
				}
				if a.lease != nil {
					if route == "api/window/ping" {
						a.lease.ping(page.ID, time.Now())
					} else {
						a.lease.close(page.ID, time.Now())
					}
				}
			case "api/quit":
				// Consume the request and flush the complete response before
				// notifying the process owner. In particular, exiting a GUI
				// process while Winsock still has an unread request or buffered
				// acknowledgment can reset the loopback connection.
				if _, e := io.Copy(io.Discard, http.MaxBytesReader(w, r.Body, 512)); e != nil {
					http.Error(w, "bad quit request", http.StatusBadRequest)
					return
				}
				a.beginClose()
				w.Header().Set("Content-Type", "application/json")
				w.Header().Set("Content-Length", "11")
				w.Header().Set("Connection", "close")
				_, _ = io.WriteString(w, `{"ok":true}`)
				_ = http.NewResponseController(w).Flush()
				// Even a disconnected client requested Exit; the operation
				// must not leave the launcher running if flushing failed.
				a.requestQuit()
				return
			default:
				http.NotFound(w, r)
				return
			}
			w.Header().Set("Content-Type", "application/json")
			if e != nil {
				w.WriteHeader(409)
				_ = json.NewEncoder(w).Encode(map[string]string{"error": e.Error()})
				return
			}
			w.Write([]byte(`{"ok":true}`))
			return
		}
		if r.Method != "GET" && r.Method != "HEAD" {
			http.Error(w, "method not allowed", 405)
			return
		}
		static.ServeHTTP(w, r)
	})
}
func run() error {
	if (len(os.Args) == 6 || len(os.Args) == 7) && os.Args[1] == "--apply-update" {
		return runHelper(os.Args[2], os.Args[3], os.Args[4], os.Args[5], len(os.Args) == 7 && os.Args[6] == "--no-browser")
	}
	data := flag.String("data", "", "data folder, default user data")
	headless := flag.Bool("no-browser", false, "serve the actual UI without opening local window (QA)")
	ready := flag.String("ready-file", "", "self-update startup acknowledgement")
	flag.Parse()
	dir, e := dataDirectory(*data)
	if e != nil {
		return e
	}
	dir, e = filepath.Abs(dir)
	if e != nil {
		return e
	}
	if e = preparePortable(dir); e != nil {
		return e
	}
	lock, e := lockFile(filepath.Join(dir, "launcher.lock"))
	if e != nil {
		return errors.New("лаунчер уже работает или папка недоступна")
	}
	defer lock.Close()
	if *data == "" {
		if legacy, err := legacyDirectory(); err == nil {
			if err = migrateLegacy(legacy, dir); err != nil {
				return fmt.Errorf("не удалось скопировать прежнюю игру, оригинал не изменён: %w", err)
			}
		}
	}
	listener, e := net.Listen("tcp4", "127.0.0.1:0")
	if e != nil {
		return e
	}
	defer listener.Close()
	nonce := make([]byte, 24)
	if _, e = rand.Read(nonce); e != nil {
		return e
	}
	prefix := "/" + hex.EncodeToString(nonce) + "/"
	host := listener.Addr().String()
	done := make(chan struct{})
	var once sync.Once
	quit := func() { once.Do(func() { close(done) }) }
	a := newApp(Installation{dir}, productionSource(), quit)
	a.headless = *headless
	if !*headless {
		a.lease = newWindowLease(time.Now())
	}
	defer a.shutdown()
	srv := &http.Server{Handler: handler(a, prefix, host), ReadHeaderTimeout: 5 * time.Second, ReadTimeout: 5 * time.Second, WriteTimeout: 10 * time.Second, IdleTimeout: 30 * time.Second, MaxHeaderBytes: 8192}
	go func() {
		if e := srv.Serve(listener); e != nil && e != http.ErrServerClosed {
			quit()
		}
	}()
	address := "http://" + host + prefix
	_ = a.check()
	if *headless {
		fmt.Println(address)
	} else {
		window, e := launchWindow(address, dir)
		if e != nil {
			return e
		}
		if window != nil {
			a.lease.owned()
			defer window.Close()
		}
	}
	if *ready != "" {
		receipt, _ := json.Marshal(BootReceipt{launcherVersion, os.Getpid()})
		if e = os.WriteFile(*ready, receipt, 0600); e != nil {
			return e
		}
	}
	signals := make(chan os.Signal, 1)
	signal.Notify(signals, os.Interrupt, syscall.SIGTERM)
	defer signal.Stop(signals)
	ticker := time.NewTicker(15 * time.Minute)
	defer ticker.Stop()
	watchdog := time.NewTicker(500 * time.Millisecond)
	defer watchdog.Stop()
	var startupErr error
wait:
	for {
		select {
		case <-done:
			break wait
		case <-signals:
			break wait
		case <-ticker.C:
			_ = a.check()
		case now := <-watchdog.C:
			if a.lease != nil {
				if expired, seen := a.lease.expired(now); expired {
					if !seen {
						startupErr = errors.New("окно лаунчера не подключилось; фоновый процесс завершён")
					}
					break wait
				}
			}

		}
	}
	a.shutdown()
	ctx, cancel := context.WithTimeout(context.Background(), 3*time.Second)
	defer cancel()
	if e := srv.Shutdown(ctx); e != nil {
		_ = srv.Close()
	}
	return startupErr
}
func main() {
	if e := run(); e != nil {
		reportStartupError(e)
		os.Exit(1)
	}
}
