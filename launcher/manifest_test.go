package main

import (
	"bytes"
	"context"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"net/url"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func hash(b []byte) string { h := sha256.Sum256(b); return hex.EncodeToString(h[:]) }
func TestManifestAndPaths(t *testing.T) {
	for _, p := range []string{"../outside", "a/../b", "C:/Windows/a", "a\\b", "/x", "NUL.txt", "a/COM9.txt", "foo. ", "a//b"} {
		if safePath(p) {
			t.Errorf("unsafe accepted: %s", p)
		}
	}
	m := Manifest{1, "stable", &Component{"1.2.3", map[string]Package{"windows-x86_64": {"game.zip", "https://github.com/x/y", 1, hash([]byte("x")), "offline-mmorpg.exe", map[string]string{"offline-mmorpg.exe": hash([]byte("x"))}}}}, nil}
	b, _ := json.Marshal(m)
	if _, e := parseManifest(bytes.NewReader(b)); e != nil {
		t.Fatal(e)
	}
	m.Game.Platforms["windows-x86_64"].Files["OFFLINE-MMORPG.EXE"] = hash([]byte("x"))
	b, _ = json.Marshal(m)
	if _, e := parseManifest(bytes.NewReader(b)); e == nil {
		t.Fatal("case collision allowed")
	}
	if compareVersion("1.10.0", "1.9.9") != 1 || compareVersion("1.0.0", "1.0.0") != 0 || compareVersion("1.0.0", "2.0.0") != -1 {
		t.Fatal("wrong version ordering")
	}
}
func TestDownloadFailureAndMissingRelease(t *testing.T) {
	payload := []byte("verified content")
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		switch r.URL.Path {
		case "/asset":
			w.Write(payload)
		case "/short":
			w.Write(payload[:3])
		default:
			w.WriteHeader(404)
		}
	}))
	defer srv.Close()
	s := Source{srv.Client(), srv.URL + "/latest", func(u *url.URL) bool { return strings.HasPrefix(u.String(), srv.URL+"/") }}
	if _, e := s.latest(context.Background()); e != ErrNoRelease {
		t.Fatal(e)
	}
	for _, test := range []struct {
		path, digest string
		ok           bool
	}{{"asset", hash(payload), true}, {"short", hash(payload), false}, {"asset", hash([]byte("wrong")), false}} {
		file := filepath.Join(t.TempDir(), "bundle")
		a := Asset{Name: "bundle", URL: srv.URL + "/" + test.path, Size: int64(len(payload))}
		p := Package{Asset: a.Name, URL: a.URL, Size: a.Size, SHA256: test.digest}
		err := s.download(context.Background(), a, p, file, func(int64, int64) {})
		if (err == nil) != test.ok {
			t.Fatal(test, err)
		}
		_, err = os.Stat(file)
		if (err == nil) != test.ok {
			t.Fatal("partial file retained", test)
		}
	}
}
