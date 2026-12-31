// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// What Chrome's installer looked like from 2009 to 2013. That window was Google
// Update's (Omaha); Chromium's setup.exe shows nothing. The dialogs in setup.rc
// have the sizes and texts of Omaha 1.2 and 1.3. The question for the look is
// new, in the same style.
#ifndef CHROME_INSTALLER_SETUP_CLASSIC_SETUP_WINDOW_H_
#define CHROME_INSTALLER_SETUP_CLASSIC_SETUP_WINDOW_H_

#include <windows.h>

#include <optional>
#include <string>

#include "base/synchronization/waitable_event.h"
#include "base/threading/simple_thread.h"
#include "chrome/installer/util/util_constants.h"

namespace base {
class FilePath;
}

namespace installer {

struct ClassicChoice {
  std::string era;    // "25"
  std::string brand;  // "", "chromium" or "chrome"
  bool shortcut_on_desktop = true;
  bool shortcut_in_start_menu = true;
};

// "What era do you want to use?", and which name and logo. Returns nothing if
// it was cancelled. COM has to be initialized, for the pictures.
std::optional<ClassicChoice> AskForClassicLook(const ClassicChoice& current);

// "Installing Patina..." Shown as long as it exists. Has its own thread,
// because installing keeps the main one busy.
class ClassicSetupWindow : public base::DelegateSimpleThread::Delegate {
 public:
  ClassicSetupWindow();
  ClassicSetupWindow(const ClassicSetupWindow&) = delete;
  ClassicSetupWindow& operator=(const ClassicSetupWindow&) = delete;
  ~ClassicSetupWindow() override;

  // Says why it didn't work, in the same window, and returns when that's
  // closed. Does nothing if it did work.
  void ShowResult(InstallStatus status);

  // base::DelegateSimpleThread::Delegate:
  void Run() override;

 private:
  static INT_PTR CALLBACK DialogProc(HWND window,
                                     UINT message,
                                     WPARAM w_param,
                                     LPARAM l_param);

  HWND window_ = nullptr;
  // For the window's thread, set before it's told.
  std::wstring error_;
  base::WaitableEvent is_ready_;
  base::DelegateSimpleThread thread_;
};

// Asks to close the browser if it's open: its files can't be replaced then.
// False if the user doesn't want to.
bool WaitUntilBrowserIsClosed(const base::FilePath& target_path);

}  // namespace installer

#endif  // CHROME_INSTALLER_SETUP_CLASSIC_SETUP_WINDOW_H_
