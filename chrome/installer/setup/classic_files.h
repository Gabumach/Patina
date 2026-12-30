// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The old looks and other files that can be changed: the "classic" folder. It's
// next to the browser's own folder, so that updates can leave people's own looks
// alone:
//   GabuChrome\Application\chrome.exe
//   GabuChrome\classic\eras\47\
//   GabuChrome\classic\installed.txt    what setup.exe put there
#ifndef CHROME_INSTALLER_SETUP_CLASSIC_FILES_H_
#define CHROME_INSTALLER_SETUP_CLASSIC_FILES_H_

namespace base {
class FilePath;
}

namespace installer {

// Moves the files from `unpacked_dir`\classic to where the browser at
// `target_path` looks for them. Replaces ours, keeps everything else.
bool InstallClassicFiles(const base::FilePath& unpacked_dir,
                         const base::FilePath& target_path);

// Deletes ours. The folder goes too if nothing else is in it.
void DeleteClassicFiles(const base::FilePath& target_path);

}  // namespace installer

#endif  // CHROME_INSTALLER_SETUP_CLASSIC_FILES_H_
