/*****************************************************************************
 * Copyright 2016 Haye Hinrichsen, Christoph Wick
 *
 * This file is part of Entropy Piano Tuner.
 *
 * Entropy Piano Tuner is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * Entropy Piano Tuner is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * Entropy Piano Tuner. If not, see http://www.gnu.org/licenses/.
 *****************************************************************************/

#include "osxnativewrapper.h"
#import <IOKit/pwr_mgt/IOPMLib.h>
#import <AppKit/AppKit.h>

IOPMAssertionID osxAssertionID;

void osxDisableScreensaver() {
    CFStringRef reasonForActivity= CFSTR("Entropy tuner working");
    IOReturn success = IOPMAssertionCreateWithName(kIOPMAssertionTypeNoDisplaySleep,
                                        kIOPMAssertionLevelOn, reasonForActivity, &osxAssertionID);
    if (success == kIOReturnSuccess) {
        //return sucess? todo..
    }

}

void osxReleaseScreensaverLock() {
    IOPMAssertionRelease(osxAssertionID);
}

bool osxSystemIsDark() {
    // The global setting, independent of the appearance chosen for this program.
    NSString *style = [[NSUserDefaults standardUserDefaults] stringForKey:@"AppleInterfaceStyle"];
    return style != nil && [style caseInsensitiveCompare:@"Dark"] == NSOrderedSame;
}

void osxSetAppearance(int appearance) {
    if (@available(macOS 10.14, *)) {
        if (NSApp == nil) {return;}
        if (appearance == 1) {
            [NSApp setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameAqua]];
        } else if (appearance == 2) {
            [NSApp setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua]];
        } else {
            [NSApp setAppearance:nil];
        }
    }
}

void osxBlendTitleBar(void *nsView, double red, double green, double blue) {
    NSView *view = (__bridge NSView *)nsView;
    NSWindow *window = view ? [view window] : nil;
    if (window == nil || ([window styleMask] & NSWindowStyleMaskTitled) == 0) {return;}
    [window setTitlebarAppearsTransparent:YES];
    [window setBackgroundColor:[NSColor colorWithSRGBRed:red green:green blue:blue alpha:1.0]];
}
