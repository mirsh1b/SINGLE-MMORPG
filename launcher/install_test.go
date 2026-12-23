package main

import (
	"archive/zip"
	"bytes"
	"context"
	"errors"
	"net/http"
	"net/http/httptest"
	"net/url"
	"os"
	"path/filepath"
	"strings"
	"testing"
)

func archive(t *testing.T, files map[string]string, symlink bool) []byte {
	t.Helper()
	var b bytes.Buffer
	z := zip.NewWriter(&b)
	for n, s := range files {
		h := &zip.FileHeader{Name: n}
		if symlink {
			h.SetMode(os.ModeSymlink | 0777)
		}
		w, e := z.CreateHeader(h)
		if e != nil {
			t.Fatal(e)
		}
		w.Write([]byte(s))
	}
	if e := z.Close(); e != nil {
		t.Fatal(e)
	}
	return b.Bytes()
}
func TestArchiveRejectsTraversalAndSymlinks(t *testing.T) {
	for _, tc := range []struct {
		name    string
		symlink bool
	}{{"../escaped", false}, {"/absolute", false}, {"link", true}, {"not-in-manifest", false}} {
		box := t.TempDir()
		stage := filepath.Join(box, "stage")
		os.Mkdir(stage, 0700)
		file := filepath.Join(box, "x.zip")
		os.WriteFile(file, archive(t, map[string]string{tc.name: "x"}, tc.symlink), 0600)
		p := Package{Entry: "game", Files: map[string]string{"game": hash([]byte("x"))}}
		if extractPackage(file, stage, p, func(int64, int64) {}) == nil {
			t.Fatal("bad package accepted", tc)
		}
		if _, e := os.Stat(filepath.Join(box, "escaped")); !os.IsNotExist(e) {
			t.Fatal("escaped staging")
		}
	}
}
func TestInstallRepairRepeatOfflineAndRollback(t *testing.T) {
	bytes1 := archive(t, map[string]string{"game": "#!/bin/sh\nexit 0\n", "story.dat": "world"}, false)
	bytes2 := archive(t, map[string]string{"game": "#!/bin/sh\nexit 0\n", "story.dat": "new world"}, false)
	count := 0
	payload := bytes1
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) { count++; w.Write(payload) }))
	defer server.Close()
	source := Source{server.Client(), server.URL, func(u *url.URL) bool { return u.String() == server.URL }}
	game := Installation{t.TempDir()}
	funcNoop := func(string, int64, int64) {}
	p := Package{Asset: "game.zip", URL: server.URL, Size: int64(len(bytes1)), SHA256: hash(bytes1), Entry: "game", Files: map[string]string{"game": hash([]byte("#!/bin/sh\nexit 0\n")), "story.dat": hash([]byte("world"))}}
	a := Asset{Name: p.Asset, URL: p.URL, Size: p.Size}
	installed, e := game.install(context.Background(), source, a, p, "1.0.0", funcNoop)
	if e != nil {
		t.Fatal(e)
	}
	if _, e = game.install(context.Background(), source, a, p, "1.0.0", funcNoop); e != nil || count != 1 {
		t.Fatal("repeat fetched unnecessarily", e, count)
	}
	faulty := p
	faulty.SHA256 = hash(bytes2)
	if _, e = game.install(context.Background(), source, a, faulty, "2.0.0", funcNoop); e == nil {
		t.Fatal("bad download activated")
	}
	if old, e := game.current(); e != nil || old.Version != "1.0.0" {
		t.Fatal("old install lost")
	}
	if runtimeOSUnix() {
		if e = game.launch(installed); e != nil {
			t.Fatal("offline launch", e)
		}
	} // no requests by launch
	oldRoot := game.rootFor(installed)
	os.WriteFile(filepath.Join(oldRoot, "story.dat"), []byte("broken"), 0600)
	fixed, e := game.install(context.Background(), source, a, p, "1.0.0", funcNoop)
	if e != nil || fixed.Directory == installed.Directory {
		t.Fatal("repair did not preserve old tree", e)
	}
	if data, e := os.ReadFile(filepath.Join(oldRoot, "story.dat")); e != nil || string(data) != "broken" {
		t.Fatal("damaged tree changed")
	}
	payload = bytes2
	p.Size = int64(len(bytes2))
	a.Size = p.Size
	p.SHA256 = hash(bytes2)
	p.Files["story.dat"] = hash([]byte("new world"))
	next, e := game.install(context.Background(), source, a, p, "2.0.0", funcNoop)
	if e != nil || next.Version != "2.0.0" {
		t.Fatal(e)
	}
	if _, e = game.install(context.Background(), source, a, p, "1.0.0", funcNoop); e == nil {
		t.Fatal("downgrade accepted")
	}
}
func runtimeOSUnix() bool { return os.PathSeparator == '/' }
func TestSelfSwapRollback(t *testing.T) {
	d := t.TempDir()
	helperDir := filepath.Join(d, ".launcher-next-test")
	os.Mkdir(helperDir, 0700)
	src := filepath.Join(helperDir, "update")
	target := filepath.Join(d, "launcher")
	os.WriteFile(src, []byte("new"), 0700)
	os.WriteFile(target, []byte("old"), 0700)
	if e := applyCandidate(src, target, hash([]byte("new")), func(string) error { return errors.New("failed launch") }); e == nil {
		t.Fatal("missing failed boot")
	}
	b, _ := os.ReadFile(target)
	if string(b) != "old" {
		t.Fatal("rollback failed")
	}
	e := applyCandidate(src, target, hash([]byte("new")), func(path string) error {
		b, _ := os.ReadFile(path)
		if !strings.EqualFold(string(b), "new") {
			return errors.New("not installed")
		}
		return nil
	})
	if e != nil {
		t.Fatal(e)
	}
	b, _ = os.ReadFile(target)
	if string(b) != "new" {
		t.Fatal("old executable remained")
	}
}
