//go:build linux || darwin

package main

import "log"

func reportStartupError(err error) { log.Print(err) }
