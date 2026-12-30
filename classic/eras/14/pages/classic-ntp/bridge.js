// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Most visited, thumbnails and closed tabs come from the browser, see
// classic_ntp_ui.cc. The apps come from chrome.management, and your own sites
// from the browser again: they're the ones of the look of Chrome 25. The order
// of the apps and which parts are open is kept in localStorage.
var STORE_URL = 'https://chromewebstore.google.com/';
var LAUNCH_TYPES = [
  'OPEN_AS_PINNED_TAB', 'OPEN_AS_REGULAR_TAB', 'OPEN_FULL_SCREEN',
  'OPEN_AS_WINDOW'
];

function nothing() {}

function quiet() {
  if (chrome.runtime && chrome.runtime.lastError)
    console.warn(chrome.runtime.lastError.message);
}

function through(name) {
  return function() {
    classic.send(name, Array.prototype.slice.call(arguments));
  };
}

// What classic_ntp_ui.cc calls. The empty boxes at the end are in the list.
function mostVisitedPages(data) {
  classic.sites_seen = true;
  setMostVisitedPages(data, localStorage.getItem('has_blacklist') == '1');
}

// ---- Apps
var order = [];  // Their ids.
try {
  order = JSON.parse(localStorage.getItem('app_order') || '[]');
} catch (e) {
}

function appIcon(info) {
  var icons = (info.icons || []).slice().sort(function(a, b) {
    return a.size - b.size;
  });
  var best = icons.filter(function(icon) { return icon.size >= 128; })[0] ||
      icons[icons.length - 1];
  return best ? best.url.replace(/\?.*/, '') :
      'chrome://extension-icon/' + info.id + '/128/0';
}

// The names of 14: what its app_launcher_handler.cc sent.
function appData(info) {
  if (order.indexOf(info.id) < 0)
    order.push(info.id);
  var small = (info.icons || []).filter(function(icon) {
    return icon.size >= 16;
  })[0];
  return {
    id: info.id,
    name: info.name,
    description: info.description,
    launch_url: info.appLaunchUrl || info.homepageUrl || '#',
    options_url: info.optionsUrl || '',
    can_uninstall: !info.mayDisable,  // It's the wrong way round in 14 too.
    icon_big: appIcon(info),
    icon_small: small ? small.url.replace(/\?.*/, '') : appIcon(info),
    launch_container: 2,
    launch_type: LAUNCH_TYPES.indexOf(info.launchType),
    app_launch_index: order.indexOf(info.id)
  };
}

var sites = null;  // Your own: {id, title, url, icon, type}. Not known yet.
var when_sites = [];

function findSite(id) {
  return (sites || []).filter(function(site) { return site.id == id; })[0];
}

// classic_ntp_ui.cc calls this, also when another page has changed the list.
function appSites(list) {
  var is_new = sites && JSON.stringify(sites) != JSON.stringify(list);
  sites = list;
  when_sites.splice(0).forEach(function(run) { run(); });
  if (is_new)
    sendApps();
}

function setSites(list) {
  classic.send('setAppSites', [list]);  // appSites() is the answer.
}

function siteData(site) {
  var data = appData({
    id: site.id,
    name: site.title,
    description: '',
    appLaunchUrl: site.url,
    mayDisable: true,
    launchType: LAUNCH_TYPES[site.type]
  });
  data.icon_big = site.icon || 'chrome://favicon/' + site.url;
  data.icon_small = 'chrome://favicon/' + site.url;
  return data;
}

function isApp(info) {
  return info.isApp && info.type != 'theme';
}

function sendApps() {
  if (!sites) {
    when_sites.push(sendApps);
    classic.send('getAppSites', []);
    return;
  }
  chrome.management.getAll(function(all) {
    var list = all.filter(isApp).map(appData).concat(sites.map(siteData));
    localStorage.setItem('app_order', JSON.stringify(order));
    getAppsCallback({
      apps: list,
      showPromo: false,
      // Google Chrome always had "Apps", with the Web Store in it.
      showLauncher: true,
      disableAppWindowLaunch: false,
      disableCreateAppShortcut: false
    });
  });
}
['onInstalled', 'onUninstalled', 'onEnabled', 'onDisabled'].forEach(
    function(name) {
      chrome.management[name].addListener(function() { sendApps(); });
    });

function open(url, event) {
  if (event.button == 1 || event.ctrlKey)
    chrome.tabs.create({url: url, active: !!event.shiftKey});
  else if (event.shiftKey)
    chrome.windows.create({url: url});
  else
    location.href = url;
}

function openSite(site, event) {
  if (event.button == 1 || event.ctrlKey || event.shiftKey)
    open(site.url, event);
  else if (site.type == 0)
    chrome.tabs.create({url: site.url, pinned: true});
  else if (site.type == 2)
    chrome.windows.create({url: site.url, state: 'fullscreen'});
  else if (site.type == 3)
    chrome.windows.create({url: site.url, type: 'popup'});
  else
    location.href = site.url;
}

classic.on({
  getMostVisited: through('getMostVisited'),
  addPinnedURL: through('addPinnedURL'),
  removePinnedURL: through('removePinnedURL'),
  blacklistURLFromMostVisited: function(url) {
    localStorage.setItem('has_blacklist', '1');
    classic.send('blacklistURLFromMostVisited', [url]);
  },
  removeURLsFromMostVisitedBlacklist:
      through('removeURLsFromMostVisitedBlacklist'),
  clearMostVisitedURLsBlacklist: function() {
    localStorage.removeItem('has_blacklist');
    classic.send('clearMostVisitedURLsBlacklist', []);
  },
  getRecentlyClosedTabs: through('getRecentlyClosedTabs'),
  reopenTab: function(id) { classic.send('reopenTab', [String(id)]); },
  setShownSections: function(sections) {
    localStorage.setItem('shown_sections_14', String(sections));
  },

  getApps: sendApps,
  launchApp: function(id, source, alt, ctrl, meta, shift, button) {
    var event = {button: button || 0, ctrlKey: ctrl, shiftKey: shift};
    var site = findSite(id);
    if (site)
      openSite(site, event);
    else
      chrome.management.launchApp(id, quiet);
  },
  setLaunchType: function(id, type) {
    if (findSite(id)) {
      setSites(sites.map(function(site) {
        return site.id == id ? Object.assign({}, site, {type: type}) : site;
      }));
    } else {
      chrome.management.setLaunchType(id, LAUNCH_TYPES[type], function() {
        quiet();
        sendApps();
      });
    }
  },
  uninstallApp: function(id) {
    if (findSite(id))
      setSites(sites.filter(function(site) { return site.id != id; }));
    else
      chrome.management.uninstall(id, {showConfirmDialog: true}, quiet);
  },
  createAppShortcut: function(id) {
    if (!findSite(id))
      chrome.management.createAppShortcut(id, quiet);
  },
  reorderApps: function(id, ids) {
    // The places these apps had stay theirs, in the new order.
    var places = order.map(function(other, n) {
      return ids.indexOf(other) >= 0 ? n : -1;
    }).filter(function(n) { return n >= 0; });
    places.forEach(function(place, n) { order[place] = ids[n]; });
    localStorage.setItem('app_order', JSON.stringify(order));
  },

  // Counting for Google, and signing in: not here.
  logEventTime: nothing,
  recordAction: nothing,
  recordInHistogram: nothing,
  recordAppLaunchByURL: nothing,
  getForeignSessions: nothing,
  openForeignSession: nothing,
  initializeLogin: nothing,
  GetSyncMessage: nothing,
  promoSeen: nothing,
  hideAppsPromo: nothing,
  closePromo: nothing
});
