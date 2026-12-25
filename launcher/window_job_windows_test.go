//go:build windows

package main

import (
	"os"
	"os/exec"
	"path/filepath"
	"strconv"
	"strings"
	"syscall"
	"testing"
	"time"
)

// Executed as a genuine independent Windows process. Only this fixture's
// exact handles are used, never a global process scan or an actual user's app.
func TestJobProcessHelper(t *testing.T) {
	var args []string
	for i, arg := range os.Args {
		if arg == "--" {
			args = os.Args[i+1:]
			break
		}
	}
	if len(args) != 2 {
		return
	}
	if args[0] == "parent" {
		exe, e := os.Executable()
		if e != nil {
			t.Fatal(e)
		}
		child := exec.Command(exe, "-test.run=^TestJobProcessHelper$", "--", "child", args[1])
		if e = child.Start(); e != nil {
			t.Fatal(e)
		}
		if e = os.WriteFile(args[1], []byte(strconv.Itoa(child.Process.Pid)), 0600); e != nil {
			t.Fatal(e)
		}
	}
	// Finite fallback so a failed assertion cannot leave an hours-long fixture.
	time.Sleep(30 * time.Second)
}
func TestOwnedBrowserJobDoesNotKillUnrelatedProcess(t *testing.T) {
	exe, e := os.Executable()
	if e != nil {
		t.Fatal(e)
	}
	marker := filepath.Join(t.TempDir(), "grandchild.pid")
	browser, e := startOwnedBrowser(exe, []string{"-test.run=^TestJobProcessHelper$", "--", "parent", marker})
	if e != nil {
		t.Fatal(e)
	}
	defer browser.close()
	var grandchild int
	until := time.Now().Add(5 * time.Second)
	for time.Now().Before(until) {
		if b, e := os.ReadFile(marker); e == nil {
			grandchild, e = strconv.Atoi(strings.TrimSpace(string(b)))
			if e == nil && grandchild > 0 {
				break
			}
		}
		time.Sleep(20 * time.Millisecond)
	}
	if grandchild <= 0 {
		t.Fatal("private browser child never started")
	}
	const synchronize = 0x00100000
	grand, e := syscall.OpenProcess(synchronize, false, uint32(grandchild))
	if e != nil {
		t.Fatal(e)
	}
	defer syscall.CloseHandle(grand)
	independent := exec.Command(exe, "-test.run=^TestJobProcessHelper$", "--", "child", marker)
	if e = independent.Start(); e != nil {
		t.Fatal(e)
	}
	defer func() { _ = independent.Process.Kill(); _ = independent.Wait() }()
	separate, e := syscall.OpenProcess(synchronize, false, uint32(independent.Process.Pid))
	if e != nil {
		t.Fatal(e)
	}
	defer syscall.CloseHandle(separate)
	browser.close()
	select {
	case <-browser.done:
	case <-time.After(5 * time.Second):
		t.Fatal("private browser parent remained")
	}
	if s, e := syscall.WaitForSingleObject(grand, 5000); e != nil || s != syscall.WAIT_OBJECT_0 {
		t.Fatal("private browser child remained", s, e)
	}
	if s, e := syscall.WaitForSingleObject(separate, 0); e != nil || s != syscall.WAIT_TIMEOUT {
		t.Fatal("unrelated process stopped by window close", s, e)
	}
}
