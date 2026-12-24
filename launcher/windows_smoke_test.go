//go:build windows

package main

import (
	"context"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"io"
	"net/http"
	"net/http/httptest"
	"net/url"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"sync"
	"testing"
	"time"
)

// Builds a genuine Windows process, never an executable placeholder. It
// checks the actual CLI and writes a marker only into the supplied save-root.
func windowsFixture(t *testing.T, version string) []byte {
	t.Helper()
	dir := t.TempDir()
	src := filepath.Join(dir, "main.go")
	exe := filepath.Join(dir, "fixture.exe")
	program := fmt.Sprintf(`package main
import("os";"path/filepath")
func main(){
 if len(os.Args)!=4||os.Args[1]!="--"||os.Args[2]!="--save-root"{os.Exit(17)}
 if e:=os.WriteFile(filepath.Join(os.Args[3],"fixture-started"),[]byte(%q),0600);e!=nil{os.Exit(18)}
}`, version)
	if e := os.WriteFile(src, []byte(program), 0600); e != nil {
		t.Fatal(e)
	}
	c := exec.Command("go", "build", "-buildvcs=false", "-trimpath", "-o", exe, src)
	c.Dir = dir
	if b, e := c.CombinedOutput(); e != nil {
		t.Fatalf("fixture native build: %v\n%s", e, b)
	}
	b, e := os.ReadFile(exe)
	if e != nil {
		t.Fatal(e)
	}
	if len(b) < 1024 || string(b[:2]) != "MZ" {
		t.Fatal("not a Windows executable")
	}
	return b
}

func TestHostedWindowsActualInstallUpdateAndOffline(t *testing.T) {
	one, two := windowsFixture(t, "one"), windowsFixture(t, "two")
	type fixture struct {
		game, archive []byte
		version       string
	}
	f1 := fixture{one, archive(t, map[string]string{"game.exe": string(one), "world.pck": "test data v1"}, false), "1.0.0"}
	f2 := fixture{two, archive(t, map[string]string{"game.exe": string(two), "world.pck": "test data v2"}, false), "2.0.0"}

	var release GHRelease
	var manifest, body []byte
	var fixtureMu sync.RWMutex
	srv := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		fixtureMu.RLock()
		defer fixtureMu.RUnlock()
		switch r.URL.Path {
		case "/latest":
			_ = json.NewEncoder(w).Encode(release)
		case "/manifest":
			_, _ = w.Write(manifest)
		case "/bundle":
			_, _ = w.Write(body)
		default:
			http.NotFound(w, r)
		}
	}))
	defer srv.Close()
	source := Source{srv.Client(), srv.URL + "/latest", func(u *url.URL) bool { return strings.HasPrefix(u.String(), srv.URL+"/") }}
	publishFixture := func(f fixture, packageHash string) {
		fixtureMu.Lock()
		defer fixtureMu.Unlock()
		if packageHash == "" {
			packageHash = hash(f.archive)
		}
		data := "test data v1"
		if f.version == "2.0.0" {
			data = "test data v2"
		}
		p := Package{Asset: "game.zip", URL: srv.URL + "/bundle", Size: int64(len(f.archive)), SHA256: packageHash, Entry: "game.exe",
			Files: map[string]string{"game.exe": hash(f.game), "world.pck": hash([]byte(data))}}
		m := Manifest{Schema: 1, Channel: "stable", Game: &Component{Version: f.version, Platforms: map[string]Package{platform(): p}}}
		manifest, _ = json.Marshal(m)
		release = GHRelease{Tag: "v" + f.version, Assets: []Asset{
			{Name: manifestName, URL: srv.URL + "/manifest", Size: int64(len(manifest)), Digest: "sha256:" + hash(manifest)},
			{Name: p.Asset, URL: p.URL, Size: p.Size, Digest: "sha256:" + p.SHA256},
		}}
		body = f.archive
	}
	dir := filepath.Join(t.TempDir(), "Portable Games Игры", portableFolder)
	if e := preparePortable(dir); e != nil {
		t.Fatal(e)
	}
	sentinel := filepath.Join(dir, "data", "save-sentinel.dat")
	if e := os.WriteFile(sentinel, []byte("original save"), 0600); e != nil {
		t.Fatal(e)
	}
	app := newApp(Installation{dir}, source, func() {})
	publishFixture(f1, "")
	if e := app.check(); e != nil {
		t.Fatal(e)
	}
	if v := idle(t, app); !v.CanInstall || v.CanPlay {
		t.Fatal(v)
	}
	if e := app.gameUpdate(); e != nil {
		t.Fatal(e)
	}
	if v := idle(t, app); !v.CanPlay || v.GameVersion != "1.0.0" {
		t.Fatal(v)
	}
	old, e := app.game.current()
	if e != nil {
		t.Fatal(e)
	}

	// Metadata advertises a different hash: download must not activate it.
	publishFixture(f2, hash([]byte("tampered")))
	if e = app.check(); e != nil {
		t.Fatal(e)
	}
	idle(t, app)
	if e = app.gameUpdate(); e != nil {
		t.Fatal(e)
	}
	idle(t, app)
	if v, e := app.game.current(); e != nil || v.Version != "1.0.0" || v.Directory != old.Directory {
		t.Fatal(v, e)
	}
	publishFixture(f2, "")
	if e = app.check(); e != nil {
		t.Fatal(e)
	}
	idle(t, app)
	if e = app.gameUpdate(); e != nil {
		t.Fatal(e)
	}
	if v := idle(t, app); !v.CanPlay || v.GameVersion != "2.0.0" {
		t.Fatal(v)
	}
	if e = app.game.verify(old, func(int64, int64) {}); e != nil {
		t.Fatal("old version not preserved", e)
	}
	if b, e := os.ReadFile(sentinel); e != nil || string(b) != "original save" {
		t.Fatal("save changed", e)
	}
	srv.Close() // actual offline local launch; no local fixture server remains.
	if e = app.check(); e != nil {
		t.Fatal(e)
	}
	if v := idle(t, app); !v.CanPlay || v.Connected {
		t.Fatal(v)
	}
	if e = app.play(); e != nil {
		t.Fatal(e)
	}
	idle(t, app)
	marker := filepath.Join(dir, "data", "fixture-started")
	until := time.Now().Add(10 * time.Second)
	for time.Now().Before(until) {
		if b, e := os.ReadFile(marker); e == nil && string(b) == "two" {
			return
		}
		time.Sleep(50 * time.Millisecond)
	}
	t.Fatal("actual installed Windows fixture executable did not receive portable save-root")
}

// Optional only in the export job: supply the actual built ZIP and release
// manifest after the workflow has exported Godot. This uses the real install
// implementation against a test-only loopback transport, not a fake Release.
func TestHostedWindowsActualExportInstall(t *testing.T) {
	packagePath := os.Getenv("SINGLE_QA_WINDOWS_PACKAGE")
	manifestPath := os.Getenv("SINGLE_QA_WINDOWS_MANIFEST")
	if packagePath == "" && manifestPath == "" {
		t.Skip("requires actual exported game package and manifest")
	}
	if packagePath == "" || manifestPath == "" {
		t.Fatal("both SINGLE_QA_WINDOWS_PACKAGE and SINGLE_QA_WINDOWS_MANIFEST required")
	}
	packagePath, e := filepath.Abs(packagePath)
	if e != nil {
		t.Fatal(e)
	}
	manifestPath, e = filepath.Abs(manifestPath)
	if e != nil {
		t.Fatal(e)
	}
	f, e := os.Open(manifestPath)
	if e != nil {
		t.Fatal(e)
	}
	m, e := parseManifest(f)
	f.Close()
	if e != nil || m.Game == nil {
		t.Fatal("real manifest", e)
	}
	pack, ok := m.Game.Platforms[platform()]
	if !ok {
		t.Fatal("Windows package absent")
	}
	if filepath.Base(packagePath) != pack.Asset {
		t.Fatal("asset filename differs from real manifest")
	}
	f, e = os.Open(packagePath)
	if e != nil {
		t.Fatal(e)
	}
	h := sha256.New()
	n, e := io.Copy(h, io.LimitReader(f, maxPackage+1))
	f.Close()
	if e != nil || n != pack.Size || hex.EncodeToString(h.Sum(nil)) != pack.SHA256 {
		t.Fatal("actual package size/hash mismatch", e)
	}
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path != "/verified-game.zip" {
			http.NotFound(w, r)
			return
		}
		http.ServeFile(w, r, packagePath)
	}))
	defer server.Close()
	pack.URL = server.URL + "/verified-game.zip"
	source := Source{server.Client(), server.URL, func(u *url.URL) bool { return u.String() == pack.URL }}
	dir := filepath.Join(t.TempDir(), "Native Windows Export Игры", portableFolder)
	if e = preparePortable(dir); e != nil {
		t.Fatal(e)
	}
	game := Installation{dir}
	data := filepath.Join(dir, "data")
	sentinel := filepath.Join(data, "save-sentinel.dat")
	if e = os.WriteFile(sentinel, []byte("existing player save"), 0600); e != nil {
		t.Fatal(e)
	}
	ctx, cancel := context.WithTimeout(context.Background(), 3*time.Minute)
	defer cancel()
	p, e := game.install(ctx, source, Asset{Name: pack.Asset, URL: pack.URL, Size: pack.Size}, pack, m.Game.Version, func(string, int64, int64) {})
	if e != nil {
		t.Fatal("real package install on Windows", e)
	}
	if e = game.verify(p, func(int64, int64) {}); e != nil {
		t.Fatal("real package verify", e)
	}
	if b, e := os.ReadFile(sentinel); e != nil || string(b) != "existing player save" {
		t.Fatal("install altered existing data", e)
	}
	server.Close()
	// Actual *installed* Godot executable, not the small fixture above.
	boot, cancelBoot := context.WithTimeout(context.Background(), 90*time.Second)
	defer cancelBoot()
	logPath := filepath.Join(t.TempDir(), "actual-godot.log")
	cmd := exec.CommandContext(boot, filepath.Join(game.rootFor(p), filepath.FromSlash(p.Entry)),
		"--headless", "--verbose", "--log-file", logPath, "--quit-after", "180", "--", "--save-root", data)
	cmd.Dir = game.rootFor(p)
	out, e := cmd.CombinedOutput()
	log, logErr := os.ReadFile(logPath)
	evidence := string(out) + "\n" + string(log)
	if e != nil || logErr != nil || !strings.Contains(evidence, "Godot Engine v4.8") {
		t.Fatalf("actual installed Godot startup failed: %v / log %v\n%s", e, logErr, evidence)
	}
	for _, bad := range []string{"SCRIPT ERROR", "ERROR:", "Failed to load GDExtension", "Cannot load library"} {
		if strings.Contains(evidence, bad) {
			t.Fatalf("actual exported game reported %s\n%s", bad, evidence)
		}
	}
	t.Logf("native Windows installed and booted actual export %s; verified %d files", p.Version, len(p.Files))
}
