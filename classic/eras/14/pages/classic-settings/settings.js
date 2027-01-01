// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// What the settings page does. In the HTML, pref="..." is the name of a setting,
// the same as in 156's own settings: Chromium's source has the list in
// chrome/browser/extensions/api/settings_private/prefs_util.cc. To add one, copy
// a checkbox and change its pref. data-page="..." on a button opens a page of
// today's settings.

function $(id) {
  return document.getElementById(id);
}

// ---- Talking to the browser

// chrome.send() with an answer: 156's settings page does it like this too.
var waiting = {};
var nextId = 0;
var listeners = {};
var cr = {
  webUIResponse: function(id, isSuccess, answer) {
    if (isSuccess)
      waiting[id](answer);
    delete waiting[id];
  },
  webUIListenerCallback: function(event, value) {
    if (listeners[event])
      listeners[event](value);
  },
};

function ask(message) {
  var args = Array.prototype.slice.call(arguments, 1);
  return new Promise(function(resolve) {
    var id = message + '_' + nextId++;
    waiting[id] = resolve;
    chrome.send(message, [id].concat(args));
  });
}

// ---- Settings

var prefs = {};

function valueOf(name) {
  return prefs[name] && prefs[name].value;
}

function isLocked(name) {
  return !prefs[name] || prefs[name].enforcement == 'ENFORCED' ||
      !!prefs[name].userControlDisabled;
}

function save(name, value) {
  if (prefs[name])
    prefs[name].value = value;
  chrome.settingsPrivate.setPref(name, value);
}

// "4" of an <option> or a radio button -> 4.
function convert(text, example, type) {
  type = type || typeof example;
  return type == 'number' ? Number(text) :
      type == 'boolean' ? text == 'true' : text;
}

function show(control) {
  var name = control.getAttribute('pref');
  var value = valueOf(name);
  if (control.className == 'controlled-setting-indicator') {
    var by = prefs[name] && prefs[name].controlledBy;
    control.textContent = '';
    control.removeAttribute('controlled-by');
    if (by && isLocked(name)) {
      control.setAttribute(
          'controlled-by', by == 'EXTENSION' ? 'extension' : 'policy');
      control.title = by == 'EXTENSION' ?
          T('This setting is controlled by an extension.') :
          T('This setting is enforced by your administrator.');
      control.appendChild(document.createElement('div'));
    }
    return;
  }
  var gray = isLocked(name);
  if (control.type == 'checkbox') {
    if ('on' in control.dataset) {
      // A number. A detail (data-gray) belongs to the checkbox above it.
      var isDetail = 'gray' in control.dataset;
      var parentOff = isDetail && value == Number(control.dataset.gray);
      control.checked = isDetail ? value == Number(control.dataset.on) :
                                   value != Number(control.dataset.off);
      gray = gray || parentOff;
    } else {
      control.checked = !!value;
    }
  } else if (control.type == 'radio') {
    control.checked = String(value) == control.value;
  } else if (value !== undefined && value !== '') {
    control.value = String(value);
  }
  control.disabled = gray;
}

function change(control) {
  var name = control.getAttribute('pref');
  if (control.type == 'checkbox') {
    save(name, 'on' in control.dataset ?
        Number(control.checked ? control.dataset.on : control.dataset.off) :
        control.checked);
  } else {
    save(name, convert(control.value, valueOf(name), control.dataset.type));
  }
  showAll();
}

function showAll() {
  document.querySelectorAll('[pref]').forEach(show);

  showHomeAndStartup();

  $('downloadLocationPath').value = valueOf('download.default_directory') || '';
  $('downloadLocationChangeButton').disabled =
      isLocked('download.default_directory');
}

// ---- Boxes over the page

function openBox(id) {
  document.querySelectorAll('#overlay > .page').forEach(
      function(page) {
        page.hidden = page.id != id;
      });
  $('overlay').hidden = false;
  var first = $(id).querySelector('input:not([hidden]):not(:disabled)');
  if (first)
    first.focus();
}

function closeBox() {
  if (isClearing)
    return;
  $('overlay').hidden = true;
}

// "example.com" -> http://example.com/
function toUrl(text) {
  text = text.trim();
  if (!text)
    return '';
  if (!/^[a-z][a-z0-9+.-]*:/i.test(text))
    text = 'http://' + text;
  try {
    return new URL(text).href;
  } catch (e) {
    return '';
  }
}

// ---- "On startup" and "Home page"

function isHomeNtp() {
  return !!valueOf('homepage_is_newtabpage') || !valueOf('homepage');
}

// "Open the home page" isn't one of today's settings. It's the new tab page, or
// a list with only the home page in it.
function opensHome() {
  var urls = valueOf('session.startup_urls') || [];
  var how = valueOf('session.restore_on_startup');
  return isHomeNtp() ? how == 5 :
                       how == 4 && urls.length == 1 && urls[0] == valueOf('homepage');
}

function openHomeAtStartup() {
  if (isHomeNtp()) {
    save('session.restore_on_startup', 5);
  } else {
    save('session.startup_urls', [valueOf('homepage')]);
    save('session.restore_on_startup', 4);
  }
}

var savePagesChosen = false;  // "Open the following pages" with an empty list.

function showHomeAndStartup() {
  var home = opensHome() && !savePagesChosen;
  $('startupHome').checked = home;
  $('startupShowPagesButton').checked = !home &&
      (savePagesChosen || valueOf('session.restore_on_startup') == 4);
  var canEdit = $('startupShowPagesButton').checked &&
      !isLocked('session.startup_urls');
  $('startupUseCurrentButton').disabled = !canEdit;
  $('startupPagesList').toggleAttribute('disabled', !canEdit);
  showPages(home ? [] : valueOf('session.startup_urls') || [], canEdit);

  var isNtp = isHomeNtp();
  var locked = isLocked('homepage') || isLocked('homepage_is_newtabpage');
  $('homepageUseNTPButton').checked = isNtp;
  $('homepageUseURLButton').checked = !isNtp;
  $('homepageUseNTPButton').disabled = locked;
  $('homepageUseURLButton').disabled = locked;
  var field = $('homepageURL');
  field.disabled = isNtp || locked;
  if (document.activeElement != field) {
    field.value = valueOf('homepage') || 'chrome://newtab/';
    field.style.backgroundImage = isHomeNtp() ? 'url(globe.png)' :
        'url("chrome://favicon/' + field.value + '")';
  }
}

function savePages(urls) {
  savePagesChosen = !urls.length;
  save('session.startup_urls', urls);
  save('session.restore_on_startup', urls.length ? 4 : 5);
  showAll();
}

var titles = {};  // Of the pages, from the history.

function showPages(urls, canEdit) {
  var list = $('startupPagesList');
  var now = JSON.stringify([urls, canEdit]);
  // Don't take away what's being typed.
  if (list.dataset.shown == now || list.contains(document.activeElement))
    return;
  list.dataset.shown = now;
  list.textContent = '';
  urls.concat('').forEach(function(url, n) {
    var row = list.appendChild(document.createElement('div'));
    row.className = 'deletable-item';
    row.setAttribute('role', 'listitem');
    var content = row.appendChild(document.createElement('div'));
    var title = content.appendChild(document.createElement('div'));
    title.className = 'title favicon-cell weakrtl';
    title.textContent = url ? titles[url] || url : T('Add a new page');
    var cell = content.appendChild(document.createElement('div'));
    cell.className = 'url weakrtl';
    var field = document.createElement('input');
    field.type = 'text';
    field.value = url;
    field.disabled = !canEdit;
    field.style.boxSizing = 'border-box';
    field.style.width = '100%';
    if (url) {
      title.style.backgroundImage = 'url("chrome://favicon/' + url + '")';
      cell.textContent = url;
      // One click selects, the next one edits.
      row.onclick = function() {
        if (!canEdit || field.parentNode)
          return;
        if (!row.hasAttribute('selected')) {
          list.querySelectorAll('[selected]').forEach(function(old) {
            old.removeAttribute('selected');
          });
          row.setAttribute('selected', '');
          return;
        }
        cell.textContent = '';
        cell.appendChild(field);
        field.focus();
        field.select();
      };
      chrome.history.search({text: url, maxResults: 20, startTime: 0},
                            function(found) {
        found.forEach(function(page) {
          if (page.url == url && page.title && titles[url] != page.title) {
            titles[url] = page.title;
            title.textContent = page.title;
          }
        });
      });
      var remove = row.appendChild(document.createElement('button'));
      remove.className = 'raw-button close-button';
      remove.tabIndex = -1;
      remove.onclick = function(e) {
        e.stopPropagation();
        savePages(urls.filter(function(other, i) { return i != n; }));
      };
    } else {
      cell.appendChild(field);
      // The space of the x of the other rows.
      var space = row.appendChild(document.createElement('button'));
      space.className = 'raw-button close-button';
      space.style.visibility = 'hidden';
      space.disabled = true;
    }
    var gaveUp = false;
    field.onkeydown = function(e) {
      gaveUp = e.key == 'Escape';
      if (gaveUp || e.key == 'Enter')
        field.blur();
      e.stopPropagation();
    };
    field.onblur = function() {
      var typed = toUrl(field.value);
      list.dataset.shown = '';
      if (gaveUp || !typed || typed == url) {
        setTimeout(showAll, 0);
        return;
      }
      var all = urls.slice();
      all[n] = typed;
      setTimeout(function() { savePages(all); }, 0);
    };
  });
}

function initStartup() {
  $('startupHome').addEventListener('change', function() {
    savePagesChosen = false;
    openHomeAtStartup();
    showAll();
  });
  $('startupShowPagesButton').addEventListener('change', function() {
    savePagesChosen = !(valueOf('session.startup_urls') || []).length ||
        !isHomeNtp() && opensHome();
    showAll();
  });
  document.querySelector('input[name=startup][value="1"]')
      .addEventListener('change', function() {
        savePagesChosen = false;
        showAll();
      });
  $('startupUseCurrentButton').onclick = function() {
    chrome.tabs.query({currentWindow: true}, function(tabs) {
      savePages(tabs.map(function(tab) {
        return tab.url;
      }).filter(function(url) {
        return url && url != location.href && !/^chrome:\/\/settings\//.test(url);
      }));
    });
  };
}

function initHomePage() {
  function changeHome(change) {
    var opened = opensHome();
    change();
    if (opened)
      openHomeAtStartup();
    showAll();
  }
  $('homepageUseNTPButton').onchange = function() {
    changeHome(function() { save('homepage_is_newtabpage', true); });
  };
  $('homepageUseURLButton').onchange = function() {
    // It can't be empty: as long as nothing is typed, nothing is saved.
    if (valueOf('homepage')) {
      changeHome(function() { save('homepage_is_newtabpage', false); });
      return;
    }
    $('homepageURL').disabled = false;
    $('homepageURL').focus();
    $('homepageURL').select();
  };
  $('homepageURL').onchange = function() {
    var url = toUrl(this.value);
    if (!url || url == 'chrome://newtab/')
      return;
    changeHome(function() {
      save('homepage', url);
      save('homepage_is_newtabpage', false);
    });
  };
  $('homepageURL').onblur = function() { setTimeout(showAll, 0); };
}

// ---- Search

function initSearch() {
  var box = $('defaultSearchEngine');
  var suggest = $('defaultSearchSuggestUrl');
  function showEngines(lists) {
    box.textContent = '';
    var current = null;
    (lists.defaults || []).forEach(function(engine) {
      var option = new Option(
          engine.displayName.replace(/ \(Default\)$/, ''), engine.modelIndex);
      option.selected = engine.default;
      if (engine.default)
        current = engine;
      box.appendChild(option);
    });
    var locked = isLocked('default_search_provider_data.template_url_data');
    box.disabled = !box.length || locked;
    if (document.activeElement !== suggest) {
      suggest.value = current ? (current.suggestUrl || '') : '';
      suggest.style.borderColor = '';
    }
    suggest.disabled = !current || !current.canBeEdited || locked;
  }
  listeners['search-engines-changed'] = showEngines;
  ask('getSearchEnginesList').then(showEngines);
  box.onchange = function() {
    // 0: changed in the settings.
    chrome.send('setDefaultSearchEngine', [Number(box.value), 0, false]);
  };
  suggest.oninput = function() { suggest.style.borderColor = ''; };
  suggest.onchange = function() {
    ask('setDefaultSearchSuggestionsUrl', suggest.value).then(function(ok) {
      suggest.style.borderColor = ok ? '' : '#d93025';
    });
  };
}

// ---- Default browser

function initDefaultBrowser() {
  function showState(state) {
    $('defaultBrowserUseAsDefaultButton').disabled =
        state.isDefault || !state.canBeDefault || state.isDisabledByPolicy;
    $('defaultBrowserState').textContent =
        state.isDefault ? T('The default browser is currently $brand{long}.') :
        state.canBeDefault && !state.isUnknownError ?
                          '$brand{long} is not currently your default browser.' :
                          '$brand{long} cannot determine or set the default browser.';
  }
  listeners['browser-default-state-changed'] = showState;
  ask('requestDefaultBrowserState').then(showState);
  $('defaultBrowserUseAsDefaultButton').onclick = function() {
    chrome.send('setAsDefaultBrowser');
  };
}

// ---- The rest

function initZoom() {
  var box = $('defaultZoomLevel');
  chrome.settingsPrivate.getDefaultZoom(function(zoom) {
    [25, 33, 50, 67, 75, 80, 90, 100, 110, 125, 150, 175, 200, 250, 300, 400,
     500].forEach(function(percent) {
      var option = new Option(percent + '%', percent / 100);
      option.selected = Math.round(zoom * 100) == percent;
      box.appendChild(option);
    });
  });
  box.onchange = function() {
    chrome.settingsPrivate.setDefaultZoom(Number(box.value));
  };
}

function initDownloads() {
  listeners['auto-open-downloads-changed'] = function(isUsed) {
    $('auto-open-file-types-label').hidden = !isUsed;
    $('autoOpenFileTypesResetToDefault').disabled = !isUsed;
  };
  chrome.send('initializeDownloads');
  $('autoOpenFileTypesResetToDefault').onclick = function() {
    chrome.send('resetAutoOpenFileTypes');
  };
  $('downloadLocationChangeButton').onclick = function() {
    chrome.send('selectDownloadLocation');
  };
}

function offerRestart() {
  if (confirm('$brand{long} has to restart for this change. Your tabs will open again. Restart now?'))
    location.href = 'chrome://restart/';
}

// ---- The list on the left and the search field above it

var PAGES = ['browserPage', 'personal-page', 'advancedPage'];
var shownPage = 'browserPage';

function openPage(id) {
  if (PAGES.indexOf(id) < 0)
    id = 'browserPage';
  shownPage = id;
  sessionStorage.setItem('page', id);
  $('search-field').value = '';
  $('search-field').dispatchEvent(new Event('input'));
}

function showPage() {
  PAGES.forEach(function(id) { $(id).hidden = id != shownPage; });
  document.querySelectorAll('[data-show]').forEach(function(item) {
    var isShown = item.dataset.show == shownPage;
    item.classList.toggle('navbar-item-selected', isShown);
    item.tabIndex = isShown ? 0 : -1;
    if (isShown)
      document.title = T('Options') + ' - ' + item.textContent;
  });
}

function initPages() {
  var items = Array.from(document.querySelectorAll('[data-show]'));
  items.forEach(function(item, n) {
    item.onclick = function() { openPage(item.dataset.show); };
    item.onkeydown = function(e) {
      var by = {ArrowUp: -1, ArrowLeft: -1, ArrowDown: 1, ArrowRight: 1}[e.key];
      var next = by ? items[n + by] :
          e.key == 'Enter' || e.key == ' ' ? item : null;
      if (!next)
        return;
      e.preventDefault();
      openPage(next.dataset.show);
      next.focus();
    };
  });
  $('navbar-content-title').onclick = function() { openPage('browserPage'); };
  shownPage = sessionStorage.getItem('page') || 'browserPage';
  if (PAGES.indexOf(shownPage) < 0)
    shownPage = 'browserPage';
  showPage();
  $('search-field').focus();
}

// Only the sections that have the words, from all pages. The words are marked,
// and a yellow bubble points at a button or list that has them.
function initSearchField() {
  function clean() {
    document.querySelectorAll('.search-highlighted').forEach(function(mark) {
      var parent = mark.parentNode;
      parent.replaceChild(document.createTextNode(mark.textContent), mark);
      parent.normalize();
    });
    document.querySelectorAll('.search-bubble').forEach(function(bubble) {
      bubble.remove();
    });
    document.querySelectorAll('.search-hidden').forEach(function(hidden) {
      hidden.classList.remove('search-hidden');
    });
  }
  function mark(section, words, bubbles) {
    var walker = document.createTreeWalker(section, NodeFilter.SHOW_TEXT);
    var texts = [];
    while (walker.nextNode())
      texts.push(walker.currentNode);
    var found = false;
    texts.forEach(function(text) {
      var at = text.data.toLowerCase().indexOf(words);
      if (at < 0 || text.parentNode.closest('[hidden]'))
        return;
      found = true;
      var control = text.parentNode.closest('select, button');
      if (control) {
        if (bubbles.indexOf(control) < 0)
          bubbles.push(control);
        return;
      }
      var match = text.splitText(at);
      match.splitText(words.length);
      var span = document.createElement('span');
      span.className = 'search-highlighted';
      match.parentNode.replaceChild(span, match);
      span.appendChild(match);
    });
    return found;
  }
  function search() {
    var text = $('search-field').value.trim();
    var words = text.toLowerCase();
    clean();
    $('searchPage').hidden = !words;
    document.querySelectorAll('.displaytable').forEach(function(table) {
      table.setAttribute('searching', words ? 'true' : 'false');
    });
    if (!words) {
      showPage();
      return;
    }
    document.title = T('Options') + ' - ' + T('Search Results');
    document.querySelectorAll('[data-show]').forEach(function(item) {
      item.classList.remove('navbar-item-selected');
    });
    var any = false;
    var bubbles = [];
    PAGES.forEach(function(id) {
      $(id).hidden = false;
      $(id).querySelector('h1').classList.add('search-hidden');
      $(id).querySelectorAll('section').forEach(function(section) {
        if (section.hidden)
          return;
        var found = mark(section, words, bubbles);
        section.classList.toggle('search-hidden', !found);
        any = any || found;
      });
    });
    $('searchPageNoMatches').hidden = any;
    bubbles.forEach(function(control) {
      var bubble = document.createElement('div');
      bubble.className = 'search-bubble';
      bubble.textContent = text;
      control.parentNode.insertBefore(bubble, control);
      bubble.style.left = control.offsetLeft + control.offsetWidth / 2 -
          bubble.offsetWidth / 2 + 'px';
      bubble.style.top = control.offsetTop + control.offsetHeight + 'px';
    });
  }
  $('search-field').addEventListener('input', search);
}

// ---- "Clear browsing data"

function showClearData() {
  var period = valueOf('browser.clear_data.time_period');
  // Today there are more than Chrome 25 had.
  $('clearBrowserDataTimePeriod').value = period <= 4 ? period : 0;
  updateClearData();
  openBox('clearBrowserDataOverlay');
}

function clearDataBoxes() {
  return Array.from(document.querySelectorAll('#clear-data-checkboxes input'));
}

function updateClearData() {
  $('clearBrowserDataCommit').disabled = isClearing ||
      !clearDataBoxes().some(function(box) { return box.checked; });
}

var isClearing = false;
function setClearing(clearing) {
  isClearing = clearing;
  $('clearBrowserDataOverlay').classList.toggle('clearing', clearing);
  $('clearBrowserDataDismiss').disabled = clearing;
  $('clearBrowserDataTimePeriod').disabled = clearing;
  if (clearing)
    clearDataBoxes().forEach(function(box) { box.disabled = true; });
  else
    showAll();
  updateClearData();
}

function initClearData() {
  $('privacyClearDataButton').onclick = showClearData;
  $('clearBrowserDataDismiss').onclick = closeBox;
  $('clear-data-checkboxes').addEventListener('change', updateClearData);
  $('clearBrowserDataTimePeriod').onchange = function() {
    save('browser.clear_data.time_period', Number(this.value));
  };
  $('clearBrowserDataCommit').onclick = function() {
    var items = clearDataBoxes().filter(function(box) {
      return box.checked;
    }).map(function(box) { return box.getAttribute('pref'); });
    var period = Number($('clearBrowserDataTimePeriod').value);
    setClearing(true);
    ask('clearData', items, period).then(function() {
      setClearing(false);
      closeBox();
    });
  };
}

// ---- Users

var OLD_PICTURES = 26;
var users = {users: [], next: {name: '', index: 0}};

function currentUser() {
  return users.users.find(function(user) { return user.isCurrent; });
}

function showUsers(now) {
  users = now;
  var many = users.users.length > 1;
  var list = $('profiles-list');
  var selected = list.querySelector('[selected]');
  var folder = selected && selected.dataset.folder;
  list.hidden = !many;
  // 14 had users only behind a flag. The first others are made in today's
  // settings, or in another look.
  $('profiles-section').hidden = !many;
  $('profiles-create').disabled = !users.canAdd;
  list.textContent = '';
  users.users.forEach(function(user) {
    var row = document.createElement('div');
    row.className = 'deletable-item';
    row.dataset.folder = user.folder;
    if (user.folder == folder)
      row.setAttribute('selected', '');
    var content = row.appendChild(document.createElement('div'));
    var picture = content.appendChild(document.createElement('img'));
    picture.className = 'profile-img';
    picture.src = user.picture;
    var name = content.appendChild(document.createElement('div'));
    name.className = user.isCurrent ? 'profile-item-current' : '';
    name.textContent = user.isCurrent ?
        T('$1 (current profile)').replace('$1', function() { return user.name; }) :
        user.name;
    var remove = row.appendChild(document.createElement('button'));
    remove.className = 'raw-button close-button';
    remove.tabIndex = -1;
    remove.disabled = !users.canDelete;
    remove.onclick = function(e) {
      e.stopPropagation();
      showDeleteUser(user);
    };
    row.onclick = function() { selectUser(row); };
    row.ondblclick = function() {
      // Chrome 25: only the one who's using this window.
      if (user.isCurrent)
        showManageUser();
    };
    list.appendChild(row);
  });
  updateUserButtons();
}

function selectedUser() {
  var row = $('profiles-list').querySelector('[selected]');
  return row && users.users.find(function(user) {
    return user.folder == row.dataset.folder;
  });
}

function selectUser(row) {
  $('profiles-list').querySelectorAll('[selected]').forEach(function(old) {
    old.removeAttribute('selected');
  });
  if (row)
    row.setAttribute('selected', '');
  updateUserButtons();
}

function updateUserButtons() {
  var many = users.users.length > 1;
  var user = selectedUser();
  $('profiles-manage').disabled = many && !(user && user.isCurrent);
  $('profiles-delete').disabled = !users.canDelete || many && !user;
}

// The arrow keys, in the list and in the pictures.
function moveWithKeys(box, select) {
  box.addEventListener('keydown', function(e) {
    var all = Array.from(box.children);
    var at = all.findIndex(function(one) {
      return one.hasAttribute('selected');
    });
    var line = all.filter(function(one) {
      return one.offsetTop == all[0].offsetTop;
    }).length;
    var by = {ArrowLeft: -1, ArrowRight: 1, ArrowUp: -line, ArrowDown: line};
    if (!(e.key in by))
      return;
    e.preventDefault();
    var next = all[at + by[e.key]] || at < 0 && all[0];
    if (next)
      select(next);
  });
}

function selectPicture(picture) {
  picture.parentNode.querySelectorAll('[selected]').forEach(function(old) {
    old.removeAttribute('selected');
  });
  picture.setAttribute('selected', '');
}

function fillPictures(grid) {
  for (var i = 0; i < OLD_PICTURES; i++) {
    var item = grid.appendChild(document.createElement('span'));
    var picture = item.appendChild(document.createElement('img'));
    picture.className = 'profile-icon';
    picture.src = 'chrome://theme/IDR_PROFILE_AVATAR_' + i;
    item.onclick = function() { selectPicture(this); };
  }
  // The last one is a picture of your own.
  var own = grid.appendChild(document.createElement('span'));
  own.className = 'own-picture';
  own.title = T('Choose a picture...');
  own.appendChild(document.createElement('img')).className = 'profile-icon';
  own.onclick = function() {
    choosePicture(192, true, function(data) {
      setOwnPicture(own, data);
      selectPicture(own);
    }, function() { alert(T('That file is not a picture.')); });
  };
  moveWithKeys(grid, function(picture) {
    // The arrow keys don't open the window for files, Enter does.
    if (picture != own || own.dataset.picture)
      selectPicture(picture);
  });
}

function setOwnPicture(item, data) {
  item.dataset.picture = data;
  item.firstChild.hidden = !data;
  if (data)
    item.firstChild.src = data;
}

function ownPicture(kind) {
  var item = $(kind + '-profile-icon-grid').querySelector('.own-picture');
  return item.hasAttribute('selected') ? item.dataset.picture : '';
}

function prepareUserBox(kind, name, index, own) {
  var grid = $(kind + '-profile-icon-grid');
  if (!grid.firstChild)
    fillPictures(grid);
  grid.querySelectorAll('[selected]').forEach(function(old) {
    old.removeAttribute('selected');
  });
  setOwnPicture(grid.lastChild, own || '');
  if (own)
    selectPicture(grid.lastChild);
  else if (grid.children[index])
    selectPicture(grid.children[index]);
  $(kind + '-profile-name').value = name;
  checkUserName(kind, name);
  openBox(kind + '-profile-overlay');
  $(kind + '-profile-name').select();
}

function checkUserName(kind, own) {
  var name = $(kind + '-profile-name').value.trim();
  var isTaken = name != own &&
      users.users.some(function(user) { return user.name == name; });
  var error = $(kind + '-profile-error-bubble');
  error.hidden = !isTaken;
  if (isTaken)
    error.textContent = T('Whoops, this name is already in use!');
  $(kind + '-profile-ok').disabled = !name || isTaken;
}

function pictureIndex(kind) {
  var index = Array.from($(kind + '-profile-icon-grid').children)
      .findIndex(function(item) { return item.hasAttribute('selected'); });
  return index < OLD_PICTURES ? index : -1;
}

function showManageUser() {
  var user = currentUser();
  if (user)
    prepareUserBox('manage', user.name, user.index, user.ownPicture);
}

function showDeleteUser(user) {
  $('delete-profile-message').textContent =
      T('Are you sure you want to delete profile "$1" and all the data ' +
        'associated with it from this computer? This cannot be undone!')
          .replace('$1', function() { return user.name; });
  $('delete-profile-message').style.backgroundImage =
      'url("' + user.picture + '")';
  $('delete-profile-ok').onclick = function() {
    closeBox();
    chrome.send('deleteUser', [user.folder]);
  };
  openBox('delete-profile-overlay');
}

function initUsers() {
  listeners['users-changed'] = showUsers;
  $('profiles-create').onclick = function() {
    prepareUserBox('create', users.next.name, users.next.index);
  };
  $('profiles-manage').onclick = showManageUser;
  $('profiles-delete').onclick = function() {
    var user = users.users.length > 1 ? selectedUser() : currentUser();
    if (user)
      showDeleteUser(user);
  };
  ['manage', 'create', 'delete'].forEach(function(kind) {
    $(kind + '-profile-cancel').onclick = closeBox;
  });
  $('manage-profile-name').oninput = function() {
    checkUserName('manage', currentUser().name);
  };
  $('create-profile-name').oninput = function() {
    checkUserName('create', '');
  };
  $('manage-profile-ok').onclick = function() {
    var user = currentUser();
    var name = $('manage-profile-name').value.trim();
    var index = pictureIndex('manage');
    var own = ownPicture('manage');
    closeBox();
    if (name != user.name)
      chrome.send('setProfileName', [name]);
    if (index >= 0 && index != user.index)
      chrome.send('setProfileIconToDefaultAvatar', [index]);
    if (own && own != user.ownPicture)
      chrome.send('setUserPicture', [own]);
  };
  $('create-profile-ok').onclick = function() {
    closeBox();
    chrome.send('createUser', [
      $('create-profile-name').value.trim(),
      Math.max(pictureIndex('create'), 0),
      ownPicture('create'),
    ]);
  };
  var list = $('profiles-list');
  moveWithKeys(list, selectUser);
  return ask('getUsers').then(showUsers);
}

// chrome://settings/clearBrowserData and chrome://settings/manageProfile are
// boxes on this page. The browser puts the name behind the #.
function openBoxFromAddress() {
  if (location.hash == '#clearBrowserData')
    showClearData();
  else if (location.hash == '#manageProfile')
    showManageUser();
  else if (/^#(browser|advanced)$/.test(location.hash))
    openPage(location.hash.slice(1) + 'Page');
  else if (location.hash == '#personal')
    openPage('personal-page');
}

function init() {
  document.querySelectorAll('[pref]').forEach(function(control) {
    control.addEventListener('change', function() {
      change(control);
      var name = control.getAttribute('pref');
      if (/^classic\./.test(name) ||
          name == 'hardware_acceleration_mode.enabled')
        offerRestart();
      // Addresses and cards are two settings today.
      if (name == 'autofill.profile_enabled')
        save('autofill.credit_card_enabled', control.checked);
    });
  });
  document.querySelectorAll('[data-page]').forEach(function(button) {
    button.addEventListener('click', function() {
      var page = button.dataset.page;
      location.href =
          /^chrome:/.test(page) ? page : 'chrome://settings/' + page;
    });
  });
  document.addEventListener('keydown', function(e) {
    if (e.key == 'Escape')
      closeBox();
  });

  initStartup();
  initHomePage();
  initDefaultBrowser();
  initZoom();
  initDownloads();
  initPages();
  initSearchField();
  initClearData();
  var usersReady = initUsers();
  $('themes-reset').onclick = function() {
    chrome.send('useDefaultTheme');
  };
  $('proxiesConfigureButton').onclick = function() {
    chrome.send('showProxySettings');
  };

  chrome.settingsPrivate.onPrefsChanged.addListener(function(changed) {
    changed.forEach(function(pref) {
      prefs[pref.key] = pref;
    });
    showAll();
  });
  chrome.settingsPrivate.getAllPrefs(function(all) {
    all.forEach(function(pref) {
      prefs[pref.key] = pref;
    });
    showAll();
    initSearch();
    usersReady.then(openBoxFromAddress);
  });
  window.addEventListener('hashchange', openBoxFromAddress);
}

init();
