// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/page_info/classic_page_info.h"

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/auto_reset.h"
#include "base/functional/bind.h"
#include "base/i18n/time_formatting.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/cancelable_task_tracker.h"
#include "base/time/time.h"
#include "chrome/browser/certificate_viewer.h"
#include "chrome/browser/content_settings/host_content_settings_map_factory.h"
#include "chrome/browser/history/history_service_factory.h"
#include "chrome/browser/platform_util.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/page_info/chrome_page_info_delegate.h"
#include "chrome/browser/ui/page_info/page_info_dialog.h"
#include "chrome/browser/ui/views/bookmarks/classic_bookmark_bar_parts.h"
#include "chrome/browser/ui/views/bubble_anchor_util_views.h"
#include "chrome/browser/ui/views/page_info/page_info_bubble_specification.h"
#include "chrome/browser/ui/views/page_info/page_info_bubble_view_base.h"
#include "chrome/browser/ui/views/page_info/page_info_view_factory.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/browsing_data/content/browsing_data_model.h"
#include "components/content_settings/browser/page_specific_content_settings.h"
#include "components/content_settings/core/browser/host_content_settings_map.h"
#include "components/content_settings/core/browser/permission_settings_registry.h"
#include "components/content_settings/core/common/features.h"
#include "components/history/core/browser/history_service.h"
#include "components/history/core/browser/history_types.h"
#include "components/page_info/page_info.h"
#include "components/page_info/page_info_ui.h"
#include "components/permissions/permission_util.h"
#include "components/security_state/core/security_state.h"
#include "components/ssl_errors/error_info.h"
#include "components/strings/grit/components_branded_strings.h"
#include "components/strings/grit/components_strings.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/url_constants.h"
#include "extensions/common/constants.h"
#include "net/base/registry_controlled_domains/registry_controlled_domain.h"
#include "net/cert/x509_certificate.h"
#include "net/ssl/ssl_cipher_suite_names.h"
#include "net/ssl/ssl_connection_status_flags.h"
#include "skia/ext/image_operations.h"
#include "third_party/skia/include/core/SkPath.h"
#include "third_party/skia/include/core/SkRRect.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/image/image_skia_operations.h"
#include "ui/gfx/range/range.h"
#include "ui/gfx/text_utils.h"
#include "ui/gfx/vector_icon_types.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/bubble/bubble_frame_view.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/button/label_button_border.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/styled_label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/fill_layout.h"
#include "ui/views/metadata/view_factory.h"
#include "ui/views/view.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"
#include "ui/views/window/dialog_client_view.h"
#include "ui/views/window/dialog_delegate.h"
#include "url/gurl.h"
#include "url/url_constants.h"

namespace classic_page_info {

namespace {

// Chrome 5: page_info_window_view.cc.
constexpr int kGapToBorder = 6;
constexpr int kGapTitleToSeparator = 2;
constexpr int kGapTitleToImage = 6;
constexpr int kGapImageToDescription = 6;
constexpr int kGapHeadLineToDescription = 2;
constexpr int kExtraSeparatorPadding = 2;
constexpr int kHorizontalPadding = 10;
constexpr int kVerticalPadding = 20;
// From a picture of the real one: the window's inside, and where Close is.
constexpr gfx::Size kWindowSize(420, 412);
constexpr gfx::Insets kButtonRowInsets = gfx::Insets::TLBR(6, 7, 7, 8);
constexpr int kButtonRowHeight = 37;
// The second window is this much further down and to the right.
constexpr int kNextWindowOffset = 15;

// Chrome 25: website_settings_popup_view.cc.
constexpr int kSideMargin = 18;
constexpr int kBubbleMarginTop = 4;
constexpr int kBubbleMarginBottom = 10;
constexpr int kMaxBubbleWidth = 500;
constexpr int kSiteNameFontSize = 14;
constexpr SkColor kVerifiedColor = SkColorSetRGB(0x29, 0x8A, 0x27);
constexpr int kHeaderPadding = 12;
constexpr int kHeaderPaddingRight = 8;
constexpr int kHeaderRowSpacing = 4;
constexpr int kHeaderMarginBottom = 10;
constexpr int kIconGap = 6;
constexpr int kConnectionPadding = 16;
constexpr int kLinkMargin = 4;
constexpr int kPermissionsPaddingTop = 16;
constexpr int kPermissionsPaddingBottom = 6;
constexpr int kPermissionsHeadlineMargin = 10;
constexpr int kPermissionRowSpacing = 2;
constexpr int kPermissionIconWidth = 20;
constexpr int kCookieRowSpacing = 11;
constexpr int kMenuMarkerGap = 3;

// Chrome 14: page_info_bubble_view.cc. Only what Chrome 25 has in its second
// tab.
constexpr int kListIconGap = 8;
constexpr auto kListMargins = gfx::Insets::TLBR(6, 6, 9, 6);
constexpr auto kListFirstPadding = gfx::Insets::TLBR(8, 11, 14, 10);
constexpr auto kListPadding = gfx::Insets::TLBR(14, 11, 14, 10);
constexpr auto kListInternalPadding = gfx::Insets::TLBR(8, 11, 8, 10);
constexpr int kListInternalGap = 6;
constexpr auto kListLinksPadding = gfx::Insets::TLBR(7, 45, 0, 10);

// Chrome 25 and 47: InternalPageInfoPopupView.
constexpr int kInternalSpacing = 4;
constexpr int kInternalMargin = 6;

// Chrome 47: the same file.
constexpr int kLaterHeaderLess = 4;
constexpr int kLaterCookiesTop = 5;
constexpr int kLaterCookiesBottom = 6;

// Chrome 66: page_info_bubble_view.cc.
constexpr int kNewerMargin = 16;
constexpr int kNewerListSpacing = 8;
constexpr int kNewerDetailsTop = 7;
constexpr int kNewerRowHeight = 42;
constexpr int kNewerIconGap = 10;
// The pictures have some space around them.
constexpr int kNewerIconSize = 20;
constexpr SkColor kNewerRed = SkColorSetRGB(0xC5, 0x22, 0x1F);
constexpr SkColor kNewerGreen = SkColorSetRGB(0x0B, 0x80, 0x43);
constexpr SkColor kNewerIconColor = SkColorSetRGB(0x75, 0x75, 0x75);
constexpr SkColor kNewerHintColor = SkColorSetRGB(0x75, 0x75, 0x75);
constexpr SkColor kNewerHoverColor = SkColorSetARGB(0x0D, 0, 0, 0);

bool IsLater() {
  return classic::Numbers().bubble_style == 47;
}

bool IsNewer() {
  return classic::Numbers().bubble_style >= 66;
}

bool IsList() {
  return classic::Numbers().page_info_is_list;
}

// Chrome 25: native_tabbed_pane_views.cc.
constexpr int kTabOffset = 18;
constexpr int kTabMinWidth = 54;
constexpr int kTabPadding = 30;
constexpr int kTabTextTop = 5;
constexpr SkColor kTabBorderColor = SkColorSetRGB(0xCC, 0xCC, 0xCC);

// "More..." was clicked, so 156's bubble is wanted.
bool g_show_todays_bubble = false;

gfx::ImageSkia GetPicture(int id) {
  return *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id);
}

std::u16string GetText(int id) {
  return l10n_util::GetStringUTF16(id);
}

std::unique_ptr<views::Label> CreateLabel(const std::u16string& text,
                                          bool bold = false) {
  auto label = std::make_unique<views::Label>(text);
  label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  if (bold) {
    label->SetFontList(
        label->font_list().DeriveWithWeight(gfx::Font::Weight::BOLD));
  }
  return label;
}

std::unique_ptr<views::Label> CreateParagraph(const std::u16string& text) {
  auto label = CreateLabel(text);
  label->SetMultiLine(true);
  // For names longer than a line.
  label->SetAllowCharacterBreak(true);
  return label;
}

// `callback` can take the click as an argument.
template <typename Callback>
std::unique_ptr<views::Link> CreateLink(int text_id, Callback callback) {
  auto link = std::make_unique<views::Link>(GetText(text_id));
  link->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  link->SetCallback(std::move(callback));
  return link;
}

void ShowTodaysBubble(base::WeakPtr<content::WebContents> web_contents) {
  if (!web_contents) {
    return;
  }
  base::AutoReset<bool> show_todays(&g_show_todays_bubble, true);
  ShowPageInfoDialog(web_contents.get(), base::DoNothing(),
                     bubble_anchor_util::Anchor::kLocationBar);
}

// Whether the page is one that 156 has to warn about.
bool IsDangerous(ChromePageInfoDelegate& delegate) {
  const security_state::VisibleSecurityState state =
      delegate.GetVisibleSecurityState();
  return state.malicious_content_status !=
             security_state::MALICIOUS_CONTENT_STATUS_NONE ||
         state.safety_tip_info.status ==
             security_state::SafetyTipStatus::kLookalike;
}

// Pages of the browser itself and of extensions got a small bubble with only one
// sentence, see CreateInternalPageView().
bool HasOwnBubble(const GURL& url) {
  if (url.SchemeIsHTTPOrHTTPS() || url.SchemeIsFile() ||
      url.SchemeIs(url::kDataScheme) || url.IsAboutBlank() ||
      url.SchemeIsBlob() || url.SchemeIsFileSystem()) {
    return true;
  }
  // Chrome 5 had the same window for everything.
  if (classic::Numbers().page_info_is_window) {
    return url.SchemeIs(content::kChromeUIScheme) ||
           url.SchemeIs(content::kViewSourceScheme) ||
           url.SchemeIs(extensions::kExtensionScheme);
  }
  return (url.SchemeIs(content::kViewSourceScheme) && !IsNewer()) ||
         (url.SchemeIs(extensions::kExtensionScheme) && IsList());
}

bool CanShow(PageInfoBubbleSpecification& specification) {
  if (g_show_todays_bubble || specification.permission_page_type() ||
      !HasOwnBubble(specification.url())) {
    return false;
  }
  ChromePageInfoDelegate delegate(specification.web_contents());
  return !delegate.IsIsolatedWebApp() && !IsDangerous(delegate);
}

////////////////////////////////////////////////////////////////////////////////
// The texts
////////////////////////////////////////////////////////////////////////////////

// view-source:http://a.com -> http://a.com
GURL GetSiteUrl(const GURL& url) {
  return url.SchemeIs(content::kViewSourceScheme) ? GURL(url.GetContent())
                                                  : url;
}

// The whole address if there's no host, for the title.
std::u16string GetSiteName(const GURL& url) {
  return base::UTF8ToUTF16(url.has_host() ? url.host()
                                          : std::string_view(url.spec()));
}

// "Your connection to unknown name is not encrypted."
std::u16string GetHostForText(const GURL& url) {
  return url.has_host() ? base::UTF8ToUTF16(url.host())
                        : GetText(IDS_CLASSIC_PAGE_INFO_UNKNOWN_NAME);
}

bool IsVerified(PageInfo::SiteIdentityStatus status) {
  return status == PageInfo::SITE_IDENTITY_STATUS_CERT ||
         status == PageInfo::SITE_IDENTITY_STATUS_EV_CERT ||
         status == PageInfo::SITE_IDENTITY_STATUS_1QWAC_CERT;
}

// Two pages of these names can be told apart: "Google Inc (www.google.com)".
std::u16string GetIdentityHeadLine(const PageInfoUI::IdentityInfo& info,
                                   const std::u16string& host) {
  if (!IsVerified(info.identity_status)) {
    return std::u16string();
  }
  if (info.identity_status == PageInfo::SITE_IDENTITY_STATUS_EV_CERT &&
      info.certificate &&
      !info.certificate->subject().organization_names.empty()) {
    return l10n_util::GetStringFUTF16(
        IDS_CLASSIC_PAGE_INFO_EV_TITLE,
        base::UTF8ToUTF16(info.certificate->subject().organization_names[0]),
        host);
  }
  return host;
}

std::u16string GetIdentityText(const PageInfoUI::IdentityInfo& info,
                               const GURL& url,
                               ChromePageInfoDelegate& delegate) {
  if (!IsVerified(info.identity_status) || !info.certificate) {
    std::u16string text = GetText(IDS_CLASSIC_PAGE_INFO_NOT_VERIFIED);
    if (info.identity_status == PageInfo::SITE_IDENTITY_STATUS_ERROR &&
        info.certificate) {
      std::vector<ssl_errors::ErrorInfo> errors;
      ssl_errors::ErrorInfo::GetErrorsForCertStatus(
          info.certificate, delegate.GetVisibleSecurityState().cert_status, url,
          &errors);
      for (const ssl_errors::ErrorInfo& error : errors) {
        base::StrAppend(&text, {u"\n \u2022 ", error.short_description()});
      }
    }
    return text;
  }
  std::u16string issuer =
      base::UTF8ToUTF16(info.certificate->issuer().GetDisplayName());
  if (issuer.empty()) {
    issuer = GetText(IDS_CLASSIC_PAGE_INFO_UNKNOWN_NAME);
  }

  const net::CertPrincipal& subject = info.certificate->subject();
  if (info.identity_status == PageInfo::SITE_IDENTITY_STATUS_EV_CERT &&
      !subject.organization_names.empty() && !subject.locality_name.empty() &&
      !subject.country_name.empty()) {
    const std::u16string city = base::UTF8ToUTF16(subject.locality_name);
    const std::u16string state =
        base::UTF8ToUTF16(subject.state_or_province_name);
    const std::u16string country = base::UTF8ToUTF16(subject.country_name);
    return l10n_util::GetStringFUTF16(
        IDS_CLASSIC_PAGE_INFO_VERIFIED_EV,
        base::UTF8ToUTF16(subject.organization_names[0]),
        state.empty() ? base::StrCat({city, u", ", country})
                      : base::StrCat({city, u", ", state, u" ", country}),
        issuer);
  }
  return l10n_util::GetStringFUTF16(IDS_CLASSIC_PAGE_INFO_VERIFIED, issuer);
}

// 156 no longer says it, but the name of the cipher does.
int GetEncryptionBits(int connection_status) {
  const char* key_exchange = nullptr;
  const char* cipher = nullptr;
  const char* mac = nullptr;
  bool is_aead = false;
  bool is_tls13 = false;
  net::SSLCipherSuiteToStrings(
      &key_exchange, &cipher, &mac, &is_aead, &is_tls13,
      net::SSLConnectionStatusToCipherSuite(connection_status));
  const std::string_view name = cipher ? cipher : "";
  if (name.contains("256") || name.contains("CHACHA20")) {
    return 256;
  }
  return name.contains("3DES") ? 112 : 128;
}

// The first paragraph like it was. Chrome 25 had more of them, with the same
// details that 156 has.
std::u16string GetConnectionText(const PageInfoUI::IdentityInfo& info,
                                 const std::u16string& host,
                                 int connection_status,
                                 bool with_details) {
  std::u16string first = base::UTF8ToUTF16(info.connection_status_description);
  std::u16string details;
  const size_t end = first.find(u"\n\n");
  if (end != std::u16string::npos) {
    details = first.substr(end);
    first.resize(end);
  }
  if (info.connection_status == PageInfo::SITE_CONNECTION_STATUS_ENCRYPTED) {
    first = l10n_util::GetStringFUTF16(
        IDS_CLASSIC_PAGE_INFO_ENCRYPTED, host,
        base::NumberToString16(GetEncryptionBits(connection_status)));
  } else if (info.connection_status ==
                 PageInfo::SITE_CONNECTION_STATUS_UNENCRYPTED ||
             info.connection_status ==
                 PageInfo::SITE_CONNECTION_STATUS_INTERNAL_PAGE) {
    // 156 originally: with the port.
    first =
        l10n_util::GetStringFUTF16(IDS_CLASSIC_PAGE_INFO_NOT_ENCRYPTED, host);
  }
  return with_details ? base::StrCat({first, details}) : first;
}

// Calls `callback` with whether the site was visited before today, and the
// text about it. Doesn't call it if that isn't known.
void GetVisitText(
    content::WebContents* web_contents,
    const GURL& url,
    base::CancelableTaskTracker* tracker,
    base::OnceCallback<void(bool, const std::u16string&)> callback) {
  Profile* const profile =
      Profile::FromBrowserContext(web_contents->GetBrowserContext());
  history::HistoryService* const history = HistoryServiceFactory::GetForProfile(
      profile, ServiceAccessType::EXPLICIT_ACCESS);
  if (!history) {
    return;
  }
  history->GetVisibleVisitCountToHost(
      url,
      base::BindOnce(
          [](base::OnceCallback<void(bool, const std::u16string&)> callback,
             history::VisibleVisitCountToHostResult result) {
            if (!result.success) {
              return;
            }
            const bool visited_before =
                result.count > 0 && result.first_visit.LocalMidnight() <
                                        base::Time::Now().LocalMidnight();
            std::move(callback).Run(
                visited_before,
                visited_before
                    ? l10n_util::GetStringFUTF16(
                          IDS_CLASSIC_PAGE_INFO_VISITED,
                          base::TimeFormatShortDate(result.first_visit))
                    : GetText(IDS_CLASSIC_PAGE_INFO_NEVER_VISITED));
          },
          std::move(callback)),
      tracker);
}

////////////////////////////////////////////////////////////////////////////////
// Chrome 5's window
////////////////////////////////////////////////////////////////////////////////

// A title with a line next to it, and below it a picture for good or bad, a
// bold line (not always) and a text.
class SectionView : public views::View {
  METADATA_HEADER(SectionView, views::View)

 public:
  SectionView(int title_id,
              bool is_good,
              const std::u16string& head_line,
              const std::u16string& description) {
    title_ = AddChildView(CreateLabel(GetText(title_id)));
    image_ = AddChildView(std::make_unique<views::ImageView>());
    image_->SetImage(ui::ImageModel::FromImageSkia(
        GetPicture(is_good ? IDR_PAGEINFO_GOOD : IDR_PAGEINFO_BAD)));
    if (!head_line.empty()) {
      head_line_ = AddChildView(CreateLabel(head_line, /*bold=*/true));
    }
    description_ = AddChildView(CreateParagraph(description));
  }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    const int width = available_size.width().value_or(kWindowSize.width() -
                                                      2 * kHorizontalPadding);
    int text_height = description_->GetHeightForWidth(TextWidth(width));
    if (head_line_) {
      text_height +=
          head_line_->GetPreferredSize({}).height() + kGapHeadLineToDescription;
    }
    return gfx::Size(
        width,
        title_->GetPreferredSize({}).height() + kGapTitleToImage +
            std::max(image_->GetPreferredSize({}).height(), text_height));
  }

  void Layout(PassKey) override {
    title_->SizeToPreferredSize();
    int y = title_->height() + kGapTitleToImage;
    image_->SizeToPreferredSize();
    image_->SetPosition(gfx::Point(kGapToBorder, y));

    const int x = image_->bounds().right() + kGapImageToDescription;
    const int text_width = TextWidth(width());
    if (head_line_) {
      const int height = head_line_->GetPreferredSize({}).height();
      head_line_->SetBounds(x, y, text_width, height);
      y += height + kGapHeadLineToDescription;
    }
    description_->SetBounds(x, y, text_width,
                            description_->GetHeightForWidth(text_width));
  }

  void OnPaint(gfx::Canvas* canvas) override {
    views::View::OnPaint(canvas);
    // Windows' own line: dark, with a light one below.
    const int x =
        title_->width() + kGapTitleToSeparator + kExtraSeparatorPadding;
    const int y = title_->height() / 2 - 1;
    const int line_width = width() - x - kExtraSeparatorPadding;
    canvas->FillRect(gfx::Rect(x, y, line_width, 1),
                     SkColorSetRGB(0xA0, 0xA0, 0xA0));
    canvas->FillRect(gfx::Rect(x, y + 1, line_width, 1), SK_ColorWHITE);
  }

 private:
  int TextWidth(int width) const {
    return std::max(0, width - kGapToBorder -
                           image_->GetPreferredSize({}).width() -
                           kGapImageToDescription);
  }

  raw_ptr<views::Label> title_;
  raw_ptr<views::ImageView> image_;
  raw_ptr<views::Label> head_line_ = nullptr;
  raw_ptr<views::Label> description_;
};

BEGIN_METADATA(SectionView)
END_METADATA

// What was true when it was opened: Chrome 5 didn't change the window either
// when the tab went to another page.
class SecurityInformationView : public views::View, public PageInfoUI {
  METADATA_HEADER(SecurityInformationView, views::View)

 public:
  SecurityInformationView(content::WebContents* web_contents, const GURL& url)
      : url_(url), host_(GetHostForText(url)) {
    SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical,
        gfx::Insets::VH(kVerticalPadding, kHorizontalPadding),
        kVerticalPadding));

    auto delegate = std::make_unique<ChromePageInfoDelegate>(web_contents);
    delegate_ = delegate.get();
    connection_status_ = delegate->GetVisibleSecurityState().connection_status;
    PageInfo page_info(std::move(delegate), web_contents, url);
    page_info.InitializeUiState(this, base::DoNothing());
    delegate_ = nullptr;
    bool reload_prompt = false;
    page_info.OnUIClosing(&reload_prompt);

    GetVisitText(web_contents, url, &tracker_,
                 base::BindOnce(&SecurityInformationView::OnVisitText,
                                base::Unretained(this)));
  }

  const scoped_refptr<net::X509Certificate>& certificate() const {
    return certificate_;
  }

  // PageInfoUI:
  void SetIdentityInfo(const IdentityInfo& info) override {
    RemoveAllChildViews();
    certificate_ = info.certificate;
    AddChildView(std::make_unique<SectionView>(
        IDS_CLASSIC_PAGE_INFO_IDENTITY, IsVerified(info.identity_status),
        GetIdentityHeadLine(info, host_),
        GetIdentityText(info, url_, *delegate_)));
    AddChildView(std::make_unique<SectionView>(
        IDS_CLASSIC_PAGE_INFO_CONNECTION,
        info.connection_status == PageInfo::SITE_CONNECTION_STATUS_ENCRYPTED,
        std::u16string(),
        GetConnectionText(info, host_, connection_status_,
                          /*with_details=*/false)));
  }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(kWindowSize.width(),
                     std::max(kWindowSize.height() - kButtonRowHeight,
                              GetLayoutManager()->GetPreferredHeightForWidth(
                                  this, kWindowSize.width())));
  }

 private:
  void OnVisitText(bool visited_before, const std::u16string& text) {
    AddChildView(std::make_unique<SectionView>(
        IDS_CLASSIC_PAGE_INFO_HISTORY, visited_before, std::u16string(), text));
    InvalidateLayout();
  }

  const GURL url_;
  const std::u16string host_;
  // Only in the constructor.
  raw_ptr<ChromePageInfoDelegate> delegate_ = nullptr;
  int connection_status_ = 0;
  scoped_refptr<net::X509Certificate> certificate_;
  base::CancelableTaskTracker tracker_;
};

BEGIN_METADATA(SecurityInformationView)
END_METADATA

int g_open_windows = 0;

}  // namespace

}  // namespace classic_page_info

// Not in a namespace, for WidgetDelegate's list of friends.
class SecurityInformationWindow : public views::DialogDelegate {
 public:
  SecurityInformationWindow(content::WebContents* web_contents, const GURL& url)
      : web_contents_(web_contents->GetWeakPtr()) {
    ++classic_page_info::g_open_windows;
    SetOwnedByWidget(OwnedByWidgetPassKey());
    SetTitle(IDS_CLASSIC_PAGE_INFO_WINDOW_TITLE);
    SetCanResize(true);
    set_margins(gfx::Insets());
    SetButtons(static_cast<int>(ui::mojom::DialogButton::kCancel));
    SetButtonLabel(ui::mojom::DialogButton::kCancel,
                   classic_page_info::GetText(IDS_CLASSIC_PAGE_INFO_CLOSE));

    auto contents =
        std::make_unique<classic_page_info::SecurityInformationView>(
            web_contents, url);
    auto buttons = std::make_unique<views::View>();
    buttons->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(),
        classic_page_info::kGapToBorder));
    if (contents->certificate()) {
      buttons->AddChildView(std::make_unique<views::MdTextButton>(
          base::BindRepeating(&SecurityInformationWindow::ShowCertificate,
                              base::Unretained(this), contents->certificate()),
          classic_page_info::GetText(IDS_CLASSIC_PAGE_INFO_CERTIFICATE)));
    }
    // Not in Chrome 5: permissions, cookies and the rest of 156's bubble.
    buttons->AddChildView(std::make_unique<views::MdTextButton>(
        base::BindRepeating(&classic_page_info::ShowTodaysBubble,
                            web_contents_),
        classic_page_info::GetText(IDS_CLASSIC_PAGE_INFO_MORE)));
    SetExtraView(std::move(buttons));
    SetContentsView(std::move(contents));
  }

  ~SecurityInformationWindow() override { --classic_page_info::g_open_windows; }

  // views::DialogDelegate:
  void OnWidgetInitialized() override {
    views::DialogDelegate::OnWidgetInitialized();
    if (GetDialogClientView()) {
      GetDialogClientView()->SetButtonRowInsets(
          classic_page_info::kButtonRowInsets);
    }
  }

 private:
  void ShowCertificate(scoped_refptr<net::X509Certificate> certificate) {
    if (web_contents_) {
      ShowCertificateViewer(web_contents_.get(), GetWidget()->GetNativeWindow(),
                            certificate.get());
    }
  }

  const base::WeakPtr<content::WebContents> web_contents_;
};

namespace classic_page_info {

namespace {

////////////////////////////////////////////////////////////////////////////////
// Chrome 25's bubble
////////////////////////////////////////////////////////////////////////////////

// The name of a tab: gray, black if it's the open one.
class TabTitle : public views::Button {
  METADATA_HEADER(TabTitle, views::Button)

 public:
  TabTitle(PressedCallback callback, const std::u16string& title)
      : views::Button(std::move(callback)),
        title_(title),
        font_list_(gfx::FontList().DeriveWithWeight(gfx::Font::Weight::BOLD)) {
    GetViewAccessibility().SetName(title);
  }

  static int GetHeight() { return gfx::FontList().GetHeight() + 10; }

  void SetSelected(bool selected) {
    selected_ = selected;
    SchedulePaint();
  }

  // views::Button:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(
        std::max(kTabMinWidth,
                 gfx::GetStringWidth(title_, font_list_) + kTabPadding),
        GetHeight());
  }

  void StateChanged(ButtonState old_state) override { SchedulePaint(); }

  void PaintButtonContents(gfx::Canvas* canvas) override {
    if (selected_) {
      // A line with round corners on top, white over the line below the tabs.
      canvas->FillRect(gfx::Rect(1, 1, width() - 2, height() - 1),
                       SK_ColorWHITE);
      cc::PaintFlags flags;
      flags.setAntiAlias(true);
      flags.setStyle(cc::PaintFlags::kStroke_Style);
      flags.setStrokeWidth(2);
      flags.setColor(kTabBorderColor);
      const std::array<SkVector, 4> radii = {SkVector{2, 2}, SkVector{2, 2},
                                             SkVector{0, 0}, SkVector{0, 0}};
      SkRRect shape;
      // The bottom and the outer half of the line are outside.
      shape.setRectRadii(SkRect::MakeWH(width(), height() + 2), radii.data());
      canvas->DrawPath(SkPath::RRect(shape), flags);
    }

    SkColor color = selected_ ? SkColorSetRGB(0x20, 0x20, 0x20)
                              : SkColorSetRGB(0x66, 0x66, 0x66);
    if (GetState() == STATE_PRESSED) {
      color = SkColorSetRGB(0x33, 0x33, 0x33);
    } else if (GetState() == STATE_HOVERED && !selected_) {
      color = SkColorSetRGB(0x22, 0x22, 0x22);
    }
    canvas->DrawStringRectWithFlags(
        title_, font_list_, color,
        gfx::Rect(0, kTabTextTop, width(), font_list_.GetHeight()),
        gfx::Canvas::TEXT_ALIGN_CENTER);
  }

 private:
  const std::u16string title_;
  const gfx::FontList font_list_;
  bool selected_ = false;
};

BEGIN_METADATA(TabTitle)
END_METADATA

// Tabs with their pages. As high as the highest page, so that nothing moves
// when another one is chosen.
class TabbedPages : public views::View {
  METADATA_HEADER(TabbedPages, views::View)

 public:
  TabbedPages() = default;

  template <typename T>
  T* AddPage(int title_id, std::unique_ptr<T> page) {
    const size_t index = pages_.size();
    titles_.push_back(AddChildView(std::make_unique<TabTitle>(
        base::BindRepeating(&TabbedPages::Select, base::Unretained(this),
                            index),
        GetText(title_id))));
    T* const added = AddChildView(std::move(page));
    pages_.push_back(added);
    Select(0);
    return added;
  }

  void Select(size_t index) {
    for (size_t i = 0; i < pages_.size(); ++i) {
      titles_[i]->SetSelected(i == index);
      pages_[i]->SetVisible(i == index);
    }
  }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    const int width = available_size.width().value_or(classic::Numbers().page_info_width);
    int height = 0;
    for (const views::View* page : pages_) {
      height = std::max(height, page->GetHeightForWidth(width));
    }
    return gfx::Size(width, TabTitle::GetHeight() + height);
  }

  void Layout(PassKey) override {
    int x = kTabOffset;
    for (views::View* title : titles_) {
      title->SizeToPreferredSize();
      title->SetPosition(gfx::Point(x, 0));
      x = title->bounds().right();
    }
    const int top = TabTitle::GetHeight();
    for (views::View* page : pages_) {
      page->SetBounds(0, top, width(), std::max(0, height() - top));
    }
  }

  void OnPaintBackground(gfx::Canvas* canvas) override {
    // White, and a little gray at the bottom.
    const int height = TabTitle::GetHeight();
    for (int y = height * 6 / 10; y < height; ++y) {
      const float position = static_cast<float>(y) / height;
      const int gray =
          position < 0.8f
              ? 0xFF - static_cast<int>((position - 0.6f) / 0.2f * 5)
              : 0xFA - static_cast<int>((position - 0.8f) / 0.2f * 8);
      canvas->FillRect(gfx::Rect(0, y, width(), 1),
                       SkColorSetRGB(gray, gray, gray));
    }
    canvas->FillRect(gfx::Rect(0, height - 1, width(), 1), kTabBorderColor);
  }

 private:
  std::vector<raw_ptr<TabTitle>> titles_;
  std::vector<raw_ptr<views::View>> pages_;
};

BEGIN_METADATA(TabbedPages)
END_METADATA

struct PermissionPictures {
  ContentSettingsType type;
  int allowed;
  int blocked;
};

// The permissions that Chrome 25 always showed. Plug-ins, full screen and
// locking the mouse can no longer be chosen.
constexpr auto kPermissions = std::to_array<PermissionPictures>({
    {ContentSettingsType::IMAGES, IDR_CLASSIC_ALLOWED_IMAGES,
     IDR_CLASSIC_BLOCKED_IMAGES},
    {ContentSettingsType::JAVASCRIPT, IDR_CLASSIC_ALLOWED_SCRIPT,
     IDR_CLASSIC_BLOCKED_SCRIPT},
    {ContentSettingsType::POPUPS, IDR_CLASSIC_ALLOWED_POPUPS,
     IDR_CLASSIC_BLOCKED_POPUPS},
    {ContentSettingsType::GEOLOCATION, IDR_CLASSIC_ALLOWED_LOCATION,
     IDR_CLASSIC_BLOCKED_LOCATION},
    {ContentSettingsType::NOTIFICATIONS, IDR_CLASSIC_ALLOWED_NOTIFICATIONS,
     IDR_CLASSIC_BLOCKED_NOTIFICATIONS},
    {ContentSettingsType::MEDIASTREAM_CAMERA, IDR_CLASSIC_ASK_MEDIA,
     IDR_CLASSIC_BLOCKED_MEDIA},
    {ContentSettingsType::MEDIASTREAM_MIC, IDR_CLASSIC_ASK_MEDIA,
     IDR_CLASSIC_BLOCKED_MEDIA},
});

// "Images:  Allowed by default v". The second half is a button with a menu.
class PermissionRow : public views::View, public ui::SimpleMenuModel::Delegate {
  METADATA_HEADER(PermissionRow, views::View)

 public:
  using ChangedCallback =
      base::RepeatingCallback<void(const PageInfo::PermissionInfo&)>;

  PermissionRow(const PageInfo::PermissionInfo& permission,
                ChangedCallback callback)
      : permission_(permission), callback_(std::move(callback)) {
    auto* layout = SetLayoutManager(std::make_unique<views::BoxLayout>());
    layout->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);

    icon_ = AddChildView(std::make_unique<views::ImageView>());
    icon_->SetPreferredSize(
        gfx::Size(kPermissionIconWidth, kPermissionIconWidth));
    icon_->SetProperty(views::kMarginsKey,
                       gfx::Insets::TLBR(0, 0, 0, kIconGap));

    std::u16string name = PageInfoUI::PermissionTypeToUIString(permission.type);
    if (permission.requesting_origin) {
      base::StrAppend(
          &name,
          {u" (", base::UTF8ToUTF16(permission.requesting_origin->host()),
           u")"});
    }
    AddChildView(CreateLabel(
        l10n_util::GetStringFUTF16(IDS_CLASSIC_PAGE_INFO_PERMISSION, name)));

    button_ = AddChildView(std::make_unique<views::LabelButton>(
        base::BindRepeating(&PermissionRow::ShowMenu, base::Unretained(this)),
        std::u16string()));
    button_->SetBorder(CreateClassicTextButtonBorder());
    button_->SetHorizontalAlignment(gfx::ALIGN_RIGHT);
    button_->SetImageLabelSpacing(kMenuMarkerGap);
    if (IsUsersChoice()) {
      // On the right of the text, since the button is right-aligned.
      button_->SetImageModel(views::Button::STATE_NORMAL,
                             ui::ImageModel::FromImageSkia(
                                 GetPicture(IDR_CLASSIC_MENU_DROPARROW)));
    } else {
      button_->SetEnabled(false);
    }
    Update();
  }

  // ui::SimpleMenuModel::Delegate:
  bool IsCommandIdChecked(int command_id) const override {
    if (command_id == kDefault) {
      return !permission_.setting;
    }
    return permission_.setting &&
           PageInfoUI::IsToggleOn(permission_) == (command_id == kAllow);
  }

  void ExecuteCommand(int command_id, int event_flags) override {
    permission_.is_one_time = false;
    permission_.is_in_use = false;
    permission_.setting.reset();
    if (command_id != kDefault) {
      SetSetting(command_id == kAllow);
    }
    Update();
    callback_.Run(permission_);
  }

 private:
  enum Command { kDefault, kAllow, kBlock };

  const content_settings::PermissionSettingsInfo::Delegate& Info() const {
    return content_settings::PermissionSettingsRegistry::GetInstance()
        ->Get(permission_.type)
        ->delegate();
  }

  bool IsUsersChoice() const {
    return permission_.source == content_settings::SettingSource::kUser;
  }

  void SetSetting(bool allow) {
    if (std::holds_alternative<GeolocationSetting>(
            permission_.default_setting)) {
      const PermissionOption option =
          allow ? PermissionOption::kAllowed : PermissionOption::kDenied;
      permission_.setting = GeolocationSetting(option, option);
      return;
    }
    // Some can only be asked for, never allowed.
    const ContentSetting allowed =
        permissions::PermissionUtil::IsGuardContentSetting(permission_.type)
            ? CONTENT_SETTING_ASK
            : CONTENT_SETTING_ALLOW;
    permission_.setting = allow ? allowed : CONTENT_SETTING_BLOCK;
  }

  // Three texts in a row: for allow, block and ask.
  std::u16string TextFor(const PermissionSetting& setting,
                         int allow_id,
                         int block_id,
                         int ask_id) const {
    if (Info().IsAnyPermissionAllowed(setting)) {
      return GetText(allow_id);
    }
    return GetText(Info().IsBlocked(setting) ? block_id : ask_id);
  }

  void Update() {
    const PermissionSetting setting =
        permission_.setting.value_or(permission_.default_setting);

    std::u16string text;
    using content_settings::SettingSource;
    switch (permission_.source) {
      case SettingSource::kPolicy:
      case SettingSource::kSupervised:
        text = TextFor(setting, IDS_CLASSIC_PAGE_INFO_ALLOWED_BY_POLICY,
                       IDS_CLASSIC_PAGE_INFO_BLOCKED_BY_POLICY,
                       IDS_CLASSIC_PAGE_INFO_ASK_BY_DEFAULT);
        break;
      case SettingSource::kExtension:
        text = TextFor(setting, IDS_CLASSIC_PAGE_INFO_ALLOWED_BY_EXTENSION,
                       IDS_CLASSIC_PAGE_INFO_BLOCKED_BY_EXTENSION,
                       IDS_CLASSIC_PAGE_INFO_ASK_BY_DEFAULT);
        break;
      default:
        text = permission_.setting
                   ? TextFor(setting, IDS_CLASSIC_PAGE_INFO_ALLOWED_BY_YOU,
                             IDS_CLASSIC_PAGE_INFO_BLOCKED_BY_YOU,
                             IDS_CLASSIC_PAGE_INFO_ASK_BY_YOU)
                   : TextFor(setting, IDS_CLASSIC_PAGE_INFO_ALLOWED_BY_DEFAULT,
                             IDS_CLASSIC_PAGE_INFO_BLOCKED_BY_DEFAULT,
                             IDS_CLASSIC_PAGE_INFO_ASK_BY_DEFAULT);
        break;
    }
    button_->SetText(text);

    const bool blocked = Info().IsBlocked(setting);
    ContentSettingsType type = permission_.type;
    if (type == ContentSettingsType::GEOLOCATION_WITH_OPTIONS) {
      type = ContentSettingsType::GEOLOCATION;
    }
    const auto pictures =
        std::ranges::find(kPermissions, type, &PermissionPictures::type);
    icon_->SetImage(
        pictures == kPermissions.end()
            ? PageInfoViewFactory::GetPermissionIcon(permission_)
            : ui::ImageModel::FromImageSkia(
                  GetPicture(blocked ? pictures->blocked : pictures->allowed)));
    PreferredSizeChanged();
  }

  void ShowMenu() {
    menu_ = std::make_unique<ui::SimpleMenuModel>(this);
    menu_->AddCheckItem(kDefault,
                        TextFor(permission_.default_setting,
                                IDS_CLASSIC_PAGE_INFO_MENU_DEFAULT_ALLOW,
                                IDS_CLASSIC_PAGE_INFO_MENU_DEFAULT_BLOCK,
                                IDS_CLASSIC_PAGE_INFO_MENU_DEFAULT_ASK));
    menu_->AddCheckItem(kAllow, GetText(IDS_CLASSIC_PAGE_INFO_MENU_ALLOW));
    menu_->AddCheckItem(kBlock, GetText(IDS_CLASSIC_PAGE_INFO_MENU_BLOCK));
    menu_runner_ = std::make_unique<views::MenuRunner>(
        menu_.get(), views::MenuRunner::HAS_MNEMONICS);
    menu_runner_->RunMenuAt(GetWidget(), nullptr, button_->GetBoundsInScreen(),
                            views::MenuAnchorPosition::kTopLeft,
                            ui::mojom::MenuSourceType::kNone);
  }

  PageInfo::PermissionInfo permission_;
  const ChangedCallback callback_;
  raw_ptr<views::ImageView> icon_;
  raw_ptr<views::LabelButton> button_;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<views::MenuRunner> menu_runner_;
};

BEGIN_METADATA(PermissionRow)
END_METADATA

std::unique_ptr<views::View> CreateColumn(const gfx::Insets& insets,
                                          int spacing) {
  auto column = std::make_unique<views::View>();
  column
      ->SetLayoutManager(std::make_unique<views::BoxLayout>(
          views::BoxLayout::Orientation::kVertical, insets, spacing))
      ->set_cross_axis_alignment(
          views::BoxLayout::CrossAxisAlignment::kStretch);
  return column;
}

// A gray line from one side to the other.
class LineView : public views::View {
  METADATA_HEADER(LineView, views::View)

 public:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(1, 1);
  }
  void OnPaint(gfx::Canvas* canvas) override {
    canvas->FillRect(GetLocalBounds(), SkColorSetRGB(0xE9, 0xE9, 0xE9));
  }
};

BEGIN_METADATA(LineView)
END_METADATA

// Chrome 66: an icon, a text and something gray after it. The whole row can be
// clicked.
class InfoRow : public views::Button {
  METADATA_HEADER(InfoRow, views::Button)

 public:
  InfoRow(PressedCallback callback, const gfx::VectorIcon& icon, int text_id)
      : views::Button(std::move(callback)) {
    SetLayoutManager(std::make_unique<views::BoxLayout>(
                         views::BoxLayout::Orientation::kHorizontal,
                         gfx::Insets::VH(0, kNewerMargin), kNewerIconGap))
        ->set_cross_axis_alignment(
            views::BoxLayout::CrossAxisAlignment::kCenter);
    AddChildView(std::make_unique<views::ImageView>())
        ->SetImage(ui::ImageModel::FromVectorIcon(
            icon, kNewerIconColor, kNewerIconSize));
    auto* texts = AddChildView(std::make_unique<views::View>());
    texts->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 4));
    texts->AddChildView(CreateLabel(GetText(text_id)));
    hint_ = texts->AddChildView(CreateLabel(std::u16string()));
    hint_->SetEnabledColor(kNewerHintColor);
    hint_->SetVisible(false);
    for (views::View* child : children()) {
      child->SetCanProcessEventsWithinSubtree(false);
    }
    GetViewAccessibility().SetName(GetText(text_id));
  }

  void SetHint(const std::u16string& hint) {
    hint_->SetText(hint);
    hint_->SetVisible(!hint.empty());
  }

  // views::Button:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(classic::Numbers().page_info_width, kNewerRowHeight);
  }
  void StateChanged(ButtonState old_state) override {
    views::Button::StateChanged(old_state);
    const bool is_active =
        GetState() == STATE_HOVERED || GetState() == STATE_PRESSED;
    SetBackground(is_active ? views::CreateSolidBackground(kNewerHoverColor)
                            : nullptr);
  }

 private:
  raw_ptr<views::Label> hint_;
};

BEGIN_METADATA(InfoRow)
END_METADATA

class WebsiteSettingsBubble : public PageInfoBubbleViewBase, public PageInfoUI {
  METADATA_HEADER(WebsiteSettingsBubble, PageInfoBubbleViewBase)

 public:
  explicit WebsiteSettingsBubble(PageInfoBubbleSpecification& specification)
      : PageInfoBubbleViewBase(
            specification.anchor(),
            specification.anchor_rect(),
            platform_util::GetViewForWindow(specification.parent_window()),
            BUBBLE_PAGE_INFO,
            specification.web_contents()),
        url_(GetSiteUrl(specification.url())),
        host_(GetHostForText(url_)),
        closing_callback_(specification.page_info_closing_callback()) {
    SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical));
    if (IsNewer()) {
      set_margins(gfx::Insets::TLBR(0, 0, kNewerListSpacing, 0));
      AddNewerContent();
    } else if (IsList()) {
      SetShowTitle(false);
      SetShowCloseButton(false);
      set_margins(kListMargins);
      AddChildView(CreateConnectionPage());
    } else {
      SetShowTitle(false);
      SetShowCloseButton(false);
      set_margins(
          gfx::Insets::TLBR(kBubbleMarginTop, 0, kBubbleMarginBottom, 0));
      AddHeader();
      tabs_ = AddChildView(std::make_unique<TabbedPages>());
      tabs_->AddPage(IDS_CLASSIC_PAGE_INFO_PERMISSIONS,
                     CreatePermissionsPage());
      tabs_->AddPage(IDS_CLASSIC_PAGE_INFO_CONNECTION, CreateConnectionPage());
    }

    auto delegate = std::make_unique<ChromePageInfoDelegate>(
        web_contents(), specification.get_browser_callback());
    delegate_ = delegate.get();
    page_info_ =
        std::make_unique<PageInfo>(std::move(delegate), web_contents(), url_);
    if (!IsNewer()) {
      SetTitle(page_info_->GetSubjectNameForDisplay());
    }
    page_info_->InitializeUiState(this, specification.initialized_callback());
    ShowCookies();
    if (!IsNewer()) {
      GetVisitText(web_contents(), url_, &tracker_,
                   base::BindOnce(&WebsiteSettingsBubble::OnVisitText,
                                  base::Unretained(this)));
    }

    views::BubbleDialogDelegateView::CreateBubble(this);
    ready_ = true;
    UpdateTitleColor();
  }

  ~WebsiteSettingsBubble() override = default;

  // PageInfoUI:
  void SetPermissionInfo(const PermissionInfoList& shown,
                         ChosenObjectInfoList chosen_objects) override {
    if (!permissions_) {
      return;
    }
    permissions_->RemoveAllChildViews();
    // Chrome 47 and newer: also only those.
    if (IsLater() || IsNewer()) {
      for (const PageInfo::PermissionInfo& permission : shown) {
        AddPermission(permission);
      }
      if (permissions_headline_) {
        permissions_headline_->SetVisible(!shown.empty());
      }
      permissions_->SetVisible(!shown.empty());
      UpdateSize();
      return;
    }
    // Chrome 25 always showed the same ones, 156 only those that a site asked
    // for or that aren't the default. Both here.
    PermissionInfoList rest = shown;
    for (const PermissionPictures& always : kPermissions) {
      ContentSettingsType type = always.type;
      if (type == ContentSettingsType::GEOLOCATION &&
          base::FeatureList::IsEnabled(
              content_settings::features::kApproximateGeolocationPermission)) {
        type = ContentSettingsType::GEOLOCATION_WITH_OPTIONS;
      }
      const auto found =
          std::ranges::find(rest, type, &PageInfo::PermissionInfo::type);
      if (found == rest.end()) {
        AddPermission(GetPermission(type));
      } else {
        AddPermission(*found);
        rest.erase(found);
      }
    }
    for (const PageInfo::PermissionInfo& permission : rest) {
      AddPermission(permission);
    }
    UpdateSize();
  }

  void SetIdentityInfo(const IdentityInfo& info) override {
    if (IsNewer()) {
      SetNewerIdentityInfo(info);
      return;
    }
    const bool verified = IsVerified(info.identity_status);
    if (name_) {
      name_->SetText(info.identity_status ==
                             PageInfo::SITE_IDENTITY_STATUS_EV_CERT
                         ? base::UTF8ToUTF16(info.site_identity)
                         : GetSiteName(url_));
      status_->SetText(
          GetText(verified ? IDS_CLASSIC_PAGE_INFO_IDENTITY_VERIFIED
                           : IDS_CLASSIC_PAGE_INFO_IDENTITY_NOT_VERIFIED));
      status_->SetEnabledColor(verified ? kVerifiedColor : SK_ColorBLACK);
    }
    if (IsLater()) {
      if (url_.has_port()) {
        name_->SetText(base::StrCat({host_, u":", base::UTF8ToUTF16(url_.port())}));
      }
      // Encrypted isn't enough: it can be anyone, with a wrong certificate.
      const bool is_private =
          verified &&
          info.connection_status == PageInfo::SITE_CONNECTION_STATUS_ENCRYPTED;
      status_->SetText(GetText(url_.IsAboutBlank()
                                   ? IDS_PAGE_INFO_INTERNAL_PAGE
                               : is_private
                                   ? IDS_CLASSIC_PAGE_INFO_PRIVATE
                                   : IDS_CLASSIC_PAGE_INFO_NOT_PRIVATE));
      status_->SetEnabledColor(SK_ColorBLACK);
    }

    int identity_picture = IDR_CLASSIC_PAGEINFO_WARNING_MAJOR;
    if (verified) {
      identity_picture = IDR_PAGEINFO_GOOD;
    } else if (info.identity_status == PageInfo::SITE_IDENTITY_STATUS_ERROR) {
      identity_picture = IDR_PAGEINFO_BAD;
    } else if (info.identity_status ==
               PageInfo::SITE_IDENTITY_STATUS_DEPRECATED_SIGNATURE_ALGORITHM) {
      identity_picture = IDR_CLASSIC_PAGEINFO_WARNING_MINOR;
    }
    std::unique_ptr<views::Link> link;
    if (info.certificate) {
      link = CreateLink(
          IDS_CLASSIC_PAGE_INFO_CERTIFICATE,
          base::BindRepeating(&WebsiteSettingsBubble::ShowCertificate,
                              base::Unretained(this), info.certificate));
    }
    FillSection(identity_, identity_picture, std::u16string(),
                GetIdentityText(info, url_, *delegate_), std::move(link));

    int connection_picture = IDR_CLASSIC_PAGEINFO_WARNING_MINOR;
    switch (info.connection_status) {
      case PageInfo::SITE_CONNECTION_STATUS_ENCRYPTED:
        connection_picture = IDR_PAGEINFO_GOOD;
        break;
      case PageInfo::SITE_CONNECTION_STATUS_UNENCRYPTED:
        connection_picture = IDR_CLASSIC_PAGEINFO_WARNING_MAJOR;
        break;
      case PageInfo::SITE_CONNECTION_STATUS_ENCRYPTED_ERROR:
      case PageInfo::SITE_CONNECTION_STATUS_INSECURE_ACTIVE_SUBRESOURCE:
        connection_picture = IDR_PAGEINFO_BAD;
        break;
      case PageInfo::SITE_CONNECTION_STATUS_UNKNOWN:
        connection_picture = IDR_CLASSIC_PAGEINFO_INFO;
        break;
      default:
        break;
    }
    const int connection_status =
        delegate_->GetVisibleSecurityState().connection_status;
    FillSection(connection_, connection_picture, std::u16string(),
                GetConnectionText(info, host_, connection_status,
                                  /*with_details=*/true),
                nullptr);
    // Something is wrong: starts with the tab that says what.
    if (tabs_ && !ready_ &&
        (identity_picture == IDR_PAGEINFO_BAD ||
         identity_picture == IDR_CLASSIC_PAGEINFO_WARNING_MINOR ||
         connection_picture == IDR_PAGEINFO_BAD ||
         connection_picture == IDR_CLASSIC_PAGEINFO_WARNING_MINOR)) {
      tabs_->Select(1);
    }
    UpdateSize();
  }

  // content::WebContentsObserver:
  void DidChangeVisibleSecurityState() override {
    page_info_->UpdateSecurityState();
  }

  // views::BubbleDialogDelegateView:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    if (IsNewer()) {
      return gfx::Size(classic::Numbers().page_info_width,
                       GetLayoutManager()->GetPreferredHeightForWidth(
                           this, classic::Numbers().page_info_width));
    }
    if (IsList()) {
      return gfx::Size(classic::Numbers().page_info_width,
                       GetLayoutManager()->GetPreferredHeightForWidth(
                           this, classic::Numbers().page_info_width));
    }
    // Chrome 25: as wide as the permissions need, texts wrap.
    const int content =
        std::max({classic::Numbers().page_info_width, cookies_->GetPreferredSize({}).width(),
                  permissions_->GetPreferredSize({}).width()});
    const int width = std::min(content + (IsLater() ? 2 : 1) * kSideMargin,
                               kMaxBubbleWidth);
    return gfx::Size(
        width, GetLayoutManager()->GetPreferredHeightForWidth(this, width));
  }

  void ChildPreferredSizeChanged(views::View* child) override { UpdateSize(); }

  void OnWidgetDestroying(views::Widget* widget) override {
    PageInfoBubbleViewBase::OnWidgetDestroying(widget);
    if (closing_callback_) {
      bool reload_prompt = false;
      page_info_->OnUIClosing(&reload_prompt);
      std::move(closing_callback_).Run(widget->closed_reason(), reload_prompt);
    }
  }

 private:
  void AddNewerContent() {
    details_ = AddChildView(std::make_unique<views::StyledLabel>());
    details_->SetProperty(
        views::kMarginsKey,
        gfx::Insets::TLBR(kNewerDetailsTop, kNewerMargin, kNewerMargin,
                          kNewerMargin));
    permissions_ = AddChildView(CreateColumn(
        gfx::Insets::TLBR(0, kNewerMargin, kNewerListSpacing, kNewerMargin),
        kNewerListSpacing));
    AddChildView(std::make_unique<LineView>());
    auto* rows = AddChildView(
        CreateColumn(gfx::Insets::TLBR(kNewerListSpacing, 0, 0, 0), 0));
    certificate_row_ = rows->AddChildView(std::make_unique<InfoRow>(
        base::BindRepeating(&WebsiteSettingsBubble::ShowNewerCertificate,
                            base::Unretained(this)),
        vector_icons::kCertificateOldIcon, IDS_CLASSIC_CERTIFICATE));
    certificate_row_->SetVisible(false);
    cookies_row_ = rows->AddChildView(std::make_unique<InfoRow>(
        base::BindRepeating(&WebsiteSettingsBubble::OpenCookies,
                            base::Unretained(this)),
        vector_icons::kCookieIcon,
        IDS_CLASSIC_PAGE_INFO_COOKIES));
    rows->AddChildView(std::make_unique<InfoRow>(
        base::BindRepeating(&WebsiteSettingsBubble::OpenSiteSettings,
                            base::Unretained(this)),
        vector_icons::kSettingsOldIcon, IDS_CLASSIC_PAGE_INFO_SITE_SETTINGS));
  }

  void SetNewerIdentityInfo(const IdentityInfo& info) {
    const std::unique_ptr<SecurityDescription> description =
        GetSecurityDescription(info);
    SetTitle(description->summary);
    title_color_ = description->summary_style == SecuritySummaryColor::GREEN
                       ? kNewerGreen
                       : kNewerRed;
    UpdateTitleColor();

    const std::u16string link = GetText(IDS_LEARN_MORE);
    details_->SetText(base::StrCat({description->details, u" ", link}));
    details_->AddStyleRange(
        gfx::Range(description->details.size() + 1,
                   description->details.size() + 1 + link.size()),
        views::StyledLabel::RangeStyleInfo::CreateForLink(base::BindRepeating(
            &WebsiteSettingsBubble::OpenHelp, base::Unretained(this))));

    certificate_ = info.certificate;
    certificate_row_->SetVisible(!!certificate_);
    certificate_row_->SetHint(GetText(
        info.identity_status == PageInfo::SITE_IDENTITY_STATUS_ERROR
            ? IDS_CLASSIC_CERTIFICATE_INVALID
            : IDS_CLASSIC_CERTIFICATE_VALID));
    UpdateSize();
  }

  void ShowNewerCertificate() {
    if (certificate_) {
      ShowCertificate(certificate_);
    }
  }

  void UpdateTitleColor() {
    if (!IsNewer() || !GetWidget()) {
      return;
    }
    static_cast<views::Label*>(GetBubbleFrameView()->title())
        ->SetEnabledColor(title_color_);
  }

  void AddHeader() {
    auto* header = AddChildView(std::make_unique<views::View>());
    auto* layout = header->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal,
        gfx::Insets::TLBR(kHeaderPadding, kSideMargin,
                          kHeaderPadding + kHeaderMarginBottom -
                              (IsLater() ? kLaterHeaderLess : 0),
                          kHeaderPaddingRight)));
    layout->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kStart);

    auto* texts =
        header->AddChildView(CreateColumn(
            gfx::Insets(),
            kHeaderRowSpacing - (IsLater() ? kLaterHeaderLess : 0)));
    layout->SetFlexForView(texts, 1);
    name_ = texts->AddChildView(CreateLabel(std::u16string(), /*bold=*/true));
    if (!IsLater()) {
      name_->SetFontList(name_->font_list().DeriveWithSizeDelta(
          kSiteNameFontSize - name_->font_list().GetFontSize()));
    }
    name_->SetElideBehavior(gfx::ELIDE_HEAD);
    status_ = texts->AddChildView(CreateLabel(std::u16string()));

    auto* close = header->AddChildView(
        std::make_unique<views::ImageButton>(base::BindRepeating(
            &WebsiteSettingsBubble::Close, base::Unretained(this))));
    close->SetImageModel(
        views::Button::STATE_NORMAL,
        ui::ImageModel::FromImageSkia(GetPicture(IDR_CLOSE_BAR)));
    close->SetImageModel(
        views::Button::STATE_HOVERED,
        ui::ImageModel::FromImageSkia(GetPicture(IDR_CLOSE_BAR_H)));
    close->SetImageModel(
        views::Button::STATE_PRESSED,
        ui::ImageModel::FromImageSkia(GetPicture(IDR_CLOSE_BAR_P)));
    close->GetViewAccessibility().SetName(GetText(IDS_CLASSIC_PAGE_INFO_CLOSE));
  }

  std::unique_ptr<views::View> CreatePermissionsPage() {
    if (IsLater()) {
      return CreateLaterPermissionsPage();
    }
    auto page = CreateColumn(gfx::Insets(), 0);
    auto add_section = [&](int headline_id, int row_spacing, int link_id,
                           base::RepeatingClosure link_callback) {
      auto* section = page->AddChildView(
          CreateColumn(gfx::Insets::TLBR(kPermissionsPaddingTop, kSideMargin,
                                         kPermissionsPaddingBottom, 0),
                       0));
      section->AddChildView(CreateLabel(GetText(headline_id), /*bold=*/true));
      auto* content = section->AddChildView(CreateColumn(
          gfx::Insets::TLBR(kPermissionsHeadlineMargin, 0, 0, 0), row_spacing));
      auto* row = section->AddChildView(std::make_unique<views::View>());
      row->SetLayoutManager(std::make_unique<views::BoxLayout>(
          views::BoxLayout::Orientation::kHorizontal,
          gfx::Insets::TLBR(kLinkMargin, 0, 0, 0)));
      row->AddChildView(CreateLink(link_id, std::move(link_callback)));
      return content;
    };
    cookies_ =
        add_section(IDS_CLASSIC_PAGE_INFO_COOKIES, kCookieRowSpacing,
                    IDS_CLASSIC_PAGE_INFO_SHOW_COOKIES,
                    base::BindRepeating(&WebsiteSettingsBubble::OpenCookies,
                                        base::Unretained(this)));
    // Chrome 25 had the text for this link, but not the link.
    permissions_ = add_section(
        IDS_CLASSIC_PAGE_INFO_PERMISSIONS, kPermissionRowSpacing,
        IDS_CLASSIC_PAGE_INFO_MANAGE_PERMISSIONS,
        base::BindRepeating(&WebsiteSettingsBubble::OpenSiteSettings,
                            base::Unretained(this)));
    return page;
  }

  // Chrome 47: the count of the cookies is the link, and the permissions are
  // only there if one was changed.
  std::unique_ptr<views::View> CreateLaterPermissionsPage() {
    auto page = CreateColumn(gfx::Insets(), 1);
    auto* section = page->AddChildView(
        CreateColumn(gfx::Insets::TLBR(kPermissionsPaddingTop, kSideMargin,
                                       kPermissionsPaddingBottom, 0),
                     0));
    section->AddChildView(
        CreateLabel(GetText(IDS_CLASSIC_PAGE_INFO_COOKIES), /*bold=*/true));
    cookies_ = section->AddChildView(CreateColumn(
        gfx::Insets::TLBR(kPermissionsHeadlineMargin + kLaterCookiesTop, 0,
                          kLaterCookiesBottom, 0),
        0));

    section = page->AddChildView(CreateColumn(
        gfx::Insets::TLBR(0, kSideMargin, kPermissionsPaddingBottom, 0), 0));
    permissions_headline_ = section->AddChildView(CreateLabel(
        GetText(IDS_CLASSIC_PAGE_INFO_PERMISSIONS), /*bold=*/true));
    permissions_headline_->SetBorder(views::CreateEmptyBorder(
        gfx::Insets::TLBR(kPermissionsPaddingTop, 0, 0, 0)));
    permissions_ = section->AddChildView(CreateColumn(
        gfx::Insets::TLBR(kPermissionsHeadlineMargin, 0, 0, 0),
        kPermissionRowSpacing));

    auto* row = page->AddChildView(std::make_unique<views::View>());
    row->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal,
        gfx::Insets::VH(kLinkMargin, kSideMargin)));
    row->AddChildView(
        CreateLink(IDS_CLASSIC_PAGE_INFO_SITE_SETTINGS,
                   base::BindRepeating(&WebsiteSettingsBubble::OpenSiteSettings,
                                       base::Unretained(this))));
    return page;
  }

  std::unique_ptr<views::View> CreateConnectionPage() {
    auto page = CreateColumn(gfx::Insets(), 0);
    const auto padding =
        IsList() ? kListPadding
                 : gfx::Insets::VH(kConnectionPadding, kSideMargin);
    identity_ = page->AddChildView(
        CreateColumn(IsList() ? kListFirstPadding : padding, 0));
    page->AddChildView(std::make_unique<LineView>());
    connection_ = page->AddChildView(CreateColumn(padding, 0));
    page->AddChildView(std::make_unique<LineView>());
    visits_ = page->AddChildView(CreateColumn(padding, 0));
    visits_->SetVisible(false);
    visits_line_ = page->AddChildView(std::make_unique<LineView>());
    visits_line_->SetVisible(false);

    auto* links = page->AddChildView(std::make_unique<views::View>());
    links->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal,
        IsList() ? kListLinksPadding
                 : gfx::Insets::VH(kLinkMargin, kSideMargin),
        kSideMargin));
    links->AddChildView(
        CreateLink(IDS_CLASSIC_PAGE_INFO_HELP,
                   base::BindRepeating(&WebsiteSettingsBubble::OpenHelp,
                                       base::Unretained(this))));
    // Not in Chrome 25: the rest of 156's bubble.
    links->AddChildView(
        CreateLink(IDS_CLASSIC_PAGE_INFO_MORE,
                   base::BindRepeating(&WebsiteSettingsBubble::ShowMore,
                                       base::Unretained(this))));
    return page;
  }

  // A picture, and next to it a bold line, a text and a link.
  void FillSection(views::View* section,
                   int picture_id,
                   const std::u16string& headline,
                   const std::u16string& text,
                   std::unique_ptr<views::Link> link) {
    section->RemoveAllChildViews();
    auto* row = section->AddChildView(std::make_unique<views::View>());
    auto* layout = row->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(),
        IsList() ? kListIconGap : kIconGap));
    layout->set_cross_axis_alignment(
        IsList() ? views::BoxLayout::CrossAxisAlignment::kCenter
                 : views::BoxLayout::CrossAxisAlignment::kStart);
    row->AddChildView(std::make_unique<views::ImageView>())
        ->SetImage(ui::ImageModel::FromImageSkia(GetPicture(picture_id)));

    auto* texts = row->AddChildView(CreateColumn(gfx::Insets(), 0));
    layout->SetFlexForView(texts, 1);
    if (!headline.empty()) {
      texts->AddChildView(CreateLabel(headline, /*bold=*/true));
    }
    texts->AddChildView(CreateParagraph(text));
    if (link) {
      // In a row of its own, so that only the text can be clicked.
      auto* link_row = texts->AddChildView(std::make_unique<views::View>());
      link_row->SetLayoutManager(std::make_unique<views::BoxLayout>());
      link_row->AddChildView(std::move(link));
    }
  }

  void ShowCookies() {
    if (cookies_) {
      cookies_->RemoveAllChildViews();
    } else if (!IsNewer()) {
      return;
    }
    auto* settings = content_settings::PageSpecificContentSettings::GetForPage(
        web_contents()->GetPrimaryPage());
    // This site's, and those of others.
    std::array<int, 2> allowed = {};
    std::array<int, 2> blocked = {};
    if (settings) {
      Count(settings->allowed_browsing_data_model(), allowed);
      Count(settings->blocked_browsing_data_model(), blocked);
    }
    if (IsNewer()) {
      cookies_row_->SetHint(l10n_util::GetStringFUTF16(
          IDS_CLASSIC_COOKIES_IN_USE,
          base::NumberToString16(allowed[0] + allowed[1])));
      return;
    }
    if (IsLater()) {
      auto* row = AddCookieRow();
      auto link = std::make_unique<views::Link>(
          l10n_util::GetStringFUTF16(IDS_CLASSIC_COOKIES_FROM_SITE,
                                     base::NumberToString16(allowed[0])));
      link->SetCallback(base::BindRepeating(&WebsiteSettingsBubble::OpenCookies,
                                            base::Unretained(this)));
      auto* texts = row->AddChildView(std::make_unique<views::View>());
      texts->SetLayoutManager(std::make_unique<views::BoxLayout>());
      texts->AddChildView(std::move(link));
      texts->AddChildView(CreateLabel(base::StrCat(
          {u", ",
           l10n_util::GetStringFUTF16(IDS_CLASSIC_COOKIES_FROM_OTHERS,
                                      base::NumberToString16(allowed[1]))})));
      return;
    }
    const std::array names = {host_, GetText(IDS_CLASSIC_PAGE_INFO_OTHERS)};
    for (size_t i = 0; i < names.size(); ++i) {
      AddCookieRow()->AddChildView(CreateLabel(l10n_util::GetStringFUTF16(
          IDS_CLASSIC_PAGE_INFO_COOKIE_COUNT, names[i],
          base::NumberToString16(allowed[i]),
          base::NumberToString16(blocked[i]))));
    }
  }

  // A row with the picture of a cookie.
  views::View* AddCookieRow() {
    auto* row = cookies_->AddChildView(std::make_unique<views::View>());
    auto* layout = row->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), kIconGap));
    layout->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    auto* icon = row->AddChildView(std::make_unique<views::ImageView>());
    icon->SetImage(ui::ImageModel::FromImageSkia(
        GetPicture(IDR_CLASSIC_ACCESSED_COOKIES)));
    icon->SetPreferredSize(
        gfx::Size(kPermissionIconWidth, icon->GetPreferredSize({}).height()));
    return row;
  }

  void Count(BrowsingDataModel* model, std::array<int, 2>& counts) const {
    if (!model) {
      return;
    }
    for (const auto& entry : *model) {
      const std::string owner = BrowsingDataModel::GetHost(*entry.data_owner);
      const bool is_this_site =
          owner == url_.host() ||
          net::registry_controlled_domains::SameDomainOrHost(
              GURL(base::StrCat({"http://", owner})), url_,
              net::registry_controlled_domains::INCLUDE_PRIVATE_REGISTRIES);
      // Something that isn't a cookie, like a database, counts as one.
      counts[is_this_site ? 0 : 1] +=
          std::max(1, static_cast<int>(entry.data_details->cookie_count));
    }
  }

  // What 156 would show for it if it showed it.
  PageInfo::PermissionInfo GetPermission(ContentSettingsType type) const {
    auto* map = HostContentSettingsMapFactory::GetForProfile(
        web_contents()->GetBrowserContext());
    content_settings::SettingInfo info;
    PageInfo::PermissionInfo permission;
    permission.type = type;
    permission.default_setting = map->GetDefaultPermissionSetting(type);
    const PermissionSetting setting =
        map->GetPermissionSetting(url_, url_, type, &info);
    permission.source = info.source;
    if (info.primary_pattern != ContentSettingsPattern::Wildcard() ||
        info.secondary_pattern != ContentSettingsPattern::Wildcard()) {
      permission.setting = setting;
    } else {
      permission.default_setting = setting;
    }
    return permission;
  }

  void AddPermission(const PageInfo::PermissionInfo& permission) {
    permissions_->AddChildView(std::make_unique<PermissionRow>(
        permission,
        base::BindRepeating(&WebsiteSettingsBubble::OnPermissionChanged,
                            base::Unretained(this))));
  }

  void OnPermissionChanged(const PageInfo::PermissionInfo& permission) {
    page_info_->OnSitePermissionChanged(permission.type, permission.setting,
                                        permission.requesting_origin,
                                        permission.is_one_time);
  }

  void OnVisitText(bool visited_before, const std::u16string& text) {
    // Chrome 14: a warning if it's the first time.
    FillSection(visits_,
                IsList() && !visited_before ? IDR_CLASSIC_PAGEINFO_WARNING_MAJOR
                                            : IDR_CLASSIC_PAGEINFO_INFO,
                GetText(IDS_CLASSIC_PAGE_INFO_SITE_INFORMATION), text, nullptr);
    visits_->SetVisible(true);
    visits_line_->SetVisible(true);
    UpdateSize();
  }

  void UpdateSize() {
    if (ready_) {
      InvalidateLayout();
      SizeToContents();
    }
  }

  void Close() {
    GetWidget()->CloseWithReason(
        views::Widget::ClosedReason::kCloseButtonClicked);
  }
  void OpenCookies() { page_info_->OpenCookiesDialog(); }
  void OpenSiteSettings() { page_info_->OpenSiteSettingsView(); }
  void OpenHelp(const ui::Event& event) {
    page_info_->OpenConnectionHelpCenterPage(event);
  }
  void ShowCertificate(scoped_refptr<net::X509Certificate> certificate) {
    page_info_->OpenCertificateDialog(certificate.get());
  }
  void ShowMore() {
    // Later, because this bubble closes when that one opens.
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(&ShowTodaysBubble, web_contents()->GetWeakPtr()));
    Close();
  }

  const GURL url_;
  const std::u16string host_;
  PageInfoClosingCallback closing_callback_;
  std::unique_ptr<PageInfo> page_info_;
  // Owned by `page_info_`.
  raw_ptr<ChromePageInfoDelegate, DanglingUntriaged> delegate_ = nullptr;
  // Whether the bubble exists, so that its size can be changed.
  bool ready_ = false;

  raw_ptr<views::Label> name_ = nullptr;
  raw_ptr<views::Label> status_ = nullptr;
  raw_ptr<TabbedPages> tabs_ = nullptr;
  raw_ptr<views::View> cookies_ = nullptr;
  raw_ptr<views::View> permissions_ = nullptr;
  // Only Chrome 47.
  raw_ptr<views::Label> permissions_headline_ = nullptr;
  raw_ptr<views::View> identity_ = nullptr;
  raw_ptr<views::View> connection_ = nullptr;
  raw_ptr<views::View> visits_ = nullptr;
  raw_ptr<views::View> visits_line_ = nullptr;
  // Only Chrome 66, which has none of the others but `permissions_`.
  raw_ptr<views::StyledLabel> details_ = nullptr;
  raw_ptr<InfoRow> certificate_row_ = nullptr;
  raw_ptr<InfoRow> cookies_row_ = nullptr;
  scoped_refptr<net::X509Certificate> certificate_;
  SkColor title_color_ = kNewerRed;
  base::CancelableTaskTracker tracker_;
};

BEGIN_METADATA(WebsiteSettingsBubble)
END_METADATA

}  // namespace

bool ShowWindow(PageInfoBubbleSpecification& specification) {
  if (!classic::Numbers().page_info_is_window || !CanShow(specification)) {
    return false;
  }
  const int offset = g_open_windows * kNextWindowOffset;
  views::Widget* const widget = views::DialogDelegate::CreateDialogWidget(
      new SecurityInformationWindow(specification.web_contents(),
                                    GetSiteUrl(specification.url())),
      gfx::NativeWindow(),
      platform_util::GetViewForWindow(specification.parent_window()));
  widget->SetBounds(widget->GetWindowBoundsInScreen() +
                    gfx::Vector2d(offset, offset));
  widget->Show();

  // For the callers, it was a bubble that has closed again.
  if (auto callback = specification.initialized_callback()) {
    std::move(callback).Run();
  }
  if (auto callback = specification.page_info_closing_callback()) {
    std::move(callback).Run(views::Widget::ClosedReason::kUnspecified, false);
  }
  return true;
}

views::BubbleDialogDelegateView* CreateBubble(
    PageInfoBubbleSpecification& specification) {
  if (classic::Numbers().page_info_is_window || !CanShow(specification)) {
    return nullptr;
  }
  return new WebsiteSettingsBubble(specification);
}

std::unique_ptr<views::View> CreateInternalPageView() {
  if (IsNewer()) {
    return nullptr;
  }
  const bool is_list = IsList();
  auto view = std::make_unique<views::View>();
  auto* const layout = view->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal,
      is_list ? kListInternalPadding : gfx::Insets(kInternalSpacing),
      is_list ? kListInternalGap : kInternalSpacing));
  layout->set_cross_axis_alignment(
      views::BoxLayout::CrossAxisAlignment::kCenter);
  auto* const logo = view->AddChildView(std::make_unique<views::ImageView>());
  logo->SetImage(ui::ImageModel::FromImageSkia(
      gfx::ImageSkiaOperations::CreateResizedImage(
          GetPicture(IDR_PRODUCT_LOGO_32),
          skia::ImageOperations::RESIZE_BEST, gfx::Size(26, 26))));
  // Also for extensions.
  view->AddChildView(CreateLabel(GetText(IDS_PAGE_INFO_INTERNAL_PAGE)));
  gfx::Size size = view->GetPreferredSize({});
  if (is_list) {
    size.set_width(std::max(size.width(), classic::Numbers().page_info_width));
  }
  view->SetPreferredSize(size);
  return view;
}

gfx::Insets GetInternalPageMargins() {
  return IsList() ? kListMargins : gfx::Insets(kInternalMargin);
}

}  // namespace classic_page_info
