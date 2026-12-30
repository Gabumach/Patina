// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The old page was an extension with an API of its own. Today that is called
// chrome.bookmarkManagerPrivate, and a few things in it are gone.
var api = chrome.bookmarkManagerPrivate;
var dragStart = null;
document.addEventListener('dragstart', function(e) { dragStart = e; }, true);

function nothing() {
  // For example when there is nothing on the clipboard.
  if (chrome.runtime && chrome.runtime.lastError)
    console.warn(chrome.runtime.lastError.message);
}

classic.bookmarkManager = {
  getStrings: function(callback) {
    // Not at once: the rest of the script has to run first.
    classic.Promise.resolve(classic.strings).then(callback);
  },
  recordLaunch: nothing,
  canEdit: function(callback) { callback(true); },
  canOpenNewWindows: function(callback) { callback(true); },
  getSubtree: function(id, foldersOnly, callback) {
    api.getSubtree(id, foldersOnly, callback);
  },
  canPaste: function(id, callback) {
    // The page also asks before it has opened any folder.
    if (id)
      api.canPaste(id, callback);
    else
      callback(false);
  },
  copy: function(ids, callback) { api.copy(ids, callback || nothing); },
  cut: function(ids, callback) { api.cut(ids, callback || nothing); },
  paste: function(id, selected) { api.paste(id, selected || [], nothing); },
  sortChildren: function(id) { api.sortChildren(id); },
  startDrag: function(ids) {
    api.startDrag(ids, 0, false, dragStart.clientX, dragStart.clientY);
  },
  drop: function(id, index) {
    if (index === undefined)
      api.drop(id, nothing);
    else
      api.drop(id, index, nothing);
  },
  import: function() { api.import(nothing); },
  export: function() { api.export(nothing); },
  onDragEnter: api.onDragEnter,
  onDragLeave: api.onDragLeave,
  onDrop: api.onDrop,
};

classic.system = {
  getIncognitoModeAvailability: function(callback) { callback('enabled'); },
};

// Today's addresses are chrome://bookmarks/?id=5 and ?q=text.
(function() {
  var asked = new URLSearchParams(location.search);
  if (asked.get('id'))
    history.replaceState(null, '', '/#' + asked.get('id'));
  else if (asked.get('q'))
    history.replaceState(null, '', '/#q=' + asked.get('q'));
})();
