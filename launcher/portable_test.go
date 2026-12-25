package main

import (
	"os"
	"path/filepath"
	"runtime"
	"testing"
)

func TestPortableRootDependsOnExecutableNotWorkingDirectory(t *testing.T) {
	base := filepath.Join(t.TempDir(), "Games With Spaces", "Игры")
	if e := os.MkdirAll(base, 0700); e != nil {
		t.Fatal(e)
	}
	exe := filepath.Join(base, "SINGLE MMORPG.exe")
	if e := os.WriteFile(exe, []byte("fixture"), 0700); e != nil {
		t.Fatal(e)
	}
	got, e := portableFromExecutable(exe)
	want := filepath.Join(base, portableFolder)
	if e != nil || got != want {
		t.Fatal(got, want, e)
	}
	if e = preparePortable(got); e != nil {
		t.Fatal(e)
	}
	for _, p := range []string{"data", "games"} {
		if f, e := os.Stat(filepath.Join(got, p)); e != nil || !f.IsDir() {
			t.Fatal(p, e)
		}
	}
	// Runtime selection is independent of env-based legacy root.
	t.Setenv("LOCALAPPDATA", filepath.Join(t.TempDir(), "AppData"))
	got, e = dataDirectory("")
	actual, e2 := os.Executable()
	want, e3 := portableFromExecutable(actual)
	if e != nil || e2 != nil || e3 != nil || got != want {
		t.Fatal(got, want, e, e2, e3)
	}
	explicit := filepath.Join(base, "fixture override")
	if got, e = dataDirectory(explicit); e != nil || got != explicit {
		t.Fatal(got, e)
	}
}
func TestPortableBlockedPathDoesNotFallBack(t *testing.T) {
	path := filepath.Join(t.TempDir(), "file")
	if e := os.WriteFile(path, []byte("original"), 0600); e != nil {
		t.Fatal(e)
	}
	if e := preparePortable(path); e == nil {
		t.Fatal("file accepted as directory")
	}
	b, e := os.ReadFile(path)
	if e != nil || string(b) != "original" {
		t.Fatal(e)
	}
	if runtime.GOOS != "windows" {
		p := filepath.Join(t.TempDir(), "read-only")
		if e = os.Mkdir(p, 0500); e != nil {
			t.Fatal(e)
		}
		defer os.Chmod(p, 0700)
		if probe, e := os.CreateTemp(p, "probe-"); e == nil {
			probe.Close()
			os.Remove(probe.Name())
			t.Log("permission check skipped for privileged user")
		} else if e = preparePortable(filepath.Join(p, portableFolder)); e == nil {
			t.Fatal("read-only parent accepted")
		}
	}
}
func makeLegacy(t *testing.T, root string) Installed {
	t.Helper()
	data := []byte("original game")
	p := Installed{Version: "0.1.0", Directory: "0.1.0-" + hash([]byte("package"))[:16], Entry: "game.exe", Files: map[string]string{"game.exe": hash(data)}, PackageHash: hash([]byte("package"))}
	i := Installation{root}
	if e := os.MkdirAll(i.rootFor(p), 0700); e != nil {
		t.Fatal(e)
	}
	if e := os.WriteFile(filepath.Join(i.rootFor(p), p.Entry), data, 0700); e != nil {
		t.Fatal(e)
	}
	if e := atomicJSON(i.pointer(), p); e != nil {
		t.Fatal(e)
	}
	return p
}
func TestMigrateVerifiedLegacyWithoutDeletingData(t *testing.T) {
	old := Installation{filepath.Join(t.TempDir(), "legacy AppData")}
	next := Installation{filepath.Join(t.TempDir(), "portable with spaces", portableFolder)}
	p := makeLegacy(t, old.Root)
	if e := os.WriteFile(filepath.Join(old.Root, "do-not-touch-save"), []byte("save"), 0600); e != nil {
		t.Fatal(e)
	}
	if e := preparePortable(next.Root); e != nil {
		t.Fatal(e)
	}
	if e := migrateLegacy(old.Root, next.Root); e != nil {
		t.Fatal(e)
	}
	got, e := next.current()
	if e != nil || got.Version != p.Version || got.PackageHash != p.PackageHash {
		t.Fatal(got, e)
	}
	if e = next.verify(got, func(int64, int64) {}); e != nil {
		t.Fatal(e)
	}
	if e = old.verify(p, func(int64, int64) {}); e != nil {
		t.Fatal(e)
	}
	if b, e := os.ReadFile(filepath.Join(old.Root, "do-not-touch-save")); e != nil || string(b) != "save" {
		t.Fatal(e)
	}
	if _, e = os.Stat(filepath.Join(next.Root, "do-not-touch-save")); !os.IsNotExist(e) {
		t.Fatal("non-manifest data copied", e)
	}
	// Never replace an already present portable pointer, even if old files change.
	if e = os.WriteFile(filepath.Join(old.rootFor(p), p.Entry), []byte("tampered"), 0600); e != nil {
		t.Fatal(e)
	}
	if e = migrateLegacy(old.Root, next.Root); e != nil {
		t.Fatal(e)
	}
	if e = next.verify(got, func(int64, int64) {}); e != nil {
		t.Fatal(e)
	}
	other := Installation{filepath.Join(t.TempDir(), portableFolder)}
	if e = preparePortable(other.Root); e != nil {
		t.Fatal(e)
	}
	if e = migrateLegacy(old.Root, other.Root); e != nil {
		t.Fatal(e)
	}
	if _, e = other.current(); !os.IsNotExist(e) {
		t.Fatal("corrupt legacy installed", e)
	}
}
