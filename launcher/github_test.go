package main

import (
	"context"
	"crypto/ed25519"
	"crypto/rand"
	"encoding/hex"
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"net/url"
	"strings"
	"testing"
)

func TestActualReleaseMetadataAndPinnedSignature(t *testing.T) {
	var latest GHRelease
	var data, sig []byte
	payload := []byte("sample launcher fixture")
	status := 200
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		switch r.URL.Path {
		case "/latest":
			w.WriteHeader(status)
			json.NewEncoder(w).Encode(latest)
		case "/manifest":
			w.Write(data)
		case "/sig":
			w.Write(sig)
		case "/launcher":
			w.Write(payload)
		default:
			w.WriteHeader(404)
		}
	}))
	defer srv.Close()
	s := Source{srv.Client(), srv.URL + "/latest", func(u *url.URL) bool { return strings.HasPrefix(u.String(), srv.URL+"/") }}
	p := Package{Asset: "launcher", URL: srv.URL + "/launcher", Size: int64(len(payload)), SHA256: hash(payload)}
	m := Manifest{Schema: 1, Channel: "stable", Launcher: &Component{Version: "0.2.0", Platforms: map[string]Package{platform(): p}}}
	data, _ = json.Marshal(m)
	pk, sk, e := ed25519.GenerateKey(rand.Reader)
	if e != nil {
		t.Fatal(e)
	}
	sig = ed25519.Sign(sk, data)
	latest = GHRelease{Tag: "v0.2.0", PublishedAt: "2026-03-04T10:00:00Z", Assets: []Asset{{Name: manifestName, URL: srv.URL + "/manifest", Size: int64(len(data)), Digest: "sha256:" + hash(data)}, {Name: manifestName + ".sig", URL: srv.URL + "/sig", Size: int64(len(sig))}, {Name: p.Asset, URL: p.URL, Size: p.Size, Digest: "sha256:" + p.SHA256, CreatedAt: "2026-03-04T11:22:33Z"}}}
	previous := embeddedPublicKey
	defer func() { embeddedPublicKey = previous }()
	embeddedPublicKey = hex.EncodeToString(pk)
	r, e := s.latest(context.Background())
	if e != nil || !r.Signed || r.Manifest.Launcher.Version != "0.2.0" {
		t.Fatal(r, e)
	}
	if r.dateFor(p) != "2026-03-04T11:22:33Z" {
		t.Fatal("actual GitHub package date", r.dateFor(p))
	}
	sig[0] ^= 1
	if _, e = s.latest(context.Background()); e == nil {
		t.Fatal("wrong signature accepted")
	}
	sig = ed25519.Sign(sk, data)
	latest.Assets[2].Digest = "sha256:" + hash([]byte("wrong"))
	if _, e = s.latest(context.Background()); e == nil {
		t.Fatal("inconsistent GitHub metadata accepted")
	}
	latest.Assets[2].Digest = "sha256:" + p.SHA256
	latest.Pre = true
	if _, e = s.latest(context.Background()); e != ErrNoRelease {
		t.Fatal("unstable release accepted", e)
	}
	latest.Pre = false
	status = 404
	if _, e = s.latest(context.Background()); e != ErrNoRelease {
		t.Fatal(e)
	}
}
