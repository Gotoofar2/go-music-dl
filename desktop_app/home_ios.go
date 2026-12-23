//go:build ios && cgo

package main

/*
#cgo CFLAGS: -x objective-c
#cgo LDFLAGS: -framework Foundation
#import <Foundation/Foundation.h>
#include <stdlib.h>
#include <string.h>
void MusicDLStartupTrace(const char *stage);
static int musicDLInsideLC(void) {
	const char *path = getenv("LC_HOME_PATH");
	return path && *path;
}

static char *musicDLCopyHome(void) {
	const char *home = getenv("HOME");
	if (home && *home) {
		return strdup(home);
	}
	@autoreleasepool {
		NSString *directory = NSHomeDirectory();
		const char *path = directory.fileSystemRepresentation;
		return path && *path ? strdup(path) : NULL;
	}
}
*/
import "C"

import (
	"log"
	"os"
	"unsafe"
)

func init() {
	// LiveContainer may provide HOME to libc but omit it from Go's environment.
	// LC changes libc HOME after the executable's original argv was formed.
	// A nonempty, stale Go HOME is just as problematic as an empty one.
	traceStartup = func(stage string) {
		marker := C.CString(stage)
		defer C.free(unsafe.Pointer(marker))
		C.MusicDLStartupTrace(marker)
	}
	traceStartup("go-init")
	if C.musicDLInsideLC() == 0 && os.Getenv("HOME") != "" {
		return
	}
	home := C.musicDLCopyHome()
	if home == nil {
		traceStartup("home-unavailable")
		log.Print("MusicDL: no home directory from libc or Foundation")
		return
	}
	defer C.free(unsafe.Pointer(home))
	if err := os.Setenv("HOME", C.GoString(home)); err != nil {
		traceStartup("home-sync-failed")
		log.Printf("MusicDL: cannot set HOME: %v", err)
	} else {
		traceStartup("home-synced")
	}
}
