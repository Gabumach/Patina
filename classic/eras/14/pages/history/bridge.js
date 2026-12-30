// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The browser's half of Chromium's own chrome://history does the work.
var pageHandler = import(
    'chrome://resources/cr_components/history/history.mojom-webui.js')
    .then(function(history) {
      var handler = history.PageHandler.getRemote();
      var page = new history.PageCallbackRouter();
      handler.setPage(page.$.bindNewPipeAndPassRemote());
      page.onHistoryDeleted.addListener(function() {
        if (!deleting)
          historyDeleted();
      });
      return handler;
    });

// Deleting needs the exact times of all visits: {url: [times]}.
var visitTimes = {};
var deleting = false;

function query(term, max, more, answer) {
  pageHandler.then(function(handler) {
    return more ? handler.queryHistoryContinuation() :
                  handler.queryHistory(term, max, null, true, false);
  }).then(function(response) {
    var results = response.results;
    results.value.forEach(function(entry) {
      var times = visitTimes[entry.url] || (visitTimes[entry.url] = []);
      var all = entry.allTimestamps;
      (all instanceof Map ? Array.from(all.values()) : Object.values(all))
          .forEach(function(some) { times.push.apply(times, some); });
    });
    answer(results.info || {term: term, finished: true}, results.value);
  });
}

// Removes the visits of these addresses on one day. Chrome 5's page waits for
// historyDeleted() to show the list again.
function removeOnDay(day, urls, tell) {
  var items = urls.map(function(url) {
    return {
      url: url,
      timestamps: (visitTimes[url] || []).filter(function(time) {
        return new Date(time).toDateString() == day.toDateString();
      })
    };
  }).filter(function(item) { return item.timestamps.length; });
  deleting = true;
  pageHandler.then(function(handler) {
    return handler.removeVisits(items);
  }).then(function() {
    deleting = false;
    deleteComplete();
    if (tell && !deleteQueue.length)
      historyDeleted();
  }, function() {
    deleting = false;
    deleteFailed();
  });
}

function clearBrowsingData() {
  pageHandler.then(function(handler) {
    handler.openClearBrowsingDataDialog();
  });
}

// "12:09 PM": today there is a narrow space in it.
function plainTimes(results) {
  results.forEach(function(result) {
    result.dateTimeOfDay = result.dateTimeOfDay.replace('\u202f', ' ');
  });
}

classic.on({
  getHistory: function(depth) {
    query('', 150, depth != '0', answer);
  },
  searchHistory: function(term, depth) {
    query(term, 150, depth != '0', answer);
  },
  removeURLsOnOneDay: function(seconds) {
    removeOnDay(new Date(seconds * 1000), [].slice.call(arguments, 1), true);
  },
  clearBrowsingData: clearBrowsingData,
  setIsLoading: function() {},
});

function answer(info, results) {
  // Chrome 5 counted in seconds.
  results.forEach(function(result) { result.time /= 1000; });
  plainTimes(results);
  historyResult(info, results);
}
