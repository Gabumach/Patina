// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/infobars/classic_question_bar.h"

#include <utility>

#include "base/time/time.h"
#include "chrome/browser/infobars/confirm_infobar_creator.h"
#include "components/infobars/content/content_infobar_manager.h"
#include "components/infobars/core/confirm_infobar_delegate.h"
#include "components/infobars/core/infobar.h"
#include "components/strings/grit/components_strings.h"
#include "ui/base/l10n/l10n_util.h"

namespace {

// A page could make you click where the bar is about to appear. Clicks don't
// count until you've had a chance to see it. The old ones didn't have this.
constexpr base::TimeDelta kTimeToSeeIt = base::Milliseconds(500);

}  // namespace

class ClassicQuestionBar::Delegate : public ConfirmInfoBarDelegate {
 public:
  Delegate(base::WeakPtr<ClassicQuestionBar> bar, Question question)
      : bar_(std::move(bar)), question_(std::move(question)) {}

  ~Delegate() override { Detach(); }

  // ConfirmInfoBarDelegate:
  InfoBarIdentifier GetIdentifier() const override {
    return question_.is_about_location ? CLASSIC_LOCATION_INFOBAR_DELEGATE
                                       : CLASSIC_QUESTION_INFOBAR_DELEGATE;
  }
  int GetIconId() const override { return question_.icon_id; }
  std::u16string GetMessageText() const override { return question_.text; }
  std::u16string GetButtonLabel(InfoBarButton button) const override {
    return button == BUTTON_OK ? question_.yes_text : question_.no_text;
  }
  std::u16string GetLinkText() const override {
    return question_.link.is_empty()
               ? std::u16string()
               : l10n_util::GetStringUTF16(IDS_LEARN_MORE);
  }
  GURL GetLinkURL() const override { return question_.link; }
  bool EqualsDelegate(infobars::InfoBarDelegate* delegate) const override {
    return delegate == this;
  }
  bool ShouldExpire(const NavigationDetails& details) const override {
    return false;
  }
  bool Accept() override { return Answer(question_.yes); }
  bool Cancel() override { return Answer(question_.no); }
  void InfoBarDismissed() override {
    Detach();
    if (question_.closed) {
      std::move(question_.closed).Run();
    }
  }

 private:
  // True: close the bar.
  bool Answer(base::OnceClosure& answer) {
    if (base::TimeTicks::Now() - shown_ < kTimeToSeeIt || !answer) {
      return false;
    }
    Detach();
    std::move(answer).Run();
    return true;
  }

  // The object can go now without closing the bar: that happens anyway.
  void Detach() {
    if (bar_) {
      bar_->infobar_ = nullptr;
      bar_.reset();
    }
  }

  base::WeakPtr<ClassicQuestionBar> bar_;
  Question question_;
  const base::TimeTicks shown_ = base::TimeTicks::Now();
};

ClassicQuestionBar::Question::Question() = default;
ClassicQuestionBar::Question::Question(Question&&) = default;
ClassicQuestionBar::Question::~Question() = default;

// static
std::unique_ptr<ClassicQuestionBar> ClassicQuestionBar::Show(
    content::WebContents* web_contents,
    Question question) {
  auto* const manager =
      infobars::ContentInfoBarManager::FromWebContents(web_contents);
  if (!manager) {
    return nullptr;
  }
  std::unique_ptr<ClassicQuestionBar> bar(new ClassicQuestionBar());
  bar->infobar_ =
      manager->AddInfoBar(CreateConfirmInfoBar(std::make_unique<Delegate>(
          bar->weak_factory_.GetWeakPtr(), std::move(question))));
  return bar->infobar_ ? std::move(bar) : nullptr;
}

ClassicQuestionBar::ClassicQuestionBar() = default;

ClassicQuestionBar::~ClassicQuestionBar() {
  // Before RemoveSelf(), so that the delegate doesn't come back here.
  weak_factory_.InvalidateWeakPtrs();
  if (infobar_) {
    std::exchange(infobar_, nullptr)->RemoveSelf();
  }
}
