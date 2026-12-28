// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

md.toolbar({
  title: T('Settings'),
  search: T('Search settings'),
  onsearch: function(text) {
    if (text)
      location.href = 'chrome://settings/?search=' + encodeURIComponent(text);
  },
  menu: function() {
    md.drawer(T('Settings'), [
      {text: T('Settings'), action: function() {
        location.href = 'chrome://settings/';
      }},
      {text: T('Extensions'), icon: 'open', action: function() {
        md.open('chrome://extensions/');
      }},
      null,
      {text: T('About $brand{short}'), selected: true, action: function() {}},
    ]);
  },
});

var page = md.main.appendChild(md.make('div'));
page.id = 'page';
page.appendChild(md.make('h2', '', T('About $brand{short}')));

var card = page.appendChild(md.make('div', 'card'));
var title = card.appendChild(md.make('div', 'row name'));
var logo = title.appendChild(md.make('img'));
logo.src = 'logo.png';
logo.alt = '';
title.append('$brand{long}');
var version = card.appendChild(md.make('div', 'row', T('Version')));
navigator.userAgentData.getHighEntropyValues(['uaFullVersion', 'bitness'])
    .then(function(values) {
      version.textContent = T('Version') + ' ' + values.uaFullVersion +
          ' (' + values.bitness + '-bit)';
    });

function link(text, url) {
  var row = card.appendChild(md.make('button', 'row'));
  row.append(md.make('span', '', text), md.icon('open'));
  row.onclick = function() { md.open(url); };
}
link(T('Get help with $brand{short}'), 'https://support.google.com/chrome/');
link(T('Report an issue'), 'https://crbug.com/new');

var legal = page.appendChild(md.make('div', 'card legal'));
legal.append(
    md.make('p', '', '$brand{long}'),
    md.make('p', '', T('Copyright') + ' ' + new Date().getFullYear() +
        ' The Chromium Authors. All rights reserved.'));
var made = legal.appendChild(md.make('p', '', '$brand{short} is made possible by the '));
function part(text, url, after) {
  var a = made.appendChild(md.make('a', '', text));
  a.href = url;
  a.target = '_blank';
  made.append(after);
}
part(T('Chromium'), 'https://www.chromium.org/', ' open source project and other ');
part('open source software', 'chrome://credits/', '.');
