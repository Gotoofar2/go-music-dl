package main

import (
	"fmt"
	"os"
	"path/filepath"
	"strings"
)

// Prepare directories before opening the database or changing the working dir.
// Do not fall back to the host application's home or an unrelated location.
func prepareIOSDirectories(home, dataDir string) error {
	if !filepath.IsAbs(home) || filepath.Clean(home) == string(filepath.Separator) {
		return fmt.Errorf("invalid iOS home directory")
	}
	if !filepath.IsAbs(dataDir) {
		return fmt.Errorf("invalid iOS data directory")
	}
	if relative, err := filepath.Rel(home, dataDir); err != nil || relative == ".." || strings.HasPrefix(relative, ".."+string(filepath.Separator)) {
		return fmt.Errorf("iOS data directory is outside the guest home")
	}
	for _, dir := range []string{filepath.Join(home, "Documents"), dataDir} {
		if err := os.MkdirAll(dir, 0700); err != nil {
			return fmt.Errorf("prepare iOS directory: %w", err)
		}
	}
	return nil
}
