// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var GRAY_WHEN_DISABLED = true;

// The list of extensions, told in the words of the old page.
var api = chrome.developerPrivate;
var views = [];  // What renderViewId means to the page: a number in here.
var devMode = false;

function oldViews(info) {
  return info.views.map(function(view) {
    views.push({
      extensionId: info.id,
      renderProcessId: view.renderProcessId,
      renderViewId: view.renderViewId,
      isServiceWorker: view.type == 'EXTENSION_SERVICE_WORKER_BACKGROUND',
      incognito: view.incognito,
    });
    var own = 'chrome-extension://' + info.id + '/';
    return {
      path: view.url.indexOf(own) == 0 ? view.url.substr(own.length) : view.url,
      renderViewId: views.length - 1,
      renderProcessId: view.renderProcessId,
      incognito: view.incognito,
    };
  });
}

function oldInfo(info) {
  var unpacked = info.location == 'UNPACKED';
  var enabled = info.state == 'ENABLED';
  // What today's page shows behind "Errors".
  var problems = info.runtimeWarnings.concat(
      info.runtimeErrors.map(function(error) { return error.message; }));
  var installProblems = info.installWarnings.concat(
      info.manifestErrors.map(function(error) { return error.message; }));
  return {
    id: info.id,
    name: info.name,
    description: info.description,
    version: info.version,
    icon: info.iconUrl,
    enabled: enabled,
    terminated: info.state == 'TERMINATED',
    order: unpacked ? 1 : 2,
    options_url: info.optionsPage ? info.optionsPage.url : '',
    optionsUrl: info.optionsPage ? info.optionsPage.url : '',
    enabledIncognito: info.incognitoAccess.isActive,
    incognitoCanBeEnabled: info.incognitoAccess.isEnabled,
    wantsFileAccess: info.fileAccess.isEnabled,
    allowFileAccess: info.fileAccess.isActive,
    // Not in the old browser: extensions like Violentmonkey need it.
    wantsUserScripts: info.userScriptsAccess.isEnabled,
    allowUserScripts: info.userScriptsAccess.isActive,
    allow_reload: unpacked,
    isUnpacked: unpacked,
    path: info.prettifiedPath || info.path || '',
    userModifiable: info.userMayModify,
    is_hosted_app: info.type == 'HOSTED_APP',
    is_platform_app: info.type == 'PLATFORM_APP',
    homepageProvided: info.homePage.specified,
    homepageUrl: info.homePage.specified ? info.homePage.url : info.webStoreUrl,
    disableReason: '',
    locationText: info.locationText || '',
    // Says whether the extension has a button at all, too.
    hasPopupAction: info.pinnedToToolbar !== undefined,
    enable_show_button: info.pinnedToToolbar === false,
    views: oldViews(info),
    warnings: problems.length ? problems : null,
    installWarnings: installProblems.length ?
        installProblems.map(function(text) { return {message: text}; }) :
        null,
  };
}

// The old browser gave the page an icon of 48 px. Today's has any size.
function smallIcon(info) {
  return new Promise(function(done) {
    var image = new Image();
    image.onerror = done;
    image.onload = function() {
      var canvas = document.createElement('canvas');
      canvas.width = canvas.height = 48;
      var context = canvas.getContext('2d');
      context.imageSmoothingQuality = 'high';
      if (GRAY_WHEN_DISABLED && info.state != 'ENABLED')
        context.filter = 'grayscale(1)';
      context.drawImage(image, 0, 0, 48, 48);
      info.iconUrl = canvas.toDataURL();
      done();
    };
    image.src = info.iconUrl;
  });
}

function sendList() {
  var infos, profile;
  Promise
      .all([
        api.getExtensionsInfo({includeDisabled: true, includeTerminated: true}),
        api.getProfileConfiguration(),
      ])
      .then(function(answers) {
        infos = answers[0];
        profile = answers[1];
        devMode = answers[1].inDeveloperMode;
        return Promise.all(infos.map(smallIcon));
      })
      .then(function() {
        views = [];
        showList(
            {
              developerMode: devMode,
              managedMode: profile.isChildAccount,
              showDisabledExtensionsWarning: false,
              loadUnpackedDisabled: !profile.canLoadUnpacked,
              // The old pages left out themes too. They are in the settings.
              extensions: infos
                              .filter(function(info) {
                                return info.type != 'THEME' &&
                                    info.type != 'SHARED_MODULE';
                              })
                              .map(oldInfo),
            },
            infos);
      });
}

// Several things change at once when an extension starts.
var waiting = 0;
function changed() {
  clearTimeout(waiting);
  waiting = setTimeout(sendList, 50);
}
api.onItemStateChanged.addListener(changed);
api.onProfileStateChanged.addListener(changed);

// "Cancel" in a file window is an error too, and nothing to talk about.
function quiet(error) {
  console.warn(error.message);
  changed();
}

function choosePath(selectType, operation) {
  api.choosePath(selectType == 'file' ? 'FILE' : 'FOLDER',
                 operation == 'pem' ? 'PEM' : 'LOAD')
      .then(function(path) { window.handleFilePathSelected(path); }, quiet);
}

function inspect(view) {
  api.openDevTools(views[view]).catch(quiet);
}

function pack(folder, key, flags) {
  return api.packDirectory(folder, key, flags || 0);
}

function setAccess(id, name, value) {
  var update = {extensionId: id};
  update[name] = value;
  api.updateExtensionConfiguration(update).catch(quiet);
}

function setEnabled(id, enabled) {
  chrome.management.setEnabled(id, enabled).catch(quiet);
}

function uninstall(id) {
  chrome.management.uninstall(id, {showConfirmDialog: true}).catch(quiet);
}

function reload(id) {
  api.reload(id, {failQuietly: false}).catch(quiet);
}

function loadUnpacked() {
  api.loadUnpacked().catch(quiet);
}

function toggleDevMode() {
  api.updateProfileConfiguration({inDeveloperMode: !devMode}).catch(quiet);
}

function showList(data, infos) {
  ExtensionSettings.returnExtensionsData(data);
  ExtensionCommandsOverlay.returnExtensionsData({
    commands: infos
                  .filter(function(info) { return info.commands.length; })
                  .map(function(info) {
                    return {
                      name: info.name,
                      commands: info.commands.map(function(command) {
                        return {
                          extension_id: info.id,
                          command_name: command.name,
                          description: command.description,
                          keybinding: command.keybinding,
                          active: command.isActive,
                        };
                      }),
                    };
                  }),
  });
}

function nothing() {}

classic.on({
  extensionSettingsRequestExtensionsData: sendList,
  extensionCommandsRequestExtensionsData: nothing,  // Comes with the others.
  extensionSettingsToggleDeveloperMode: toggleDevMode,
  extensionSettingsInspect: function(id, process, view) { inspect(view); },
  extensionSettingsReload: reload,
  extensionSettingsEnable: function(id, enable) {
    setEnabled(id, enable == 'true');
  },
  extensionSettingsEnableIncognito: function(id, enable) {
    setAccess(id, 'incognitoAccess', enable == 'true');
  },
  extensionSettingsAllowFileAccess: function(id, enable) {
    setAccess(id, 'fileAccess', enable == 'true');
  },
  extensionSettingsAllowUserScripts: function(id, enable) {
    setAccess(id, 'userScriptsAccess', enable == 'true');
  },
  extensionSettingsShowButton: function(id) {
    setAccess(id, 'pinnedToToolbar', true);
  },
  extensionSettingsUninstall: uninstall,
  extensionSettingsOptions: function(id) { api.showOptions(id).catch(quiet); },
  extensionSettingsLaunch: function(id) {
    chrome.management.launchApp(id).catch(quiet);
  },
  extensionSettingsRestart: reload,
  extensionSettingsAutoupdate: function() {
    api.autoUpdate().then(changed, quiet);
  },
  extensionSettingsLoadUnpackedExtension: loadUnpacked,
  packExtensionSelectFilePath: choosePath,
  pack: function(folder, key, flags) {
    pack(folder, key, flags).then(function(answer) {
      if (answer.status == 'SUCCESS') {
        PackExtensionOverlay.showSuccessMessage(answer.message);
      } else if (answer.status == 'ERROR') {
        PackExtensionOverlay.showError(answer.message);
      } else {
        ExtensionSettings.askToOverrideWarning(
            answer.message, answer.item_path, answer.pem_path,
            answer.override_flags);
      }
    }, quiet);
  },
  setExtensionCommandShortcut: function(id, name, keys) {
    api.updateExtensionCommand(
           {extensionId: id, commandName: name, keybinding: keys})
        .then(changed, quiet);
  },
  setShortcutHandlingSuspended: function(suspended) {
    api.setShortcutHandlingSuspended(suspended);
  },
  // A file from the desktop, dropped on the page.
  startDrag: function() { api.notifyDragInstallInProgress(); },
  stopDrag: nothing,
  installDroppedFile: function() { api.installDroppedFile().catch(quiet); },
  coreOptionsUserMetricsAction: nothing,
});

// Today's name for the page with the keyboard shortcuts.
if (location.pathname == '/shortcuts')
  history.replaceState(null, '', '/configureCommands');
