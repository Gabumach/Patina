// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The small "Installing..." window. Chromium's setup.exe shows nothing because
// Google's updater does it there.
#ifndef CHROME_INSTALLER_SETUP_CLASSIC_SETUP_WINDOW_H_
#define CHROME_INSTALLER_SETUP_CLASSIC_SETUP_WINDOW_H_

#include <windows.h>

#include "base/synchronization/waitable_event.h"
#include "base/threading/simple_thread.h"
#include "chrome/installer/util/util_constants.h"

namespace base {
class FilePath;
}

namespace installer {

// Shown as long as it exists. Has its own thread, because installing keeps the
// main one busy.
class ClassicSetupWindow : public base::DelegateSimpleThread::Delegate {
 public:
  ClassicSetupWindow();
  ClassicSetupWindow(const ClassicSetupWindow&) = delete;
  ClassicSetupWindow& operator=(const ClassicSetupWindow&) = delete;
  ~ClassicSetupWindow() override;

  // base::DelegateSimpleThread::Delegate:
  void Run() override;

 private:
  HWND window_ = nullptr;
  base::WaitableEvent is_ready_;
  base::DelegateSimpleThread thread_;
};

// Asks to close the browser if it's open: its files can't be replaced then.
// False if the user doesn't want to.
bool WaitUntilBrowserIsClosed(const base::FilePath& target_path);

// Says why it didn't work. Nothing if it did.
void ShowInstallResult(InstallStatus status);

}  // namespace installer

#endif  // CHROME_INSTALLER_SETUP_CLASSIC_SETUP_WINDOW_H_
