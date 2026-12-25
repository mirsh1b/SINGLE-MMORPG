//go:build linux || darwin

package main

import (
	"os/exec"
	"sync"
	"syscall"
	"time"
)

func startOwnedBrowser(binary string, args []string) (*ownedBrowser, error) {
	cmd := exec.Command(binary, args...)
	cmd.SysProcAttr = &syscall.SysProcAttr{Setpgid: true}
	if e := cmd.Start(); e != nil {
		return nil, e
	}
	done := make(chan struct{})
	go func() { _ = cmd.Wait(); close(done) }()
	var once sync.Once
	return &ownedBrowser{done: done, pid: cmd.Process.Pid, close: func() {
		once.Do(func() {
			// The child's private group was made at Start. Do not signal a group if
			// the primary process already exited and its numeric PID may be reused.
			select {
			case <-done:
				return
			default:
				_ = syscall.Kill(-cmd.Process.Pid, syscall.SIGKILL)
			}
			select {
			case <-done:
			case <-time.After(5 * time.Second):
			}
		})
	}}, nil
}
