// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/permissions/classic_permission_bar.h"

#include <algorithm>
#include <string>
#include <utility>

#include "base/functional/bind.h"
#include "base/memory/ptr_util.h"
#include "base/memory/weak_ptr.h"
#include "chrome/browser/infobars/classic_question_bar.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/url_identity.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/permissions/permission_request.h"
#include "components/permissions/permission_uma_util.h"
#include "components/permissions/request_type.h"
#include "components/permissions/resolvers/permission_prompt_options.h"
#include "components/url_formatter/elide_url.h"
#include "components/url_formatter/url_formatter.h"
#include "content/public/browser/web_contents.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/classic/classic_era.h"

namespace {

using permissions::RequestType;
using Delegate = permissions::PermissionPrompt::Delegate;

constexpr char kLearnMoreAboutLocation[] =
    "https://support.google.com/chrome/answer/142065";

// Chrome 5: "http://maps.google.com/". Chrome 25: "maps.google.com".
std::u16string GetSite(content::WebContents* web_contents, const GURL& origin) {
  if (!origin.SchemeIsHTTPOrHTTPS()) {
    // An extension has a name, and a file isn't a site.
    return UrlIdentity::CreateFromUrl(
               Profile::FromBrowserContext(web_contents->GetBrowserContext()),
               origin,
               {UrlIdentity::Type::kDefault,
                UrlIdentity::Type::kChromeExtension,
                UrlIdentity::Type::kIsolatedWebApp, UrlIdentity::Type::kFile},
               {.default_options =
                    {UrlIdentity::DefaultFormatOptions::kRawSpec}})
        .name;
  }
  return classic::Numbers().questions_have_whole_address
             ? url_formatter::FormatUrl(
                   origin, url_formatter::kFormatUrlOmitNothing,
                   base::UnescapeRule::NONE, nullptr, nullptr, nullptr)
             : url_formatter::FormatUrlForSecurityDisplay(
                   origin, url_formatter::SchemeDisplay::OMIT_HTTP_AND_HTTPS);
}

PromptOptions GetOptions(const Delegate& delegate) {
  if (delegate.Requests()[0]->GetContentSettingsType() ==
      ContentSettingsType::GEOLOCATION_WITH_OPTIONS) {
    return GeolocationPromptOptions{
        .selected_accuracy = delegate.GetInitialGeolocationAccuracySelection()};
  }
  return std::monostate();
}

void SetTextAndIcon(content::WebContents* web_contents,
                    const Delegate& delegate,
                    ClassicQuestionBar::Question& question) {
  const auto& requests = delegate.Requests();
  const std::u16string site =
      GetSite(web_contents, delegate.GetRequestingOrigin());
  const auto has = [&requests](RequestType type) {
    return std::ranges::any_of(requests, [type](const auto& request) {
      return request->request_type() == type;
    });
  };

  question.icon_id = IDR_INFOBAR_QUESTIONMARK;
  int text_id = 0;
  if (requests.size() == 1 && has(RequestType::kGeolocation)) {
    question.icon_id = IDR_INFOBAR_GEOLOCATION;
    question.is_about_location = true;
    question.link = GURL(kLearnMoreAboutLocation);
    text_id = classic::Numbers().questions_have_whole_address
                  ? IDS_CLASSIC_ASK_LOCATION_LONG
                  : IDS_CLASSIC_ASK_LOCATION;
  } else if (requests.size() == 1 && has(RequestType::kNotifications)) {
    // Chrome 5: the logo.
    question.icon_id = classic::Numbers().questions_have_whole_address
                           ? IDR_PRODUCT_LOGO_32
                           : IDR_INFOBAR_NOTIFICATION;
    text_id = IDS_CLASSIC_ASK_NOTIFICATIONS;
  } else if (requests.size() == 2 && has(RequestType::kCameraStream) &&
             has(RequestType::kMicStream)) {
    text_id = IDS_CLASSIC_ASK_CAMERA_AND_MICROPHONE;
  } else if (requests.size() == 1 && has(RequestType::kCameraStream)) {
    text_id = IDS_CLASSIC_ASK_CAMERA;
  } else if (requests.size() == 1 && has(RequestType::kMicStream)) {
    text_id = IDS_CLASSIC_ASK_MICROPHONE;
  }
  if (text_id) {
    question.text = l10n_util::GetStringFUTF16(text_id, site);
    return;
  }

  // What the old ones didn't know yet, in 156's words.
  std::u16string what;
  for (const auto& request : requests) {
    if (!what.empty()) {
      what += u", ";
    }
    what += request->GetMessageTextFragment();
  }
  question.text = l10n_util::GetStringFUTF16(IDS_CLASSIC_ASK_OTHER, site, what);
}

}  // namespace

// static
std::unique_ptr<ClassicPermissionBar> ClassicPermissionBar::Create(
    content::WebContents* web_contents,
    Delegate* delegate) {
  // These say which two sites it's about.
  if (std::ranges::any_of(delegate->Requests(), [](const auto& request) {
        return request->ShouldUseTwoOriginPrompt();
      })) {
    return nullptr;
  }
  auto prompt =
      base::WrapUnique(new ClassicPermissionBar(web_contents, delegate));
  return prompt->bar_ ? std::move(prompt) : nullptr;
}

ClassicPermissionBar::ClassicPermissionBar(content::WebContents* web_contents,
                                           Delegate* delegate)
    : PermissionPromptDesktop(web_contents, delegate) {
  ClassicQuestionBar::Question question;
  SetTextAndIcon(web_contents, *delegate, question);
  question.yes_text = l10n_util::GetStringUTF16(IDS_CLASSIC_ALLOW);
  question.no_text = l10n_util::GetStringUTF16(IDS_CLASSIC_DENY);
  // Each of these deletes us.
  const base::WeakPtr<Delegate> weak = delegate->GetWeakPtr();
  question.yes = base::BindOnce(
      [](base::WeakPtr<Delegate> delegate) {
        if (delegate) {
          delegate->Accept(GetOptions(*delegate));
        }
      },
      weak);
  question.no = base::BindOnce(
      [](base::WeakPtr<Delegate> delegate) {
        if (delegate) {
          delegate->Deny(GetOptions(*delegate));
        }
      },
      weak);
  question.closed = base::BindOnce(
      [](base::WeakPtr<Delegate> delegate) {
        if (delegate) {
          delegate->Dismiss(GetOptions(*delegate));
        }
      },
      weak);
  bar_ = ClassicQuestionBar::Show(web_contents, std::move(question));
  if (bar_) {
    delegate->SetPromptShown();
  }
}

ClassicPermissionBar::~ClassicPermissionBar() = default;

permissions::PermissionPromptDisposition
ClassicPermissionBar::GetPromptDisposition() const {
  return permissions::PermissionPromptDisposition::ANCHORED_BUBBLE;
}
