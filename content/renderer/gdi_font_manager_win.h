// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CONTENT_RENDERER_GDI_FONT_MANAGER_WIN_H_
#define CONTENT_RENDERER_GDI_FONT_MANAGER_WIN_H_

namespace content {

// Makes GDI the renderer's default font manager, so web content text is drawn
// through GDI and picked up by GDI hooks such as MacType. Used with
// --disable-direct-write. Must run before anything uses the default
// SkFontMgr.
void InstallGdiFontManager();

}  // namespace content

#endif  // CONTENT_RENDERER_GDI_FONT_MANAGER_WIN_H_
