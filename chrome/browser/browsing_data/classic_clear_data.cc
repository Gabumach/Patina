// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/browsing_data/classic_clear_data.h"

#include <cstdint>
#include <utility>

#include "base/functional/bind.h"
#include "chrome/browser/browsing_data/browsing_data_important_sites_util.h"
#include "chrome/browser/browsing_data/chrome_browsing_data_remover_constants.h"
#include "chrome/browser/profiles/profile.h"
#include "components/browsing_data/core/browsing_data_utils.h"
#include "components/browsing_data/core/pref_names.h"
#include "components/history/core/common/pref_names.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/browsing_data_filter_builder.h"
#include "content/public/browser/browsing_data_remover.h"

namespace classic {

void ClearData(Profile* profile,
               const std::vector<std::string>& items,
               int period,
               base::OnceClosure done) {
  using content::BrowsingDataRemover;
  namespace prefs = browsing_data::prefs;

  if (period < static_cast<int>(browsing_data::TimePeriod::LAST_HOUR) ||
      period > static_cast<int>(browsing_data::TimePeriod::ALL_TIME)) {
    std::move(done).Run();
    return;
  }

  // Like in ClearBrowsingDataHandler.
  const bool may_delete_history =
      profile->GetPrefs()->GetBoolean(::prefs::kAllowDeletingBrowserHistory);
  uint64_t remove = 0;
  uint64_t origins = 0;
  for (const std::string& item : items) {
    if (item == prefs::kDeleteBrowsingHistory && may_delete_history) {
      remove |= chrome_browsing_data_remover::DATA_TYPE_HISTORY;
    } else if (item == prefs::kDeleteDownloadHistory && may_delete_history) {
      remove |= BrowsingDataRemover::DATA_TYPE_DOWNLOADS;
    } else if (item == prefs::kDeleteCache) {
      remove |= BrowsingDataRemover::DATA_TYPE_CACHE;
    } else if (item == prefs::kDeleteCookies) {
      remove |= chrome_browsing_data_remover::DATA_TYPE_SITE_DATA;
      origins |= BrowsingDataRemover::ORIGIN_TYPE_UNPROTECTED_WEB;
    } else if (item == prefs::kDeletePasswords) {
      remove |= chrome_browsing_data_remover::DATA_TYPE_PASSWORDS;
    } else if (item == prefs::kDeleteFormData) {
      remove |= chrome_browsing_data_remover::DATA_TYPE_FORM_DATA;
    } else if (item == prefs::kDeleteSiteSettings) {
      remove |= chrome_browsing_data_remover::DATA_TYPE_CONTENT_SETTINGS;
    } else if (item == prefs::kDeleteHostedAppsData) {
      remove |= chrome_browsing_data_remover::DATA_TYPE_SITE_DATA;
      origins |= BrowsingDataRemover::ORIGIN_TYPE_PROTECTED_WEB;
    }
  }
  if (!remove) {
    std::move(done).Run();
    return;
  }
  browsing_data_important_sites_util::Remove(
      remove, origins, static_cast<browsing_data::TimePeriod>(period),
      content::BrowsingDataFilterBuilder::Create(
          content::BrowsingDataFilterBuilder::Mode::kPreserve),
      profile->GetBrowsingDataRemover(),
      base::BindOnce([](base::OnceClosure done,
                        uint64_t failed) { std::move(done).Run(); },
                     std::move(done)));
}

}  // namespace classic
