// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Most visited, thumbnails and closed tabs: classic_ntp_ui.cc answers those for
// both eras, so these messages only need to get through. The apps come from
// chrome.management. Where they are on the pages, and which page was open last,
// is kept in localStorage.
var STORE = 'ahfgeienlihckogmohjhadlkjgocpleb';
var LAUNCH_TYPES = [
  'OPEN_AS_PINNED_TAB', 'OPEN_AS_REGULAR_TAB', 'OPEN_FULL_SCREEN',
  'OPEN_AS_WINDOW'
];

var saved = {};
try {
  saved = JSON.parse(localStorage['ntp'] || '{}');
} catch (e) {
}
saved.order = saved.order || [];  // Ids of the apps, for all pages together.
saved.page = saved.page || {};    // {id: number of the page}
saved.names = saved.names && saved.names.length ? saved.names : ['Apps'];

function save() {
  localStorage['ntp'] = JSON.stringify(saved);
}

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

// What classic_ntp_ui.cc calls.
var got_sites = false;
function mostVisitedPages(data) {
  // The empty boxes at the end are Chrome 5's.
  var sites = data.filter(function(site) { return !site.filler; });
  // This page puts later sites only where it had a site, or room for one.
  while (!got_sites && sites.length < 8)
    sites.push(null);
  got_sites = true;
  ntp.setMostVisitedPages(sites, false);
}

function recentlyClosedTabs(list) {
  ntp.setRecentlyClosedTabs(list);
}

// The stripe under a site or app: the color most of the icon has, black, white
// and gray only if there is nothing else.
function dominantColor(src, answer) {
  var image = new Image();
  image.onload = function() {
    var canvas = document.createElement('canvas');
    canvas.width = canvas.height = 16;
    var context = canvas.getContext('2d');
    context.drawImage(image, 0, 0, 16, 16);
    var pixels = context.getImageData(0, 0, 16, 16).data;
    var best = null;
    var bins = {};
    for (var i = 0; i < pixels.length; i += 4) {
      if (pixels[i + 3] < 128)
        continue;
      var color = [pixels[i], pixels[i + 1], pixels[i + 2]];
      var range = Math.max.apply(null, color) - Math.min.apply(null, color);
      var key = color.map(function(c) { return c >> 5; }).join();
      var bin = bins[key] || (bins[key] = {weight: 0, count: 0, sum: [0, 0, 0]});
      bin.weight += range > 40 ? 10 : 1;
      bin.count++;
      color.forEach(function(c, n) { bin.sum[n] += c; });
      if (!best || bin.weight > best.weight)
        best = bin;
    }
    if (best) {
      answer('rgb(' + best.sum.map(function(sum) {
        return Math.round(sum / best.count);
      }).join() + ')');
    }
  };
  image.src = src;
}

function icon(info, size) {
  var icons = (info.icons || []).slice().sort(function(a, b) {
    return a.size - b.size;
  });
  var fitting = icons.filter(function(icon) { return icon.size >= size; })[0];
  return fitting && fitting.url.replace(/\?.*/, '');
}

function appData(info) {
  var big = icon(info, 128);
  var small = icon(info, 16);
  var any = info.icons && info.icons.length ?
      info.icons[info.icons.length - 1].url.replace(/\?.*/, '') :
      '';
  if (saved.order.indexOf(info.id) < 0)
    saved.order.push(info.id);
  if (!(info.id in saved.page))
    saved.page[info.id] = 0;
  // More pages than names can't be: a page could have been closed.
  var page = Math.min(saved.page[info.id], saved.names.length - 1);
  return {
    id: info.id,
    title: info.name,
    direction: 'ltr',
    url: info.appLaunchUrl || info.homepageUrl || '',
    description: info.description,
    version: info.version,
    enabled: info.enabled,
    mayDisable: info.mayDisable,
    offlineEnabled: info.offlineEnabled || !/^http/.test(info.appLaunchUrl),
    packagedApp: info.type != 'hosted_app',
    icon_big: big || any,
    icon_big_exists: !!big || !small,
    icon_small: small || any,
    icon_small_exists: !!small,
    launch_type: LAUNCH_TYPES.indexOf(info.launchType),
    optionsUrl: info.optionsUrl,
    detailsUrl: info.homepageUrl,
    is_component: false,
    is_webstore: false,
    page_index: page,
    // Compared as text.
    app_launch_ordinal: ('0000' + saved.order.indexOf(info.id)).slice(-5),
  };
}

// The Chrome Web Store was an app that came with the browser.
function store() {
  if (saved.order.indexOf(STORE) < 0)
    saved.order.unshift(STORE);
  return {
    id: STORE,
    // The page of the Apps button is from Chrome 47, which had the short name.
    title: loadTimeData.getString(
        window.APPS_ONLY ? 'webStoreTitleShort' : 'webStoreTitle'),
    direction: 'ltr',
    url: loadTimeData.getString('webStoreLink'),
    description: '',
    version: '0.2',
    enabled: true,
    mayDisable: false,
    offlineEnabled: true,
    packagedApp: false,
    icon_big: 'webstore.png',
    icon_big_exists: true,
    icon_small: 'webstore.png',
    icon_small_exists: true,
    launch_type: 1,
    optionsUrl: '',
    detailsUrl: '',
    is_component: true,
    is_webstore: true,
    page_index: Math.min(saved.page[STORE] || 0, saved.names.length - 1),
    app_launch_ordinal: ('0000' + saved.order.indexOf(STORE)).slice(-5),
  };
}

// ---- Sites of your own, see site_box.js: {id, title, url, icon, type}
var sites = null;    // Not known yet.
var when_sites = [];  // What waits for them.

function findSite(id) {
  return (sites || []).filter(function(site) { return site.id == id; })[0];
}

// classic_ntp_ui.cc calls this, also when another page has changed the list.
function appSites(list) {
  var is_new = sites && JSON.stringify(sites) != JSON.stringify(list);
  sites = list;
  when_sites.splice(0).forEach(function(run) { run(); });
  if (is_new)
    sendApps(ntp.getAppsCallback);
}

function setSites(list) {
  classic.send('setAppSites', [list]);  // appSites() is the answer.
}

function saveSite(old, values, page) {
  var site = {
    id: old ? old.id : 'site' + Date.now().toString(36),
    title: values.title,
    url: values.url,
    icon: values.icon,
    type: old ? old.type : 1,
  };
  if (old) {
    setSites(sites.map(function(other) {
      return other.id == site.id ? site : other;
    }));
  } else {
    saved.page[site.id] = page;
    save();
    setSites(sites.concat(site));
  }
}

function removeSite(id) {
  forget(id);
  setSites(sites.filter(function(site) { return site.id != id; }));
}

function siteData(site) {
  var data = appData({
    id: site.id,
    name: site.title,
    description: '',
    version: '',
    enabled: true,
    mayDisable: true,
    offlineEnabled: true,
    appLaunchUrl: site.url,
    type: 'hosted_app',
    launchType: LAUNCH_TYPES[site.type],
  });
  data.is_site = true;
  data.icon_big = site.icon || '';
  data.icon_big_exists = !!site.icon;
  data.icon_small = site.icon || 'chrome://favicon/' + site.url;
  data.icon_small_exists = true;
  return data;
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

function forget(id) {
  saved.order = saved.order.filter(function(other) { return other != id; });
  delete saved.page[id];
  save();
}

function isApp(info) {
  return info.isApp && info.type != 'theme';
}

function sendApps(answer) {
  if (!sites) {
    when_sites.push(function() { sendApps(answer); });
    classic.send('getAppSites', []);
    return;
  }
  chrome.management.getAll(function(all) {
    var web_store = store();
    var apps = [web_store].concat(
        all.filter(isApp).map(appData), sites.map(siteData));
    // A new app changes the numbers of the ones before it.
    save();
    answer({apps: apps, appPageNames: saved.names});
  });
}

chrome.management.onInstalled.addListener(function(info) {
  if (isApp(info))
    ntp.appAdded(appData(info), true);
  save();
});

function changed(info) {
  if (isApp(info) && document.getElementById(info.id))
    ntp.appRemoved(appData(info), false, false);
}
chrome.management.onEnabled.addListener(changed);
chrome.management.onDisabled.addListener(changed);

var removing = '';  // Dragged onto the trash: the page took it away already.
chrome.management.onUninstalled.addListener(function(id) {
  forget(id);
  if (document.getElementById(id))
    ntp.appRemoved({id: id}, true, removing == id);
  removing = '';
});

function open(url, event) {
  if (event.button == 1 || event.ctrlKey)
    chrome.tabs.create({url: url, active: !!event.shiftKey});
  else if (event.shiftKey)
    chrome.windows.create({url: url});
  else
    location.href = url;
}

classic.on({
  getMostVisited: through('getMostVisited'),
  blacklistURLFromMostVisited: through('blacklistURLFromMostVisited'),
  removeURLsFromMostVisitedBlacklist:
      through('removeURLsFromMostVisitedBlacklist'),
  clearMostVisitedURLsBlacklist: through('clearMostVisitedURLsBlacklist'),
  getRecentlyClosedTabs: through('getRecentlyClosedTabs'),
  reopenTab: function(id) { classic.send('reopenTab', [String(id)]); },

  getApps: function() { sendApps(ntp.getAppsCallback); },
  launchApp: function(id, source, url, button, alt, ctrl, meta, shift) {
    if (id == STORE) {
      open(url || loadTimeData.getString('webStoreLink'),
           {button: button, ctrlKey: ctrl, shiftKey: shift});
      return;
    }
    var site = findSite(id);
    if (site)
      openSite(site, {button: button, ctrlKey: ctrl, shiftKey: shift});
    else
      chrome.management.launchApp(id, quiet);
  },
  setLaunchType: function(id, type) {
    if (findSite(id)) {
      setSites(sites.map(function(site) {
        return site.id == id ? Object.assign({}, site, {type: type}) : site;
      }));
      return;
    }
    chrome.management.setLaunchType(id, LAUNCH_TYPES[type], quiet);
  },
  uninstallApp: function(id, dragged) {
    if (findSite(id)) {
      removeSite(id);
      return;
    }
    if (dragged)
      removing = id;
    chrome.management.uninstall(id, {showConfirmDialog: true}, function() {
      // "Cancel": it has to come back.
      if (chrome.runtime.lastError && dragged) {
        removing = '';
        chrome.management.get(id, function(info) {
          ntp.appAdded(appData(info));
        });
      }
    });
  },
  createAppShortcut: function(id) {
    chrome.management.createAppShortcut(id, quiet);
  },
  generateAppForLink: function(url, title, page) {
    chrome.management.generateAppForLink(url, title, function(info) {
      quiet();
      if (info) {
        saved.page[info.id] = page;
        save();
      }
    });
  },
  setPageIndex: function(id, page) {
    saved.page[id] = page;
    save();
  },
  reorderApps: function(id, ids) {
    // The places these apps had stay theirs, in the new order.
    var places = saved.order.filter(function(other) {
      return ids.indexOf(other) >= 0;
    }).map(function(other) { return saved.order.indexOf(other); });
    places.forEach(function(place, n) { saved.order[place] = ids[n]; });
    save();
  },
  saveAppPageName: function(name, page) {
    saved.names[page] = name;
    save();
  },
  pageSelected: function(type, index) {
    saved.shown = [type, index];
    save();
  },
  getFaviconDominantColor: function(src, id) {
    dominantColor(src, function(color) {
      ntp.setFaviconDominantColor(id, color);
    });
  },
  getAppIconDominantColor: function(id) {
    // The app asks before it's in the page.
    setTimeout(function() {
      var app = document.getElementById(id);
      if (!app)
        return;
      dominantColor(app.appData.icon_small, function(color) {
        ntp.setFaviconDominantColor(id, color);
      });
    }, 0);
  },

  // Counting for Google, and signing in: not here.
  recordAppLaunchByURL: nothing,
  mostVisitedAction: nothing,
  mostVisitedSelected: nothing,
  logTimeToClick: nothing,
  initializeSyncLogin: nothing,
  getForeignSessions: nothing,
  'metricsHandler:recordInHistogram': nothing,
  'metricsHandler:logEventTime': nothing,
});

// The browser calls this one when it has another theme.
function themeChanged() {
  ntp.themeChanged();
}
