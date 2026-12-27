// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/classic_about_box.h"

#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/i18n/message_formatter.h"
#include "base/memory/raw_ptr.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/common/url_constants.h"
#include "chrome/common/webui_url_constants.h"
#include "chrome/grit/branded_strings.h"
#include "chrome/grit/theme_resources.h"
#include "components/constrained_window/constrained_window_views.h"
#include "components/strings/grit/components_branded_strings.h"
#include "components/version_info/version_info.h"
#include "ui/base/base_window.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/mojom/ui_base_types.mojom-shared.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/window_open_disposition.h"
#include "ui/color/color_id.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/range/range.h"
#include "ui/gfx/text_utils.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/styled_label.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/style/typography.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"
#include "ui/views/window/dialog_delegate.h"

namespace chrome {

namespace {

// Chrome 5: IDS_ABOUT_DIALOG_WIDTH_CHARS, 86 of the font's average letters.
constexpr int kWidth = 516;
// Chrome 5: kPanelHorizMargin, kPanelVertMargin and
// kRelatedControlVerticalSpacing.
constexpr int kMargin = 13;
constexpr int kSpacing = 7;
constexpr int kVersionFieldWidth = 195;
// How much bigger the name is than normal text.
constexpr int kTitleSizeDelta = 18;

// Splits "made by <a href=...>Chromium</a> and" into the text to show and where
// its links are.
std::u16string TakeOutLinks(std::u16string_view html,
                            std::vector<gfx::Range>* links) {
  std::u16string text;
  size_t link_start = 0;
  while (!html.empty()) {
    const size_t tag = html.find(u'<');
    text += html.substr(0, tag);
    if (tag == std::u16string_view::npos) {
      break;
    }
    html.remove_prefix(tag);
    if (html.starts_with(u"</")) {
      links->emplace_back(link_start, text.size());
    } else {
      link_start = text.size();
    }
    const size_t tag_end = html.find(u'>');
    if (tag_end == std::u16string_view::npos) {
      break;
    }
    html.remove_prefix(tag_end + 1);
  }
  return text;
}

class AboutBoxView : public views::View {
  METADATA_HEADER(AboutBoxView, views::View)

 public:
  explicit AboutBoxView(Profile* profile) : profile_(profile) {
    ui::ResourceBundle& bundle = ui::ResourceBundle::GetSharedInstance();
    strip_ = *bundle.GetImageSkiaNamed(IDR_CLASSIC_ABOUT_BACKGROUND_COLOR);

    logo_ = AddChildView(std::make_unique<views::ImageView>());
    logo_->SetImage(ui::ImageModel::FromImageSkia(
        *bundle.GetImageSkiaNamed(IDR_CLASSIC_ABOUT_BACKGROUND)));

    title_ = AddChildView(std::make_unique<views::Label>(
        l10n_util::GetStringUTF16(IDS_PRODUCT_NAME)));
    title_->SetFontList(
        title_->font_list().DeriveWithSizeDelta(kTitleSizeDelta));
    title_->SetEnabledColor(SK_ColorBLACK);
    title_->SetBackgroundColor(SK_ColorWHITE);
    title_->SetHorizontalAlignment(gfx::ALIGN_LEFT);

    // A text field, so that the version can be copied.
    version_ = AddChildView(std::make_unique<views::Textfield>());
    version_->SetText(base::UTF8ToUTF16(version_info::GetVersionNumber()));
    version_->SetReadOnly(true);
    version_->SetBorder(nullptr);
    version_->SetBackgroundColor(SK_ColorWHITE);
    // 156 originally: gray, because it is read-only.
    version_->SetDisabledTextColorId(ui::kColorTextfieldForeground);
    version_->SetTextColorId(ui::kColorTextfieldForeground);
    version_->GetViewAccessibility().SetName(
        l10n_util::GetStringUTF16(IDS_PRODUCT_NAME));

    copyright_ = AddChildView(std::make_unique<views::Label>(
        base::i18n::MessageFormatter::FormatWithNumberedArgs(
            l10n_util::GetStringUTF16(IDS_ABOUT_VERSION_COPYRIGHT),
            base::Time::Now()),
        views::style::CONTEXT_DIALOG_BODY_TEXT));
    copyright_->SetHorizontalAlignment(gfx::ALIGN_LEFT);

    std::vector<gfx::Range> links;
    const std::u16string text =
        TakeOutLinks(l10n_util::GetStringUTF16(IDS_VERSION_UI_LICENSE), &links);
    license_ = AddChildView(std::make_unique<views::StyledLabel>());
    license_->SetTextContext(views::style::CONTEXT_DIALOG_BODY_TEXT);
    license_->SetText(text);
    const std::array urls = {GURL(chrome::kChromiumProjectURL),
                         GURL(chrome::kChromeUICreditsURL)};
    for (size_t i = 0; i < std::min(links.size(), std::size(urls)); ++i) {
      license_->AddStyleRange(
          links[i],
          views::StyledLabel::RangeStyleInfo::CreateForLink(base::BindRepeating(
              &AboutBoxView::OpenInNewWindow, base::Unretained(this),
              urls[i])));
    }
  }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(kWidth, strip_.height() + kSpacing + LineHeight() +
                                 license_->GetHeightForWidth(TextWidth()) +
                                 kSpacing);
  }

  void Layout(PassKey) override {
    const gfx::Size logo = logo_->GetPreferredSize({});
    logo_->SetBounds(width() - logo.width(), 0, logo.width(), logo.height());

    const gfx::Size title = title_->GetPreferredSize({});
    title_->SetBounds(kMargin, kMargin, title.width(), title.height());
    version_->SetBounds(kMargin, title_->bounds().bottom() + kSpacing,
                        kVersionFieldWidth, LineHeight());

    copyright_->SetBounds(kMargin, strip_.height() + kSpacing, TextWidth(),
                          LineHeight());
    license_->SetBounds(kMargin, copyright_->bounds().bottom(), TextWidth(),
                        license_->GetHeightForWidth(TextWidth()));
  }

  void OnPaintBackground(gfx::Canvas* canvas) override {
    canvas->TileImageInt(strip_, 0, 0, width(), strip_.height());
  }

 private:
  static int TextWidth() { return kWidth - 2 * kMargin; }

  int LineHeight() const { return copyright_->GetPreferredSize({}).height(); }

  void OpenInNewWindow(const GURL& url) {
    NavigateParams params(profile_, url, ui::PAGE_TRANSITION_LINK);
    params.disposition = WindowOpenDisposition::NEW_WINDOW;
    Navigate(&params);
  }

  const raw_ptr<Profile> profile_;
  // The white with a line below it, one pixel wide.
  gfx::ImageSkia strip_;
  raw_ptr<views::ImageView> logo_;
  raw_ptr<views::Label> title_;
  raw_ptr<views::Textfield> version_;
  raw_ptr<views::Label> copyright_;
  raw_ptr<views::StyledLabel> license_;
};

BEGIN_METADATA(AboutBoxView)
END_METADATA

}  // namespace

}  // namespace chrome

class ClassicAboutBox : public views::DialogDelegate {
 public:
  explicit ClassicAboutBox(Profile* profile) {
    SetOwnedByWidget(OwnedByWidgetPassKey());
    SetModalType(ui::mojom::ModalType::kWindow);
    SetButtons(static_cast<int>(ui::mojom::DialogButton::kOk));
    SetTitle(gfx::RemoveAccelerator(l10n_util::GetStringUTF16(IDS_ABOUT)));
    set_margins(gfx::Insets());
    SetContentsView(std::make_unique<chrome::AboutBoxView>(profile));
  }
};

namespace chrome {

void ShowClassicAboutBox(BrowserWindowInterface* browser) {
  constrained_window::CreateBrowserModalDialogViews(
      std::make_unique<ClassicAboutBox>(browser->GetProfile()),
      browser->GetWindow()->GetNativeWindow())
      ->Show();
}

}  // namespace chrome
