package main

import (
	"net/http/httptest"
	"strings"
	"testing"
)

func TestLocalInterfaceRejectsCrossOriginAndWrongHost(t *testing.T) {
	a := newApp(Installation{t.TempDir()}, Source{}, func() {})
	h := handler(a, "/random-proof/", "127.0.0.1:12345")
	for _, tc := range []struct {
		method, path, host, origin string
		code                       int
	}{{"GET", "/random-proof/", "127.0.0.1:12345", "", 200}, {"GET", "/api/state", "127.0.0.1:12345", "", 404}, {"GET", "/random-proof/api/state", "attacker.example", "", 404}, {"POST", "/random-proof/api/play", "127.0.0.1:12345", "https://attacker.example", 403}, {"POST", "/random-proof/api/play", "127.0.0.1:12345", "", 403}, {"POST", "/random-proof/api/invalid", "127.0.0.1:12345", "http://127.0.0.1:12345", 404}} {
		req := httptest.NewRequest(tc.method, "http://127.0.0.1:12345"+tc.path, strings.NewReader("{}"))
		req.Host = tc.host
		req.Header.Set("Origin", tc.origin)
		req.Header.Set("Content-Type", "application/json")
		w := httptest.NewRecorder()
		h.ServeHTTP(w, req)
		if w.Code != tc.code {
			t.Fatal(tc, w.Code, w.Body.String())
		}
	}
}
