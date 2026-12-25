package main

import (
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"path"
	"regexp"
	"runtime"
	"strconv"
	"strings"
)

const repository = "mirsh1b/SINGLE-MMORPG"
const manifestName = "launcher-manifest-v1.json"
const maxPackage = int64(2 << 30)
const maxFile = int64(1 << 30)
const maxFiles = 10000

var launcherVersion = "0.1.3" // source candidate; overridden by -ldflags at release time
var embeddedPublicKey string  // optional pinned Ed25519 public key (hex)
var plainVersion = regexp.MustCompile(`^[0-9]{1,6}\.[0-9]{1,6}\.[0-9]{1,6}$`)
var assetName = regexp.MustCompile(`^[a-zA-Z0-9][a-zA-Z0-9_.-]{0,119}$`)

type Manifest struct {
	Schema   int        `json:"schemaVersion"`
	Channel  string     `json:"channel"`
	Game     *Component `json:"game,omitempty"`
	Launcher *Component `json:"launcher,omitempty"`
}
type Component struct {
	Version   string             `json:"version"`
	Platforms map[string]Package `json:"platforms"`
}
type Package struct {
	Asset  string            `json:"asset"`
	URL    string            `json:"url"`
	Size   int64             `json:"size"`
	SHA256 string            `json:"sha256"`
	Entry  string            `json:"entrypoint,omitempty"`
	Files  map[string]string `json:"files,omitempty"`
}

func platform() string {
	a := runtime.GOARCH
	if a == "amd64" {
		a = "x86_64"
	}
	return runtime.GOOS + "-" + a
}
func validHash(h string) bool {
	b, e := hex.DecodeString(h)
	return len(b) == 32 && e == nil && strings.ToLower(h) == h
}
func compareVersion(a, b string) int {
	if !plainVersion.MatchString(a) || !plainVersion.MatchString(b) {
		return -1
	}
	as, bs := strings.Split(a, "."), strings.Split(b, ".")
	for i := 0; i < 3; i++ {
		x, _ := strconv.Atoi(as[i])
		y, _ := strconv.Atoi(bs[i])
		if x < y {
			return -1
		}
		if x > y {
			return 1
		}
	}
	return 0
}
func safePath(p string) bool {
	if p == "" || len(p) > 240 || strings.ContainsAny(p, "\\:\x00\r\n") || p != path.Clean(p) || strings.HasPrefix(p, "/") {
		return false
	}
	for _, ch := range p {
		if ch < 32 || ch == 127 {
			return false
		}
	}
	for _, seg := range strings.Split(p, "/") {
		if seg == "." || seg == ".." || strings.HasSuffix(seg, ".") || strings.HasSuffix(seg, " ") || strings.TrimSpace(seg) != seg || strings.ContainsAny(seg, "*?\"<>|") {
			return false
		}
		stem := strings.ToUpper(strings.Split(seg, ".")[0])
		if stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL" || stem == "CLOCK$" || (len(stem) == 4 && (strings.HasPrefix(stem, "COM") || strings.HasPrefix(stem, "LPT")) && stem[3] >= '0' && stem[3] <= '9') {
			return false
		}
	}
	return true
}
func parseManifest(r io.Reader) (Manifest, error) {
	var m Manifest
	d := json.NewDecoder(r)
	d.DisallowUnknownFields()
	if e := d.Decode(&m); e != nil {
		return m, e
	}
	if d.Decode(new(any)) != io.EOF {
		return m, errors.New("trailing manifest data")
	}
	if m.Schema != 1 || m.Channel != "stable" || (m.Game == nil && m.Launcher == nil) {
		return m, errors.New("unsupported release manifest")
	}
	used := map[string]bool{}
	for kind, c := range map[string]*Component{"game": m.Game, "launcher": m.Launcher} {
		if c == nil {
			continue
		}
		if !plainVersion.MatchString(c.Version) || len(c.Platforms) == 0 {
			return m, errors.New("invalid component version/platforms")
		}
		for os, p := range c.Platforms {
			if !regexp.MustCompile(`^(windows|linux|darwin)-(x86_64|arm64)$`).MatchString(os) {
				return m, fmt.Errorf("invalid platform %q", os)
			}
			if !assetName.MatchString(p.Asset) || p.Asset == manifestName || used[p.Asset] || p.URL == "" || p.Size < 1 || p.Size > maxPackage || !validHash(p.SHA256) {
				return m, fmt.Errorf("invalid or duplicate asset for %s/%s", kind, os)
			}
			used[p.Asset] = true
			if kind == "launcher" {
				if p.Entry != "" || len(p.Files) > 0 {
					return m, errors.New("launcher asset must be a raw executable")
				}
				continue
			}
			if !safePath(p.Entry) || !strings.HasSuffix(strings.ToLower(p.Asset), ".zip") || len(p.Files) == 0 || len(p.Files) > maxFiles || !validHash(p.Files[p.Entry]) {
				return m, errors.New("invalid game package entry or inventory")
			}
			if strings.HasPrefix(os, "windows-") && !strings.HasSuffix(strings.ToLower(p.Entry), ".exe") {
				return m, errors.New("Windows game entry must be an exe")
			}
			folded := map[string]bool{}
			for f, h := range p.Files {
				k := strings.ToLower(f)
				if !safePath(f) || !validHash(h) || folded[k] {
					return m, fmt.Errorf("invalid/colliding file: %q", f)
				}
				folded[k] = true
			}
		}
	}
	return m, nil
}
