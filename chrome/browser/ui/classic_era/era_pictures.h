// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_CLASSIC_ERA_ERA_PICTURES_H_
#define CHROME_BROWSER_UI_CLASSIC_ERA_ERA_PICTURES_H_

#include <memory>
#include <string>
#include <vector>

namespace classic {

struct EraData;

// Swaps in the pictures of the era we're running. Call it once, before the first
// window opens.
void RegisterEraPictures();

// LoadEra() and its pictures. On any thread that may read files.
std::unique_ptr<EraData> LoadEraWithPictures();

// Says what's wrong with an era's files, instead of quietly looking strange.
// Returns when the message is closed.
void ShowEraProblems(const std::vector<std::string>& problems);

}  // namespace classic

#endif  // CHROME_BROWSER_UI_CLASSIC_ERA_ERA_PICTURES_H_
