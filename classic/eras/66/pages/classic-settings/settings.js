// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The settings page is a list: SECTIONS says what is on it, the rest of the file
// draws it. To add a setting, add a line. `pref` is its name, the same as in
// Chromium's own settings; the list of those is in
// chrome/browser/extensions/api/settings_private/prefs_util.cc.

// ---- Talking to the browser

// chrome.send() with an answer: today's settings page does it like this too.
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
  updateAll();
}

// ---- What a row can be. Each one makes an element; what has to change later is
// in `updates`.

var updates = [];
function updateAll() {
  updates.forEach(function(update) { update(); });
}

function row(title, about) {
  var line = md.make('div', 'row');
  var text = line.appendChild(md.make('div', 'text', title));
  if (about !== undefined)
    line.about = text.appendChild(md.make('small', '', about));
  return line;
}

// Goes to a page of today's settings, or to any address.
function link(title, page, about) {
  var line = md.make('button', 'row');
  var text = line.appendChild(md.make('div', 'text', title));
  if (about !== undefined)
    line.about = text.appendChild(md.make('small', '', about));
  var outside = /^https?:|^chrome:/.test(page);
  line.appendChild(md.icon(outside ? 'open' : 'right'));
  line.onclick = typeof page == 'function' ? page : function() {
    if (/^https?:/.test(page))
      md.open(page);
    else
      location.href = outside ? page : 'chrome://settings/' + page;
  };
  return line;
}

// Does something on this page.
function action(title, run, about) {
  var line = link(title, run, about);
  line.lastElementChild.replaceWith(md.icon('right'));
  return line;
}

// `values`: [on, off] for a setting that is a number. `parentOff`: it belongs to
// the row above, and this is the number with which that one is off.
function toggle(title, pref, about, values, parentOff) {
  var line = row(title, about);
  if (parentOff !== undefined)
    line.classList.add('inner');
  var control = md.check('switch', false, function(on) {
    save(pref, values ? values[on ? 0 : 1] : on);
    // Addresses and cards are two settings today.
    if (pref == 'autofill.profile_enabled')
      save('autofill.credit_card_enabled', on);
    if (pref == 'hardware_acceleration_mode.enabled')
      offerRestart();
  });
  control.setAttribute('aria-label', title);
  line.appendChild(control);
  updates.push(function() {
    var value = valueOf(pref);
    // Off is one number, on can be several.
    control.checked = !values ? !!value : parentOff !== undefined ?
        value === values[0] : value !== undefined && value !== values[1];
    control.disabled = isLocked(pref) ||
        parentOff !== undefined && value === parentOff;
    line.classList.toggle('locked', control.disabled);
  });
  return line;
}

function choose(title, pref, options, about) {
  var line = row(title, about);
  var select = line.appendChild(md.make('select', 'field'));
  select.setAttribute('aria-label', title);
  options.forEach(function(option) { select.add(new Option(option[1])); });
  select.selectedIndex = -1;
  select.onchange = function() { save(pref, options[select.selectedIndex][0]); };
  updates.push(function() {
    select.selectedIndex = options.findIndex(function(option) {
      return option[0] === valueOf(pref);
    });
    select.disabled = isLocked(pref);
  });
  return line;
}

function radio(title, pref, value) {
  var line = md.make('div', 'row radio-row');
  var button = line.appendChild(md.make('input', 'radio'));
  button.type = 'radio';
  button.name = pref;
  button.id = pref + value;
  var label = line.appendChild(md.make('label', '', title));
  label.htmlFor = button.id;
  button.onchange = function() { save(pref, value); };
  updates.push(function() {
    button.checked = valueOf(pref) === value;
    button.disabled = isLocked(pref);
  });
  return line;
}

function offerRestart() {
  md.message(T('This change needs a restart. Your tabs will open again.'),
      T('Relaunch'), function() { location.href = 'chrome://restart/'; });
}

// ---- The rows that are special

// "example.com" -> http://example.com/
function toUrl(text) {
  text = text.trim();
  if (text && !/^[a-z][a-z0-9+.-]*:/i.test(text))
    text = 'http://' + text;
  try {
    return new URL(text).href;
  } catch (e) {
    return '';
  }
}

function person() {
  var line = row(T('Person 1'));
  line.classList.add('person');
  line.prepend(md.icon('person'));
  var name = line.querySelector('.text');
  name.onclick = showPerson;
  var picture = md.make('img', 'icon');
  function showPicture() {
    ask('getUsers').then(function(info) {
      var user = info.users.find(function(user) { return user.isCurrent; });
      var has = !!user && user.hasPicture;
      if (has)
        picture.src = user.picture;
      var old = line.firstElementChild;
      var figure = has ? picture : old == picture ? md.icon('person') : old;
      if (figure != old)
        old.replaceWith(figure);
    });
  }
  function show(info) {
    name.textContent = info.name;
    showPicture();
  }
  listeners['profile-info-changed'] = show;
  ask('getProfileInfo').then(show);
  var button = line.appendChild(md.button(T('Sign in to $brand{short}'),
      function() { location.href = 'chrome://settings/people'; }, 'blue'));
  whenSignedIn.push(function(is) { button.hidden = is; });
  return line;
}

// Called with true or false, when that changes.
var whenSignedIn = [];
function askWhetherSignedIn() {
  function show(status) {
    // 0: signed out. 3: signed in to the web only.
    var is = status.signedInState == 1 || status.signedInState == 2 ||
        status.signedInState == 4;
    whenSignedIn.forEach(function(tell) { tell(is); });
  }
  listeners['sync-status-changed'] = show;
  ask('SyncSetupGetSyncStatus').then(show);
}

function whySignIn() {
  var line = row(T('Sign in to get your bookmarks, history, passwords, and ' +
      'other settings on all your devices. You\'ll also automatically be ' +
      'signed in to your Google services.') + ' ');
  var a = line.firstChild.appendChild(md.make('a', '', T('Learn more')));
  a.href = 'https://support.google.com/chrome/answer/165139';
  a.target = '_blank';
  whenSignedIn.push(function(is) { line.hidden = is; });
  return line;
}

function sync() {
  var line = link(T('Sync and Google services'), 'syncSetup');
  line.hidden = true;
  whenSignedIn.push(function(is) { line.hidden = !is; });
  return line;
}

function homeButton() {
  var line = toggle(T('Show home button'), 'browser.show_home_button', '');
  updates.push(function() {
    line.about.textContent = !valueOf('browser.show_home_button') ? T('Disabled') :
        valueOf('homepage_is_newtabpage') || !valueOf('homepage') ?
        T('New Tab page') : valueOf('homepage');
  });
  return line;
}

function themes() {
  var line = link(T('Themes'),
      'https://chromewebstore.google.com/category/themes',
      T('Open Chrome Web Store'));
  return line;
}

function resetTheme() {
  var line = row(T('Reset to default theme'));
  line.appendChild(md.button(T('Reset'), function() {
    chrome.send('useDefaultTheme');
  }, 'blue'));
  return line;
}

function homePage() {
  var box = md.make('div');
  function choice(title, isNtp) {
    var line = box.appendChild(md.make('div', 'row radio-row'));
    var button = line.appendChild(md.make('input', 'radio'));
    button.type = 'radio';
    button.name = 'home';
    button.id = 'home' + isNtp;
    button.onchange = function() { save('homepage_is_newtabpage', isNtp); };
    line.appendChild(md.make('label', '', title)).htmlFor = button.id;
    return button;
  }
  var ntp = choice(T('New Tab page'), true);
  var other = choice('', false);
  other.nextSibling.remove();
  var field = other.parentNode.appendChild(md.make('input', 'field'));
  field.placeholder = T('Enter custom web address');
  field.style.maxWidth = 'none';
  field.onchange = function() {
    var url = toUrl(field.value);
    if (url)
      save('homepage', url);
    save('homepage_is_newtabpage', !url);
  };
  updates.push(function() {
    var locked = isLocked('homepage') && isLocked('homepage_is_newtabpage');
    box.hidden = !valueOf('browser.show_home_button');
    ntp.checked = !!valueOf('homepage_is_newtabpage') || !valueOf('homepage');
    other.checked = !ntp.checked;
    ntp.disabled = other.disabled = field.disabled = locked;
    if (document.activeElement != field)
      field.value = valueOf('homepage') || '';
  });
  return box;
}

function zoom() {
  var line = row(T('Page zoom'));
  var select = line.appendChild(md.make('select', 'field'));
  select.setAttribute('aria-label', T('Page zoom'));
  var steps = [25, 33, 50, 67, 75, 80, 90, 100, 110, 125, 150, 175, 200, 250,
               300, 400, 500];
  chrome.settingsPrivate.getDefaultZoom(function(now) {
    steps.forEach(function(percent) {
      select.add(new Option(percent + '%', percent / 100, false,
                            Math.round(now * 100) == percent));
    });
  });
  select.onchange = function() {
    chrome.settingsPrivate.setDefaultZoom(Number(select.value));
  };
  return line;
}

function searchEngine() {
  var line = row(T('Search engine used in the address bar'));
  var select = line.appendChild(md.make('select', 'field'));
  select.setAttribute('aria-label', T('Search engine'));
  var suggestLine = row(T('Suggestions URL'),
                        T('Optional (%s for query)'));
  var suggest = suggestLine.appendChild(md.make('input', 'field'));
  suggest.type = 'text';
  suggest.placeholder = 'Optional (%s for query)';
  suggest.setAttribute('aria-label', T('Suggestions URL'));
  suggest.style.width = '280px';
  function show(lists) {
    select.textContent = '';
    var current = null;
    (lists.defaults || []).forEach(function(engine) {
      select.add(new Option(engine.displayName.replace(/ \(Default\)$/, ''),
                            engine.modelIndex, false, engine.default));
      if (engine.default)
        current = engine;
    });
    var locked = isLocked('default_search_provider_data.template_url_data');
    select.disabled = !select.length || locked;
    if (document.activeElement !== suggest) {
      suggest.value = current ? (current.suggestUrl || '') : '';
      suggest.style.borderColor = '';
    }
    suggest.disabled = !current || !current.canBeEdited || locked;
  }
  listeners['search-engines-changed'] = show;
  ask('getSearchEnginesList').then(show);
  select.onchange = function() {
    // 0: changed in the settings.
    chrome.send('setDefaultSearchEngine', [Number(select.value), 0, false]);
  };
  suggest.oninput = function() { suggest.style.borderColor = ''; };
  suggest.onchange = function() {
    ask('setDefaultSearchSuggestionsUrl', suggest.value).then(function(ok) {
      suggest.style.borderColor = ok ? '' : '#d93025';
    });
  };
  return [line, suggestLine];
}

function defaultBrowser() {
  var line = row(T('Default browser'), '');
  var button = line.appendChild(md.button(T('Make default'), function() {
    chrome.send('setAsDefaultBrowser');
  }, 'blue'));
  function show(state) {
    button.hidden = state.isDefault || !state.canBeDefault ||
        state.isDisabledByPolicy;
    line.about.textContent = state.isDefault ?
        '$brand{short} is your default browser' :
        state.canBeDefault && !state.isUnknownError ?
        T('Make $brand{short} the default browser') :
        '$brand{short} cannot determine or set the default browser';
  }
  listeners['browser-default-state-changed'] = show;
  ask('requestDefaultBrowserState').then(show);
  return line;
}

// "Open a specific page or set of pages"
function startupPages() {
  var box = md.make('div');
  function saveAll(urls) { save('session.startup_urls', urls); }
  function change(at) {
    var urls = (valueOf('session.startup_urls') || []).slice();
    var field = md.field(T('Site URL'), urls[at]);
    md.dialog(at < urls.length ? T('Edit page') : T('Add a new page'), [field],
        [[T('Cancel')], [at < urls.length ? T('Save') : T('Add'), function() {
          var url = toUrl(field.input.value);
          if (!url)
            return false;
          urls[at] = url;
          saveAll(urls);
        }, 'main']]);
  }
  var shown;
  updates.push(function() {
    var urls = valueOf('session.startup_urls') || [];
    var locked = isLocked('session.startup_urls');
    box.hidden = valueOf('session.restore_on_startup') !== 4;
    var now = JSON.stringify([urls, locked]);
    if (now == shown)
      return;
    shown = now;
    box.textContent = '';
    urls.forEach(function(url, n) {
      var line = box.appendChild(md.make('div', 'row inner'));
      line.appendChild(md.make('div', 'text', url));
      var more = md.iconButton('more', T('More actions'), function() {
        md.menu(more, [
          [T('Edit'), function() { change(n); }],
          [T('Remove'), function() {
            saveAll(urls.filter(function(one, at) { return at != n; }));
          }],
        ]);
      });
      more.hidden = locked;
      line.appendChild(more);
    });
    if (locked)
      return;
    [[T('Add a new page'), function() { change(urls.length); }],
     [T('Use current pages'), function() {
       chrome.tabs.query({currentWindow: true}, function(tabs) {
         saveAll(tabs.map(function(tab) { return tab.url; })
                     .filter(function(url) {
                       return url && !/^chrome:\/\/settings/.test(url);
                     }));
       });
     }]].forEach(function(one) {
      var line = box.appendChild(md.make('div', 'row inner'));
      var a = line.appendChild(md.make('a', '', one[0]));
      a.href = '#';
      a.onclick = function(e) {
        e.preventDefault();
        one[1]();
      };
    });
  });
  return box;
}

function downloadFolder() {
  var line = row(T('Location'), '');
  var button = line.appendChild(md.button(T('Change'), function() {
    chrome.send('selectDownloadLocation');
  }, 'blue'));
  updates.push(function() {
    line.about.textContent = valueOf('download.default_directory') || '';
    button.disabled = isLocked('download.default_directory');
  });
  return line;
}

function autoOpen() {
  var line = row(T('Open certain file types automatically after downloading'));
  line.hidden = true;
  line.appendChild(md.button(T('Clear'), function() {
    chrome.send('resetAutoOpenFileTypes');
  }, 'blue'));
  listeners['auto-open-downloads-changed'] = function(isUsed) {
    line.hidden = !isUsed;
  };
  chrome.send('initializeDownloads');
  return line;
}

// ---- Dialogs. Both also have an address, see openDialogFromAddress().

function showClearData() {
  var period = md.make('select', 'field');
  [T('Last hour'), T('Last 24 hours'), T('Last 7 days'), T('Last 4 weeks'),
   T('All time')].forEach(function(text) { period.add(new Option(text)); });
  var last = valueOf('browser.clear_data.time_period');
  // Today there are more than Chrome 66 had.
  period.selectedIndex = last <= 4 ? last : 0;
  var range = md.make('label', 'clear-range', T('Time range'));
  range.appendChild(period);

  var checks = [
    [T('Browsing history'), 'browsing_history'],
    [T('Download history'), 'download_history'],
    [T('Cookies and other site data'), 'cookies'],
    [T('Cached images and files'), 'cache'],
    [T('Passwords'), 'passwords'],
    [T('Autofill form data'), 'form_data'],
    [T('Content settings'), 'site_settings'],
    [T('Hosted app data'), 'hosted_apps_data'],
  ].map(function(entry) {
    var pref = 'browser.clear_data.' + entry[1];
    var line = md.make('div', 'clear-item');
    var check = md.check('checkbox', !!valueOf(pref), update);
    check.setAttribute('aria-label', entry[0]);
    line.append(check, md.make('span', '', entry[0]));
    return {line: line, check: check, pref: pref};
  });
  function chosen() {
    return checks.filter(function(one) { return one.check.checked; });
  }
  function update() {
    commit.disabled = !chosen().length;
  }

  var commit = document.createElement('button');  // Until there's the real one.
  var close = md.dialog(T('Clear browsing data'),
      [range].concat(checks.map(function(one) { return one.line; })), [
        [T('Cancel')],
        [T('Clear data'), function() {
          save('browser.clear_data.time_period', period.selectedIndex);
          checks.forEach(function(one) { save(one.pref, one.check.checked); });
          commit.disabled = true;
          ask('clearData', chosen().map(function(one) { return one.pref; }),
              period.selectedIndex).then(function() { close(); });
          return false;
        }, 'main'],
      ]);
  commit = document.querySelector('.dialog .buttons .main');
  update();
}

var OLD_PICTURES = 26;
function showPerson() {
  ask('getUsers').then(function(users) {
    var user = users.users.find(function(one) { return one.isCurrent; });
    if (!user)
      return;
    var name = md.field(T('Name'), user.name);
    var pictures = md.make('div', 'pictures');
    var index = user.index;
    for (var i = 0; i < OLD_PICTURES; i++) {
      var one = pictures.appendChild(md.make('button', i == index ? 'on' : ''));
      one.appendChild(md.make('img')).src =
          'chrome://theme/IDR_PROFILE_AVATAR_' + i;
      one.onclick = function(i) {
        index = i;
        Array.from(pictures.children).forEach(function(other, at) {
          other.className = at == i ? 'on' : '';
        });
      }.bind(null, i);
    }
    // The last one is a picture of your own.
    var own = user.ownPicture;
    var ownButton = pictures.appendChild(md.make('button', own ? 'own on' : 'own'));
    ownButton.title = T('Choose a picture...');
    var ownImage = ownButton.appendChild(md.make('img'));
    ownImage.hidden = !own;
    if (own)
      ownImage.src = own;
    ownButton.onclick = function() {
      choosePicture(192, true, function(data) {
        own = ownImage.src = data;
        ownImage.hidden = false;
        index = OLD_PICTURES;
        Array.from(pictures.children).forEach(function(other) {
          other.className = other == ownButton ? 'own on' : '';
        });
      }, function() { alert(T('That file is not a picture.')); });
    };
    md.dialog(T('Edit person'), [name, pictures], [
      [T('Cancel')],
      [T('Save'), function() {
        var text = name.input.value.trim();
        if (!text)
          return false;
        if (text != user.name)
          chrome.send('setProfileName', [text]);
        if (index == OLD_PICTURES) {
          if (own != user.ownPicture)
            chrome.send('setUserPicture', [own]);
        } else if (index >= 0 && index != user.index) {
          chrome.send('setProfileIconToDefaultAvatar', [index]);
        }
      }, 'main'],
    ]);
  });
}

// chrome://settings/clearBrowserData and chrome://settings/manageProfile are
// dialogs on this page. The browser puts the name behind the #.
function openDialogFromAddress() {
  if (document.querySelector('.dialog'))
    return;
  if (location.hash == '#clearBrowserData')
    showClearData();
  else if (location.hash == '#manageProfile')
    showPerson();
}

// ---- The page. The first five are what you see at once in Chrome 66.

var SECTIONS = [
  [T('People'), function() { return [
    person(),
    whySignIn(),
    sync(),
    action(T('Manage other people'), function() { chrome.send('showUsers'); }),
    link(T('Import bookmarks and settings'), 'importData'),
  ]; }],
  [T('Appearance'), function() { return [
    themes(),
    resetTheme(),
    homeButton(),
    homePage(),
    toggle(T('Show bookmarks bar'), 'bookmark_bar.show_on_all_tabs'),
    toggle(T('Show tab groups in bookmarks bar'), 'bookmark_bar.show_tab_groups'),
    toggle(T('Show tab search button'), 'tab_search.pinned_to_tabstrip'),
    toggle(T('Show tab preview images'), 'browser.hovercard.image_previews_enabled'),
    toggle(T('Show tab memory usage'), 'browser.hovercard.memory_usage_enabled'),
    choose(T('Font size'), 'webkit.webprefs.default_font_size', [
      [9, T('Very small')], [12, T('Small')], [16, T('Medium (Recommended)')],
      [20, T('Large')], [24, T('Very large')]]),
    link(T('Customize fonts'), 'fonts'),
    zoom(),
    link(T('Eras, name and logo'), 'chrome://flags/#classic-era',
         T('Now: $era{name}')),
  ]; }],
  [T('Search engine'), function() { return searchEngine().concat([
    link(T('Manage search engines'), 'searchEngines'),
  ]); }],
  [T('Default browser'), function() { return [defaultBrowser()]; }],
  [T('On startup'), function() { return [
    radio(T('Open the New Tab page'), 'session.restore_on_startup', 5),
    radio(T('Continue where you left off'), 'session.restore_on_startup', 1),
    radio(T('Open a specific page or set of pages'),
          'session.restore_on_startup', 4),
    startupPages(),
  ]; }],
  T('Advanced'),
  [T('Privacy and security'), function() { return [
    toggle(T('Use a prediction service to help complete searches and URLs typed ' +
           'in the address bar'), 'search.suggest_enabled'),
    toggle(T('Use a prediction service to load pages more quickly'),
           'net.network_prediction_options', undefined, [0, 2]),
    toggle(T('Extended preloading'), 'net.network_prediction_options', undefined,
           [3, 0], 2),
    toggle(T('Protect you and your device from dangerous sites'),
           'generated.safe_browsing', undefined, [1, 0]),
    toggle(T('Enhanced protection'), 'generated.safe_browsing', undefined,
           [2, 1], 0),
    toggle(T('Send a "Do Not Track" request with your browsing traffic'),
           'enable_do_not_track'),
    toggle(T('Block third-party cookies'),
           'generated.third_party_cookie_blocking_setting', undefined, [0, 1]),
    toggle(T('Always use secure connections'),
           'generated.https_first_mode_enabled', undefined, [3, 0]),
    toggle(T('Make searches and browsing better'),
           'url_keyed_anonymized_data_collection.enabled',
           T('Sends URLs of pages you visit to Google')),
    link(T('Manage certificates'), 'chrome://certificate-manager/',
         T('Manage HTTPS/SSL certificates and settings')),
    link(T('Content settings'), 'content',
         T('Control what information websites can use and what content they can ' +
         'show you')),
    link(T('Security'), 'security'),
    action(T('Clear browsing data'), showClearData,
           T('Clear history, cookies, cache, and more')),
  ]; }],
  [T('Passwords and forms'), function() { return [
    toggle(T('Autofill forms'), 'autofill.profile_enabled',
           T('Fill out forms in a single click')),
    link(T('Addresses and payment methods'), 'autofill'),
    toggle(T('Offer to save passwords'), 'credentials_enable_service'),
    toggle(T('Warn you if a password was found in a data breach'),
           'generated.password_leak_detection'),
    link(T('Manage passwords'), 'chrome://password-manager/'),
  ]; }],
  [T('Languages'), function() { return [
    link(T('Language'), 'languages'),
    toggle(T('Offer to translate pages that aren\'t in a language you read'),
           'translate.enabled'),
    toggle(T('Spell check'), 'browser.enable_spellchecking'),
  ]; }],
  [T('Downloads'), function() { return [
    downloadFolder(),
    toggle(T('Ask where to save each file before downloading'),
           'download.prompt_for_download'),
    toggle(T('Show downloads when they\'re done'),
           'download_bubble.partial_view_enabled'),
    autoOpen(),
  ]; }],
  [T('Performance'), function() { return [
    toggle(T('Free up memory from tabs that aren\'t used'),
           'performance_tuning.high_efficiency_mode.state', undefined, [2, 0]),
    choose(T('How soon tabs are freed'),
           'performance_tuning.high_efficiency_mode.aggressiveness',
           [[0, T('Moderate')], [1, T('Balanced (recommended)')], [2, T('Maximum')]]),
    link(T('Sites that always stay active'), 'performance'),
  ]; }],
  [T('Accessibility'), function() { return [
    toggle(T('Show a quick highlight on the focused object'),
           'settings.a11y.focus_highlight'),
    toggle(T('Navigate pages with a text cursor'),
           'settings.a11y.caretbrowsing.enabled'),
    link(T('Add accessibility features'),
         'https://chromewebstore.google.com/category/extensions/make_chrome_yours/accessibility'),
    link(T('More accessibility settings'), 'accessibility'),
  ]; }],
  [T('System'), function() { return [
    toggle(T('Continue running background apps when $brand{long} is closed'),
           'background_mode.enabled'),
    toggle(T('Use hardware acceleration when available'),
           'hardware_acceleration_mode.enabled'),
    link(T('All settings of today'), 'people'),
    link(T('Open proxy settings'), function() { chrome.send('showProxySettings'); }),
  ]; }],
  [T('Reset and clean up'), function() { return [
    link(T('Restore settings to their original defaults'), 'resetProfileSettings'),
  ]; }],
];

// ---- Drawing it

var bar = md.toolbar({
  title: T('Settings'),
  search: T('Search settings'),
  onsearch: search,
  menu: function() {
    var entries = SECTIONS.map(function(section) {
      return section == 'Advanced' ? null : {text: section[0],
        action: function() { goTo(section[0]); }};
    });
    md.drawer(T('Settings'), entries.concat([null,
      {text: T('Extensions'), icon: 'open', action: function() {
        md.open('chrome://extensions/');
      }},
      {text: T('About $brand{short}'), action: function() {
        location.href = 'chrome://help/';
      }}]));
  },
});
var page = md.main.appendChild(md.make('div'));
page.id = 'page';
var parts = {};
var isOpen = false;
var isAdvanced = false;
var words = '';

SECTIONS.forEach(function(section) {
  if (section == 'Advanced') {
    isAdvanced = true;
    return;
  }
  var part = page.appendChild(md.make('section'));
  part.dataset.advanced = isAdvanced ? 1 : '';
  part.appendChild(md.make('h2', '', section[0]));
  var card = part.appendChild(md.make('div', 'card'));
  section[1]().forEach(function(line) { card.appendChild(line); });
  parts[section[0]] = part;
});

askWhetherSignedIn();

var advanced = md.make('button', 'button', T('Advanced'));
advanced.id = 'advanced';
advanced.appendChild(md.icon('down'));
advanced.onclick = function() {
  isOpen = !isOpen;
  showParts();
};
var nothing = page.appendChild(md.make('div', 'empty', T('No search results found')));
page.insertBefore(advanced, parts[T('Privacy and security')]);

function showParts() {
  var any = false;
  Object.values(parts).forEach(function(part) {
    var found = !words || part.textContent.toLowerCase().includes(words);
    part.hidden = !found || !words && !isOpen && !!part.dataset.advanced;
    any = any || found;
  });
  advanced.hidden = !!words;
  advanced.classList.toggle('open', isOpen);
  nothing.hidden = any;
}

function goTo(name) {
  isOpen = isOpen || !!parts[name].dataset.advanced;
  words = md.searchField.value = '';
  search('');
  parts[name].scrollIntoView();
  md.main.scrollTop -= 56;
}

// Only the sections that have the words, and those are marked.
function search(text) {
  words = text.toLowerCase();
  page.querySelectorAll('mark').forEach(function(mark) {
    var parent = mark.parentNode;
    parent.replaceChild(document.createTextNode(mark.textContent), mark);
    parent.normalize();
  });
  showParts();
  if (!words)
    return;
  var walker = document.createTreeWalker(page, NodeFilter.SHOW_TEXT);
  var texts = [];
  while (walker.nextNode()) {
    if (!walker.currentNode.parentNode.closest('option, button.button'))
      texts.push(walker.currentNode);
  }
  texts.forEach(function(text) {
    var at = text.data.toLowerCase().indexOf(words);
    if (at < 0)
      return;
    var match = text.splitText(at);
    match.splitText(words.length);
    var mark = md.make('mark');
    match.parentNode.replaceChild(mark, match);
    mark.appendChild(match);
  });
}

chrome.settingsPrivate.onPrefsChanged.addListener(function(changed) {
  changed.forEach(function(pref) { prefs[pref.key] = pref; });
  updateAll();
});
chrome.settingsPrivate.getAllPrefs(function(all) {
  all.forEach(function(pref) { prefs[pref.key] = pref; });
  updateAll();
  openDialogFromAddress();
});
window.addEventListener('hashchange', openDialogFromAddress);
var asked = new URLSearchParams(location.search).get('search') || '';
md.searchField.value = asked;
search(asked);
