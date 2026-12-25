package main

import (
	"context"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"os"
	"os/exec"
	"path/filepath"
	"time"
)

// The child helper is an already verified copy of the newer launcher. It waits
// for the old process' OS-backed lock to be released, then closes the lock
// before starting the replaced launcher. Windows never overwrites a running exe.
func scheduleSelf(ctx context.Context, s Source, a Asset, p Package, dir, version string, headless bool, progress func(int64, int64)) error {
	exe, e := os.Executable()
	if e != nil {
		return e
	}
	exe, e = filepath.EvalSymlinks(exe)
	if e != nil {
		return e
	}
	staging, e := os.MkdirTemp(filepath.Dir(exe), ".launcher-next-")
	if e != nil {
		return fmt.Errorf("нет доступа к папке лаунчера: %w", e)
	}
	suffix := filepath.Ext(exe)
	helper := filepath.Join(staging, "update"+suffix)
	ok := false
	defer func() {
		if !ok {
			os.RemoveAll(staging)
		}
	}()
	if e = s.download(ctx, a, p, helper, progress); e != nil {
		return e
	}
	if e = os.Chmod(helper, 0700); e != nil {
		return e
	}
	args := []string{"--apply-update", exe, dir, p.SHA256, version}
	if headless {
		args = append(args, "--no-browser")
	}
	if e = ctx.Err(); e != nil {
		return e
	}
	cmd := exec.Command(helper, args...)
	if e = cmd.Start(); e != nil {
		return e
	}
	ok = true
	go cmd.Wait()
	return nil
}
func copyCandidate(src, dst, h string) error {
	actual, e := digestFile(src)
	if e != nil || actual != h {
		return errors.New("self update hash mismatch")
	}
	in, e := os.Open(src)
	if e != nil {
		return e
	}
	defer in.Close()
	out, e := os.OpenFile(dst, os.O_WRONLY|os.O_CREATE|os.O_EXCL, 0700)
	if e != nil {
		return e
	}
	_, e = io.Copy(out, in)
	syncErr := out.Sync()
	closeErr := out.Close()
	if e != nil {
		return e
	}
	if syncErr != nil {
		return syncErr
	}
	if closeErr != nil {
		return closeErr
	}
	actual, e = digestFile(dst)
	if e != nil || actual != h {
		return errors.New("copied self update hash mismatch")
	}
	return nil
}
func applyCandidate(helper, target, digest string, launch func(string) error) error {
	// both paths are in the launcher's own directory structure, not the game/data tree
	if !validHash(digest) || filepath.Dir(filepath.Dir(helper)) != filepath.Dir(target) {
		return errors.New("invalid self update target")
	}
	fi, e := os.Lstat(target)
	if e != nil || !fi.Mode().IsRegular() {
		return errors.New("invalid old launcher")
	}
	temp, e := os.MkdirTemp(filepath.Dir(target), ".launcher-swap-")
	if e != nil {
		return e
	}
	defer os.RemoveAll(temp)
	candidate := filepath.Join(temp, "replacement"+filepath.Ext(target))
	if e = copyCandidate(helper, candidate, digest); e != nil {
		return e
	}
	old := filepath.Join(filepath.Dir(target), ".launcher-prev-"+filepath.Base(target))
	if _, e = os.Lstat(old); e == nil {
		previous, e := os.Lstat(old)
		if e != nil || !previous.Mode().IsRegular() {
			return errors.New("invalid backup")
		}
		if e = os.Remove(old); e != nil {
			return e
		}
	} else if !os.IsNotExist(e) {
		return e
	}
	oldHash, e := digestFile(target)
	if e != nil {
		return e
	}
	if e = copyCandidate(target, old, oldHash); e != nil {
		return e
	}
	// Replace in one filesystem operation. Windows may keep the old image mapped
	// briefly after its lock is released; retry rather than deleting the target.
	deadline := time.Now().Add(12 * time.Second)
	for {
		e = os.Rename(candidate, target)
		if e == nil {
			break
		}
		if time.Now().After(deadline) {
			return e
		}
		time.Sleep(200 * time.Millisecond)
	}
	if e = launch(target); e != nil {
		if re := os.Rename(old, target); re != nil {
			return fmt.Errorf("%v; резервная копия: %s; %v", e, old, re)
		}
		return e
	}
	return nil
}

type BootReceipt struct {
	Version string `json:"version"`
	PID     int    `json:"pid"`
}

func runHelper(target, data, digest, version string, headless bool) error {
	if launcherVersion != version {
		return errors.New("версия полученного лаунчера не соответствует манифесту")
	}

	helper, e := os.Executable()
	if e != nil {
		return e
	}
	var locked *os.File
	deadline := time.Now().Add(45 * time.Second)
	for time.Now().Before(deadline) {
		locked, e = lockFile(filepath.Join(data, "launcher.lock"))
		if e == nil {
			break
		}
		time.Sleep(250 * time.Millisecond)
	}
	if locked == nil {
		return errors.New("старый лаунчер не завершился")
	}
	defer locked.Close()
	return applyCandidate(helper, target, digest, func(path string) error {
		ready := filepath.Join(filepath.Dir(helper), "boot-ready")
		_ = os.Remove(ready)
		locked.Close()
		args := []string{"--data", data, "--ready-file", ready}
		// A self-update of the pre-portable launcher carried its old default
		// OS-config path. Let the updated program perform the safe one-time
		// copy into the actual executable's portable folder on its first boot.
		if legacy, err := legacyDirectory(); err == nil && sameDirectory(legacy, data) {
			args = []string{"--ready-file", ready}
		}
		if headless {
			args = append(args, "--no-browser")
		}
		cmd := exec.Command(path, args...)
		if e := cmd.Start(); e != nil {
			return e
		}
		done := make(chan error, 1)
		go func() { done <- cmd.Wait() }()
		deadline := time.NewTimer(20 * time.Second)
		defer deadline.Stop()
		tick := time.NewTicker(150 * time.Millisecond)
		defer tick.Stop()
		for {
			select {
			case <-tick.C:
				if b, e := os.ReadFile(ready); e == nil {
					var receipt BootReceipt
					if json.Unmarshal(b, &receipt) == nil && receipt.Version == version && receipt.PID == cmd.Process.Pid {
						return nil
					}
				}
			case <-done:
				return errors.New("новый лаунчер не запустился")
			case <-deadline.C:
				_ = cmd.Process.Kill()
				<-done
				return errors.New("новый лаунчер не подтвердил запуск")
			}
		}
	})
}
