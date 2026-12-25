package main

import (
	"encoding/hex"
	"sync"
	"time"
)

// The browser process is NOT the window lifecycle: Chromium may keep its
// root running after X, or hand an invocation to another process. A private,
// authenticated page lease is authoritative. Reload/back navigation has a
// grace period; minimized windows maintain heartbeats instead of hiding a
// launcher which has no tray mode. A shared default browser is never killed.
const windowStartup = 45 * time.Second
const windowGrace = 2 * time.Second
const windowOwnedTTL = 30 * time.Second
const windowSharedTTL = 100 * time.Second // Chromium can throttle background tabs to 60s
const maxPageLeases = 32

type WindowLease struct {
	mu                sync.Mutex
	startup, deadline time.Time
	ttl               time.Duration
	seen              bool
	clients           map[string]time.Time
	retired           map[string]time.Time
}

func newWindowLease(now time.Time) *WindowLease {
	return &WindowLease{startup: now.Add(windowStartup), ttl: windowSharedTTL, clients: make(map[string]time.Time), retired: make(map[string]time.Time)}
}
func validPageID(id string) bool {
	if len(id) != 32 {
		return false
	}
	b, e := hex.DecodeString(id)
	return e == nil && len(b) == 16
}
func (l *WindowLease) owned() { l.mu.Lock(); defer l.mu.Unlock(); l.ttl = windowOwnedTTL }
func (l *WindowLease) prune(now time.Time) {
	for id, last := range l.clients {
		if !now.Before(last.Add(l.ttl)) {
			delete(l.clients, id)
		}
	}
	for id, until := range l.retired {
		if !now.Before(until) {
			delete(l.retired, id)
		}
	}
}
func (l *WindowLease) ping(id string, now time.Time) bool {
	if !validPageID(id) {
		return false
	}
	l.mu.Lock()
	defer l.mu.Unlock()
	l.prune(now)
	if _, closed := l.retired[id]; closed {
		return false
	} // delayed in-flight ping cannot reopen a closed document
	if _, known := l.clients[id]; !known && len(l.clients) >= maxPageLeases {
		return false
	}
	l.seen = true
	l.clients[id] = now
	l.deadline = time.Time{}
	return true
}
func (l *WindowLease) close(id string, now time.Time) bool {
	if !validPageID(id) {
		return false
	}
	l.mu.Lock()
	defer l.mu.Unlock()
	l.prune(now)
	if _, known := l.clients[id]; !known {
		// A page can close before its first heartbeat arrives. Retire this ID
		// so the delayed ping cannot resurrect it. Only the authenticated
		// first document may finish an otherwise empty startup lease.
		if len(l.retired) < maxPageLeases*2 {
			l.retired[id] = now.Add(windowSharedTTL)
		}
		if !l.seen && len(l.clients) == 0 {
			l.seen = true
			l.deadline = now.Add(windowGrace)
			return true
		}
		return false
	}
	delete(l.clients, id)
	if len(l.retired) < maxPageLeases*2 {
		l.retired[id] = now.Add(windowSharedTTL)
	}
	if len(l.clients) == 0 {
		l.deadline = now.Add(windowGrace)
	}
	return true
}
func (l *WindowLease) expired(now time.Time) (expired, connected bool) {
	l.mu.Lock()
	defer l.mu.Unlock()
	l.prune(now)
	if !l.seen {
		return !now.Before(l.startup), false
	}
	if len(l.clients) > 0 {
		return false, true
	}
	// Two checks/grace after a timeout avoid interpreting a long suspended
	// host or blocked timer as an immediate intentional close.
	if l.deadline.IsZero() {
		l.deadline = now.Add(windowGrace)
	}
	return !now.Before(l.deadline), true
}
