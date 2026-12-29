// Copyright 2011 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/win/app_icon.h"

#include <memory>

#include "base/hash/hash.h"
#include "base/memory/ref_counted_memory.h"
#include "chrome/common/chrome_constants.h"
#include "chrome/grit/chrome_unscaled_resources.h"
#include "chrome/grit/theme_resources.h"
#include "chrome/install_static/install_details.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/gfx/codec/png_codec.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/image/image.h"
#include "ui/gfx/image/image_family.h"
#include "ui/gfx/win/icon_util.h"

namespace {

// Returns the resource id of the application icon.
int GetAppIconResourceId() {
  return install_static::InstallDetails::Get().app_icon_resource_id();
}

// The logo of the brand and the era, see ui/classic/brand.h. Null if there are
// no resources, like in some tests.
// 156 originally: the icon in chrome.dll, like further down.
std::unique_ptr<gfx::ImageFamily> GetBrandIcons() {
  if (!ui::ResourceBundle::HasSharedInstance()) {
    return nullptr;
  }
  auto family = std::make_unique<gfx::ImageFamily>();
  // Not GetImageNamed(), because some ask on other threads.
  for (int id : {IDR_PRODUCT_LOGO_16, IDR_PRODUCT_LOGO_32,
                 IDR_BRAND_CHROMIUM5_PRODUCT_LOGO_48, IDR_PRODUCT_LOGO_256}) {
    const scoped_refptr<base::RefCountedMemory> png =
        ui::ResourceBundle::GetSharedInstance().LoadDataResourceBytes(id);
    const SkBitmap bitmap = png ? gfx::PNGCodec::Decode(*png) : SkBitmap();
    if (bitmap.isNull()) {
      return nullptr;
    }
    family->Add(gfx::Image::CreateFrom1xBitmap(bitmap));
  }
  return family;
}

HICON GetBrandIcon(const gfx::Size& size) {
  const std::unique_ptr<gfx::ImageFamily> family = GetBrandIcons();
  return family ? IconUtil::CreateHICONFromSkBitmap(
                      family->CreateExact(size).AsBitmap())
                      .release()
                : nullptr;
}

}  // namespace

int GetAppIconVersion() {
  // 156 originally: a number that somebody has to raise.
  uint32_t hash = 0;
  if (ui::ResourceBundle::HasSharedInstance()) {
    for (int id : {IDR_PRODUCT_LOGO_16, IDR_PRODUCT_LOGO_32,
                   IDR_BRAND_CHROMIUM5_PRODUCT_LOGO_48, IDR_PRODUCT_LOGO_256}) {
      const scoped_refptr<base::RefCountedMemory> png =
          ui::ResourceBundle::GetSharedInstance().LoadDataResourceBytes(id);
      hash = hash * 31 + (png ? base::PersistentHash(*png) : 0);
    }
  }
  // Not one of 156's own small numbers.
  return static_cast<int>((hash & 0x3fffffff) | 0x40000000);
}

HICON GetAppIcon() {
  if (HICON icon = GetBrandIcon(GetAppIconSize())) {
    return icon;
  }
  // TODO(mgiuca): Use GetAppIconImageFamily/CreateExact instead of LoadIcon, to
  // get correct scaling. (See http://crbug.com/40443246)
  const int icon_id = GetAppIconResourceId();
  // HICON returned from LoadIcon do not leak and do not have to be destroyed.
  return LoadIcon(GetModuleHandle(chrome::kBrowserResourcesDll),
                  MAKEINTRESOURCE(icon_id));
}

HICON GetSmallAppIcon() {
  if (HICON icon = GetBrandIcon(GetSmallAppIconSize())) {
    return icon;
  }
  // TODO(mgiuca): Use GetAppIconImageFamily/CreateExact instead of LoadIcon, to
  // get correct scaling. (See http://crbug.com/40443246)
  const int icon_id = GetAppIconResourceId();
  gfx::Size size = GetSmallAppIconSize();
  // HICON returned from LoadImage must be released using DestroyIcon.
  return static_cast<HICON>(LoadImage(
      GetModuleHandle(chrome::kBrowserResourcesDll), MAKEINTRESOURCE(icon_id),
      IMAGE_ICON, size.width(), size.height(), LR_DEFAULTCOLOR | LR_SHARED));
}

gfx::Size GetAppIconSize() {
  return gfx::Size(GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON));
}

gfx::Size GetSmallAppIconSize() {
  return gfx::Size(GetSystemMetrics(SM_CXSMICON),
                   GetSystemMetrics(SM_CYSMICON));
}

std::unique_ptr<gfx::ImageFamily> GetAppIconImageFamily() {
  if (auto family = GetBrandIcons()) {
    return family;
  }
  const int icon_id = GetAppIconResourceId();
  // Get the icon from chrome.dll (not chrome.exe, which has different resource
  // IDs). If chrome.dll is not loaded, we are probably in a unit test, so fall
  // back to getting the icon from the current module (assuming it is
  // unit_tests.exe, that has the same resource IDs as chrome.dll).
  HMODULE module = GetModuleHandle(chrome::kBrowserResourcesDll);
  if (!module)
    module = GetModuleHandle(nullptr);
  DCHECK(module);

  return IconUtil::CreateImageFamilyFromIconResource(module, icon_id);
}
