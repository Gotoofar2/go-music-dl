package main

import (
	"os"
	"path/filepath"
	"testing"
)

func TestPrepareIOSDirectories(t *testing.T) {
	home := t.TempDir()
	dataDir := filepath.Join(home, "Library", "Application Support")
	for i := 0; i < 2; i++ {
		if err := prepareIOSDirectories(home, dataDir); err != nil {
			t.Fatal(err)
		}
	}
	for _, dir := range []string{filepath.Join(home, "Documents"), dataDir} {
		info, err := os.Stat(dir)
		if err != nil || !info.IsDir() {
			t.Fatalf("directory not prepared: %s (%v)", dir, err)
		}
	}
	if err := prepareIOSDirectories("/", "/Library"); err == nil {
		t.Fatal("root home accepted")
	}
	if err := prepareIOSDirectories(home, filepath.Join(home, "..", "outside")); err == nil {
		t.Fatal("outside data directory accepted")
	}
}
