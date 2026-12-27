// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_WEBUI_CLASSIC_NTP_CLASSIC_THUMBNAILS_H_
#define CHROME_BROWSER_UI_WEBUI_CLASSIC_NTP_CLASSIC_THUMBNAILS_H_

#include <string>
#include <vector>

#include "base/files/file_path.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/supports_user_data.h"
#include "base/task/cancelable_task_tracker.h"
#include "base/timer/timer.h"
#include "components/history/core/browser/history_service.h"
#include "components/history/core/browser/history_service_observer.h"
#include "content/public/browser/render_widget_host_view.h"
#include "content/public/browser/url_data_source.h"
#include "content/public/browser/web_contents_observer.h"
#include "content/public/browser/web_contents_user_data.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "url/gurl.h"

class Profile;

// Chrome 5's pictures of the sites on the new tab page. Three parts:
//
//   ClassicThumbnailTabHelper  one per tab: takes a picture of each page
//             |
//             v
//   ClassicThumbnailStore      one per profile: keeps them on the disk
//             |
//             v
//   ClassicThumbnailSource     chrome://thumb/<address>: shows them to the page

// Chrome 5: ThumbnailStore (browser/thumbnail_store.h). The pictures are small
// JPEGs in the profile's "Classic Thumbnails" folder.
class ClassicThumbnailStore : public base::SupportsUserData::Data,
                              public history::HistoryServiceObserver {
 public:
  explicit ClassicThumbnailStore(Profile* profile);
  ClassicThumbnailStore(const ClassicThumbnailStore&) = delete;
  ClassicThumbnailStore& operator=(const ClassicThumbnailStore&) = delete;
  ~ClassicThumbnailStore() override;

  // The profile's store; made the first time somebody asks.
  static ClassicThumbnailStore* Get(Profile* profile);

  // Saves `picture` for every address in `urls` that's in your history.
  void SetPageThumbnail(const std::vector<GURL>& urls, const SkBitmap& picture);

  // Runs `callback` with the JPEG, or with null if there's no picture.
  void GetPageThumbnail(const GURL& url,
                        content::URLDataSource::GotDataCallback callback);

  // history::HistoryServiceObserver:
  void OnHistoryDeletions(history::HistoryService* history_service,
                          const history::DeletionInfo& deletion_info) override;
  void HistoryServiceBeingDeleted(
      history::HistoryService* history_service) override;

 private:
  base::FilePath GetFile(const GURL& url) const;

  const raw_ptr<Profile> profile_;
  const base::FilePath folder_;

  // Reading and writing files is slow, so it may not happen on the main thread
  // (the window would stutter). This runs it elsewhere, one job at a time.
  const scoped_refptr<base::SequencedTaskRunner> file_runner_;

  base::CancelableTaskTracker history_tasks_;
  base::ScopedObservation<history::HistoryService,
                          history::HistoryServiceObserver>
      history_observation_{this};
  base::WeakPtrFactory<ClassicThumbnailStore> weak_factory_{this};
};

// Chrome 5: RenderView::CaptureThumbnail (renderer/render_view.cc). There the
// page's own process drew the page again, small. 156 can copy it off the
// screen, already drawn, from the browser's side.
class ClassicThumbnailTabHelper
    : public content::WebContentsObserver,
      public content::WebContentsUserData<ClassicThumbnailTabHelper> {
 public:
  ~ClassicThumbnailTabHelper() override;

  // content::WebContentsObserver:
  void PrimaryPageChanged(content::Page& page) override;
  void DidStopLoading() override;
  void OnVisibilityChanged(content::Visibility visibility) override;

 private:
  friend class content::WebContentsUserData<ClassicThumbnailTabHelper>;
  explicit ClassicThumbnailTabHelper(content::WebContents* web_contents);

  void Capture();
  void OnCaptured(int page_id,
                  std::vector<GURL> urls,
                  const content::CopyFromSurfaceResult& result);

  // Whether this page still needs its picture taken.
  bool wanted_ = false;
  base::OneShotTimer timer_;
  base::WeakPtrFactory<ClassicThumbnailTabHelper> weak_factory_{this};

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

// Chrome 5: DOMUIThumbnailSource (browser/dom_ui/dom_ui_thumbnail_source.h).
class ClassicThumbnailSource : public content::URLDataSource {
 public:
  explicit ClassicThumbnailSource(Profile* profile);
  ~ClassicThumbnailSource() override;

  // content::URLDataSource:
  std::string GetSource() override;
  void StartDataRequest(const GURL& url,
                        const content::WebContents::Getter& wc_getter,
                        GotDataCallback callback) override;
  std::string GetMimeType(const GURL& url) override;
  bool AllowCaching() override;

 private:
  const raw_ptr<Profile> profile_;
};

#endif  // CHROME_BROWSER_UI_WEBUI_CLASSIC_NTP_CLASSIC_THUMBNAILS_H_
