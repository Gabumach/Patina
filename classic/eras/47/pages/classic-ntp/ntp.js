// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The browser's half is chrome/browser/ui/webui/classic_ntp/classic_ntp_ui.cc,
// the same for every era: chrome.send('getMostVisited') is answered with
// mostVisitedPages(list).

function $(id) {
  return document.getElementById(id);
}

var removed = '';

function icon(url, size) {
  return 'image-set(url("chrome://favicon/size/' + size + '@1x/' +
      encodeURI(url) + '") 1x, url("chrome://favicon/size/' + size + '@2x/' +
      encodeURI(url) + '") 2x)';
}

function site(data) {
  var tile = document.createElement('a');
  tile.className = 'site';
  tile.href = data.url;
  tile.title = data.title;
  var title = tile.appendChild(document.createElement('span'));
  title.className = 'title';
  title.textContent = data.title;
  title.style.backgroundImage = icon(data.url, 16);
  var picture = tile.appendChild(document.createElement('span'));
  picture.className = 'picture';
  var image = picture.appendChild(document.createElement('img'));
  image.alt = '';
  image.onerror = image.onload = function() {
    // No picture is one of 1 x 1.
    if (image.naturalWidth > 1)
      return;
    var small = document.createElement('div');
    small.className = 'icon';
    small.style.backgroundImage = icon(data.url, 32);
    image.replaceWith(small);
  };
  image.src = 'chrome://thumb/' + data.url;
  var remove = tile.appendChild(document.createElement('button'));
  remove.title = T('Don\'t show on this page');
  remove.onclick = function(e) {
    e.preventDefault();
    removed = data.url;
    $('notice').hidden = false;
    chrome.send('blacklistURLFromMostVisited', [data.url]);
  };
  return tile;
}

// These two are called by the browser.
function mostVisitedPages(list) {
  $('sites').replaceChildren.apply($('sites'), list.filter(function(data) {
    return !data.filler;
  }).slice(0, 8).map(site));
}

function recentlyClosedTabs() {}

function themeChanged() {
  $('theme').href = 'chrome://theme/css/classic_theme.css?' + Date.now();
}

function checkTheme() {
  document.body.classList.toggle('themed', getComputedStyle(
      document.documentElement).backgroundImage != 'none');
}
$('theme').onload = checkTheme;
checkTheme();

$('undo').onclick = function() {
  $('notice').hidden = true;
  chrome.send('removeURLsFromMostVisitedBlacklist', [removed]);
};
$('restore').onclick = function() {
  $('notice').hidden = true;
  chrome.send('clearMostVisitedURLsBlacklist');
};
$('close').onclick = function() {
  $('notice').hidden = true;
};

// An address or a search, like in the address bar.
$('box').onsubmit = function(e) {
  e.preventDefault();
  var text = $('query').value.trim();
  if (!text)
    return;
  if (/^[a-z][a-z0-9+.-]*:\S+$/i.test(text))
    location.href = text;
  else if (/^[^\s/]+\.[a-z]{2,}(:\d+)?(\/\S*)?$/i.test(text))
    location.href = 'http://' + text;
  else
    location.href = 'https://www.google.com/search?q=' + encodeURIComponent(text);
};

chrome.send('getMostVisited');
