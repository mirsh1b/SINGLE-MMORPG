package main

import (
	"context"
	"encoding/json"
	"net/http"
	"net/http/httptest"
	"net/url"
	"os"
	"path/filepath"
	"strings"
	"testing"
	"time"
)

func TestCloseCancelsDownloadJoinsAndPreservesPointer(t *testing.T) {
	dir := t.TempDir()
	if e := preparePortable(dir); e != nil {
		t.Fatal(e)
	}
	i := Installation{dir}
	oldData := []byte("old verified game")
	oldHash := hash(oldData)
	prior := Installed{Version: "1.0.0", Directory: "1.0.0-" + oldHash[:16], Entry: "game.exe", Files: map[string]string{"game.exe": oldHash}, PackageHash: oldHash}
	if e := os.MkdirAll(i.rootFor(prior), 0700); e != nil {
		t.Fatal(e)
	}
	if e := os.WriteFile(filepath.Join(i.rootFor(prior), prior.Entry), oldData, 0700); e != nil {
		t.Fatal(e)
	}
	if e := atomicJSON(i.pointer(), prior); e != nil {
		t.Fatal(e)
	}
	pointer, _ := os.ReadFile(i.pointer())
	sentinel := filepath.Join(dir, "data", "existing-save")
	if e := os.WriteFile(sentinel, []byte("keep"), 0600); e != nil {
		t.Fatal(e)
	}
	bundle := archive(t, map[string]string{"game.exe": "new", "world.pck": "world"}, false)
	requested := make(chan struct{})
	cancelled := make(chan struct{})
	var manifest []byte
	var release GHRelease
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		switch r.URL.Path {
		case "/latest":
			_ = json.NewEncoder(w).Encode(release)
		case "/manifest":
			_, _ = w.Write(manifest)
		case "/bundle":
			_, _ = w.Write(bundle[:5])
			w.(http.Flusher).Flush()
			close(requested)
			<-r.Context().Done()
			close(cancelled)
		default:
			http.NotFound(w, r)
		}
	}))
	defer srv.Close()
	source := Source{srv.Client(), srv.URL + "/latest", func(u *url.URL) bool { return strings.HasPrefix(u.String(), srv.URL+"/") }}
	p := Package{Asset: "game.zip", URL: srv.URL + "/bundle", Size: int64(len(bundle)), SHA256: hash(bundle), Entry: "game.exe", Files: map[string]string{"game.exe": hash([]byte("new")), "world.pck": hash([]byte("world"))}}
	manifest, _ = json.Marshal(Manifest{Schema: 1, Channel: "stable", Game: &Component{Version: "2.0.0", Platforms: map[string]Package{platform(): p}}})
	release = GHRelease{Tag: "v2.0.0", PublishedAt: "2026-01-02T03:04:05Z", Assets: []Asset{{Name: manifestName, URL: srv.URL + "/manifest", Size: int64(len(manifest)), Digest: "sha256:" + hash(manifest)}, {Name: p.Asset, URL: p.URL, Size: p.Size, Digest: "sha256:" + p.SHA256}}}
	a := newApp(i, source, func() {})
	if e := a.check(); e != nil {
		t.Fatal(e)
	}
	before := idle(t, a)
	if !before.CanPlay || !before.CanInstall || before.GameLatestPublishedAt != "2026-01-02T03:04:05Z" {
		t.Fatal(before)
	}
	if e := a.gameUpdate(); e != nil {
		t.Fatal(e)
	}
	select {
	case <-requested:
	case <-time.After(5 * time.Second):
		t.Fatal("download never started")
	}
	done := make(chan struct{})
	go func() { a.shutdown(); close(done) }()
	select {
	case <-done:
	case <-time.After(5 * time.Second):
		t.Fatal("shutdown didn't join download")
	}
	select {
	case <-cancelled:
	case <-time.After(time.Second):
		t.Fatal("network request not cancelled")
	}
	after := a.state()
	if after.Busy || !after.Closing {
		t.Fatal(after)
	}
	if e := a.check(); e == nil {
		t.Fatal("operation admitted during close")
	}
	if got, _ := os.ReadFile(i.pointer()); string(got) != string(pointer) {
		t.Fatal("active pointer changed on cancellation")
	}
	if got, _ := os.ReadFile(sentinel); string(got) != "keep" {
		t.Fatal("save changed")
	}
	if e := i.verify(prior, func(int64, int64) {}); e != nil {
		t.Fatal(e)
	}
	stages, _ := filepath.Glob(filepath.Join(dir, ".install-*"))
	if len(stages) != 0 {
		t.Fatal("staging remains", stages)
	}
	for _, event := range after.Events {
		if event.Message == "Операция отменена" {
			return
		}
	}
	t.Fatal("real cancellation event missing")
}
func TestCancellationDuringExtractionAndHash(t *testing.T) {
	dir := t.TempDir()
	bundle := archive(t, map[string]string{"a": "first", "game.exe": strings.Repeat("second", 20000)}, false)
	archivePath := filepath.Join(dir, "game.zip")
	if e := os.WriteFile(archivePath, bundle, 0600); e != nil {
		t.Fatal(e)
	}
	stage := filepath.Join(dir, "stage")
	if e := os.Mkdir(stage, 0700); e != nil {
		t.Fatal(e)
	}
	ctx, cancel := context.WithCancel(context.Background())
	p := Package{Entry: "game.exe", Files: map[string]string{"a": hash([]byte("first")), "game.exe": hash([]byte(strings.Repeat("second", 20000)))}}
	if e := extractPackageContext(ctx, archivePath, stage, p, func(n, d int64) { cancel() }); e != context.Canceled {
		t.Fatal("extract did not stop", e)
	}
	if _, e := digestFileContext(ctx, archivePath); e != context.Canceled {
		t.Fatal("cancelled hash", e)
	}
	if entries, e := os.ReadDir(stage); e != nil || len(entries) != 1 {
		t.Fatal("processed next file despite cancellation", entries, e)
	}
}
func TestReleaseDateMetadataAndExactLauncherHash(t *testing.T) {
	dir := t.TempDir()
	exe := filepath.Join(dir, "launcher.exe")
	data := []byte("official launcher")
	if e := os.WriteFile(exe, data, 0700); e != nil {
		t.Fatal(e)
	}
	p := Package{Asset: "launcher.exe", SHA256: hash(data)}
	r := Release{PublishedAt: "2026-03-04T10:00:00Z", Assets: map[string]Asset{p.Asset: {Name: p.Asset, CreatedAt: "2026-03-04T11:22:33+00:00"}}}
	date := r.dateFor(p)
	if date != "2026-03-04T11:22:33Z" {
		t.Fatal(date)
	}
	if got := rememberLauncherRelease(context.Background(), dir, exe, p, launcherVersion, date); got != date {
		t.Fatal(got)
	}
	if got := readLauncherReceipt(context.Background(), dir, exe); got != date {
		t.Fatal(got)
	}
	if e := os.WriteFile(exe, []byte("different copy"), 0700); e != nil {
		t.Fatal(e)
	}
	if got := readLauncherReceipt(context.Background(), dir, exe); got != "" {
		t.Fatal("guessed installed release for different binary", got)
	}
	if got := (Release{}).dateFor(p); got != "" {
		t.Fatal("guessed missing publication time", got)
	}
	if normalizedDate("not a date") != "" {
		t.Fatal("invalid timestamp")
	}
}

func TestActualGameContinuesAfterLauncherShutdown(t *testing.T) {
	if !runtimeOSUnix() {
		t.Skip("shell fixture")
	}
	dir := t.TempDir()
	if e := preparePortable(dir); e != nil {
		t.Fatal(e)
	}
	// This actual child is intentionally long-lived. Launcher shutdown must
	// neither cancel it via CommandContext nor put it into the browser job.
	script := []byte("#!/bin/sh\nsleep 1\nprintf game-survives > \"$3/child-alive\"\n")
	h := hash(script)
	p := Installed{Version: "1.0.0", Directory: "1.0.0-" + h[:16], Entry: "game", Files: map[string]string{"game": h}, PackageHash: h}
	i := Installation{dir}
	if e := os.MkdirAll(i.rootFor(p), 0700); e != nil {
		t.Fatal(e)
	}
	if e := os.WriteFile(filepath.Join(i.rootFor(p), p.Entry), script, 0700); e != nil {
		t.Fatal(e)
	}
	if e := atomicJSON(i.pointer(), p); e != nil {
		t.Fatal(e)
	}
	a := newApp(i, Source{}, func() {})
	if e := a.play(); e != nil {
		t.Fatal(e)
	}
	v := idle(t, a)
	if v.Status != "Игра запущена" {
		t.Fatal(v)
	}
	a.shutdown()
	marker := filepath.Join(dir, "data", "child-alive")
	until := time.Now().Add(4 * time.Second)
	for time.Now().Before(until) {
		if b, e := os.ReadFile(marker); e == nil && string(b) == "game-survives" {
			return
		}
		time.Sleep(50 * time.Millisecond)
	}
	t.Fatal("actual game process was stopped with launcher")
}
