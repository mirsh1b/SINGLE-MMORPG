package main

import (
	"context"
	"io"
	"net"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"
	"time"
)

func TestLocalInterfaceRejectsCrossOriginAndWrongHost(t *testing.T) {
	a := newApp(Installation{t.TempDir()}, Source{}, func() {})
	h := handler(a, "/random-proof/", "127.0.0.1:12345")
	for _, tc := range []struct {
		method, path, host, origin string
		code                       int
	}{{"GET", "/random-proof/", "127.0.0.1:12345", "", 200}, {"GET", "/api/state", "127.0.0.1:12345", "", 404}, {"GET", "/random-proof/api/state", "attacker.example", "", 404}, {"POST", "/random-proof/api/play", "127.0.0.1:12345", "https://attacker.example", 403}, {"POST", "/random-proof/api/play", "127.0.0.1:12345", "", 403}, {"POST", "/random-proof/api/invalid", "127.0.0.1:12345", "http://127.0.0.1:12345", 404}} {
		req := httptest.NewRequest(tc.method, "http://127.0.0.1:12345"+tc.path, strings.NewReader("{}"))
		req.Host = tc.host
		req.Header.Set("Origin", tc.origin)
		req.Header.Set("Content-Type", "application/json")
		w := httptest.NewRecorder()
		h.ServeHTTP(w, req)
		if w.Code != tc.code {
			t.Fatal(tc, w.Code, w.Body.String())
		}
	}
}

// Regression for an abrupt Winsock quit acknowledgment: the handler must
// drain the body, publish a complete response, and flush BEFORE signaling quit.
func TestQuitFlushPrecedesSignal(t *testing.T) {
	w := httptest.NewRecorder()
	a := newApp(Installation{t.TempDir()}, Source{}, func() {
		if w.Code != http.StatusOK || w.Body.String() != `{"ok":true}` || !w.Flushed {
			t.Errorf("signaled quit before acknowledgment: status=%d body=%q flushed=%v", w.Code, w.Body.String(), w.Flushed)
		}
	})
	host := "127.0.0.1:12345"
	req := httptest.NewRequest("POST", "http://"+host+"/nonce/api/quit", strings.NewReader(`{}`))
	req.Header.Set("Origin", "http://"+host)
	req.Header.Set("Content-Type", "application/json")
	handler(a, "/nonce/", host).ServeHTTP(w, req)
	if !a.state().Closing || w.Header().Get("Connection") != "close" {
		t.Fatal("quit did not close the app and connection")
	}
	op, err := req.Body.Read(make([]byte, 1))
	if op != 0 || err != io.EOF {
		t.Fatal("quit request body not drained")
	}
}

// Real TCP, connection-close clients just like the external Windows QA.
// A quit notification wakes Shutdown concurrently with the live handler.
func TestQuitTCPAcknowledgementAndGracefulShutdown(t *testing.T) {
	for i := 0; i < 32; i++ {
		l, err := net.Listen("tcp4", "127.0.0.1:0")
		if err != nil {
			t.Fatal(err)
		}
		host := l.Addr().String()
		quit, finished := make(chan struct{}), make(chan error, 1)
		a := newApp(Installation{t.TempDir()}, Source{}, func() { close(quit) })
		srv := &http.Server{Handler: handler(a, "/nonce/", host), ReadTimeout: time.Second, WriteTimeout: time.Second}
		go srv.Serve(l)
		go func() {
			<-quit
			a.shutdown()
			ctx, cancel := context.WithTimeout(context.Background(), time.Second)
			defer cancel()
			finished <- srv.Shutdown(ctx)
		}()
		func() {
			defer srv.Close()
			client := &http.Client{Timeout: 2 * time.Second, Transport: &http.Transport{DisableKeepAlives: true}}
			defer client.CloseIdleConnections()
			req, _ := http.NewRequest("POST", "http://"+host+"/nonce/api/quit", strings.NewReader(`{}`))
			req.Header.Set("Origin", "http://"+host)
			req.Header.Set("Content-Type", "application/json")
			res, err := client.Do(req)
			if err != nil {
				t.Fatal(i, err)
			}
			body, err := io.ReadAll(res.Body)
			res.Body.Close()
			if res.StatusCode != http.StatusOK || err != nil || string(body) != `{"ok":true}` {
				t.Fatalf("attempt %d: status=%d, body=%q, err=%v", i, res.StatusCode, body, err)
			}
			select {
			case err = <-finished:
				if err != nil {
					t.Fatal(err)
				}
			case <-time.After(2 * time.Second):
				t.Fatal("shutdown did not finish")
			}
		}()
	}
}
