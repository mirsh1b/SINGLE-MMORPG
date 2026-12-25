package main

import (
	"bytes"
	"context"
	"crypto/ed25519"
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"strings"
	"time"
)

type Asset struct {
	Name      string `json:"name"`
	URL       string `json:"browser_download_url"`
	Size      int64  `json:"size"`
	Digest    string `json:"digest"`
	CreatedAt string `json:"created_at"`
}
type GHRelease struct {
	Tag         string  `json:"tag_name"`
	Draft       bool    `json:"draft"`
	Pre         bool    `json:"prerelease"`
	Assets      []Asset `json:"assets"`
	PublishedAt string  `json:"published_at"`
}
type Release struct {
	Manifest    Manifest
	Assets      map[string]Asset
	Tag         string
	Signed      bool
	PublishedAt string
}
type Source struct {
	client *http.Client
	api    string
	allow  func(*url.URL) bool
}

var ErrNoRelease = errors.New("нет опубликованного стабильного релиза")

func productionSource() Source {
	allowed := func(u *url.URL) bool {
		return u.Scheme == "https" && u.User == nil && u.Port() == "" && map[string]bool{"api.github.com": true, "github.com": true, "release-assets.githubusercontent.com": true, "objects.githubusercontent.com": true}[u.Hostname()]
	}
	c := &http.Client{Timeout: 20 * time.Minute, CheckRedirect: func(req *http.Request, via []*http.Request) error {
		if len(via) > 7 || !allowed(req.URL) {
			return errors.New("blocked download redirect")
		}
		return nil
	}}
	return Source{c, "https://api.github.com/repos/" + repository + "/releases/latest", allowed}
}
func (s Source) request(ctx context.Context, address string) (*http.Response, error) {
	u, e := url.Parse(address)
	if e != nil || !s.allow(u) {
		return nil, errors.New("неразрешённый адрес загрузки")
	}
	req, e := http.NewRequestWithContext(ctx, http.MethodGet, address, nil)
	if e != nil {
		return nil, e
	}
	req.Header.Set("User-Agent", "SINGLE-MMORPG-Launcher/"+launcherVersion)
	return s.client.Do(req)
}
func (s Source) small(ctx context.Context, address string, limit int64) ([]byte, error) {
	resp, e := s.request(ctx, address)
	if e != nil {
		return nil, e
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return nil, fmt.Errorf("GitHub HTTP %d", resp.StatusCode)
	}
	data, e := io.ReadAll(io.LimitReader(resp.Body, limit+1))
	if int64(len(data)) > limit {
		return nil, errors.New("oversized metadata")
	}
	return data, e
}
func (s Source) latest(ctx context.Context) (Release, error) {
	var out Release
	resp, e := s.request(ctx, s.api)
	if e != nil {
		return out, e
	}
	defer resp.Body.Close()
	if resp.StatusCode == 404 {
		return out, ErrNoRelease
	}
	if resp.StatusCode != 200 {
		return out, fmt.Errorf("GitHub HTTP %d", resp.StatusCode)
	}
	b, e := io.ReadAll(io.LimitReader(resp.Body, 4<<20))
	if e != nil {
		return out, e
	}
	var rel GHRelease
	if e = json.Unmarshal(b, &rel); e != nil {
		return out, e
	}
	if rel.Draft || rel.Pre || len(rel.Tag) == 0 {
		return out, ErrNoRelease
	}
	out.Assets = map[string]Asset{}
	for _, a := range rel.Assets {
		if _, exists := out.Assets[a.Name]; exists {
			return out, errors.New("duplicate release asset")
		}
		out.Assets[a.Name] = a
	}
	manifest, ok := out.Assets[manifestName]
	if !ok {
		return out, ErrNoRelease
	}
	raw, e := s.small(ctx, manifest.URL, 1<<20)
	if e != nil {
		return out, e
	}
	if int64(len(raw)) != manifest.Size {
		return out, errors.New("manifest size mismatch")
	}
	if e = checkDigest(manifest.Digest, raw); e != nil {
		return out, e
	}
	if embeddedPublicKey != "" {
		pk, x := hex.DecodeString(embeddedPublicKey)
		if x != nil || len(pk) != ed25519.PublicKeySize {
			return out, errors.New("invalid pinned launcher key")
		}
		a, ok := out.Assets[manifestName+".sig"]
		if !ok {
			return out, errors.New("missing signed manifest")
		}
		sig, e := s.small(ctx, a.URL, ed25519.SignatureSize)
		if e != nil {
			return out, e
		}
		if !ed25519.Verify(pk, raw, sig) {
			return out, errors.New("неверная подпись манифеста")
		}
		out.Signed = true
	}
	m, e := parseManifest(bytes.NewReader(raw))
	if e != nil {
		return out, e
	}
	for _, c := range []*Component{m.Game, m.Launcher} {
		if c == nil {
			continue
		}
		for _, p := range c.Platforms {
			a, ok := out.Assets[p.Asset]
			if !ok || a.Size != p.Size || a.URL != p.URL || (a.Digest != "" && a.Digest != "sha256:"+p.SHA256) {
				return out, fmt.Errorf("release manifest/asset mismatch: %s", p.Asset)
			}
			u, e := url.Parse(a.URL)
			if e != nil || !s.allow(u) {
				return out, errors.New("untrusted asset URL")
			}
		}
	}
	out.Manifest = m
	out.Tag = rel.Tag
	out.PublishedAt = normalizedDate(rel.PublishedAt)
	return out, nil
}
func checkDigest(d string, raw []byte) error {
	if d == "" {
		return nil
	}
	h := sha256.Sum256(raw)
	if d != "sha256:"+hex.EncodeToString(h[:]) {
		return errors.New("GitHub metadata digest mismatch")
	}
	return nil
}
func (s Source) download(ctx context.Context, a Asset, p Package, dest string, progress func(int64, int64)) error {
	if a.Name != p.Asset || a.URL != p.URL || a.Size != p.Size {
		return errors.New("asset metadata mismatch")
	}
	r, e := s.request(ctx, a.URL)
	if e != nil {
		return e
	}
	defer r.Body.Close()
	if r.StatusCode != 200 {
		return fmt.Errorf("download HTTP %d", r.StatusCode)
	}
	if r.ContentLength >= 0 && r.ContentLength != p.Size {
		return errors.New("unexpected download length")
	}
	f, e := os.OpenFile(dest, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0600)
	if e != nil {
		return e
	}
	success := false
	defer func() {
		f.Close()
		if !success {
			os.Remove(dest)
		}
	}()
	h := sha256.New()
	buf := make([]byte, 128<<10)
	var total int64
	for {
		n, e := r.Body.Read(buf)
		if n > 0 {
			total += int64(n)
			if total > p.Size {
				return errors.New("download exceeds manifest size")
			}
			if _, x := f.Write(buf[:n]); x != nil {
				return x
			}
			h.Write(buf[:n])
			progress(total, p.Size)
		}
		if e == io.EOF {
			break
		}
		if e != nil {
			return e
		}
	}
	if err := ctx.Err(); err != nil {
		return err
	}
	if total != p.Size || !strings.EqualFold(hex.EncodeToString(h.Sum(nil)), p.SHA256) {
		return errors.New("проверка SHA-256 не пройдена")
	}
	if e = f.Sync(); e != nil {
		return e
	}
	if e = f.Close(); e != nil {
		return e
	}
	success = true
	return nil
}
