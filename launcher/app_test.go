package main

import (
	"context"
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"net/url"
	"os"
	"path/filepath"
	"strconv"
	"strings"
	"testing"
	"time"
)

func idle(t *testing.T, a *App) View {
	t.Helper()
	until := time.Now().Add(5 * time.Second)
	for time.Now().Before(until) {
		s := a.state()
		if !s.Busy {
			return s
		}
		time.Sleep(10 * time.Millisecond)
	}
	t.Fatal("app never became idle")
	return View{}
}
func TestAppInstallVerifyAndPlayWithNetworkUnavailable(t *testing.T) {
	if !runtimeOSUnix() {
		t.Skip("shell fixture for a Linux/macOS test only")
	}
	dir := filepath.Join(t.TempDir(), "portable with spaces")
	if e := preparePortable(dir); e != nil {
		t.Fatal(e)
	}
	marker := filepath.Join(dir, "game-started")
	saveRoot := filepath.Join(dir, "data")
	script := "#!/bin/sh\ntest \"$1\" = -- && test \"$2\" = --save-root && test \"$3\" = " + strconv.Quote(saveRoot) + " || exit 17\nprintf done > " + strconv.Quote(marker) + "\n"
	bundle := archive(t, map[string]string{"game": script, "world.pck": "original data"}, false)
	var release GHRelease
	var manifest []byte
	assets := 0
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		switch r.URL.Path {
		case "/latest":
			json.NewEncoder(w).Encode(release)
		case "/manifest":
			w.Write(manifest)
		case "/bundle":
			assets++
			w.Write(bundle)
		default:
			http.NotFound(w, r)
		}
	}))
	s := Source{srv.Client(), srv.URL + "/latest", func(u *url.URL) bool { return strings.HasPrefix(u.String(), srv.URL+"/") }}
	p := Package{Asset: "game.zip", URL: srv.URL + "/bundle", Size: int64(len(bundle)), SHA256: hash(bundle), Entry: "game", Files: map[string]string{"game": hash([]byte(script)), "world.pck": hash([]byte("original data"))}}
	m := Manifest{Schema: 1, Channel: "stable", Game: &Component{Version: "0.1.1", Platforms: map[string]Package{platform(): p}}}
	manifest, _ = json.Marshal(m)
	release = GHRelease{Tag: "v0.1.1", Assets: []Asset{{Name: manifestName, URL: srv.URL + "/manifest", Size: int64(len(manifest)), Digest: "sha256:" + hash(manifest)}, {Name: p.Asset, URL: p.URL, Size: p.Size, Digest: "sha256:" + p.SHA256}}}
	a := newApp(Installation{dir}, s, func() {})
	if e := a.check(); e != nil {
		t.Fatal(e)
	}
	v := idle(t, a)
	if !v.CanInstall || v.CanPlay || !v.Connected {
		t.Fatal(v)
	}
	if e := a.gameUpdate(); e != nil {
		t.Fatal(e)
	}
	v = idle(t, a)
	if !v.CanPlay || v.GameVersion != "0.1.1" || v.CanInstall || assets != 1 {
		t.Fatal(v, assets)
	}
	if e := a.verify(); e != nil {
		t.Fatal(e)
	}
	if v = idle(t, a); !v.CanPlay {
		t.Fatal(v)
	}
	srv.Close()
	if e := a.check(); e != nil {
		t.Fatal(e)
	}
	v = idle(t, a)
	if !v.CanPlay || v.Connected || v.CanInstall {
		t.Fatal(v)
	}
	if e := a.play(); e != nil {
		t.Fatal(e)
	}
	v = idle(t, a)
	for j := 0; j < 20; j++ {
		if _, e := os.Stat(marker); e == nil {
			break
		}
		time.Sleep(20 * time.Millisecond)
	}
	if b, e := os.ReadFile(marker); e != nil || string(b) != "done" {
		t.Fatal("actual offline process did not start", v, e)
	}
	if assets != 1 {
		t.Fatal("offline play redownloaded game")
	}
}
func TestInterruptedTransferRemovesStaging(t *testing.T) {
	payload := []byte("complete fixture")
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Length", strconv.Itoa(len(payload)))
		w.Write(payload[:3])
		w.(http.Flusher).Flush()
	}))
	defer srv.Close()
	s := Source{srv.Client(), srv.URL, func(u *url.URL) bool { return u.String() == srv.URL }}
	p := Package{Asset: "game.zip", URL: srv.URL, Size: int64(len(payload)), SHA256: hash(payload)}
	f := filepath.Join(t.TempDir(), "stage.zip")
	if e := s.download(context.Background(), Asset{Name: p.Asset, URL: p.URL, Size: p.Size}, p, f, func(int64, int64) {}); e == nil {
		t.Fatal("interrupted content activated")
	}
	if _, e := os.Stat(f); !os.IsNotExist(e) {
		t.Fatal("partial download retained")
	}
}
