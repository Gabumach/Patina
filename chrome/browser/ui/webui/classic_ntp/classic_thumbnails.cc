// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "chrome/browser/ui/webui/classic_ntp/classic_thumbnails.h"

#include <algorithm>
#include <array>
#include <memory>
#include <optional>
#include <utility>

#include "base/files/file_enumerator.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/memory/ref_counted_memory.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/bind_post_task.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "chrome/browser/history/history_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/grit/browser_resources.h"
#include "components/history/core/browser/history_types.h"
#include "components/keyed_service/core/service_access_type.h"
#include "components/viz/common/frame_sinks/copy_output_result.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/web_contents.h"
#include "crypto/sha2.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/gfx/codec/jpeg_codec.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/geometry/size_conversions.h"

namespace {

// Chrome 5: kThumbnailWidth and kThumbnailHeight in render_view.cc.
constexpr gfx::Size kThumbnailSize(212, 132);

// Chrome 5: kDelayForCaptureMs. Gives a page that just finished loading a
// moment to settle.
constexpr base::TimeDelta kDelayForCapture = base::Milliseconds(500);

// Chrome 5: ThumbnailScore::kThumbnailMaximumBoringness.
constexpr double kMaximumBoringness = 0.94;

// Chrome 5 threw a picture away when its page expired from history. We also
// keep no more than this many; they're around 5 to 10 KB each.
constexpr size_t kMaxFiles = 500;

const char kStoreKey[] = "classic_thumbnail_store";

// Chrome 5: CalculateBoringScore. How much of the picture is one and the same
// brightness, from 0 to 1. A blank page is 1.
double CalculateBoringScore(const SkBitmap& picture) {
  std::array<int, 256> histogram = {};
  for (int y = 0; y < picture.height(); ++y) {
    for (int x = 0; x < picture.width(); ++x) {
      const SkColor c = picture.getColor(x, y);
      // Green looks brightest to us and blue darkest, hence the weights.
      const int luma =
          (SkColorGetR(c) * 77 + SkColorGetG(c) * 150 + SkColorGetB(c) * 29) /
          256;
      ++histogram[luma];
    }
  }
  return static_cast<double>(*std::ranges::max_element(histogram)) /
         (picture.width() * picture.height());
}

// The functions from here to TrimFolder run on the store's file runner.

// Chrome 5 weighed boringness, age and scrolling against each other
// (ShouldReplaceThumbnailWith). We always take the newer picture, unless it's
// nearly blank and there is one already.
void SaveFiles(const std::vector<base::FilePath>& files,
               const SkBitmap& picture) {
  const bool boring = CalculateBoringScore(picture) > kMaximumBoringness;
  std::optional<std::vector<uint8_t>> jpeg =
      gfx::JPEGCodec::Encode(picture, /*quality=*/90);  // 90 as in Chrome 5.
  if (!jpeg) {
    return;
  }
  for (const base::FilePath& file : files) {
    if (!(boring && base::PathExists(file)) &&
        base::CreateDirectory(file.DirName())) {
      base::WriteFile(file, *jpeg);
    }
  }
}

scoped_refptr<base::RefCountedMemory> LoadFile(const base::FilePath& file) {
  std::optional<std::vector<uint8_t>> jpeg = base::ReadFileToBytes(file);
  if (!jpeg || jpeg->empty()) {
    return nullptr;
  }
  return base::MakeRefCounted<base::RefCountedBytes>(std::move(*jpeg));
}

void DeleteFiles(const std::vector<base::FilePath>& files) {
  for (const base::FilePath& file : files) {
    base::DeleteFile(file);
  }
}

// Only our own *.jpg, never the folder with whatever else may be in it.
void DeleteAllFiles(const base::FilePath& folder) {
  base::FileEnumerator files(folder, /*recursive=*/false,
                             base::FileEnumerator::FILES,
                             FILE_PATH_LITERAL("*.jpg"));
  for (base::FilePath file = files.Next(); !file.empty(); file = files.Next()) {
    base::DeleteFile(file);
  }
}

// Deletes the oldest pictures if there are more than kMaxFiles.
void TrimFolder(const base::FilePath& folder) {
  std::vector<std::pair<base::Time, base::FilePath>> found;
  base::FileEnumerator files(folder, /*recursive=*/false,
                             base::FileEnumerator::FILES,
                             FILE_PATH_LITERAL("*.jpg"));
  for (base::FilePath file = files.Next(); !file.empty(); file = files.Next()) {
    found.emplace_back(files.GetInfo().GetLastModifiedTime(), file);
  }
  if (found.size() <= kMaxFiles) {
    return;
  }
  std::ranges::sort(found);  // Oldest first.
  found.resize(found.size() - kMaxFiles);
  for (const auto& [time, file] : found) {
    base::DeleteFile(file);
  }
}

}  // namespace

////////////////////////////////////////////////////////////////////////////////
// ClassicThumbnailStore

ClassicThumbnailStore::ClassicThumbnailStore(Profile* profile)
    : profile_(profile),
      folder_(profile->GetPath().AppendASCII("Classic Thumbnails")),
      file_runner_(base::ThreadPool::CreateSequencedTaskRunner(
          {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
           base::TaskShutdownBehavior::BLOCK_SHUTDOWN})) {
  if (history::HistoryService* history = HistoryServiceFactory::GetForProfile(
          profile, ServiceAccessType::EXPLICIT_ACCESS)) {
    history_observation_.Observe(history);
  }
  file_runner_->PostTask(FROM_HERE, base::BindOnce(&TrimFolder, folder_));
}

ClassicThumbnailStore::~ClassicThumbnailStore() = default;

// static
ClassicThumbnailStore* ClassicThumbnailStore::Get(Profile* profile) {
  // Anything can be hung on a profile under a name; it's deleted with it.
  auto* store =
      static_cast<ClassicThumbnailStore*>(profile->GetUserData(kStoreKey));
  if (!store) {
    auto new_store = std::make_unique<ClassicThumbnailStore>(profile);
    store = new_store.get();
    profile->SetUserData(kStoreKey, std::move(new_store));
  }
  return store;
}

void ClassicThumbnailStore::SetPageThumbnail(const std::vector<GURL>& urls,
                                             const SkBitmap& picture) {
  // IMPLICIT_ACCESS gives null if the profile isn't allowed to keep history.
  history::HistoryService* history = HistoryServiceFactory::GetForProfile(
      profile_, ServiceAccessType::IMPLICIT_ACCESS);
  if (!history) {
    return;
  }
  // As in Chrome 5, a page that isn't in your history gets no picture. Without
  // this, a tab left open while you clear your history would save a new one.
  history->QueryUrlIds(
      urls,
      base::BindOnce(
          [](base::WeakPtr<ClassicThumbnailStore> store, std::vector<GURL> urls,
             SkBitmap picture, std::optional<std::vector<history::URLID>> ids) {
            if (!store || !ids) {
              return;
            }
            std::vector<base::FilePath> files;
            for (size_t i = 0; i < urls.size() && i < ids->size(); ++i) {
              if ((*ids)[i]) {  // 0: not in history.
                files.push_back(store->GetFile(urls[i]));
              }
            }
            if (!files.empty()) {
              store->file_runner_->PostTask(
                  FROM_HERE,
                  base::BindOnce(&SaveFiles, std::move(files), picture));
            }
          },
          weak_factory_.GetWeakPtr(), urls, picture),
      &history_tasks_);
}

void ClassicThumbnailStore::GetPageThumbnail(
    const GURL& url,
    content::URLDataSource::GotDataCallback callback) {
  // Runs LoadFile over there, then `callback` back here with what it returned.
  file_runner_->PostTaskAndReplyWithResult(
      FROM_HERE, base::BindOnce(&LoadFile, GetFile(url)), std::move(callback));
}

// You cleared your history, or part of it, or a page got too old for it (90
// days). Its picture goes as well.
void ClassicThumbnailStore::OnHistoryDeletions(
    history::HistoryService* history_service,
    const history::DeletionInfo& deletion_info) {
  if (deletion_info.IsAllHistory()) {
    file_runner_->PostTask(FROM_HERE, base::BindOnce(&DeleteAllFiles, folder_));
    return;
  }
  std::vector<base::FilePath> files;
  for (const history::URLRow& row : deletion_info.deleted_rows()) {
    files.push_back(GetFile(row.url()));
  }
  file_runner_->PostTask(FROM_HERE,
                         base::BindOnce(&DeleteFiles, std::move(files)));
}

void ClassicThumbnailStore::HistoryServiceBeingDeleted(
    history::HistoryService* history_service) {
  history_observation_.Reset();
}

// An address can be too long for a file name and have characters that Windows
// doesn't allow in one, so the name is the address's SHA-256 instead.
base::FilePath ClassicThumbnailStore::GetFile(const GURL& url) const {
  return folder_.AppendASCII(
      base::HexEncodeLower(crypto::SHA256HashString(url.spec())) + ".jpg");
}

////////////////////////////////////////////////////////////////////////////////
// ClassicThumbnailTabHelper

ClassicThumbnailTabHelper::ClassicThumbnailTabHelper(
    content::WebContents* web_contents)
    : content::WebContentsObserver(web_contents),
      content::WebContentsUserData<ClassicThumbnailTabHelper>(*web_contents) {
  // Make the store now, so that it hears about it when you clear your history.
  ClassicThumbnailStore::Get(
      Profile::FromBrowserContext(web_contents->GetBrowserContext()));
}

ClassicThumbnailTabHelper::~ClassicThumbnailTabHelper() = default;

// The tab went to another page: forget about the old one.
void ClassicThumbnailTabHelper::PrimaryPageChanged(content::Page& page) {
  timer_.Stop();
  wanted_ = false;
}

void ClassicThumbnailTabHelper::DidStopLoading() {
  wanted_ = true;
  timer_.Start(FROM_HERE, kDelayForCapture, this,
               &ClassicThumbnailTabHelper::Capture);
}

// A tab in the background isn't drawn, so there's nothing to copy yet. If one
// finished loading there, it gets its picture when you switch to it.
void ClassicThumbnailTabHelper::OnVisibilityChanged(
    content::Visibility visibility) {
  if (visibility == content::Visibility::VISIBLE && wanted_) {
    timer_.Start(FROM_HERE, kDelayForCapture, this,
                 &ClassicThumbnailTabHelper::Capture);
  }
}

void ClassicThumbnailTabHelper::Capture() {
  content::NavigationEntry* entry =
      web_contents()->GetController().GetLastCommittedEntry();
  content::RenderWidgetHostView* view =
      web_contents()->GetRenderWidgetHostView();
  if (!entry || entry->IsInitialEntry() ||
      entry->GetPageType() != content::PAGE_TYPE_NORMAL || !view ||
      !view->IsSurfaceAvailableForCopy() ||
      web_contents()->GetVisibility() != content::Visibility::VISIBLE) {
    return;
  }

  // Chrome 5: `src_rect` in CaptureThumbnail. The biggest part of the page with
  // the shape of the box: the middle of a wide window, or the top of a tall
  // one.
  const gfx::Size page_size = view->GetViewBounds().size();
  if (page_size.IsEmpty()) {
    return;
  }
  gfx::Rect source(page_size);
  const int fitting_width =
      page_size.height() * kThumbnailSize.width() / kThumbnailSize.height();
  if (page_size.width() > fitting_width) {
    source.set_x((page_size.width() - fitting_width) / 2);
    source.set_width(fitting_width);
  } else {
    source.set_height(page_size.width() * kThumbnailSize.height() /
                      kThumbnailSize.width());
  }
  if (source.IsEmpty()) {
    return;
  }

  // If you typed site.com and landed on www.site.com, history may list either,
  // so the picture is saved for both. Chrome 5: QueryRedirectsTo.
  std::vector<GURL> urls = entry->GetRedirectChain();
  if (!std::ranges::contains(urls, entry->GetURL())) {
    urls.push_back(entry->GetURL());
  }

  wanted_ = false;
  // Copies and shrinks the page on the graphics card and calls OnCaptured with
  // the result. On a display set to 150% the picture is 150% as big, so that
  // it's as sharp as the rest.
  view->CopyFromSurface(
      source,
      gfx::ScaleToCeiledSize(kThumbnailSize, view->GetDeviceScaleFactor()),
      base::Seconds(5),
      base::BindPostTaskToCurrentDefault(base::BindOnce(
          &ClassicThumbnailTabHelper::OnCaptured, weak_factory_.GetWeakPtr(),
          entry->GetUniqueID(), std::move(urls))));
}

void ClassicThumbnailTabHelper::OnCaptured(
    int page_id,
    std::vector<GURL> urls,
    const content::CopyFromSurfaceResult& result) {
  // Did the tab go somewhere else in the meantime? Then it may be a picture of
  // the wrong page.
  content::NavigationEntry* entry =
      web_contents()->GetController().GetLastCommittedEntry();
  if (!entry || entry->GetUniqueID() != page_id || !result.has_value() ||
      result->bitmap.drawsNothing()) {
    return;
  }
  ClassicThumbnailStore::Get(
      Profile::FromBrowserContext(web_contents()->GetBrowserContext()))
      ->SetPageThumbnail(urls, result->bitmap);
}

WEB_CONTENTS_USER_DATA_KEY_IMPL(ClassicThumbnailTabHelper);

////////////////////////////////////////////////////////////////////////////////
// ClassicThumbnailSource

ClassicThumbnailSource::ClassicThumbnailSource(Profile* profile)
    : profile_(profile) {}

ClassicThumbnailSource::~ClassicThumbnailSource() = default;

std::string ClassicThumbnailSource::GetSource() {
  return "thumb";  // chrome://thumb/
}

// Somebody wants chrome://thumb/https://site/.
void ClassicThumbnailSource::StartDataRequest(
    const GURL& url,
    const content::WebContents::Getter& wc_getter,
    GotDataCallback callback) {
  ClassicThumbnailStore::Get(profile_)->GetPageThumbnail(
      GURL(URLToRequestPath(url)),
      base::BindOnce(
          [](GotDataCallback callback,
             scoped_refptr<base::RefCountedMemory> picture) {
            if (!picture) {  // Chrome 5: IDR_DEFAULT_THUMBNAIL, the camera.
              picture =
                  ui::ResourceBundle::GetSharedInstance().LoadDataResourceBytes(
                      IDR_CLASSIC_NTP_IMAGES_DEFAULT_THUMBNAIL_PNG);
            }
            std::move(callback).Run(std::move(picture));
          },
          std::move(callback)));
}

// Ours are JPEGs and the camera is a PNG; the page looks at the data itself.
// Chrome 5 said PNG for everything too.
std::string ClassicThumbnailSource::GetMimeType(const GURL& url) {
  return "image/png";
}

// Or the page would go on showing an old picture after a new one was taken.
bool ClassicThumbnailSource::AllowCaching() {
  return false;
}
