// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/views/site_data/classic_cookie_window.h"

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/i18n/time_formatting.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/content_settings/cookie_settings_factory.h"
#include "chrome/browser/infobars/infobar_features.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/collected_cookies_infobar_delegate.h"
#include "chrome/browser/ui/views/controls/classic_tabs.h"
#include "chrome/browser/ui/views/site_data/page_specific_site_data_dialog_controller.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/grit/theme_resources.h"
#include "components/browsing_data/content/browsing_data_model.h"
#include "components/constrained_window/constrained_window_views.h"
#include "components/content_settings/browser/page_specific_content_settings.h"
#include "components/content_settings/core/browser/cookie_settings.h"
#include "components/content_settings/core/common/content_settings.h"
#include "components/infobars/content/content_infobar_manager.h"
#include "content/public/browser/web_contents.h"
#include "net/base/schemeful_site.h"
#include "net/cookies/canonical_cookie.h"
#include "net/cookies/cookie_util.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/models/tree_node_model.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/mojom/ui_base_types.mojom-shared.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/classic/classic_era.h"
#include "ui/classic/era_numbers.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/resources/grit/ui_resources.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/border.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/scroll_view.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/controls/tree/tree_view.h"
#include "ui/views/controls/tree/tree_view_controller.h"
#include "ui/views/layout/box_layout_view.h"
#include "ui/views/layout/table_layout.h"
#include "ui/views/widget/widget.h"
#include "ui/views/window/dialog_delegate.h"
#include "url/gurl.h"

namespace {

// Chrome 25: collected_cookies_views.cc, cookie_info_view.cc and
// layout_constants.h.
constexpr gfx::Size kTreeSize(400, 125);
constexpr int kMargin = 13;
constexpr int kSpacing = 8;
constexpr int kSmallSpacing = 4;
constexpr int kInfoInset = 3;
constexpr auto kNoticeInsets = gfx::Insets::VH(3, 8);
constexpr SkColor kLineColor = SK_ColorGRAY;
// Chrome 47.
constexpr SkColor kFlatLineColor = SkColorSetRGB(0xC8, 0xC8, 0xC8);
constexpr int kFlatLabelSpacing = 17;
constexpr auto kFlatPageInsets = gfx::Insets::VH(15, 20);

// What's in the tree: sites, below them kinds of data, below them the data.
struct CookieItem {
  // Of a site.
  std::optional<BrowsingDataModel::DataOwner> owner;
  std::optional<net::CanonicalCookie> cookie;
  // An index in GetIcons(). Without one it's a folder.
  std::optional<size_t> icon;
};
using CookieNode = ui::TreeNodeWithValue<CookieItem>;

class CookieTreeModel : public ui::TreeNodeModel<CookieNode> {
 public:
  using ui::TreeNodeModel<CookieNode>::TreeNodeModel;

  // ui::TreeModel:
  void GetIcons(std::vector<ui::ImageModel>* icons) override {
    for (int id : {IDR_CLASSIC_DEFAULT_FAVICON, IDR_CLASSIC_COOKIE,
                   IDR_CLASSIC_COOKIE_STORAGE}) {
      icons->push_back(ui::ImageModel::FromImageSkia(
          *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(id)));
    }
  }
  std::optional<size_t> GetIconIndex(ui::TreeModelNode* node) override {
    return AsNode(node)->value.icon;
  }
};

constexpr size_t kSiteIcon = 0;
constexpr size_t kCookieIcon = 1;
constexpr size_t kStorageIcon = 2;

// The folder for a kind of data. What Chrome 25 didn't know is with the file
// systems.
int GetFolder(BrowsingDataModel::StorageType type) {
  switch (type) {
    case BrowsingDataModel::StorageType::kCookie:
      return IDS_CLASSIC_COOKIES_COOKIES;
    case BrowsingDataModel::StorageType::kLocalStorage:
      return IDS_CLASSIC_COOKIES_LOCAL_STORAGE;
    case BrowsingDataModel::StorageType::kSessionStorage:
      return IDS_CLASSIC_COOKIES_SESSION_STORAGE;
    case BrowsingDataModel::StorageType::kQuotaStorage:
      return IDS_CLASSIC_COOKIES_INDEXED_DBS;
    default:
      return IDS_CLASSIC_COOKIES_FILE_SYSTEMS;
  }
}

std::unique_ptr<CookieTreeModel> MakeModel(const BrowsingDataModel* data) {
  auto root = std::make_unique<CookieNode>();
  std::map<std::string, CookieNode*> sites;
  std::map<std::pair<CookieNode*, int>, CookieNode*> folders;
  if (data) {
    for (const auto& entry : *data) {
      const std::string host = BrowsingDataModel::GetHost(*entry.data_owner);
      CookieNode*& site = sites[host];
      if (!site) {
        site = root->Add(std::make_unique<CookieNode>(
            base::UTF8ToUTF16(host),
            CookieItem{.owner = *entry.data_owner, .icon = kSiteIcon}));
      }
      const auto* const cookie =
          std::get_if<net::CanonicalCookie>(&*entry.data_key);
      for (const BrowsingDataModel::StorageType type :
           entry.data_details->storage_types) {
        const int folder_id = GetFolder(type);
        CookieNode*& folder = folders[{site, folder_id}];
        if (!folder) {
          folder = site->Add(std::make_unique<CookieNode>(
              l10n_util::GetStringUTF16(folder_id), CookieItem()));
        }
        folder->Add(
            cookie
                ? std::make_unique<CookieNode>(
                      base::UTF8ToUTF16(cookie->Name()),
                      CookieItem{.cookie = *cookie, .icon = kCookieIcon})
                : std::make_unique<CookieNode>(
                      base::UTF8ToUTF16(BrowsingDataModel::GetOriginForDataKey(
                                            *entry.data_key)
                                            .Serialize()),
                      CookieItem{.icon = kStorageIcon}));
      }
    }
  }
  return std::make_unique<CookieTreeModel>(std::move(root));
}

std::unique_ptr<views::Label> MakeLabel(int text_id) {
  auto label =
      std::make_unique<views::Label>(l10n_util::GetStringUTF16(text_id));
  label->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  return label;
}

SkColor GetLineColor() {
  return classic::Numbers().dialogs_are_flat ? kFlatLineColor : kLineColor;
}

// What's in a cookie. The texts can be selected.
class CookieInfoView : public views::View {
  METADATA_HEADER(CookieInfoView, views::View)

 public:
  CookieInfoView() {
    SetBorder(views::CreatePaddedBorder(
        views::CreateSolidBorder(1, GetLineColor()), gfx::Insets(kInfoInset)));
    auto* const layout =
        SetLayoutManager(std::make_unique<views::TableLayout>());
    layout
        ->AddColumn(views::LayoutAlignment::kEnd,
                    views::LayoutAlignment::kCenter,
                    views::TableLayout::kFixedSize,
                    views::TableLayout::ColumnSize::kUsePreferred, 0, 0)
        .AddPaddingColumn(views::TableLayout::kFixedSize, kSpacing)
        .AddColumn(views::LayoutAlignment::kStretch,
                   views::LayoutAlignment::kCenter, 1.0f,
                   views::TableLayout::ColumnSize::kFixed, 0, 0);
    for (size_t i = 0; i < kLabels.size(); ++i) {
      layout->AddRows(1, views::TableLayout::kFixedSize)
          .AddPaddingRow(views::TableLayout::kFixedSize, kSmallSpacing);
      const std::u16string name = l10n_util::GetStringUTF16(kLabels[i]);
      AddChildView(std::make_unique<views::Label>(name));
      auto* const field = AddChildView(std::make_unique<views::Textfield>());
      field->SetReadOnly(true);
      field->SetBorder(nullptr);
      field->SetBackgroundColor(SK_ColorTRANSPARENT);
      field->GetViewAccessibility().SetName(name);
      fields_[i] = field;
    }
    Show(std::nullopt);
  }

  void Show(const std::optional<net::CanonicalCookie>& cookie) {
    std::array<std::u16string, kLabels.size()> texts;
    if (cookie) {
      texts = {
          base::UTF8ToUTF16(cookie->Name()),
          base::UTF8ToUTF16(cookie->Value()),
          base::UTF8ToUTF16(cookie->Domain()),
          base::UTF8ToUTF16(cookie->Path()),
          l10n_util::GetStringUTF16(cookie->SecureAttribute()
                                        ? IDS_CLASSIC_COOKIES_SEND_FOR_SECURE
                                        : IDS_CLASSIC_COOKIES_SEND_FOR_ANY),
          base::TimeFormatFriendlyDateAndTime(cookie->CreationDate()),
          cookie->IsPersistent()
              ? base::TimeFormatFriendlyDateAndTime(cookie->ExpiryDate())
              : l10n_util::GetStringUTF16(IDS_CLASSIC_COOKIES_EXPIRES_SESSION)};
    } else {
      texts.fill(l10n_util::GetStringUTF16(IDS_CLASSIC_COOKIES_NONE_SELECTED));
    }
    for (size_t i = 0; i < texts.size(); ++i) {
      fields_[i]->SetText(texts[i]);
      fields_[i]->SetEnabled(cookie.has_value());
    }
  }

 private:
  static constexpr auto kLabels = std::to_array<int>(
      {IDS_CLASSIC_COOKIES_NAME, IDS_CLASSIC_COOKIES_CONTENT,
       IDS_CLASSIC_COOKIES_DOMAIN, IDS_CLASSIC_COOKIES_PATH,
       IDS_CLASSIC_COOKIES_SEND_FOR, IDS_CLASSIC_COOKIES_CREATED,
       IDS_CLASSIC_COOKIES_EXPIRES});
  std::array<raw_ptr<views::Textfield>, kLabels.size()> fields_;
};

BEGIN_METADATA(CookieInfoView)
END_METADATA

class CookieWindowView : public views::BoxLayoutView,
                         public views::TreeViewController {
  METADATA_HEADER(CookieWindowView, views::BoxLayoutView)

 public:
  explicit CookieWindowView(content::WebContents* web_contents)
      : web_contents_(web_contents->GetWeakPtr()),
        cookie_settings_(CookieSettingsFactory::GetForProfile(
            Profile::FromBrowserContext(web_contents->GetBrowserContext()))) {
    SetOrientation(views::BoxLayout::Orientation::kVertical);
    SetCrossAxisAlignment(views::BoxLayout::CrossAxisAlignment::kStretch);
    SetBetweenChildSpacing(kSpacing);

    const bool can_remove = classic::Numbers().cookie_window_style >= 47;
    std::vector<int> allowed_buttons = {IDS_CLASSIC_COOKIES_BLOCK};
    if (can_remove) {
      allowed_buttons.push_back(IDS_CLASSIC_COOKIES_REMOVE);
    }
    auto tabs = std::make_unique<ClassicTabs>(base::BindRepeating(
        &CookieWindowView::OnTabSelected, base::Unretained(this)));
    tabs->AddPage(l10n_util::GetStringUTF16(IDS_CLASSIC_COOKIES_ALLOWED_TAB),
                  MakePage(allowed_, GetData(/*blocked=*/false),
                           IDS_CLASSIC_COOKIES_ALLOWED_LABEL, allowed_buttons));
    tabs->AddPage(l10n_util::GetStringUTF16(IDS_CLASSIC_COOKIES_BLOCKED_TAB),
                  MakePage(blocked_, GetData(/*blocked=*/true),
                           cookie_settings_->ShouldBlockThirdPartyCookies()
                               ? IDS_CLASSIC_COOKIES_BLOCKED_THIRD_PARTY_LABEL
                               : IDS_CLASSIC_COOKIES_BLOCKED_LABEL,
                           {IDS_CLASSIC_COOKIES_ALLOW,
                            IDS_CLASSIC_COOKIES_SESSION_ONLY}));
    tabs_ = AddChildView(std::move(tabs));
    SetFlexForView(tabs_, 1);
    info_ = AddChildView(std::make_unique<CookieInfoView>());

    notice_ = AddChildView(std::make_unique<views::BoxLayoutView>());
    notice_->SetBorder(views::CreateSolidBorder(1, GetLineColor()));
    notice_->SetInsideBorderInsets(kNoticeInsets);
    notice_->SetBetweenChildSpacing(kSpacing);
    notice_->AddChildView(
        std::make_unique<views::ImageView>(ui::ImageModel::FromImageSkia(
            *ui::ResourceBundle::GetSharedInstance().GetImageSkiaNamed(
                IDR_CLASSIC_INFO_SMALL))));
    notice_text_ = notice_->AddChildView(std::make_unique<views::Label>());
    notice_->SetVisible(false);

    tabs_->Select(0);
  }
  ~CookieWindowView() override {
    for (Page* page : {&allowed_, &blocked_}) {
      page->tree->SetController(nullptr);
      page->tree->SetModel(nullptr);
    }
  }

  views::View* GetSelectedTab() { return tabs_->GetSelectedTab(); }
  bool has_changed() const { return has_changed_; }

  // views::TreeViewController:
  void OnTreeViewSelectionChanged(views::TreeView* tree) override { Update(); }

 private:
  struct Page {
    std::unique_ptr<CookieTreeModel> model;
    raw_ptr<views::TreeView> tree = nullptr;
    std::vector<raw_ptr<views::MdTextButton>> buttons;
  };

  BrowsingDataModel* GetData(bool blocked) {
    auto* const settings =
        web_contents_
            ? content_settings::PageSpecificContentSettings::GetForFrame(
                  web_contents_->GetPrimaryMainFrame())
            : nullptr;
    if (!settings) {
      return nullptr;
    }
    return blocked ? settings->blocked_browsing_data_model()
                   : settings->allowed_browsing_data_model();
  }

  std::unique_ptr<views::View> MakePage(Page& page,
                                        const BrowsingDataModel* data,
                                        int label_id,
                                        const std::vector<int>& button_ids) {
    const bool is_flat = classic::Numbers().dialogs_are_flat;
    auto view = std::make_unique<views::BoxLayoutView>();
    view->SetOrientation(views::BoxLayout::Orientation::kVertical);
    view->SetCrossAxisAlignment(views::BoxLayout::CrossAxisAlignment::kStretch);
    view->SetInsideBorderInsets(is_flat ? kFlatPageInsets
                                        : gfx::Insets(kMargin));
    view->SetBetweenChildSpacing(kSpacing);

    auto label = MakeLabel(label_id);
    label->SetMultiLine(true);
    label->SetMaximumWidth(kTreeSize.width());
    if (is_flat) {
      label->SetBorder(views::CreateEmptyBorder(
          gfx::Insets::TLBR(0, 0, kFlatLabelSpacing - kSpacing, 0)));
    }
    view->AddChildView(std::move(label));

    page.model = MakeModel(data);
    auto tree = std::make_unique<views::TreeView>();
    tree->GetViewAccessibility().SetName(l10n_util::GetStringUTF16(label_id));
    tree->SetRootShown(false);
    tree->SetEditable(false);
    tree->set_auto_expand_children(true);
    tree->SetModel(page.model.get());
    tree->SetController(this);
    page.tree = tree.get();
    auto* const scroll = view->AddChildView(
        views::TreeView::CreateScrollViewWithTree(std::move(tree)));
    scroll->SetPreferredSize(kTreeSize);
    view->SetFlexForView(scroll, 1);

    auto* const row =
        view->AddChildView(std::make_unique<views::BoxLayoutView>());
    row->SetBetweenChildSpacing(kSpacing);
    for (const int id : button_ids) {
      page.buttons.push_back(
          row->AddChildView(std::make_unique<views::MdTextButton>(
              base::BindRepeating(&CookieWindowView::OnButton,
                                  base::Unretained(this), id),
              l10n_util::GetStringUTF16(id))));
    }
    return view;
  }

  // While the window is still being made, there's no `tabs_` yet.
  Page* GetPage() {
    return tabs_ ? (tabs_->selected() == 0 ? &allowed_ : &blocked_) : nullptr;
  }
  CookieNode* GetSelectedNode(Page& page) {
    return static_cast<CookieNode*>(page.tree->GetSelectedNode());
  }

  void OnTabSelected(size_t tab) { Update(); }

  void Update() {
    Page* const page = GetPage();
    if (!page || !info_) {
      return;
    }
    const CookieNode* const node = GetSelectedNode(*page);
    for (views::MdTextButton* const button : page->buttons) {
      button->SetEnabled(node && node->value.owner &&
                         GetUrl(*node->value.owner).SchemeIsHTTPOrHTTPS());
    }
    info_->Show(node ? node->value.cookie : std::nullopt);
  }

  GURL GetUrl(const BrowsingDataModel::DataOwner& owner) const {
    if (const auto* const origin = std::get_if<url::Origin>(&owner)) {
      return origin->GetURL();
    }
    return net::cookie_util::CookieOriginToURL(
        std::get<std::string>(owner),
        web_contents_ &&
            web_contents_->GetVisibleURL().SchemeIsCryptographic());
  }

  void OnButton(int id) {
    Page* const page = GetPage();
    CookieNode* const node = page ? GetSelectedNode(*page) : nullptr;
    if (!node || !node->value.owner || !web_contents_) {
      return;
    }
    has_changed_ = true;
    if (id == IDS_CLASSIC_COOKIES_REMOVE) {
      Remove(*page, node);
      return;
    }
    const GURL url = GetUrl(*node->value.owner);
    ContentSetting setting = CONTENT_SETTING_ALLOW;
    int text_id = IDS_CLASSIC_COOKIES_ALLOW_CREATED;
    if (id == IDS_CLASSIC_COOKIES_BLOCK) {
      setting = CONTENT_SETTING_BLOCK;
      text_id = IDS_CLASSIC_COOKIES_BLOCK_CREATED;
    } else if (id == IDS_CLASSIC_COOKIES_SESSION_ONLY) {
      setting = CONTENT_SETTING_SESSION_ONLY;
      text_id = IDS_CLASSIC_COOKIES_SESSION_CREATED;
    }
    cookie_settings_->ResetCookieSetting(url);
    cookie_settings_->SetCookieSetting(url, setting);
    notice_text_->SetText(
        l10n_util::GetStringFUTF16(text_id, node->GetTitle()));
    notice_->SetVisible(true);
    InvalidateLayout();
  }

  void Remove(Page& page, CookieNode* node) {
    // Like today's window does it.
    const BrowsingDataModel::DataOwner owner = *node->value.owner;
    const net::SchemefulSite site(GetUrl(owner));
    for (const bool blocked : {false, true}) {
      if (BrowsingDataModel* const data = GetData(blocked)) {
        data->RemoveBrowsingData(owner, base::DoNothing());
        data->RemovePartitionedBrowsingData(owner, site, base::DoNothing());
      }
    }
    page.model->Remove(page.model->GetRoot(), node);
    Update();
  }

  const base::WeakPtr<content::WebContents> web_contents_;
  const scoped_refptr<content_settings::CookieSettings> cookie_settings_;
  Page allowed_;
  Page blocked_;
  raw_ptr<ClassicTabs> tabs_ = nullptr;
  raw_ptr<CookieInfoView> info_ = nullptr;
  raw_ptr<views::BoxLayoutView> notice_ = nullptr;
  raw_ptr<views::Label> notice_text_ = nullptr;
  bool has_changed_ = false;
};

BEGIN_METADATA(CookieWindowView)
END_METADATA

}  // namespace

// Not in a namespace, for WidgetDelegate's list of friends.
class ClassicCookieWindow : public views::DialogDelegate {
 public:
  explicit ClassicCookieWindow(content::WebContents* web_contents)
      : web_contents_(web_contents->GetWeakPtr()) {
    SetOwnedByWidget(OwnedByWidgetPassKey());
    SetModalType(ui::mojom::ModalType::kChild);
    SetTitle(IDS_CLASSIC_COOKIES_TITLE);
    set_margins(classic::Numbers().dialogs_are_flat
                    ? gfx::Insets::TLBR(14, 0, 4, 0)
                    : gfx::Insets(kMargin));
    SetButtons(static_cast<int>(ui::mojom::DialogButton::kCancel));
    SetButtonLabel(ui::mojom::DialogButton::kCancel,
                   l10n_util::GetStringUTF16(IDS_CLASSIC_PAGE_INFO_CLOSE));
    const auto closed = [](ClassicCookieWindow* window) { window->OnClosed(); };
    SetCancelCallback(base::BindOnce(closed, base::Unretained(this)));
    SetCloseCallback(base::BindOnce(closed, base::Unretained(this)));
    auto view = std::make_unique<CookieWindowView>(web_contents);
    SetInitiallyFocusedView(view->GetSelectedTab());
    view_ = SetContentsView(std::move(view));
  }

  // views::DialogDelegate:
  void WindowClosing() override {
    view_ = nullptr;
    views::DialogDelegate::WindowClosing();
  }

 private:
  // See OnDialogExplicitlyClosed() of today's window.
  void OnClosed() {
    if (!web_contents_ || web_contents_->IsBeingDestroyed()) {
      return;
    }
    if (view_ && view_->has_changed()) {
      if (infobars::IsInfoBarMigrated(
              infobars::InfoBarDelegate::COLLECTED_COOKIES_INFOBAR_DELEGATE)) {
        PageSpecificSiteDataDialogController::ShowCollectedCookiesInfoBar(
            web_contents_.get());
      } else {
        CollectedCookiesInfoBarDelegate::Create(
            infobars::ContentInfoBarManager::FromWebContents(
                web_contents_.get()));
      }
    }
    // So that it can be opened again.
    web_contents_->RemoveUserData(
        PageSpecificSiteDataDialogController::UserDataKey());
  }

  const base::WeakPtr<content::WebContents> web_contents_;
  raw_ptr<CookieWindowView> view_ = nullptr;
};

views::Widget* MaybeShowClassicCookieWindow(
    content::WebContents* web_contents) {
  if (!classic::Numbers().cookie_window_style) {
    return nullptr;
  }
  return constrained_window::ShowWebModalDialogViews(
      new ClassicCookieWindow(web_contents), web_contents);
}
