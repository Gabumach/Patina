// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_LOCATION_BAR_CLASSIC_LOCATION_BAR_PARTS_H_
#define CHROME_BROWSER_UI_VIEWS_LOCATION_BAR_CLASSIC_LOCATION_BAR_PARTS_H_

#include <memory>
#include <string>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/color/color_variant.h"
#include "ui/gfx/font_list.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/label.h"
#include "ui/views/view.h"

namespace views {
class Background;
class Label;
}  // namespace views

// The parts of Chrome 5's address bar that LocationBarView puts together. In
// Chrome 5 they were classes inside its own LocationBarView.

// Distances from Chrome 5's location_bar_view.cc.
inline constexpr int kClassicPopupVertMargin = 2;  // kVertMargin
inline constexpr int kClassicInnerPadding = 3;  // kInnerPadding: between items

// Chrome 5: LocationBarView::Paint(). The frame picture repeated over the whole
// bar, then `color` over everything but the top and bottom 2 pixels.
// Chrome 25: LocationBarView::OnPaint(). A frame with round corners, then
// `color` inside it.
std::unique_ptr<views::Background> CreateClassicLocationBarBackground(
    SkColor color,
    bool popup_mode);

// Chrome 5: SecurityImageView, the lock or warning triangle on the right. A
// click opens the page info bubble. In Chrome 25 this is LocationIconView, on
// the left, and there is always something in it.
class ClassicSecurityImageView : public views::ImageButton {
  METADATA_HEADER(ClassicSecurityImageView, views::ImageButton)

 public:
  enum class Image {
    kNone,
    kPage,
    kSearch,
    kLock,
    kWarning,
    kInvalid,
    kProduct
  };

  explicit ClassicSecurityImageView(base::RepeatingClosure show_page_info);
  ~ClassicSecurityImageView() override;

  // `can_have_focus`: it can be clicked, there's a page to tell about.
  void SetImageShown(Image image, bool can_have_focus);

  // views::ImageButton:
  bool OnMousePressed(const ui::MouseEvent& event) override;
  void OnThemeChanged() override;

 private:
  void ButtonPressed();
  void UpdatePicture();

  Image image_ = Image::kNone;
  bool ignore_click_ = false;  // The mouse went down with the bubble open.
  base::RepeatingClosure show_page_info_;
};

// The company name next to the lock. In Chrome 66 also "Secure", and there's a
// line between it and the address.
class ClassicSecurityLabel : public views::Label {
  METADATA_HEADER(ClassicSecurityLabel, views::Label)

 public:
  explicit ClassicSecurityLabel(const gfx::FontList& font_list);
  ~ClassicSecurityLabel() override;

  void SetSecurityText(const std::u16string& text, ui::ColorVariant color);

  // views::Label:
  void OnPaint(gfx::Canvas* canvas) override;

 private:
  bool has_line_ = false;
};

// Chrome 5: SelectedKeywordView, the blue "Search YouTube:" box on the left.
class ClassicSelectedKeywordView : public views::View {
  METADATA_HEADER(ClassicSelectedKeywordView, views::View)

 public:
  explicit ClassicSelectedKeywordView(const gfx::FontList& font_list);
  ~ClassicSelectedKeywordView() override;

  // `short_text` is used when there is no room for `full_text`.
  void SetTexts(const std::u16string& full_text,
                const std::u16string& short_text);

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  gfx::Size GetMinimumSize() const override;
  void Layout(PassKey) override;
  void OnPaint(gfx::Canvas* canvas) override;

 private:
  raw_ptr<views::Label> full_label_;
  raw_ptr<views::Label> partial_label_;
};

// Chrome 5: KeywordHintView, "Press [Tab] to search YouTube" on the right.
class ClassicKeywordHintView : public views::View {
  METADATA_HEADER(ClassicKeywordHintView, views::View)

 public:
  explicit ClassicKeywordHintView(const gfx::FontList& font_list);
  ~ClassicKeywordHintView() override;

  void SetEngineName(const std::u16string& name);

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override;
  gfx::Size GetMinimumSize() const override;
  void Layout(PassKey) override;
  void OnPaint(gfx::Canvas* canvas) override;

 private:
  raw_ptr<views::Label> leading_label_;
  raw_ptr<views::Label> trailing_label_;
};

#endif  // CHROME_BROWSER_UI_VIEWS_LOCATION_BAR_CLASSIC_LOCATION_BAR_PARTS_H_
