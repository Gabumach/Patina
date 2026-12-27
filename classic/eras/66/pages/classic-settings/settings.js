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
  md.message('This change needs a restart. Your tabs will open again.',
      'Relaunch', function() { location.href = 'chrome://restart/'; });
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
  var line = row('Person 1');
  line.classList.add('person');
  line.prepend(md.icon('person'));
  var name = line.querySelector('.text');
  function show(info) { name.textContent = info.name; }
  listeners['profile-info-changed'] = show;
  ask('getProfileInfo').then(show);
  line.appendChild(md.button('Sign in to $brand{short}', function() {
    location.href = 'chrome://settings/people';
  }, 'blue'));
  return line;
}

function themes() {
  var line = link('Themes',
      'https://chromewebstore.google.com/category/themes',
      'Open Chrome Web Store');
  return line;
}

function resetTheme() {
  var line = row('Reset to default theme');
  line.appendChild(md.button('Reset', function() {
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
  var ntp = choice('New Tab page', true);
  var other = choice('', false);
  other.nextSibling.remove();
  var field = other.parentNode.appendChild(md.make('input', 'field'));
  field.placeholder = 'Enter custom web address';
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
  var line = row('Page zoom');
  var select = line.appendChild(md.make('select', 'field'));
  select.setAttribute('aria-label', 'Page zoom');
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
  var line = row('Search engine used in the address bar');
  var select = line.appendChild(md.make('select', 'field'));
  select.setAttribute('aria-label', 'Search engine');
  function show(lists) {
    select.textContent = '';
    (lists.defaults || []).forEach(function(engine) {
      select.add(new Option(engine.displayName.replace(/ \(Default\)$/, ''),
                            engine.modelIndex, false, engine.default));
    });
    select.disabled = !select.length ||
        isLocked('default_search_provider_data.template_url_data');
  }
  listeners['search-engines-changed'] = show;
  ask('getSearchEnginesList').then(show);
  select.onchange = function() {
    // 0: changed in the settings.
    chrome.send('setDefaultSearchEngine', [Number(select.value), 0, false]);
  };
  return line;
}

function defaultBrowser() {
  var line = row('Default browser', '');
  var button = line.appendChild(md.button('Make default', function() {
    chrome.send('setAsDefaultBrowser');
  }, 'blue'));
  function show(state) {
    button.hidden = state.isDefault || !state.canBeDefault ||
        state.isDisabledByPolicy;
    line.about.textContent = state.isDefault ?
        '$brand{short} is your default browser' :
        state.canBeDefault && !state.isUnknownError ?
        'Make $brand{short} the default browser' :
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
    var field = md.field('Site URL', urls[at]);
    md.dialog(at < urls.length ? 'Edit page' : 'Add a new page', [field],
        [['Cancel'], [at < urls.length ? 'Save' : 'Add', function() {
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
      var more = md.iconButton('more', 'More actions', function() {
        md.menu(more, [
          ['Edit', function() { change(n); }],
          ['Remove', function() {
            saveAll(urls.filter(function(one, at) { return at != n; }));
          }],
        ]);
      });
      more.hidden = locked;
      line.appendChild(more);
    });
    if (locked)
      return;
    [['Add a new page', function() { change(urls.length); }],
     ['Use current pages', function() {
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
  var line = row('Location', '');
  var button = line.appendChild(md.button('Change', function() {
    chrome.send('selectDownloadLocation');
  }, 'blue'));
  updates.push(function() {
    line.about.textContent = valueOf('download.default_directory') || '';
    button.disabled = isLocked('download.default_directory');
  });
  return line;
}

function autoOpen() {
  var line = row('Open certain file types automatically after downloading');
  line.hidden = true;
  line.appendChild(md.button('Clear', function() {
    chrome.send('resetAutoOpenFileTypes');
  }, 'blue'));
  listeners['auto-open-downloads-changed'] = function(isUsed) {
    line.hidden = !isUsed;
  };
  chrome.send('initializeDownloads');
  return line;
}

// ---- The page. The first five are what you see at once in Chrome 66.

var SECTIONS = [
  ['People', function() { return [
    person(),
    link('Sync and Google services', 'syncSetup'),
    link('$brand{short} name and picture',
         'manageProfile'),
    link('Import bookmarks and settings', 'importData'),
  ]; }],
  ['Autofill', function() { return [
    toggle('Autofill forms', 'autofill.profile_enabled',
           'Fill out forms in a single click'),
    link('Addresses and payment methods', 'autofill'),
    toggle('Offer to save passwords', 'credentials_enable_service'),
    toggle('Warn you if a password was found in a data breach',
           'generated.password_leak_detection'),
    link('Manage passwords', 'chrome://password-manager/'),
  ]; }],
  ['Appearance', function() { return [
    themes(),
    resetTheme(),
    toggle('Show home button', 'browser.show_home_button'),
    homePage(),
    toggle('Show bookmarks bar', 'bookmark_bar.show_on_all_tabs'),
    toggle('Show tab groups in bookmarks bar', 'bookmark_bar.show_tab_groups'),
    toggle('Show tab search button', 'tab_search.pinned_to_tabstrip'),
    toggle('Show tab preview images', 'browser.hovercard.image_previews_enabled'),
    toggle('Show tab memory usage', 'browser.hovercard.memory_usage_enabled'),
    choose('Font size', 'webkit.webprefs.default_font_size', [
      [9, 'Very small'], [12, 'Small'], [16, 'Medium (Recommended)'],
      [20, 'Large'], [24, 'Very large']]),
    link('Customize fonts', 'fonts'),
    zoom(),
    link('Eras, name and logo', 'chrome://flags/#classic-era',
         'Now: $era{name}'),
  ]; }],
  ['Search engine', function() { return [
    searchEngine(),
    link('Manage search engines', 'searchEngines'),
  ]; }],
  ['Default browser', function() { return [defaultBrowser()]; }],
  ['On startup', function() { return [
    radio('Open the New Tab page', 'session.restore_on_startup', 5),
    radio('Continue where you left off', 'session.restore_on_startup', 1),
    radio('Open a specific page or set of pages',
          'session.restore_on_startup', 4),
    startupPages(),
  ]; }],
  'Advanced',
  ['Privacy and security', function() { return [
    toggle('Use a prediction service to help complete searches and URLs typed ' +
           'in the address bar', 'search.suggest_enabled'),
    toggle('Use a prediction service to load pages more quickly',
           'net.network_prediction_options', undefined, [0, 2]),
    toggle('Extended preloading', 'net.network_prediction_options', undefined,
           [3, 0], 2),
    toggle('Protect you and your device from dangerous sites',
           'generated.safe_browsing', undefined, [1, 0]),
    toggle('Enhanced protection', 'generated.safe_browsing', undefined,
           [2, 1], 0),
    toggle('Send a "Do Not Track" request with your browsing traffic',
           'enable_do_not_track'),
    toggle('Block third-party cookies',
           'generated.third_party_cookie_blocking_setting', undefined, [0, 1]),
    toggle('Always use secure connections',
           'generated.https_first_mode_enabled', undefined, [3, 0]),
    toggle('Make searches and browsing better',
           'url_keyed_anonymized_data_collection.enabled',
           'Sends URLs of pages you visit to Google'),
    link('Manage certificates', 'chrome://certificate-manager/',
         'Manage HTTPS/SSL certificates and settings'),
    link('Content settings', 'content',
         'Control what information websites can use and what content they can ' +
         'show you'),
    link('Security', 'security'),
    link('Clear browsing data', 'clearBrowserData',
         'Clear history, cookies, cache, and more'),
  ]; }],
  ['Languages', function() { return [
    link('Language', 'languages'),
    toggle('Offer to translate pages that aren\'t in a language you read',
           'translate.enabled'),
    toggle('Spell check', 'browser.enable_spellchecking'),
  ]; }],
  ['Downloads', function() { return [
    downloadFolder(),
    toggle('Ask where to save each file before downloading',
           'download.prompt_for_download'),
    toggle('Show downloads when they\'re done',
           'download_bubble.partial_view_enabled'),
    autoOpen(),
  ]; }],
  ['Performance', function() { return [
    toggle('Free up memory from tabs that aren\'t used',
           'performance_tuning.high_efficiency_mode.state', undefined, [2, 0]),
    choose('How soon tabs are freed',
           'performance_tuning.high_efficiency_mode.aggressiveness',
           [[0, 'Moderate'], [1, 'Balanced (recommended)'], [2, 'Maximum']]),
    link('Sites that always stay active', 'performance'),
  ]; }],
  ['Accessibility', function() { return [
    toggle('Show a quick highlight on the focused object',
           'settings.a11y.focus_highlight'),
    toggle('Navigate pages with a text cursor',
           'settings.a11y.caretbrowsing.enabled'),
    link('Add accessibility features',
         'https://chromewebstore.google.com/category/extensions/make_chrome_yours/accessibility'),
    link('More accessibility settings', 'accessibility'),
  ]; }],
  ['System', function() { return [
    toggle('Continue running background apps when $brand{long} is closed',
           'background_mode.enabled'),
    toggle('Use hardware acceleration when available',
           'hardware_acceleration_mode.enabled'),
    link('All settings of today', 'people'),
    link('Open proxy settings', function() { chrome.send('showProxySettings'); }),
  ]; }],
  ['Reset and clean up', function() { return [
    link('Restore settings to their original defaults', 'resetProfileSettings'),
  ]; }],
];

// ---- Drawing it

var bar = md.toolbar({
  title: 'Settings',
  search: 'Search settings',
  onsearch: search,
  menu: function() {
    var entries = SECTIONS.map(function(section) {
      return section == 'Advanced' ? null : {text: section[0],
        action: function() { goTo(section[0]); }};
    });
    md.drawer('Settings', entries.concat([null,
      {text: 'Extensions', icon: 'open', action: function() {
        md.open('chrome://extensions/');
      }},
      {text: 'About $brand{short}', action: function() {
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

var advanced = md.make('button', 'button', 'Advanced');
advanced.id = 'advanced';
advanced.appendChild(md.icon('down'));
advanced.onclick = function() {
  isOpen = !isOpen;
  showParts();
};
var nothing = page.appendChild(md.make('div', 'empty', 'No search results found'));
page.insertBefore(advanced, parts['Privacy and security']);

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
});
var asked = new URLSearchParams(location.search).get('search') || '';
md.searchField.value = asked;
search(asked);
