//go:build windows

package main

import (
	"fmt"
	"strings"
	"sync"
	"syscall"
	"time"
	"unsafe"
)

// Chromium's private process tree is placed in a fresh Windows Job Object
// BEFORE it is resumed. This closes the spawn-to-assign race; no global PID
// lookup, taskkill, process-name matches or shared-browser termination.
var (
	createJob    = kernel.NewProc("CreateJobObjectW")
	configureJob = kernel.NewProc("SetInformationJobObject")
	assignJob    = kernel.NewProc("AssignProcessToJobObject")
	resumeThread = kernel.NewProc("ResumeThread")
)

type basicJobLimits struct {
	PerProcessTime, PerJobTime     int64
	LimitFlags                     uint32
	MinWorkingSet, MaxWorkingSet   uintptr
	ActiveProcessLimit             uint32
	Affinity                       uintptr
	PriorityClass, SchedulingClass uint32
}
type jobIOCounters struct{ ReadOperations, WriteOperations, OtherOperations, ReadBytes, WriteBytes, OtherBytes uint64 }
type extendedJobLimits struct {
	Basic                                                                basicJobLimits
	IO                                                                   jobIOCounters
	ProcessMemoryLimit, JobMemoryLimit, PeakProcessMemory, PeakJobMemory uintptr
}

func startOwnedBrowser(binary string, args []string) (*ownedBrowser, error) {
	job, _, e := createJob.Call(0, 0)
	if job == 0 {
		return nil, fmt.Errorf("private browser job: %w", e)
	}
	keep := false
	defer func() {
		if !keep {
			_ = syscall.CloseHandle(syscall.Handle(job))
		}
	}()
	info := extendedJobLimits{}
	info.Basic.LimitFlags = 0x2000 // JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
	if result, _, e := configureJob.Call(job, 9, uintptr(unsafe.Pointer(&info)), unsafe.Sizeof(info)); result == 0 {
		return nil, fmt.Errorf("private browser limit: %w", e)
	}
	app, e := syscall.UTF16PtrFromString(binary)
	if e != nil {
		return nil, e
	}
	values := append([]string{binary}, args...)
	for j := range values {
		values[j] = syscall.EscapeArg(values[j])
	}
	command, e := syscall.UTF16PtrFromString(strings.Join(values, " "))
	if e != nil {
		return nil, e
	}
	startup := syscall.StartupInfo{Cb: uint32(unsafe.Sizeof(syscall.StartupInfo{}))}
	var proc syscall.ProcessInformation
	const suspended = 0x00000004
	if e = syscall.CreateProcess(app, command, nil, nil, false, suspended, nil, nil, &startup, &proc); e != nil {
		return nil, e
	}
	defer syscall.CloseHandle(proc.Thread)
	started := false
	defer func() {
		if !started {
			_ = syscall.TerminateProcess(proc.Process, 1)
			_, _ = syscall.WaitForSingleObject(proc.Process, 5000)
			_ = syscall.CloseHandle(proc.Process)
		}
	}()
	if result, _, e := assignJob.Call(job, uintptr(proc.Process)); result == 0 {
		return nil, fmt.Errorf("assign private browser: %w", e)
	}
	if result, _, e := resumeThread.Call(uintptr(proc.Thread)); uint32(result) == 0xffffffff {
		return nil, fmt.Errorf("resume private browser: %w", e)
	}
	started = true
	keep = true
	done := make(chan struct{})
	go func() {
		_, _ = syscall.WaitForSingleObject(proc.Process, syscall.INFINITE)
		_ = syscall.CloseHandle(proc.Process)
		close(done)
	}()
	var once sync.Once
	return &ownedBrowser{done: done, pid: int(proc.ProcessId), close: func() {
		once.Do(func() {
			_ = syscall.CloseHandle(syscall.Handle(job))
			select {
			case <-done:
			case <-time.After(5 * time.Second):
			}
		})
	}}, nil
}
