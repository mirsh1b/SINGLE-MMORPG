package main

import (
	"context"
	"io"
)

// Keep cancellation points within large reads, including hashes and zip
// extraction. Never use CommandContext for the actual game process: a game
// intentionally survives the launcher closing.
type contextReader struct {
	ctx context.Context
	r   io.Reader
}

func (r contextReader) Read(p []byte) (int, error) {
	if err := r.ctx.Err(); err != nil {
		return 0, err
	}
	if len(p) > 128<<10 {
		p = p[:128<<10]
	}
	return r.r.Read(p)
}
