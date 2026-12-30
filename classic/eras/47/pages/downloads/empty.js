// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Chrome 47 says when there's nothing, and has no title above the list.
(function() {
  function show(downloads) {
    var search = downloads.searchText_;
    var isEmpty = !Object.keys(downloads.downloads_).length;
    downloads.summary_.textContent =
        search ? loadTimeData.getStringF('searchresultsfor', search) : '';
    $('no-downloads-or-results').textContent = !isEmpty ? '' :
        search ? T('No search results found.') : T('No downloads found.');
    $('no-downloads-or-results').hidden = !isEmpty;
    downloads.node_.hidden = isEmpty;
    $('clear-all').hidden = isEmpty || !!search;
  }

  Downloads.prototype.updateSummary = function() { show(this); };
  var updated = Downloads.prototype.updated;
  Downloads.prototype.updated = function(download) {
    updated.call(this, download);
    show(this);
  };
})();
