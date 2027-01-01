// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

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
  file: T('This type of file can harm your computer.'),
  url: T('This file is dangerous, so $brand{short} has blocked it.'),
  host: T('This file is dangerous, so $brand{short} has blocked it.'),
  content: T('This file appears malicious.'),
  uncommon: T('This file is not commonly downloaded and may be dangerous.'),
  unwanted: T('This file may be unwanted or unsafe.'),
  passwordProtected: T('This file is password protected and could not be scanned.'),
  blockedTooLarge: T('This file is too large to be scanned.'),
  sensitiveContentWarning: T('This file may contain sensitive content.'),
  sensitiveContentBlock: T('This file is blocked because it contains sensitive content.'),
  deepScannedFailed: T('Security scan failed for this file.'),
  deepScannedOpenedDangerous: T('This file was opened before scanning finished and may be dangerous.'),
  promptForScanning: T('This file may be dangerous. You can scan it in modern Downloads or keep it anyway.'),
  promptForLocalPasswordScanning: T('This file is password protected. Open modern Downloads to scan it or keep it anyway.'),
  accountCompromise: T('This file may pose a risk to your account.'),
  asyncScanning: T('Scanning this file for safety...'),
  asyncLocalPasswordScanning: T('Scanning password-protected file...'),
};
var copiedId = -1;
var copiedUntil = 0;
var term = '';
var lastSeen = {};  // {id: {time, bytes, speed}}
var timer = 0;
var rows = {};  // {id: {element, data as text}}
var icons = {};

function clearAll() {
  chrome.downloads.erase({state: 'complete'}, function() {
    chrome.downloads.erase({state: 'interrupted'}, refresh);
  });
}

var more = md.iconButton('more', T('More actions'), function() {
  md.menu(more, [
    [T('Clear all'), clearAll],
    [T('Open downloads folder'), function() {
      chrome.downloads.showDefaultFolder();
    }],
  ]);
});
md.toolbar({
  title: T('Downloads'),
  search: T('Search downloads'),
  onsearch: function(text) {
    term = text;
    refresh();
  },
  right: [more],
});
var list = md.main.appendChild(md.make('div'));
list.id = 'list';

function size(bytes) {
  var units = ['B', 'KB', 'MB', 'GB', 'TB'];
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
  [[86400, 'day'], [3600, 'hour'], [60, 'min']].some(function(step) {
    if (amount < step[0])
      return false;
    amount = Math.round(amount / step[0]);
    unit = step[1];
    return true;
  });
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
  var text = item.paused ? '' : size(speed) + '/s - ';
  text += size(item.bytesReceived);
  if (item.totalBytes > 0)
    text += ' of ' + size(item.totalBytes);
  if (item.paused)
    return text + ', Paused';
  if (item.totalBytes > 0 && speed > 0)
    text += ', ' + timeLeft((item.totalBytes - item.bytesReceived) / speed);
  return text;
}

function row(item) {
  var going = item.state == 'in_progress';
  var dangerous = going && !SAFE_DANGER[item.danger];
  var gone = item.state == 'interrupted' ||
      item.state == 'complete' && !item.exists;
  var url = item.finalUrl || item.url;
  var name = (item.filename || url.replace(/[?#].*/, '')).replace(/.*[\\/]/, '');

  var box = md.make('div', 'item' + (gone ? ' gone' : '') +
      (dangerous ? ' dangerous' : ''));
  if (dangerous) {
    box.appendChild(md.icon('warning'));
  } else {
    var image = box.appendChild(md.make('img'));
    image.alt = '';
    var key = item.id + item.state;
    if (icons[key]) {
      image.src = icons[key];
    } else {
      chrome.downloads.getFileIcon(item.id, {size: 32}, function(icon) {
        md.quiet();
        if (icon)
          image.src = icons[key] = icon;
      });
    }
  }

  var details = box.appendChild(md.make('div', 'details'));
  var title = details.appendChild(md.make('span', 'name', name));
  if (item.state == 'complete' && !gone) {
    title.tabIndex = 0;
    title.setAttribute('role', 'link');
    title.onclick = function() { chrome.downloads.open(item.id, md.quiet); };
    title.onkeydown = function(e) {
      if (e.key == 'Enter')
        title.click();
    };
  }
  if (gone) {
    details.appendChild(md.make('span', 'tag',
        item.state == 'complete' ? T('Removed') :
        item.error == 'USER_CANCELED' ? T('Canceled') : T('Failed')));
  }
  var link = details.appendChild(md.make('a', 'url', url));
  link.href = url;
  link.target = '_blank';

  var controls = md.make('div', 'controls');
  function control(text, action, className) {
    controls.appendChild(md.button(text, action, 'small ' + (className || '')));
  }
  if (dangerous) {
    details.appendChild(md.make('div', 'about',
        DANGER[item.danger] || T('This file may be dangerous.')));
    control(T('Discard'), function() {
      chrome.downloads.cancel(item.id, function() {
        md.quiet();
        chrome.downloads.erase({id: item.id}, md.quiet);
      });
    });
    if (!BLOCKED_DANGER[item.danger]) {
      // Today's Chrome asks once more.
      control(T('Keep'), function() {
        chrome.downloads.acceptDanger(item.id, md.quiet);
      });
    }
    if (url) {
      var copied = copiedId == item.id && Date.now() < copiedUntil;
      control(copied ? T('Link copied') : T('Copy download link'), function() {
        if (navigator.clipboard && navigator.clipboard.writeText)
          navigator.clipboard.writeText(url).catch(md.quiet);
        copiedId = item.id;
        copiedUntil = Date.now() + 1500;
        refresh();
        setTimeout(refresh, 1550);
      });
    }
    control(T('Learn more'), function() {
      window.open('https://support.google.com/chrome?p=ib_download_blocked',
                  '_blank');
    });
  } else if (going) {
    details.appendChild(md.make('div', 'about', status(item)));
    var bar = details.appendChild(md.make('div', 'progress' +
        (item.totalBytes > 0 || item.paused ? '' : ' unknown')));
    var done = bar.appendChild(md.make('div'));
    if (item.totalBytes > 0)
      done.style.width = item.bytesReceived * 100 / item.totalBytes + '%';
    control(item.paused ? T('Resume') : T('Pause'), function() {
      chrome.downloads[item.paused ? 'resume' : 'pause'](item.id, md.quiet);
    }, 'blue');
    control(T('Cancel'), function() {
      chrome.downloads.cancel(item.id, md.quiet);
    });
  } else if (item.state == 'interrupted') {
    if (item.canResume) {
      control(T('Resume'), function() {
        chrome.downloads.resume(item.id, md.quiet);
      }, 'blue');
    } else if (/^https?:/.test(url)) {
      control(T('Retry'), function() {
        chrome.downloads.download({url: url}, md.quiet);
      }, 'blue');
    }
  } else if (!gone) {
    control(T('Show in folder'), function() {
      chrome.downloads.show(item.id);
    }, 'blue');
  }
  if (controls.firstChild)
    details.appendChild(controls);
  if (!going) {
    box.appendChild(md.iconButton('close', T('Remove from list'), function() {
      chrome.downloads.erase({id: item.id}, md.quiet);
    }));
  }
  return box;
}

function dayOf(item) {
  var date = new Date(item.startTime);
  var day = new Date();
  if (date.toDateString() == day.toDateString())
    return T('Today');
  day.setDate(day.getDate() - 1);
  return date.toDateString() == day.toDateString() ? T('Yesterday') :
      date.toLocaleDateString(
          'en-US', {month: 'short', day: 'numeric', year: 'numeric'});
}

// chrome.downloads tells when a download starts, ends or disappears, but not how
// far it is, so this asks twice a second while something is loading.
function refresh() {
  chrome.downloads.search({
    query: term ? term.split(/\s+/) : [], orderBy: ['-startTime'], limit: 150,
  }, function(items) {
    clearTimeout(timer);
    if (items.some(function(item) { return item.state == 'in_progress'; }))
      timer = setTimeout(refresh, 500);
    var parts = [];
    var old = rows;
    var day;
    rows = {};
    items.forEach(function(item) {
      if (dayOf(item) != day) {
        day = dayOf(item);
        parts.push(md.make('h2', '', day));
      }
      var data = JSON.stringify(item);
      var is = old[item.id];
      // Unchanged ones stay, and with them the keyboard's place.
      rows[item.id] = is && is.data == data && item.state != 'in_progress' ?
          is : {element: row(item), data: data};
      parts.push(rows[item.id].element);
    });
    if (!items.length) {
      parts.push(md.make('div', 'empty', term ? T('No search results found') :
          T('Files you download appear here')));
    }
    var holdsMouse = list.querySelector('.button:active');
    if (!holdsMouse)
      list.replaceChildren.apply(list, parts);
  });
}

chrome.downloads.onCreated.addListener(refresh);
chrome.downloads.onErased.addListener(refresh);
chrome.downloads.onChanged.addListener(refresh);
refresh();
