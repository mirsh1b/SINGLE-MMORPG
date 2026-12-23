//go:build windows

package main

import (
	"syscall"
	"unsafe"
)

func reportStartupError(err error) {
	user := syscall.NewLazyDLL("user32.dll")
	message := user.NewProc("MessageBoxW")
	title, _ := syscall.UTF16PtrFromString("SINGLE MMORPG — Лаунчер")
	text, _ := syscall.UTF16PtrFromString(err.Error())
	message.Call(0, uintptr(unsafe.Pointer(text)), uintptr(unsafe.Pointer(title)), 0x10)
}
