package main

import (
	"errors"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"runtime"
	"sort"
)

const portableFolder = "SINGLE-MMORPG"

// Normal launches use the actual executable's directory, never the CWD or
// AppData. The explicit test/legacy helper path remains supported.
func dataDirectory(explicit string) (string, error) {
	if explicit != "" {
		return filepath.Abs(explicit)
	}
	exe, err := os.Executable()
	if err != nil {
		return "", fmt.Errorf("не удалось найти файл лаунчера: %w", err)
	}
	return portableFromExecutable(exe)
}

func portableFromExecutable(exe string) (string, error) {
	exe, err := filepath.EvalSymlinks(exe)
	if err != nil {
		return "", err
	}
	exe, err = filepath.Abs(exe)
	if err != nil {
		return "", err
	}
	return filepath.Join(filepath.Dir(exe), portableFolder), nil
}

func legacyDirectory() (string, error) {
	if p := os.Getenv("LOCALAPPDATA"); p != "" && runtime.GOOS == "windows" {
		return filepath.Join(p, portableFolder), nil
	}
	p, e := os.UserConfigDir()
	if e != nil {
		return "", e
	}
	return filepath.Join(p, portableFolder), nil
}

func ensureRealDirectory(path string) error {
	if err := os.MkdirAll(path, 0700); err != nil {
		return err
	}
	fi, err := os.Lstat(path)
	if err != nil {
		return err
	}
	if !fi.IsDir() || fi.Mode()&os.ModeSymlink != 0 {
		return errors.New("папка установки не должна быть символической ссылкой или файлом")
	}
	return nil
}

func preparePortable(dir string) error {
	// Refuse to silently fall back into AppData on a read-only volume.
	fail := func(err error) error {
		return fmt.Errorf("нет доступа к папке %s. Перемести лаунчер в доступную для записи папку: %w", dir, err)
	}
	for _, path := range []string{dir, filepath.Join(dir, "data"), filepath.Join(dir, "games")} {
		if err := ensureRealDirectory(path); err != nil {
			return fail(err)
		}
	}
	for _, path := range []string{dir, filepath.Join(dir, "data"), filepath.Join(dir, "games")} {
		f, err := os.CreateTemp(path, ".write-check-")
		if err != nil {
			return fail(err)
		}
		name := f.Name()
		if err = f.Close(); err != nil {
			os.Remove(name)
			return fail(err)
		}
		if err = os.Remove(name); err != nil {
			return fail(err)
		}
	}
	return nil
}

func copyLegacyFile(src, dst string, entry bool) error {
	fi, err := os.Lstat(src)
	if err != nil {
		return err
	}
	if !fi.Mode().IsRegular() || fi.Size() > maxFile {
		return errors.New("legacy file is not a regular package file")
	}
	in, err := os.Open(src)
	if err != nil {
		return err
	}
	defer in.Close()
	if err = os.MkdirAll(filepath.Dir(dst), 0700); err != nil {
		return err
	}
	mode := os.FileMode(0600)
	if entry {
		mode = 0700
	}
	out, err := os.OpenFile(dst, os.O_CREATE|os.O_EXCL|os.O_WRONLY, mode)
	if err != nil {
		return err
	}
	n, err := io.Copy(out, io.LimitReader(in, maxFile+1))
	syncErr := out.Sync()
	closeErr := out.Close()
	if err != nil {
		return err
	}
	if syncErr != nil {
		return syncErr
	}
	if closeErr != nil {
		return closeErr
	}
	if n != fi.Size() {
		return errors.New("legacy package changed during copy")
	}
	return nil
}

func sameDirectory(a, b string) bool {
	if filepath.Clean(a) == filepath.Clean(b) {
		return true
	}
	ai, e := os.Stat(a)
	if e != nil {
		return false
	}
	bi, e := os.Stat(b)
	return e == nil && os.SameFile(ai, bi)
}

// Preserve an existing verified legacy installation by copying only its
// declared immutable game files. Never move/remove old data, copy a browser
// profile, or overwrite a portable pointer. Godot's own save migration is
// independent, because those files are not part of this manifest.
func migrateLegacy(oldDir, newDir string) error {
	old := Installation{oldDir}
	next := Installation{newDir}
	if filepath.Clean(oldDir) == filepath.Clean(newDir) {
		return nil
	}
	if a, e := os.Stat(oldDir); e == nil {
		if b, e := os.Stat(newDir); e == nil && os.SameFile(a, b) {
			return nil
		}
	}
	if _, e := os.Lstat(next.pointer()); e == nil {
		return nil
	} else if !os.IsNotExist(e) {
		return e
	}
	p, e := old.current()
	if e != nil {
		return nil
	} // absent or unreadable legacy pointer: no automatic reuse
	if e = old.verify(p, func(int64, int64) {}); e != nil {
		return nil
	} // retain old files; offer normal reinstall
	if e = ensureRealDirectory(next.games()); e != nil {
		return e
	}
	stage, e := os.MkdirTemp(next.games(), ".legacy-copy-")
	if e != nil {
		return e
	}
	defer os.RemoveAll(stage)
	names := make([]string, 0, len(p.Files))
	for name := range p.Files {
		names = append(names, name)
	}
	sort.Strings(names)
	for _, name := range names {
		if !safePath(name) {
			return errors.New("legacy entry is unsafe")
		}
		if e = copyLegacyFile(filepath.Join(old.rootFor(p), filepath.FromSlash(name)),
			filepath.Join(stage, filepath.FromSlash(name)), name == p.Entry); e != nil {
			return e
		}
	}
	if e = verifyTree(stage, p.Files, func(int64, int64) {}); e != nil {
		return e
	}
	target := next.rootFor(p)
	if _, e = os.Lstat(target); e == nil {
		if e = verifyTree(target, p.Files, func(int64, int64) {}); e != nil {
			// Do not repair or remove existing user data in this migration.
			return errors.New("существующая папка версии отличается; старые файлы сохранены")
		}
	} else if !os.IsNotExist(e) {
		return e
	} else if e = os.Rename(stage, target); e != nil {
		return e
	}
	return atomicJSON(next.pointer(), p)
}
