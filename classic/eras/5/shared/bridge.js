// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Old pages talk to the browser with chrome.send('name', [...]) and get the
// answer as a call of one of their own functions. Most of what they ask for has
// other names today. The page's own bridge.js says what each one does:
//
//   classic.on({ clearAll: function() { chrome.downloads.erase(...); } });
//
// Put it into the page before every other script.

var classic = {
  answers: {},
  on: function(answers) {
    for (var name in answers)
      this.answers[name] = answers[name];
  },
  // The browser's own chrome.send(), for messages Chromium still knows.
  send: chrome.send.bind(chrome),
  // Some old pages have a Promise of their own.
  Promise: Promise,
};

chrome.send = function(name, args) {
  if (classic.answers[name])
    classic.answers[name].apply(null, args || []);
  else
    console.warn('Nothing answers chrome.send("' + name + '")', args);
};

// Pictures drawn by a script: -webkit-canvas(name) in the CSS was removed from
// Chrome. The old pages' CSS says var(--canvas-name) instead.
document.getCSSCanvasContext = function(type, name, width, height) {
  var canvas = document.createElement('canvas');
  canvas.width = width;
  canvas.height = height;
  classic.Promise.resolve().then(function() {
    document.documentElement.style.setProperty(
        '--canvas-' + name, 'url(' + canvas.toDataURL() + ')');
  });
  return canvas.getContext(type);
};

// The old name of a key: "Up", "Enter", "U+007F" (Delete). Removed in Chrome 54.
if (!('keyIdentifier' in KeyboardEvent.prototype)) {
  Object.defineProperty(KeyboardEvent.prototype, 'keyIdentifier', {
    get: function() {
      if (/^Arrow/.test(this.key))
        return this.key.substr(5);
      var special = {Backspace: 8, Tab: 9, Escape: 27, Delete: 127};
      var code = special[this.key] ||
          (this.key.length == 1 && this.key.toUpperCase().charCodeAt(0));
      if (!code)
        return this.key;
      return 'U+' + ('000' + code.toString(16).toUpperCase()).slice(-4);
    }
  });
}
