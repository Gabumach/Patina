// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var INTERRUPTED = true;
function templateText(name) {
  return loadTimeData.valueExists(name) ? loadTimeData.getString(name) : '';
}

// What chrome.downloads says, in the words of the old page. chrome.downloads
// tells when a download starts, ends or disappears, but not how far it is, so
// the page asks twice a second while something is loading.
var searchTerm = '';
var lastSeen = {};  // {id: {time, bytes, speed}}
var timer = 0;

function size(bytes) {
  var units = ['B', 'kB', 'MB', 'GB', 'TB'];
  var unit = 0;
  while (bytes >= 1024 && unit < units.length - 1) {
    bytes /= 1024;
    unit++;
  }
  return (unit && bytes < 100 ? bytes.toFixed(1) : Math.floor(bytes)) + ' ' +
      units[unit];
}

function timeLeft(seconds) {
  var amount = Math.max(1, Math.round(seconds));
  var unit = 'sec';
  if (amount >= 86400) {
    amount = Math.round(amount / 86400);
    unit = 'day';
  } else if (amount >= 3600) {
    amount = Math.round(amount / 3600);
    unit = 'hour';
  } else if (amount >= 60) {
    amount = Math.round(amount / 60);
    unit = 'min';
  }
  return amount + ' ' + unit + (amount == 1 ? '' : 's') + ' left';
}

function status(item) {
  var now = Date.now();
  var last = lastSeen[item.id];
  var speed = last ? last.speed : 0;
  if (!last || now - last.time > 400) {
    if (last) {
      var current = (item.bytesReceived - last.bytes) / (now - last.time) * 1000;
      speed = speed ? speed * 0.7 + current * 0.3 : current;
    }
    lastSeen[item.id] = {time: now, bytes: item.bytesReceived, speed: speed};
  }
  var text = size(speed) + '/s - ' + size(item.bytesReceived);
  if (item.totalBytes > 0) {
    text += ' of ' + size(item.totalBytes);
    if (speed > 0)
      text += ', ' + timeLeft((item.totalBytes - item.bytesReceived) / speed);
  }
  return text;
}

function state(item) {
  if (item.state == 'in_progress') {
    if (!SAFE_DANGER[item.danger])
      return 'DANGEROUS';
    return item.paused ? 'PAUSED' : 'IN_PROGRESS';
  }
  if (item.state == 'complete')
    return 'COMPLETE';
  return item.error == 'USER_CANCELED' || !INTERRUPTED ? 'CANCELLED' :
                                                         'INTERRUPTED';
}

function since(date) {
  var day = new Date();
  if (date.toDateString() == day.toDateString())
    return T('Today');
  day.setDate(day.getDate() - 1);
  return date.toDateString() == day.toDateString() ? T('Yesterday') : '';
}

function oldItem(item) {
  var date = new Date(item.startTime);
  var name = item.filename || item.finalUrl.replace(/[?#].*/, '');
  return {
    id: item.id,
    started: Math.floor(date.getTime() / 1000),
    since_string: since(date),
    date_string: date.toLocaleDateString(
        'en-US', {month: 'short', day: 'numeric', year: 'numeric'}),
    file_path: item.filename,
    file_url: 'file:///' + encodeURI(item.filename.replace(/\\/g, '/'))
                               .replace(/#/g, '%23').replace(/\?/g, '%3F'),
    file_name: name.replace(/.*[\\/]/, ''),
    url: item.finalUrl || item.url,
    otr: item.incognito,
    total: item.totalBytes,
    received: item.bytesReceived,
    percent: item.totalBytes > 0 ?
        Math.floor(item.bytesReceived * 100 / item.totalBytes) : -1,
    file_externally_removed: item.state == 'complete' && !item.exists,
    state: state(item),
    danger_type: DANGER[item.danger] || 'DANGEROUS_CONTENT',
    can_keep: !BLOCKED_DANGER[item.danger],
    progress_status_text: item.state == 'in_progress' ? status(item) : '',
    last_reason_text: templateText('error_' + item.error) ||
        templateText('error_OTHER'),
  };
}

var SAFE_DANGER = {
  safe: true,
  accepted: true,
  allowlistedByPolicy: true,
  deepScannedSafe: true,
};

var BLOCKED_DANGER = {
  blockedTooLarge: true,
  sensitiveContentBlock: true,
};

var DANGER = {
  file: 'DANGEROUS_FILE',
  url: 'DANGEROUS_URL',
  host: 'DANGEROUS_URL',
  content: 'DANGEROUS_CONTENT',
  uncommon: 'UNCOMMON_CONTENT',
  unwanted: 'POTENTIALLY_UNWANTED',
  passwordProtected: 'PASSWORD_PROTECTED',
  blockedTooLarge: 'BLOCKED_TOO_LARGE',
  sensitiveContentWarning: 'SENSITIVE_CONTENT_WARNING',
  sensitiveContentBlock: 'SENSITIVE_CONTENT_BLOCK',
  deepScannedFailed: 'DEEP_SCANNED_FAILED',
  deepScannedOpenedDangerous: 'DEEP_SCANNED_OPENED_DANGEROUS',
  promptForScanning: 'PROMPT_FOR_SCANNING',
  promptForLocalPasswordScanning: 'PROMPT_FOR_LOCAL_PASSWORD_SCANNING',
  accountCompromise: 'ACCOUNT_COMPROMISE',
  asyncScanning: 'ASYNC_SCANNING',
  asyncLocalPasswordScanning: 'ASYNC_LOCAL_PASSWORD_SCANNING',
};

function ask(answer) {
  chrome.downloads.search({
    query: searchTerm ? searchTerm.split(/\s+/) : [],
    orderBy: ['-startTime'],
    limit: 150,
  }, function(items) {
    clearTimeout(timer);
    if (items.some(function(item) { return item.state == 'in_progress'; }))
      timer = setTimeout(ask, 500, downloadUpdated);
    answer(items.map(oldItem));
  });
}

function showAll() {
  ask(downloadsList);
}

chrome.downloads.onCreated.addListener(showAll);
chrome.downloads.onErased.addListener(showAll);
chrome.downloads.onChanged.addListener(function() { ask(downloadUpdated); });

function done() {
  // An error here is something like "the file is gone": nothing to do.
  if (chrome.runtime && chrome.runtime.lastError)
    console.warn(chrome.runtime.lastError.message);
}

classic.on({
  getDownloads: function(term) {
    searchTerm = term.trim();
    showAll();
  },
  openFile: function(id) { chrome.downloads.open(Number(id), done); },
  show: function(id) { chrome.downloads.show(Number(id)); },
  remove: function(id) { chrome.downloads.erase({id: Number(id)}, done); },
  cancel: function(id) { chrome.downloads.cancel(Number(id), done); },
  togglepause: function(id) {
    chrome.downloads.search({id: Number(id)}, function(items) {
      if (items[0] && items[0].paused)
        chrome.downloads.resume(Number(id), done);
      else
        chrome.downloads.pause(Number(id), done);
    });
  },
  // Today's Chrome asks once more.
  saveDangerous: function(id) {
    chrome.downloads.acceptDanger(Number(id), done);
  },
  discardDangerous: function(id) {
    chrome.downloads.cancel(Number(id), function() {
      done();
      chrome.downloads.erase({id: Number(id)}, done);
    });
  },
  clearAll: function() {
    chrome.downloads.erase({state: 'complete'}, function() {
      chrome.downloads.erase({state: 'interrupted'}, showAll);
    });
  },
  openDownloadsFolder: function() { chrome.downloads.showDefaultFolder(); },
  onPageLoaded: function() {},
  drag: function() {},  // No way to do it from a page today.
});
