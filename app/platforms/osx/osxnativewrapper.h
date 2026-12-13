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

#ifndef OSXNATIVEWRAPPER_H
#define OSXNATIVEWRAPPER_H

void osxDisableScreensaver();
void osxReleaseScreensaverLock();

/// Is the dark appearance selected in the settings of the system?
bool osxSystemIsDark();

/// Appearance of title bars and native dialogs: 0 follows the system, 1 is light, 2 is dark.
void osxSetAppearance(int appearance);

/// Let the title bar of a window take the given background colour, so that it
/// blends into the contents. nsView is the native view of a top level widget,
/// appearance is as for osxSetAppearance. Returns false if the native window
/// does not exist yet, so that the caller can try again later.
bool osxBlendTitleBar(void *nsView, double red, double green, double blue, int appearance);

#endif  // OSXNATIVEWRAPPER_H
