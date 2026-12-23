package main

import (
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"time"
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
func launchWindow(address, dir string, closed func()) (*exec.Cmd, error) {
	if binary := appBrowser(); binary != "" {
		profile := filepath.Join(dir, "window-profile")
		cmd := exec.Command(binary, "--user-data-dir="+profile, "--app="+address, "--window-size=1040,750", "--no-first-run", "--no-default-browser-check")
		if e := cmd.Start(); e == nil {
			go func() {
				t := time.Now()
				cmd.Wait()
				if time.Since(t) > time.Second {
					closed()
				} else {
					_ = openExternal(address)
				}
			}()
			return cmd, nil
		}
	}
	return nil, openExternal(address)
}
