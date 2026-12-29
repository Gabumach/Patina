// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_PROFILES_CLASSIC_USER_PICTURE_H_
#define CHROME_BROWSER_PROFILES_CLASSIC_USER_PICTURE_H_

#include <stddef.h>
#include <stdint.h>

#include "base/containers/span.h"
#include "base/files/file_path.h"
#include "ui/gfx/image/image_skia.h"

class ProfileAttributesEntry;

namespace classic {

// Which of the 26 old pictures a user has who never chose one. Today that's a
// round figure in the colors of the theme. Chrome 25 gave the first user the
// first picture, the next one the second and so on. The folder's name keeps it
// the same: "Default", "Profile 1".
size_t GetDefaultUserPictureIndex(const base::FilePath& profile_path);

// Chooses a picture of the user's own: a square PNG of at most 256 pixels, or
// empty for none. False if it isn't one.
bool SetOwnUserPicture(ProfileAttributesEntry& user,
                       base::span<const uint8_t> png);

// The user's picture as it is, `photo_size` pixels wide if it's not one of the
// old ones. `is_photo` says if that's so.
gfx::ImageSkia GetUserPicture(const ProfileAttributesEntry& user,
                              int photo_size,
                              bool& is_photo);

}  // namespace classic

#endif  // CHROME_BROWSER_PROFILES_CLASSIC_USER_PICTURE_H_
