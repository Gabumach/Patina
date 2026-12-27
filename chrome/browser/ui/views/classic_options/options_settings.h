// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_SETTINGS_H_
#define CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_SETTINGS_H_

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/values.h"
#include "chrome/browser/extensions/api/settings_private/prefs_util.h"
#include "components/prefs/pref_observer.h"

class PrefService;
class Profile;

namespace classic_options {

// Reads and changes settings by the names 156's own settings page uses, so the
// rules are the same too: what a policy or an extension has decided is locked.
class Settings : public PrefObserver {
 public:
  struct Setting {
    base::Value value;
    bool locked = true;
  };

  explicit Settings(Profile* profile);
  Settings(const Settings&) = delete;
  Settings& operator=(const Settings&) = delete;
  ~Settings() override;

  Profile* profile() const { return profile_; }

  // A setting that doesn't exist is locked and has no value.
  Setting Get(const std::string& name);
  void Set(const std::string& name, base::Value value);

  // Back to what it was at first. `value` is for a setting that's made of
  // others and can only be set.
  void Reset(const std::string& name, base::Value value);

  // `update` shows what's set now. It runs once right away, and again after
  // anything has changed.
  void AddUpdate(base::RepeatingClosure update);
  void UpdateSoon();

  // PrefObserver:
  void OnServiceDestroyed(PrefService* service) override {}
  void OnPreferenceChanged(PrefService* service,
                           std::string_view name) override;

 private:
  void Update();

  const raw_ptr<Profile> profile_;
  extensions::PrefsUtil prefs_;
  std::vector<base::RepeatingClosure> updates_;
  bool will_update_ = false;
  base::WeakPtrFactory<Settings> weak_factory_{this};
};

}  // namespace classic_options

#endif  // CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_SETTINGS_H_
