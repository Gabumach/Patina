// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_CONTROLS_H_
#define CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_CONTROLS_H_

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/values.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/views/controls/button/radio_button.h"
#include "ui/views/view.h"

class BrowserWindowInterface;

namespace views {
class Checkbox;
class Combobox;
class Label;
class Link;
class MdTextButton;
}  // namespace views

namespace classic_options {

class Settings;

// Controls that show a setting and change it right away. They are gray if a
// policy or an extension has decided.

// A checkbox. For a setting that's a number, `on` and `off` are its values.
// Any other one counts as on.
struct Check {
  const char* setting;
  int text_id;
  int on = 1;
  int off = 0;
  // For a detail of the checkbox above it, with the same setting: gray and off
  // while the setting has this value, because that one is off.
  std::optional<int> gray_at = std::nullopt;
};
std::unique_ptr<views::Checkbox> CreateCheckbox(Settings& settings,
                                                const Check& check);

// A list to choose from. `chosen` runs after the setting was changed.
struct Choice {
  base::Value value;
  std::u16string text;
};
std::unique_ptr<views::Combobox> CreateCombobox(
    Settings& settings,
    const std::string& setting,
    std::u16string name,
    std::vector<Choice> choices,
    base::RepeatingClosure chosen = base::RepeatingClosure());

// A radio button for something that isn't just one value. `is_on` says whether
// it's this one, `setting` if it's locked.
std::unique_ptr<views::RadioButton> CreateRadio(
    Settings& settings,
    const std::string& setting,
    int text_id,
    int group,
    base::RepeatingCallback<bool()> is_on,
    base::RepeatingClosure choose);

std::unique_ptr<views::Label> CreateText(std::u16string text);
std::unique_ptr<views::Label> CreateTitle(int text_id);
std::unique_ptr<views::MdTextButton> CreateButton(int text_id,
                                                  base::RepeatingClosure click);
// Opens a page of 156's settings and closes the options, which would cover it.
std::unique_ptr<views::MdTextButton> CreatePageButton(
    int text_id,
    BrowserWindowInterface* browser,
    std::string_view sub_page);
std::unique_ptr<views::Link> CreateLink(int text_id,
                                        base::RepeatingClosure click);
// Side by side, in the middle of the row.
std::unique_ptr<views::View> CreateRow(
    std::vector<std::unique_ptr<views::View>> views,
    int spacing);

// Something was changed that needs a restart. Asks if it should be now.
void OfferRestart(views::View* from);

// A page where everything has its place. The numbers are from a picture of the
// real window.
class FixedPage : public views::View {
  METADATA_HEADER(FixedPage, views::View)

 public:
  FixedPage();
  ~FixedPage() override;

  // Without a width or a height, it's as big as it wants to be; `y` is its
  // middle then.
  template <typename T>
  T* Add(std::unique_ptr<T> view, int x, int y, int width = 0, int height = 0) {
    T* const added = AddChildView(std::move(view));
    places_.push_back({added, gfx::Rect(x, y, width, height)});
    return added;
  }
  // The line between two groups.
  void AddLine(int y) { lines_.push_back(y); }

  // How much wider than in English the page has to be for its texts.
  int GetExtraWidth() const;

  // views::View:
  void Layout(PassKey) override;
  void OnPaint(gfx::Canvas* canvas) override;

 private:
  // Where everything goes if the page is `extra` wider than in English.
  std::vector<gfx::Rect> GetAllBounds(int extra) const;
  void MakeRoomForLongTexts(std::vector<gfx::Rect>& all) const;

  struct Place {
    raw_ptr<views::View> view;
    gfx::Rect bounds;
  };
  std::vector<Place> places_;
  std::vector<int> lines_;
};

}  // namespace classic_options

#endif  // CHROME_BROWSER_UI_VIEWS_CLASSIC_OPTIONS_OPTIONS_CONTROLS_H_
