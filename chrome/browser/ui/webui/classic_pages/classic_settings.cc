// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/classic_pages/classic_settings.h"

#include <stdint.h>

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/base64.h"
#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/browsing_data/classic_clear_data.h"
#include "chrome/browser/profiles/classic_user_picture.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_attributes_entry.h"
#include "chrome/browser/profiles/profile_attributes_storage.h"
#include "chrome/browser/profiles/profile_attributes_storage_observer.h"
#include "chrome/browser/profiles/profile_avatar_icon_util.h"
#include "chrome/browser/profiles/profile_manager.h"
#include "chrome/browser/profiles/profile_metrics.h"
#include "chrome/browser/profiles/profile_window.h"
#include "chrome/browser/profiles/profiles_state.h"
#include "chrome/browser/ui/profiles/profile_picker.h"
#include "chrome/browser/ui/webui/profile_helper.h"
#include "chrome/common/pref_names.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_message_handler.h"
#include "ui/base/webui/web_ui_util.h"

namespace classic {

namespace {

constexpr int kPhotoSize = 31;

ProfileAttributesStorage& GetStorage() {
  return g_browser_process->profile_manager()->GetProfileAttributesStorage();
}

bool CanAddUsers() {
  return profiles::IsMultipleProfilesEnabled() &&
         g_browser_process->local_state()->GetBoolean(
             prefs::kBrowserAddPersonEnabled);
}

class SettingsHandler : public content::WebUIMessageHandler,
                        public ProfileAttributesStorageObserver {
 public:
  SettingsHandler() = default;

  // content::WebUIMessageHandler:
  void RegisterMessages() override {
    web_ui()->RegisterMessageCallback(
        "getUsers", base::BindRepeating(&SettingsHandler::GetUsers,
                                        base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "createUser", base::BindRepeating(&SettingsHandler::CreateUser,
                                          base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "setUserPicture", base::BindRepeating(&SettingsHandler::SetUserPicture,
                                              base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "deleteUser", base::BindRepeating(&SettingsHandler::DeleteUser,
                                          base::Unretained(this)));
    web_ui()->RegisterMessageCallback(
        "showUsers", base::BindRepeating([](const base::ListValue&) {
          ProfilePicker::Show(ProfilePicker::Params::FromEntryPoint(
              ProfilePicker::EntryPoint::kAppMenuProfileSubMenuManageProfiles));
        }));
    web_ui()->RegisterMessageCallback(
        "clearData",
        base::BindRepeating(&SettingsHandler::Clear, base::Unretained(this)));
  }
  void OnJavascriptAllowed() override { observation_.Observe(&GetStorage()); }
  void OnJavascriptDisallowed() override {
    observation_.Reset();
    weak_factory_.InvalidateWeakPtrs();
  }

  // ProfileAttributesStorageObserver:
  void OnProfileAdded(const base::FilePath& profile_path) override {
    SendUsers();
  }
  void OnProfileWasRemoved(const base::FilePath& profile_path,
                           const std::u16string& profile_name) override {
    SendUsers();
  }
  void OnProfileNameChanged(const base::FilePath& profile_path,
                            const std::u16string& old_profile_name) override {
    SendUsers();
  }
  void OnProfileAvatarChanged(const base::FilePath& profile_path) override {
    SendUsers();
  }
  void OnProfileHighResAvatarLoaded(
      const base::FilePath& profile_path) override {
    SendUsers();
  }
  void OnProfileIsOmittedChanged(const base::FilePath& profile_path) override {
    SendUsers();
  }

 private:
  Profile* profile() {
    return Profile::FromWebUI(web_ui())->GetOriginalProfile();
  }

  base::DictValue MakeUsers() {
    base::ListValue users;
    for (const ProfileAttributesEntry* const user :
         GetStorage().GetAllProfilesAttributesSortedByNameWithCheck()) {
      if (user->IsOmitted()) {
        continue;
      }
      bool is_photo = false;
      const gfx::ImageSkia picture =
          GetUserPicture(*user, kPhotoSize, is_photo);
      size_t index = user->GetAvatarIconIndex();
      const bool has_picture =
          is_photo || index != profiles::GetPlaceholderAvatarIndex();
      if (index == profiles::GetPlaceholderAvatarIndex()) {
        index = GetDefaultUserPictureIndex(user->GetPath());
      }
      users.Append(
          base::DictValue()
              .Set("folder", user->GetPath().BaseName().AsUTF8Unsafe())
              .Set("name", user->GetName())
              .Set("picture", webui::GetBitmapDataUrl(*picture.bitmap()))
              .Set("ownPicture",
                   user->GetClassicPicture()
                       ? webui::GetBitmapDataUrl(*picture.bitmap())
                       : std::string())
              // Someone chose it. If not, it's only one of the old ones.
              .Set("hasPicture", has_picture)
              // Which one is chosen among the old ones: -1 for none.
              .Set("index", is_photo ? -1 : static_cast<int>(index))
              .Set("isCurrent", user->GetPath() == profile()->GetPath()));
    }
    const int count = static_cast<int>(users.size());
    return base::DictValue()
        .Set("users", std::move(users))
        .Set("next",
             base::DictValue()
                 .Set("name", GetStorage().ChooseNameForNewProfile())
                 .Set("index",
                      count % static_cast<int>(
                                  profiles::GetPlaceholderAvatarIndex())))
        .Set("canAdd", CanAddUsers())
        .Set("canDelete", profiles::IsMultipleProfilesEnabled());
  }

  void SendUsers() {
    if (IsJavascriptAllowed()) {
      FireWebUIListener("users-changed", MakeUsers());
    }
  }

  void GetUsers(const base::ListValue& args) {
    if (args.size() != 1) {
      return;
    }
    AllowJavascript();
    ResolveJavascriptCallback(args[0], MakeUsers());
  }

  // Chrome 25: also opens a window for the new one.
  void CreateUser(const base::ListValue& args) {
    if (args.size() != 3 || !args[0].is_string() || !args[1].is_int() ||
        !args[2].is_string() || !CanAddUsers()) {
      return;
    }
    std::u16string name = base::UTF8ToUTF16(args[0].GetString());
    base::TrimWhitespace(name, base::TRIM_ALL, &name);
    const int index = args[1].GetInt();
    if (name.empty() || index < 0 ||
        index >= static_cast<int>(profiles::GetPlaceholderAvatarIndex())) {
      return;
    }
    ProfileManager::CreateMultiProfileAsync(
        name, index, /*is_hidden=*/false,
        base::BindOnce(
            [](std::string picture, Profile* profile) {
              if (profile) {
                if (!picture.empty()) {
                  SetPicture(profile->GetPath(), picture);
                }
                profiles::SwitchToProfile(profile->GetPath(),
                                          /*always_create=*/true);
              }
            },
            args[2].GetString()));
  }

  // A picture of the user's own, "data:image/png;base64,...".
  static void SetPicture(const base::FilePath& path, std::string_view data) {
    constexpr std::string_view kStart = "data:image/png;base64,";
    ProfileAttributesEntry* const user =
        GetStorage().GetProfileAttributesWithPath(path);
    if (!user || !data.starts_with(kStart)) {
      return;
    }
    const std::optional<std::vector<uint8_t>> png =
        base::Base64Decode(data.substr(kStart.size()));
    if (png && !png->empty()) {
      SetOwnUserPicture(*user, *png);
    }
  }
  void SetUserPicture(const base::ListValue& args) {
    if (args.size() == 1 && args[0].is_string()) {
      SetPicture(profile()->GetPath(), args[0].GetString());
    }
  }

  void DeleteUser(const base::ListValue& args) {
    if (args.size() != 1 || !args[0].is_string()) {
      return;
    }
    for (const ProfileAttributesEntry* const user :
         GetStorage().GetAllProfilesAttributes()) {
      if (user->GetPath().BaseName().AsUTF8Unsafe() == args[0].GetString()) {
        // A copy: the entry goes away with the user.
        const base::FilePath path = user->GetPath();
        webui::DeleteProfileAtPath(path,
                                   ProfileMetrics::DELETE_PROFILE_SETTINGS);
        return;
      }
    }
  }

  void Clear(const base::ListValue& args) {
    if (args.size() != 3 || !args[1].is_list() || !args[2].is_int()) {
      return;
    }
    AllowJavascript();
    std::vector<std::string> items;
    for (const base::Value& item : args[1].GetList()) {
      if (item.is_string()) {
        items.push_back(item.GetString());
      }
    }
    ClearData(profile(), items, args[2].GetInt(),
              base::BindOnce(
                  [](base::WeakPtr<SettingsHandler> self, base::Value id) {
                    if (self && self->IsJavascriptAllowed()) {
                      self->ResolveJavascriptCallback(id, base::Value());
                    }
                  },
                  weak_factory_.GetWeakPtr(), args[0].Clone()));
  }

  base::ScopedObservation<ProfileAttributesStorage,
                          ProfileAttributesStorageObserver>
      observation_{this};
  base::WeakPtrFactory<SettingsHandler> weak_factory_{this};
};

}  // namespace

std::unique_ptr<content::WebUIMessageHandler> MakeSettingsHandler() {
  return std::make_unique<SettingsHandler>();
}

}  // namespace classic
