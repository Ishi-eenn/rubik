#include "MacWindow.hpp"

#import <Cocoa/Cocoa.h>

namespace rubik {

void makeWindowsClosable() {
	for (NSWindow* window in [NSApp windows])
		window.styleMask |= NSWindowStyleMaskClosable;
}

} // namespace rubik
