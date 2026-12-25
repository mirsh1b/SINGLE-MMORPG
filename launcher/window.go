package main

import (
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"sync"
)

func appBrowser() string {
	var candidates []string
	if runtime.GOOS == "windows" {
		for _, env := range []string{"ProgramFiles(x86)", "ProgramFiles", "LOCALAPPDATA"} {
			if root := os.Getenv(env); root != "" {
				candidates = append(candidates, filepath.Join(root, "Microsoft", "Edge", "Application", "msedge.exe"), filepath.Join(root, "Google", "Chrome", "Application", "chrome.exe"))
			}
		}
	} else if runtime.GOOS == "darwin" {
		candidates = []string{"/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge"}
	} else {
		for _, n := range []string{"chromium", "google-chrome", "chromium-browser", "microsoft-edge"} {
			if p, e := exec.LookPath(n); e == nil {
				candidates = append(candidates, p)
			}
		}
	}
	for _, p := range candidates {
		if f, e := os.Stat(p); e == nil && f.Mode().IsRegular() {
			return p
		}
	}
	return ""
}
func openExternal(target string) error {
	var cmd *exec.Cmd
	switch runtime.GOOS {
	case "windows":
		cmd = exec.Command("rundll32.exe", "url.dll,FileProtocolHandler", target)
	case "darwin":
		cmd = exec.Command("open", target)
	default:
		cmd = exec.Command("xdg-open", target)
	}
	if e := cmd.Start(); e != nil {
		return e
	}
	go cmd.Wait()
	return nil
}

// Close has authority only over this process tree, never arbitrary browser
// processes, game processes, user browser profiles, or saved game files.
type ownedBrowser struct {
	done  <-chan struct{}
	close func()
	pid   int
}
type managedWindow struct {
	browser *ownedBrowser
	profile string
	once    sync.Once
}

func (w *managedWindow) Close() {
	if w == nil {
		return
	}
	w.once.Do(func() { w.browser.close(); _ = os.RemoveAll(w.profile) })
}
func launchWindow(address, dir string) (*managedWindow, error) {
	if binary := appBrowser(); binary != "" {
		// A fresh private directory prevents Chromium's persistent singleton from
		// handing a new launcher window to yesterday's background process. The
		// pre-existing window-profile directory is deliberately left untouched.
		profile, e := os.MkdirTemp(dir, ".launcher-window-")
		if e == nil {
			args := []string{"--user-data-dir=" + profile, "--app=" + address, "--window-size=1040,750", "--no-first-run", "--no-default-browser-check", "--disable-background-mode", "--disable-background-timer-throttling", "--disable-renderer-backgrounding", "--disable-extensions"}
			browser, err := startOwnedBrowser(binary, args)
			if err == nil {
				return &managedWindow{browser: browser, profile: profile}, nil
			}
			_ = os.RemoveAll(profile)
		}
	}
	// No supported private browser: a shared default browser can show the same
	// UI with a page lease. Its existing process/tabs are not owned by us.
	return nil, openExternal(address)
}
