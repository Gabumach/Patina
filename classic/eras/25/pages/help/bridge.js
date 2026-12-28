// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The version, as "Version 156.0.1234.5".
document.addEventListener('DOMContentLoaded', function() {
  navigator.userAgentData.getHighEntropyValues(['uaFullVersion'])
      .then(function(values) {
        document.querySelector('[i18n-content=browserVersion]').textContent =
            T('Version') + ' ' + values.uaFullVersion;
      });
  var copyright = document.querySelector('[i18n-content=productCopyright]');
  copyright.textContent = loadTimeData.getStringF(
      'productCopyright', new Date().getFullYear());
});

function open(url) {
  chrome.tabs.create({url: url});
}

classic.on({
  openHelpPage: function() { open('https://support.google.com/chrome/'); },
  openFeedbackDialog: function() { open('https://crbug.com/new'); },
  // Looked for updates. Chromium has none.
  onPageLoaded: function() {},
});
