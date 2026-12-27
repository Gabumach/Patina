// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_options/options_settings.h"

#include <utility>

#include "base/functional/bind.h"
#include "base/location.h"
#include "base/task/single_thread_task_runner.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/common/extensions/api/settings_private.h"
#include "components/prefs/pref_service.h"

namespace classic_options {

Settings::Settings(Profile* profile) : profile_(profile), prefs_(profile) {
  profile_->GetPrefs()->AddPrefObserverAllPrefs(this);
  g_browser_process->local_state()->AddPrefObserverAllPrefs(this);
}

Settings::~Settings() {
  profile_->GetPrefs()->RemovePrefObserverAllPrefs(this);
  g_browser_process->local_state()->RemovePrefObserverAllPrefs(this);
}

Settings::Setting Settings::Get(const std::string& name) {
  std::optional<extensions::api::settings_private::PrefObject> pref =
      prefs_.GetPref(name);
  Setting setting;
  if (!pref || !pref->value) {
    return setting;
  }
  setting.value = std::move(*pref->value);
  setting.locked =
      pref->enforcement ==
          extensions::api::settings_private::Enforcement::kEnforced ||
      pref->user_control_disabled.value_or(false);
  return setting;
}

void Settings::Set(const std::string& name, base::Value value) {
  prefs_.SetPref(name, &value);
  UpdateSoon();
}

void Settings::Reset(const std::string& name, base::Value value) {
  if (Get(name).locked) {
    return;
  }
  for (PrefService* const service :
       {profile_->GetPrefs(), g_browser_process->local_state()}) {
    if (service->FindPreference(name)) {
      service->ClearPref(name);
      return;
    }
  }
  Set(name, std::move(value));
}

void Settings::AddUpdate(base::RepeatingClosure update) {
  update.Run();
  updates_.push_back(std::move(update));
}

void Settings::UpdateSoon() {
  if (will_update_) {
    return;
  }
  will_update_ = true;
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE, base::BindOnce(&Settings::Update, weak_factory_.GetWeakPtr()));
}

void Settings::OnPreferenceChanged(PrefService* service,
                                   std::string_view name) {
  // Many change at once, and some are made of others.
  UpdateSoon();
}

void Settings::Update() {
  will_update_ = false;
  for (const base::RepeatingClosure& update : updates_) {
    update.Run();
  }
}

}  // namespace classic_options
