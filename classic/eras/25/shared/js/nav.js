// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The list on the left of Chrome 25's History, Extensions, Settings and Help.
// There, all of them were frames of one page, chrome://chrome. Here each one is
// a page of its own.
(function() {
  var pages = [
    ['history', T('History')],
    ['extensions', T('Extensions')],
    ['settings', T('Settings')],
    ['help', T('Help')],
  ];
  var list = document.createElement('ul');
  pages.forEach(function(page) {
    var item = document.createElement('li');
    item.className = page[0];
    // Settings is chrome://classic-settings, but the address says
    // chrome://settings.
    var isOpen = location.host.replace('classic-', '') == page[0];
    if (isOpen)
      item.classList.add('selected');
    var button = document.createElement('button');
    button.className = 'custom-appearance';
    button.textContent = page[1];
    item.appendChild(button);
    item.addEventListener('click', function() {
      // Not location.href: only the browser knows that chrome://settings is ours.
      if (!isOpen)
        chrome.tabs.update({url: 'chrome://' + page[0] + '/'});
    });
    list.appendChild(item);
  });

  var title = document.createElement('h1');
  title.textContent = '$brand{short}';
  var navigation = document.createElement('div');
  navigation.id = 'navigation';
  navigation.appendChild(title);
  navigation.appendChild(list);
  document.body.appendChild(navigation);
})();

// What the pages used to tell the frame around them.
var uber = {
  onContentFrameLoaded: function() {},
  invokeMethodOnParent: function() {},
};
