package main

import (
	"archive/zip"
	"context"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"io/fs"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"strings"
)

// A versioned directory is immutable after activation. Only the small JSON
// pointer is replaced; no game save directory is ever inside this tree.
type Installed struct {
	Version     string            `json:"version"`
	Directory   string            `json:"directory"`
	Entry       string            `json:"entrypoint"`
	Files       map[string]string `json:"files"`
	PackageHash string            `json:"packageHash"`
	ReleasedAt  string            `json:"releasedAt,omitempty"`
}
type Installation struct{ Root string }

func (i Installation) pointer() string { return filepath.Join(i.Root, "installed-game.json") }
func (i Installation) games() string   { return filepath.Join(i.Root, "games") }
func (i Installation) current() (Installed, error) {
	var p Installed
	b, e := os.ReadFile(i.pointer())
	if e != nil {
		return p, e
	}
	if len(b) > 1<<20 {
		return p, errors.New("invalid installed inventory")
	}
	e = json.Unmarshal(b, &p)
	if e != nil {
		return p, e
	}
	if !plainVersion.MatchString(p.Version) || !validHash(p.PackageHash) || !regexp.MustCompile(`^`+regexp.QuoteMeta(p.Version+"-"+p.PackageHash[:16])+`(-[a-zA-Z0-9]+)?$`).MatchString(p.Directory) || !safePath(p.Entry) || !validHash(p.Files[p.Entry]) || len(p.Files) > maxFiles {
		return p, errors.New("invalid installed-game metadata")
	}
	p.ReleasedAt = normalizedDate(p.ReleasedAt)
	return p, nil
}
func (i Installation) rootFor(p Installed) string { return filepath.Join(i.games(), p.Directory) }
func digestFile(file string) (string, error)      { return digestFileContext(context.Background(), file) }
func digestFileContext(ctx context.Context, file string) (string, error) {
	if err := ctx.Err(); err != nil {
		return "", err
	}
	fi, e := os.Lstat(file)
	if e != nil {
		return "", e
	}
	if !fi.Mode().IsRegular() || fi.Size() > maxFile {
		return "", errors.New("not a regular package file")
	}
	f, e := os.Open(file)
	if e != nil {
		return "", e
	}
	defer f.Close()
	h := sha256.New()
	if _, e = io.Copy(h, contextReader{ctx, io.LimitReader(f, maxFile+1)}); e != nil {
		return "", e
	}
	if err := ctx.Err(); err != nil {
		return "", err
	}
	return hex.EncodeToString(h.Sum(nil)), nil
}
func verifyTree(root string, files map[string]string, progress func(int64, int64)) error {
	return verifyTreeContext(context.Background(), root, files, progress)
}
func verifyTreeContext(ctx context.Context, root string, files map[string]string, progress func(int64, int64)) error {
	if err := ctx.Err(); err != nil {
		return err
	}
	if len(files) == 0 || len(files) > maxFiles {
		return errors.New("empty/oversized file inventory")
	}
	seen := map[string]bool{}
	var scanned int64
	total := int64(len(files))
	e := filepath.WalkDir(root, func(p string, d fs.DirEntry, walkErr error) error {
		if walkErr != nil {
			return walkErr
		}
		if err := ctx.Err(); err != nil {
			return err
		}
		if d.Type()&os.ModeSymlink != 0 {
			return errors.New("symlink in game files")
		}
		if d.IsDir() {
			return nil
		}
		rel, e := filepath.Rel(root, p)
		if e != nil {
			return e
		}
		rel = filepath.ToSlash(rel)
		h, ok := files[rel]
		if !ok || !safePath(rel) || !validHash(h) {
			return fmt.Errorf("лишний или недопустимый файл: %s", rel)
		}
		actual, e := digestFileContext(ctx, p)
		if e != nil {
			return e
		}
		if actual != h {
			return fmt.Errorf("повреждён файл: %s", rel)
		}
		seen[rel] = true
		scanned++
		progress(scanned, total)
		return nil
	})
	if e != nil {
		return e
	}
	if err := ctx.Err(); err != nil {
		return err
	}
	if len(seen) != len(files) {
		return errors.New("часть игровых файлов отсутствует")
	}
	return nil
}
func (i Installation) verify(p Installed, progress func(int64, int64)) error {
	return i.verifyContext(context.Background(), p, progress)
}
func (i Installation) verifyContext(ctx context.Context, p Installed, progress func(int64, int64)) error {
	return verifyTreeContext(ctx, i.rootFor(p), p.Files, progress)
}
func atomicJSON(target string, object any) error {
	b, e := json.MarshalIndent(object, "", "  ")
	if e != nil {
		return e
	}
	dir := filepath.Dir(target)
	f, e := os.CreateTemp(dir, ".pointer-")
	if e != nil {
		return e
	}
	name := f.Name()
	defer func() { f.Close(); os.Remove(name) }()
	if _, e = f.Write(b); e != nil {
		return e
	}
	if e = f.Sync(); e != nil {
		return e
	}
	if e = f.Close(); e != nil {
		return e
	}
	return os.Rename(name, target)
}
func extractPackage(bundle, stage string, p Package, progress func(int64, int64)) error {
	return extractPackageContext(context.Background(), bundle, stage, p, progress)
}
func extractPackageContext(ctx context.Context, bundle, stage string, p Package, progress func(int64, int64)) error {
	if err := ctx.Err(); err != nil {
		return err
	}
	z, e := zip.OpenReader(bundle)
	if e != nil {
		return e
	}
	defer z.Close()
	if len(z.File) > maxFiles {
		return errors.New("too many zip entries")
	}
	seen := map[string]bool{}
	done := map[string]bool{}
	var total uint64
	for _, f := range z.File {
		if err := ctx.Err(); err != nil {
			return err
		}
		dir := f.FileInfo().IsDir()
		name := strings.TrimSuffix(f.Name, "/")
		if !safePath(name) {
			return fmt.Errorf("unsafe zip member: %s", name)
		}
		fold := strings.ToLower(name)
		if seen[fold] {
			return errors.New("duplicate/case-colliding ZIP member")
		}
		seen[fold] = true
		if dir {
			if e = os.MkdirAll(filepath.Join(stage, filepath.FromSlash(name)), 0700); e != nil {
				return e
			}
			continue
		}
		if !f.Mode().IsRegular() || f.UncompressedSize64 > uint64(maxFile) || total+f.UncompressedSize64 > uint64(maxPackage) {
			return errors.New("nonregular or oversized ZIP member")
		}
		total += f.UncompressedSize64
		expected, ok := p.Files[name]
		if !ok {
			return fmt.Errorf("undeclared ZIP member: %s", name)
		}
		dest := filepath.Join(stage, filepath.FromSlash(name))
		if e = os.MkdirAll(filepath.Dir(dest), 0700); e != nil {
			return e
		}
		r, e := f.Open()
		if e != nil {
			return e
		}
		perm := os.FileMode(0600)
		if name == p.Entry {
			perm = 0700
		}
		w, e := os.OpenFile(dest, os.O_CREATE|os.O_EXCL|os.O_WRONLY, perm)
		if e != nil {
			r.Close()
			return e
		}
		h := sha256.New()
		n, e := io.Copy(io.MultiWriter(w, h), contextReader{ctx, io.LimitReader(r, int64(f.UncompressedSize64)+1)})
		ce := r.Close()
		we := w.Close()
		if e != nil {
			return e
		}
		if ce != nil {
			return ce
		}
		if we != nil {
			return we
		}
		if n != int64(f.UncompressedSize64) || hex.EncodeToString(h.Sum(nil)) != expected {
			return fmt.Errorf("invalid zip contents: %s", name)
		}
		done[name] = true
		progress(int64(len(done)), int64(len(p.Files)))
	}
	if err := ctx.Err(); err != nil {
		return err
	}
	if len(done) != len(p.Files) {
		return errors.New("archive is incomplete")
	}
	return nil
}
func (i Installation) install(ctx context.Context, s Source, a Asset, p Package, v string, progress func(string, int64, int64), published ...string) (Installed, error) {
	var pending Installed
	if err := ctx.Err(); err != nil {
		return pending, err
	}
	if !plainVersion.MatchString(v) || !validHash(p.SHA256) {
		return pending, errors.New("invalid install version/hash")
	}
	if prior, err := i.current(); err == nil {
		if compareVersion(v, prior.Version) < 0 {
			return pending, errors.New("downgrade is not allowed")
		}
		if prior.Version == v && prior.PackageHash == p.SHA256 && i.verifyContext(ctx, prior, func(n, d int64) { progress("verify", n, d) }) == nil {
			return prior, nil
		}
	}
	if err := ctx.Err(); err != nil {
		return pending, err
	}
	if e := os.MkdirAll(i.games(), 0700); e != nil {
		return pending, e
	}
	box, e := os.MkdirTemp(i.Root, ".install-")
	if e != nil {
		return pending, e
	}
	defer os.RemoveAll(box)
	bundle := filepath.Join(box, "package.zip")
	if e = s.download(ctx, a, p, bundle, func(n, d int64) { progress("download", n, d) }); e != nil {
		return pending, e
	}
	if ctx.Err() != nil {
		return pending, ctx.Err()
	}
	stage := filepath.Join(box, "game")
	if e = os.Mkdir(stage, 0700); e != nil {
		return pending, e
	}
	if e = extractPackageContext(ctx, bundle, stage, p, func(n, d int64) { progress("extract", n, d) }); e != nil {
		return pending, e
	}
	pending = Installed{Version: v, Directory: v + "-" + p.SHA256[:16], Entry: p.Entry, Files: p.Files, PackageHash: p.SHA256}
	if len(published) > 0 {
		pending.ReleasedAt = normalizedDate(published[0])
	}
	if err := ctx.Err(); err != nil {
		return pending, err
	}
	target := i.rootFor(pending)
	if _, err := os.Lstat(target); err == nil {
		if e = verifyTreeContext(ctx, target, p.Files, func(n, d int64) { progress("verify", n, d) }); e != nil {
			if err := ctx.Err(); err != nil {
				return pending, err
			}
			unique, e := os.MkdirTemp(i.games(), pending.Directory+"-")
			if e != nil {
				return pending, e
			}
			if e = os.Remove(unique); e != nil {
				return pending, e
			}
			pending.Directory = filepath.Base(unique)
			target = unique
			if e = os.Rename(stage, target); e != nil {
				return pending, e
			}
		}
	} else if !os.IsNotExist(err) {
		return pending, err
	} else if e = os.Rename(stage, target); e != nil {
		return pending, e
	}
	if ctx.Err() != nil {
		return pending, ctx.Err()
	}
	if e = atomicJSON(i.pointer(), pending); e != nil {
		return pending, e
	}
	return pending, nil
}
func (i Installation) launch(p Installed) error {
	return i.launchContext(context.Background(), p, func(int64, int64) {})
}
func (i Installation) launchContext(ctx context.Context, p Installed, progress func(int64, int64)) error {
	if e := i.verifyContext(ctx, p, progress); e != nil {
		return e
	}
	saveRoot, e := filepath.Abs(filepath.Join(i.Root, "data"))
	if e != nil {
		return e
	}
	if e = ensureRealDirectory(saveRoot); e != nil {
		return e
	}
	cmd := exec.Command(filepath.Join(i.rootFor(p), filepath.FromSlash(p.Entry)),
		"--", "--save-root", saveRoot)
	cmd.Dir = i.rootFor(p)
	if err := ctx.Err(); err != nil {
		return err
	}
	if e := cmd.Start(); e != nil {
		return e
	}
	go cmd.Wait()
	return nil
}
