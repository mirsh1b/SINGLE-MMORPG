package main

import (
	"net/http/httptest"
	"strings"
	"sync/atomic"
	"testing"
	"time"
)

const pageA = "abababababababababababababababab"
const pageB = "cdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcd"
const pageC = "dededededededededededededededede"
const unknownPage = "efefefefefefefefefefefefefefefef"

func TestWindowLeaseMinimizeReloadCloseAndLostWindow(t *testing.T) {
	now := time.Unix(1000, 0)
	l := newWindowLease(now)
	l.owned()
	if expired, seen := l.expired(now.Add(windowStartup - time.Second)); expired || seen {
		t.Fatal("premature startup expiry")
	}
	if !l.ping(pageA, now.Add(time.Second)) {
		t.Fatal("initial document")
	}
	// Minimize/switching task keeps the same document. Holding it in the
	// background with heartbeats for minutes does not turn it into tray exit.
	for i := 1; i < 20; i++ {
		tick := now.Add(time.Duration(i) * 4 * time.Second)
		if !l.ping(pageA, tick) {
			t.Fatal("heartbeat")
		}
		if expired, _ := l.expired(tick); expired {
			t.Fatal("minimized page expired")
		}
	}
	tick := now.Add(80 * time.Second)
	if l.close(unknownPage, tick) {
		t.Fatal("unregistered document closed window")
	}
	if !l.close(pageA, tick) {
		t.Fatal("close missing")
	}
	if l.ping(pageA, tick.Add(time.Millisecond)) {
		t.Fatal("in-flight old ping revived closed page")
	}
	if expired, _ := l.expired(tick.Add(time.Second)); expired {
		t.Fatal("reload grace missing")
	}
	if !l.ping(pageB, tick.Add(time.Second)) {
		t.Fatal("new document")
	}
	if expired, _ := l.expired(tick.Add(5 * time.Second)); expired {
		t.Fatal("reload incorrectly quit")
	}
	if !l.ping(pageC, tick.Add(5*time.Second)) || !l.close(pageB, tick.Add(5*time.Second)) {
		t.Fatal("second tab")
	}
	if expired, _ := l.expired(tick.Add(8 * time.Second)); expired {
		t.Fatal("closed another active tab")
	}
	if !l.close(pageC, tick.Add(8*time.Second)) {
		t.Fatal("exit")
	}
	if expired, _ := l.expired(tick.Add(10 * time.Second)); !expired {
		t.Fatal("X/pagehide didn't end lease")
	}
	// Crash/no pagehide: future ticks first retire the lease, then a short
	// reconnect grace. The normal shared fallback keeps its longer timeout.
	crashed := newWindowLease(now)
	crashed.owned()
	crashed.ping(pageA, now)
	if expired, _ := crashed.expired(now.Add(windowOwnedTTL + time.Second)); expired {
		t.Fatal("missing last-ping grace")
	}
	if expired, _ := crashed.expired(now.Add(windowOwnedTTL + time.Second + windowGrace)); !expired {
		t.Fatal("abandoned process stayed alive")
	}
	early := newWindowLease(now)
	if !early.close(pageA, now) || early.ping(pageA, now.Add(time.Millisecond)) {
		t.Fatal("close before first heartbeat")
	}
	if expired, _ := early.expired(now.Add(windowGrace)); !expired {
		t.Fatal("early close lingered")
	}
	startup := newWindowLease(now)
	if expired, seen := startup.expired(now.Add(windowStartup)); !expired || seen {
		t.Fatal("never-opened window stayed alive")
	}
}
func TestWindowEndpointOriginAndQuitIdempotence(t *testing.T) {
	var calls atomic.Int32
	a := newApp(Installation{t.TempDir()}, Source{}, func() { calls.Add(1) })
	a.lease = newWindowLease(time.Now())
	host := "127.0.0.1:12345"
	h := handler(a, "/nonce/", host)
	post := func(path, origin, body string) int {
		r := httptest.NewRequest("POST", "http://"+host+"/nonce/api/"+path, strings.NewReader(body))
		r.Host = host
		r.Header.Set("Origin", origin)
		r.Header.Set("Content-Type", "application/json")
		w := httptest.NewRecorder()
		h.ServeHTTP(w, r)
		return w.Code
	}
	if post("window/ping", "https://attacker.example", `{"id":"`+pageA+`"}`) != 403 {
		t.Fatal("foreign origin")
	}
	if post("window/ping", "http://"+host, `{"id":"bad"}`) != 400 {
		t.Fatal("bad id")
	}
	if post("window/ping", "http://"+host, `{"id":"`+pageA+`"}`) != 200 {
		t.Fatal("ping")
	}
	if post("window/close", "http://"+host, `{"id":"`+pageA+`"}`) != 200 {
		t.Fatal("close")
	}
	if expired, _ := a.lease.expired(time.Now().Add(windowGrace + time.Second)); !expired {
		t.Fatal("beacon route didn't close document")
	}
	for i := 0; i < 2; i++ {
		if post("quit", "http://"+host, `{}`) != 200 {
			t.Fatal("quit")
		}
	}
	if calls.Load() != 1 || !a.state().Closing {
		t.Fatal("quit not idempotent")
	}
	if e := a.check(); e == nil {
		t.Fatal("new operation allowed after close")
	}
}
