// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/profiles/classic_user_picture.h"

#include <algorithm>
#include <string>

#include "base/strings/string_number_conversions.h"
#include "chrome/browser/profiles/profile_attributes_entry.h"
#include "chrome/browser/profiles/profile_avatar_icon_util.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/gfx/codec/png_codec.h"
#include "ui/gfx/image/image.h"

namespace classic {

size_t GetDefaultUserPictureIndex(const base::FilePath& profile_path) {
  const std::string name = profile_path.BaseName().MaybeAsASCII();
  const size_t digits = name.find_first_of("0123456789");
  int number = 0;
  if (digits != std::string::npos) {
    base::StringToInt(name.substr(digits), &number);
  }
  return static_cast<size_t>(std::max(number, 0)) %
         profiles::GetPlaceholderAvatarIndex();
}

bool SetOwnUserPicture(ProfileAttributesEntry& user,
                       base::span<const uint8_t> png) {
  constexpr size_t kMaxBytes = 512 * 1024;
  constexpr int kMaxSize = 256;
  if (!png.empty()) {
    if (png.size() > kMaxBytes) {
      return false;
    }
    const SkBitmap bitmap = gfx::PNGCodec::Decode(png);
    if (bitmap.isNull() || bitmap.width() != bitmap.height() ||
        bitmap.width() > kMaxSize) {
      return false;
    }
  }
  user.SetClassicPicture(png);
  return true;
}

gfx::ImageSkia GetUserPicture(const ProfileAttributesEntry& user,
                              int photo_size,
                              bool& is_photo) {
  if (const gfx::Image* own = user.GetClassicPicture()) {
    is_photo = true;
    return own->AsImageSkia();
  }
  is_photo = user.IsUsingGAIAPicture() && user.GetGAIAPicture();
  if (is_photo) {
    return user.GetGAIAPicture()->AsImageSkia();
  }
  size_t index = user.GetAvatarIconIndex();
  if (profiles::IsModernAvatarIconIndex(index)) {
    is_photo = true;
    return user.GetAvatarIcon(photo_size).AsImageSkia();
  }
  if (index == profiles::GetPlaceholderAvatarIndex()) {
    index = GetDefaultUserPictureIndex(user.GetPath());
  }
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
      profiles::GetDefaultAvatarIconResourceIDAtIndex(index));
}

}  // namespace classic
