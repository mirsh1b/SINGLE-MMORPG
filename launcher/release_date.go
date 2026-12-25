package main

import (
	"context"
	"encoding/json"
	"os"
	"path/filepath"
	"time"
)

// Publication time is metadata, never a build timestamp guessed from the
// local clock or file modification time. A late uploaded artifact could not
// have been available before either its creation or release publication.
func normalizedDate(s string) string {
	t, err := time.Parse(time.RFC3339, s)
	if err != nil || t.IsZero() {
		return ""
	}
	return t.UTC().Format(time.RFC3339)
}
func (r Release) dateFor(p Package) string {
	a := r.Assets[p.Asset]
	artifact := normalizedDate(a.CreatedAt)
	release := normalizedDate(r.PublishedAt)
	if artifact == "" {
		return release
	}
	if release == "" || artifact > release {
		return artifact
	}
	return release
}

// Offline launcher publication metadata is valid only for the exact executable
// hash once checked against the official release. A dev build with the same
// version, an older copied binary, or absent metadata shows unknown.
type launcherReceipt struct {
	Version    string `json:"version"`
	SHA256     string `json:"sha256"`
	ReleasedAt string `json:"releasedAt"`
}

func launcherReceiptPath(root string) string { return filepath.Join(root, "launcher-release.json") }
func readLauncherReceipt(ctx context.Context, root, exe string) string {
	b, e := os.ReadFile(launcherReceiptPath(root))
	if e != nil || len(b) > 4096 {
		return ""
	}
	var r launcherReceipt
	if json.Unmarshal(b, &r) != nil || r.Version != launcherVersion || !validHash(r.SHA256) || normalizedDate(r.ReleasedAt) == "" {
		return ""
	}
	h, e := digestFileContext(ctx, exe)
	if e != nil || h != r.SHA256 {
		return ""
	}
	return normalizedDate(r.ReleasedAt)
}
func rememberLauncherRelease(ctx context.Context, root, exe string, p Package, version, date string) string {
	date = normalizedDate(date)
	if version != launcherVersion || date == "" || !validHash(p.SHA256) {
		return ""
	}
	h, e := digestFileContext(ctx, exe)
	if e != nil || h != p.SHA256 || ctx.Err() != nil {
		return ""
	}
	// Date is display metadata. Failure to cache must never block playing,
	// installing, or checking a verified package.
	_ = atomicJSON(launcherReceiptPath(root), launcherReceipt{version, h, date})
	return date
}
