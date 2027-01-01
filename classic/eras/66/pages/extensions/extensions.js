// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var api = chrome.developerPrivate;
var infos = [];
var profile = {};
var term = '';
var changed;

var developerSwitch = md.check('switch', false, function(on) {
  api.updateProfileConfiguration({inDeveloperMode: on}).catch(md.quiet);
});
var label = md.make('label', '', T('Developer mode'));
label.appendChild(developerSwitch);
md.toolbar({
  title: T('Extensions'),
  search: T('Search extensions'),
  onsearch: function(text) {
    term = text.toLowerCase();
    if (location.search || location.pathname != '/')
      go('/');
    else
      show();
  },
  menu: function() {
    md.drawer(T('Extensions'), [
      {text: T('My extensions'), icon: 'folder', selected: location.pathname == '/',
        action: function() { go('/'); }},
      {text: T('Keyboard shortcuts'), icon: 'menu',
        selected: location.pathname == '/shortcuts',
        action: function() { go('/shortcuts'); }},
      null,
      {text: T('Get more extensions'), icon: 'open', action: function() {
        md.open('https://chromewebstore.google.com/category/extensions');
      }},
    ]);
  },
  right: [label],
  narrow: 1000,
});

// ---- What the browser says

function load() {
  Promise.all([
    api.getExtensionsInfo({includeDisabled: true, includeTerminated: true}),
    api.getProfileConfiguration(),
  ]).then(function(answers) {
    infos = answers[0].filter(function(info) {
      return info.type != 'THEME' && info.type != 'SHARED_MODULE';
    });
    profile = answers[1];
    developerSwitch.checked = profile.inDeveloperMode;
    developerSwitch.disabled = profile.isDeveloperModeControlledByPolicy;
    show();
  }, md.quiet);
}

// Several things change at once when an extension starts.
function reload() {
  clearTimeout(changed);
  changed = setTimeout(load, 50);
}
api.onItemStateChanged.addListener(reload);
api.onProfileStateChanged.addListener(reload);

function wrong(error) {
  md.message(error && error.message || String(error));
  reload();
}

// ---- Which page

function go(address) {
  history.pushState(null, '', address);
  show();
}
window.onpopstate = function() { show(); };

function show() {
  if (location.pathname == '/configureCommands')
    history.replaceState(null, '', '/shortcuts');
  var id = new URLSearchParams(location.search).get('id');
  var one = infos.find(function(info) { return info.id == id; });
  var top = md.main.scrollTop;
  md.main.textContent = '';
  if (location.pathname == '/shortcuts')
    showShortcuts();
  else if (one)
    showOne(one);
  else
    showCards();
  md.main.scrollTop = top;
}

// ---- What can be done with one

function setEnabled(info, on) {
  chrome.management.setEnabled(info.id, on).catch(wrong);
}

function uninstall(info) {
  chrome.management.uninstall(info.id, {showConfirmDialog: true})
      .then(function() {
        if (location.search)
          go('/');
      }, md.quiet);
}

function setAccess(info, name, on) {
  var update = {extensionId: info.id};
  update[name] = on;
  api.updateExtensionConfiguration(update).catch(wrong);
}

function viewName(info, view) {
  var own = 'chrome-extension://' + info.id + '/';
  var name = view.type == 'EXTENSION_SERVICE_WORKER_BACKGROUND' ?
      'service worker' :
      view.url.indexOf(own) == 0 ? view.url.substr(own.length) : view.url;
  return (/_generated_background_page/.test(name) ? 'background page' : name) +
      (view.incognito ? ' (Incognito)' : '');
}

function viewLink(info, view) {
  var link = md.make('a', '', viewName(info, view));
  link.href = '#';
  link.onclick = function(e) {
    e.preventDefault();
    api.openDevTools({
      extensionId: info.id,
      renderProcessId: view.renderProcessId,
      renderViewId: view.renderViewId,
      isServiceWorker: view.type == 'EXTENSION_SERVICE_WORKER_BACKGROUND',
      incognito: view.incognito,
    }).catch(wrong);
  };
  return link;
}

function problems(info) {
  return info.manifestErrors.concat(info.runtimeErrors).map(function(error) {
    return error.message;
  }).concat(info.runtimeWarnings || []);
}

function showProblems(info) {
  md.dialog(T('Errors'), problems(info).map(function(text) {
    return md.make('p', '', text);
  }), [
    [T('Clear all'), function() {
      api.deleteExtensionErrors({extensionId: info.id}).then(reload, wrong);
    }],
    ['OK', null, 'main'],
  ]);
}

function enableSwitch(info) {
  var control = md.check('switch', info.state == 'ENABLED', function(on) {
    setEnabled(info, on);
  });
  control.disabled = !info.userMayModify;
  control.setAttribute('aria-label', T('Enable') + ' ' + info.name);
  return control;
}

function reloadExtension(info) {
  api.reload(info.id, {failQuietly: true}).then(function() {
    md.message(T('Reloaded'));
  }, wrong);
}

// ---- All of them

function card(info) {
  var box = md.make('div', 'card' + (info.state == 'ENABLED' ? '' : ' off'));
  var top = box.appendChild(md.make('div', 'top'));
  var picture = top.appendChild(md.make('div', 'picture'));
  var image = picture.appendChild(md.make('img'));
  image.src = info.iconUrl;
  image.alt = '';
  if (info.location == 'UNPACKED') {
    var sign = picture.appendChild(md.make('div', 'unpacked'));
    sign.title = T('Loaded from:') + ' ' + info.prettifiedPath;
    sign.appendChild(md.icon('folder'));
  }
  var content = top.appendChild(md.make('div', 'content'));
  var name = content.appendChild(md.make('div', 'name', info.name));
  name.title = info.name;
  if (profile.inDeveloperMode)
    name.appendChild(md.make('span', '', info.version));
  var stopped = info.state == 'TERMINATED';
  content.appendChild(md.make('div', 'about' + (stopped ? ' bad' : ''),
      stopped ? T('This extension has crashed. Reload it to use it again.') :
                info.description));
  if (profile.inDeveloperMode) {
    content.appendChild(md.make('div', 'id', 'ID: ' + info.id));
    var views = content.appendChild(md.make('div', 'views'));
    if (info.views.length) {
      views.append(T('Inspect views') + ' ', viewLink(info, info.views[0]));
      if (info.views.length > 1)
        views.append(', ' + (info.views.length - 1) + ' more...');
    }
  }
  var bottom = box.appendChild(md.make('div', 'bottom'));
  bottom.append(
      md.button(T('Details'), function() { go('/?id=' + info.id); }, 'blue'),
      md.button(T('Remove'), function() { uninstall(info); }, 'blue'));
  bottom.lastChild.disabled = !info.userMayModify;
  if (problems(info).length) {
    bottom.appendChild(
        md.button(T('Errors'), function() { showProblems(info); }, 'bad'));
  }
  bottom.appendChild(md.make('span', 'space'));
  if (stopped || info.location == 'UNPACKED' && info.state == 'ENABLED' &&
      profile.inDeveloperMode) {
    bottom.appendChild(md.iconButton('refresh', T('Reload'), function() {
      reloadExtension(info);
    }));
  }
  bottom.appendChild(enableSwitch(info));
  return box;
}

function showCards() {
  md.main.className = profile.inDeveloperMode ? 'developer' : '';
  if (profile.inDeveloperMode) {
    var row = md.main.appendChild(md.make('div'));
    row.id = 'developer';
    row.append(
        md.button(T('Load unpacked'), function() {
          api.loadUnpacked({failQuietly: true, populateError: true})
              .then(function(error) {
                if (error)
                  wrong({message: error.error});
              }, md.quiet);
        }),
        md.button(T('Pack extension'), packDialog),
        md.make('span', 'space'),
        md.button(T('Update'), function() {
          api.autoUpdate().then(function() {
            md.message(T('Extensions updated'));
            reload();
          }, wrong);
        }));
    row.firstChild.disabled = !profile.canLoadUnpacked;
  }
  var found = infos.filter(function(info) {
    return !term || (info.name + ' ' + info.id).toLowerCase().includes(term);
  });
  if (!found.length) {
    var empty = md.main.appendChild(md.make('div', 'empty', term ?
        T('No search results found') : T('Find extensions and themes in the') + ' '));
    if (!term) {
      var link = empty.appendChild(md.make('a', '', T('Chrome Web Store')));
      link.href = 'https://chromewebstore.google.com/category/extensions';
      link.target = '_blank';
    }
    return;
  }
  var all = md.main.appendChild(md.make('div'));
  all.id = 'cards';
  [[T('Extensions'), false], [T('Chrome Apps'), true]].forEach(function(kind) {
    var its = found.filter(function(info) {
      return (info.type != 'EXTENSION') == kind[1];
    });
    if (!its.length)
      return;
    all.appendChild(md.make('h2', '', kind[0]));
    var cards = all.appendChild(md.make('div', 'cards'));
    its.sort(function(a, b) {
      return (b.location == 'UNPACKED') - (a.location == 'UNPACKED') ||
          a.name.localeCompare(b.name);
    }).forEach(function(info) { cards.appendChild(card(info)); });
  });
}

// ---- "Details"

function showOne(info) {
  var box = md.main.appendChild(md.make('div'));
  box.id = 'one';
  function row(title, about, control) {
    var line = box.appendChild(md.make('div', 'row'));
    var text = line.appendChild(md.make('div', '', title));
    if (about)
      text.appendChild(md.make('small', '', about));
    if (control)
      line.appendChild(control);
    return text;
  }
  function button(title, action, icon) {
    var line = box.appendChild(md.make('button', 'row'));
    line.append(md.make('span', '', title), md.icon(icon || 'open'));
    line.onclick = action;
  }
  function access(title, about, name, state) {
    row(title, about, md.check('switch', state, function(on) {
      setAccess(info, name, on);
    }));
  }

  var title = box.appendChild(md.make('div', 'row title'));
  title.appendChild(md.iconButton('close', T('Back'), function() { go('/'); }));
  title.appendChild(md.make('img')).src = info.iconUrl;
  title.appendChild(md.make('span', '', info.name));
  row(info.state == 'ENABLED' ? T('On') : T('Off'), '', enableSwitch(info));
  row(T('Description'), info.description || T('No description provided'));
  row(T('Version'), info.version);
  if (profile.inDeveloperMode)
    row('ID', info.id);
  if (info.views.length) {
    var views = row(T('Inspect views')).appendChild(md.make('ul'));
    info.views.forEach(function(view) {
      views.appendChild(md.make('li')).appendChild(viewLink(info, view));
    });
  }
  var may = (info.permissions.simplePermissions || []).map(function(one) {
    return '\u2022 ' + one.message;
  });
  row(T('Permissions'), may.join('\n') ||
      T('This extension requires no special permissions'));
  var sites = info.permissions.runtimeHostPermissions;
  if (sites) {
    var select = md.make('select', 'field');
    [['ON_CLICK', T('On click')], ['ON_SPECIFIC_SITES', T('On specific sites')],
     ['ON_ALL_SITES', T('On all sites')]].forEach(function(one) {
      if (one[0] != 'ON_SPECIFIC_SITES' || sites.hostAccess == one[0])
        select.add(new Option(one[1], one[0], false, sites.hostAccess == one[0]));
    });
    select.onchange = function() {
      setAccess(info, 'hostAccess', select.value);
    };
    row(T('Site access'), T('Which sites this extension can read and change'), select);
  }
  if (info.pinnedToToolbar !== undefined) {
    access(T('Show in toolbar'), '', 'pinnedToToolbar', info.pinnedToToolbar);
  }
  if (info.incognitoAccess.isEnabled) {
    access(T('Allow in incognito'), T('Warning: $brand{long} cannot prevent ' +
        'extensions from recording your browsing history. To disable this ' +
        'extension in incognito mode, unselect this option.'),
        'incognitoAccess', info.incognitoAccess.isActive);
  }
  if (info.fileAccess.isEnabled) {
    access(T('Allow access to file URLs'), '', 'fileAccess',
        info.fileAccess.isActive);
  }
  // Not in Chrome 66: extensions like Violentmonkey need it today.
  if (info.userScriptsAccess.isEnabled) {
    access(T('Allow User Scripts'), T('The extension will be able to run code which has not been reviewed by Google. It may be unsafe and you should only enable this if you know what you are doing.'),
        'userScriptsAccess', info.userScriptsAccess.isActive);
  }
  row(T('Source'), info.location == 'UNPACKED' ?
      T('Unpacked extension') + '\n' + T('Loaded from:') + ' ' + info.prettifiedPath :
      info.locationText || (info.location == 'FROM_STORE' ?
          T('Chrome Web Store') : T('Added by a third party')));
  if (problems(info).length)
    button(T('Errors'), function() { showProblems(info); }, 'warning');
  if (info.optionsPage) {
    button(T('Extension options'), function() {
      api.showOptions(info.id).catch(wrong);
    });
  }
  if (info.homePage.specified) {
    button(T('Extension website'), function() { md.open(info.homePage.url); });
  } else if (info.webStoreUrl) {
    button(T('View in Chrome Web Store'), function() {
      md.open(info.webStoreUrl);
    });
  }
  if (info.userMayModify)
    button(T('Remove extension'), function() { uninstall(info); }, 'right');
}

// ---- Keyboard shortcuts

var MODIFIERS = ['Control', 'Alt', 'Shift', 'Meta'];

function keysOf(e) {
  var names = {ArrowUp: 'Up', ArrowDown: 'Down', ArrowLeft: 'Left',
    ArrowRight: 'Right', ' ': 'Space', ',': 'Comma', '.': 'Period',
    MediaTrackNext: 'MediaNextTrack', MediaTrackPrevious: 'MediaPrevTrack'};
  var key = names[e.key] || (/^(Key|Digit)/.test(e.code) ? e.code.slice(-1) :
                                                           e.key);
  var parts = [];
  if (e.ctrlKey)
    parts.push('Ctrl');
  if (e.altKey)
    parts.push('Alt');
  if (e.shiftKey)
    parts.push('Shift');
  return (/^Media/.test(key) || e.ctrlKey || e.altKey) ?
      parts.concat(key).join('+') : '';
}

function showShortcuts() {
  var page = md.main.appendChild(md.make('div'));
  page.id = 'shortcuts';
  var its = infos.filter(function(info) { return info.commands.length; });
  if (!its.length)
    page.appendChild(md.make('div', 'empty', T('No extension has shortcuts')));
  its.forEach(function(info) {
    var card = page.appendChild(md.make('div', 'card'));
    var title = card.appendChild(md.make('div', 'row title'));
    title.appendChild(md.make('img')).src = info.iconUrl;
    title.appendChild(md.make('span', '', info.name));
    info.commands.forEach(function(command) {
      var row = card.appendChild(md.make('div', 'row'));
      row.appendChild(md.make('span', '', command.description));
      var field = row.appendChild(md.make('input', 'field shortcut'));
      field.readOnly = true;
      field.value = command.keybinding;
      field.placeholder = T('Not set');
      field.setAttribute('aria-label', command.description);
      function save(keys) {
        api.updateExtensionCommand({extensionId: info.id,
          commandName: command.name, keybinding: keys}).then(reload, wrong);
      }
      field.onfocus = function() {
        // The keys belong to this field now, not to the browser.
        api.setShortcutHandlingSuspended(true);
        field.value = '';
        field.placeholder = T('Type a shortcut');
      };
      field.onblur = function() {
        api.setShortcutHandlingSuspended(false);
        field.value = command.keybinding;
        field.placeholder = T('Not set');
      };
      field.onkeydown = function(e) {
        if (e.key == 'Tab')
          return;
        e.preventDefault();
        if (e.key == 'Escape') {
          field.blur();
        } else if (e.key == 'Backspace' || e.key == 'Delete') {
          command.keybinding = '';
          save('');
          field.blur();
        } else if (MODIFIERS.indexOf(e.key) < 0 && keysOf(e)) {
          command.keybinding = keysOf(e);
          save(command.keybinding);
          field.blur();
        }
      };
      row.appendChild(md.iconButton('close', T('Clear'), function() {
        command.keybinding = field.value = '';
        save('');
      }));
    });
  });
}

// ---- "Pack extension"

function packDialog() {
  var folder = md.field(T('Extension root directory'));
  var key = md.field(T('Private key file (optional)'));
  function browse(label, type, operation) {
    var button = md.button(T('Browse'), function(e) {
      e.preventDefault();
      api.choosePath(type, operation).then(function(path) {
        label.input.value = path;
      }, md.quiet);
    }, 'blue small');
    label.appendChild(button);
  }
  browse(folder, 'FOLDER', 'LOAD');
  browse(key, 'FILE', 'PEM');
  function pack(flags) {
    api.packDirectory(folder.input.value, key.input.value, flags)
        .then(function(answer) {
          var text = md.make('p', '', answer.message);
          text.style.whiteSpace = 'pre-line';
          if (answer.status == 'WARNING') {
            md.dialog(T('Pack extension warning'), [text],
                [[T('Cancel')], [T('Proceed anyway'), function() {
                  pack(answer.overrideFlags || 0);
                }, 'main']]);
          } else {
            md.dialog(answer.status == 'SUCCESS' ? T('Pack extension') :
                          T('Pack extension error'), [text], [['OK', null, 'main']]);
          }
        }, wrong);
  }
  md.dialog(T('Pack extension'), [md.make('p', '', T('Select the root directory ' +
      'of the extension to pack. To update an extension, also select the ' +
      'private key file to reuse.')), folder, key],
      [[T('Cancel')], [T('Pack extension'), function() {
        // After this dialog has closed.
        setTimeout(pack, 0, 0);
      }, 'main']]);
}

// A file from the desktop, dropped on the page.
document.addEventListener('dragenter', function(e) {
  if (e.dataTransfer.types.indexOf('Files') >= 0)
    api.notifyDragInstallInProgress();
});
document.addEventListener('dragover', function(e) { e.preventDefault(); });
document.addEventListener('drop', function(e) {
  e.preventDefault();
  var item = e.dataTransfer.items[0];
  var entry = item && item.webkitGetAsEntry && item.webkitGetAsEntry();
  if (entry && entry.isDirectory)
    api.loadUnpacked({useDraggedPath: true}).catch(wrong);
  else if (item)
    api.installDroppedFile().catch(wrong);
});

load();
