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

  // The home page.
  $('change-home-page-section').hidden = !valueOf('browser.show_home_button');
  var isNtp = !!valueOf('homepage_is_newtabpage') || !valueOf('homepage');
  $('home-page-ntp').hidden = !isNtp;
  $('home-page-url').hidden = isNtp;
  $('home-page-url').textContent = valueOf('homepage') || '';
  $('change-home-page').disabled =
      isLocked('homepage') && isLocked('homepage_is_newtabpage');

  $('startup-set-pages').disabled = isLocked('session.startup_urls');
  $('downloadLocationPath').value = valueOf('download.default_directory') || '';
  $('downloadLocationChangeButton').disabled =
      isLocked('download.default_directory');
}

// ---- Boxes over the page

function openBox(id) {
  document.querySelectorAll('#overlay-container-1 > .page').forEach(
      function(page) {
        page.hidden = page.id != id;
      });
  $('overlay-container-1').hidden = false;
  var first = $(id).querySelector('input:not([hidden]):not(:disabled)');
  if (first)
    first.focus();
}

function closeBox() {
  if (isClearing)
    return;
  $('overlay-container-1').hidden = true;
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

// ---- "Set pages": what opens at startup

function addPageRow(url) {
  var row = document.createElement('div');
  row.className = 'deletable-item';
  var field = document.createElement('input');
  field.type = 'text';
  field.value = url;
  field.placeholder = T('Add a new page');
  field.addEventListener('input', function() {
    // There's always an empty one at the end.
    if (row == row.parentNode.lastElementChild && field.value)
      addPageRow('');
  });
  var remove = document.createElement('button');
  remove.className = 'raw-button row-delete-button custom-appearance';
  remove.addEventListener('click', function() {
    if (row != row.parentNode.lastElementChild)
      row.remove();
  });
  row.appendChild(field);
  row.appendChild(remove);
  $('startupPagesList').appendChild(row);
}

function showPages(urls) {
  $('startupPagesList').textContent = '';
  urls.forEach(addPageRow);
  addPageRow('');
}

function initStartup() {
  $('startup-set-pages').onclick = function() {
    showPages(valueOf('session.startup_urls') || []);
    openBox('startup-overlay');
  };
  $('startupUseCurrentButton').onclick = function() {
    chrome.tabs.query({currentWindow: true}, function(tabs) {
      showPages(tabs.map(function(tab) {
        return tab.url;
      }).filter(function(url) {
        return url && url != location.href && url != 'chrome://settings/';
      }));
    });
  };
  $('startup-overlay-cancel').onclick = closeBox;
  $('startup-overlay-confirm').onclick = function() {
    var urls = [];
    $('startupPagesList').querySelectorAll('input').forEach(function(field) {
      var url = toUrl(field.value);
      if (url)
        urls.push(url);
    });
    save('session.startup_urls', urls);
    if (urls.length)
      save('session.restore_on_startup', 4);
    closeBox();
    showAll();
  };
}

// ---- "Change" next to the home page

function initHomePage() {
  $('change-home-page').onclick = function() {
    var isNtp = !!valueOf('homepage_is_newtabpage');
    $('homepage-use-ntp').checked = isNtp;
    $('homepage-use-url').checked = !isNtp;
    $('homepage-url-field').value = valueOf('homepage') || '';
    openBox('home-page-overlay');
  };
  $('homepage-url-field').onfocus = function() {
    $('homepage-use-url').checked = true;
  };
  $('home-page-cancel').onclick = closeBox;
  $('home-page-confirm').onclick = function() {
    var url = toUrl($('homepage-url-field').value);
    if (url)
      save('homepage', url);
    save('homepage_is_newtabpage', $('homepage-use-ntp').checked || !url);
    closeBox();
    showAll();
  };
}

// ---- Search

function initSearch() {
  var box = $('default-search-engine');
  var suggest = $('default-search-suggest-url');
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
    $('set-as-default-browser').hidden =
        state.isDefault || !state.canBeDefault || state.isDisabledByPolicy;
    $('default-browser-state').textContent =
        state.isDefault ? T('The default browser is currently $brand{long}.') :
        state.canBeDefault && !state.isUnknownError ?
                          '$brand{long} is not currently your default browser.' :
                          '$brand{long} cannot determine or set the default browser.';
  }
  listeners['browser-default-state-changed'] = showState;
  ask('requestDefaultBrowserState').then(showState);
  $('set-as-default-browser').onclick = function() {
    chrome.send('setAsDefaultBrowser');
  };
}

// ---- The rest

function initZoom() {
  var box = $('defaultZoomFactor');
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
    $('auto-open-file-types-section').hidden = !isUsed;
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

// "Show advanced settings..." at the bottom, with the slide.
function toggleAdvanced(isOpen) {
  var area = $('advanced-settings');
  var height = $('advanced-settings-container').offsetHeight;
  area.classList.add('sliding');
  if (isOpen) {
    area.hidden = false;
    height = $('advanced-settings-container').offsetHeight;
    area.style.height = '0';
    area.offsetHeight;
    area.style.height = height + 'px';
  } else {
    area.style.height = height + 'px';
    area.offsetHeight;
    area.style.height = '0';
  }
  setTimeout(function() {
    area.classList.remove('sliding');
    area.style.height = isOpen ? 'auto' : '0';
    area.hidden = !isOpen;
  }, 200);
  $('advanced-settings-expander').textContent =
      isOpen ? T('Hide advanced settings...') : T('Show advanced settings...');
}

// The field at the top: only the sections that have the words, and those are
// marked.
function initSearchField() {
  var isSearching = false;
  function unmark() {
    document.querySelectorAll('.search-highlighted').forEach(function(mark) {
      var parent = mark.parentNode;
      parent.replaceChild(document.createTextNode(mark.textContent), mark);
      parent.normalize();
    });
  }
  function mark(section, words) {
    var walker = document.createTreeWalker(section, NodeFilter.SHOW_TEXT);
    var texts = [];
    while (walker.nextNode())
      texts.push(walker.currentNode);
    var found = false;
    texts.forEach(function(text) {
      var at = text.data.toLowerCase().indexOf(words);
      if (at < 0)
        return;
      found = true;
      if (text.parentNode.closest('option, button'))
        return;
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
    var words = $('search-field').value.trim().toLowerCase();
    unmark();
    var area = $('advanced-settings');
    if (words && !isSearching) {
      area.dataset.wasHidden = area.hidden;
      area.hidden = false;
      area.style.height = 'auto';
    } else if (!words && isSearching) {
      area.hidden = area.dataset.wasHidden == 'true';
      area.style.height = area.hidden ? '0' : 'auto';
    }
    isSearching = !!words;
    var any = false;
    document.querySelectorAll('#settings section').forEach(function(section) {
      var found = !words || mark(section, words);
      section.classList.toggle('search-hidden', !found);
      any = any || found;
    });
    $('searchPage').hidden = !words;
    $('searchPageNoMatches').hidden = any;
    document.querySelector('#settings > header').hidden = isSearching;
    document.querySelector('#settings > footer').hidden = isSearching;
  }
  $('search-field').addEventListener('input', search);
}

// ---- "Clear browsing data"

function showClearData() {
  var period = valueOf('browser.clear_data.time_period');
  // Today there are more than Chrome 25 had.
  $('clear-browser-data-time-period').value = period <= 4 ? period : 0;
  updateClearData();
  openBox('clear-browser-data-overlay');
}

function clearDataBoxes() {
  return Array.from(document.querySelectorAll('#clear-data-checkboxes input'));
}

function updateClearData() {
  $('clear-browser-data-commit').disabled = isClearing ||
      !clearDataBoxes().some(function(box) { return box.checked; });
}

var isClearing = false;
function setClearing(clearing) {
  isClearing = clearing;
  $('clear-browser-data-overlay').classList.toggle('clearing', clearing);
  $('clear-browser-data-dismiss').disabled = clearing;
  $('clear-browser-data-time-period').disabled = clearing;
  if (clearing)
    clearDataBoxes().forEach(function(box) { box.disabled = true; });
  else
    showAll();
  updateClearData();
}

function initClearData() {
  $('privacyClearDataButton').onclick = showClearData;
  $('clear-browser-data-dismiss').onclick = closeBox;
  $('clear-data-checkboxes').addEventListener('change', updateClearData);
  $('clear-browser-data-time-period').onchange = function() {
    save('browser.clear_data.time_period', Number(this.value));
  };
  $('clear-browser-data-commit').onclick = function() {
    var items = clearDataBoxes().filter(function(box) {
      return box.checked;
    }).map(function(box) { return box.getAttribute('pref'); });
    var period = Number($('clear-browser-data-time-period').value);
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
  $('profiles-single-message').hidden = many;
  $('profiles-delete').textContent =
      T(many ? 'Delete...' : 'Delete this user');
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
        T('$1 (current)').replace('$1', function() { return user.name; }) :
        user.name;
    var remove = row.appendChild(document.createElement('button'));
    remove.className = 'raw-button row-delete-button custom-appearance';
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
      T('Are you sure you want to delete "$1" and all the data associated ' +
        'with it from this computer? This cannot be undone!')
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
  document.querySelectorAll('.close-button').forEach(function(button) {
    button.addEventListener('click', closeBox);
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
  initSearchField();
  initClearData();
  var usersReady = initUsers();
  $('themes-gallery').onclick = function() {
    window.open('https://chromewebstore.google.com/category/themes');
  };
  $('themes-reset').onclick = function() {
    chrome.send('useDefaultTheme');
  };
  $('proxiesConfigureButton').onclick = function() {
    chrome.send('showProxySettings');
  };
  $('advanced-settings-expander').onclick = function() {
    toggleAdvanced($('advanced-settings').hidden);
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
