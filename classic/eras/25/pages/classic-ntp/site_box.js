// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Sites of your own on the Apps page: right-click an empty spot, "Add page...".
// classic_ntp_ui.cc keeps the list, bridge.js shows it.
(function() {
  var box = null;
  var editing = null;  // The site, or null for a new one.
  var icon = '';       // Empty: the site's own.
  var page = 0;

  function make(tag, parent, text) {
    var element = parent.appendChild(document.createElement(tag));
    if (text)
      element.textContent = text;
    return element;
  }

  // "example.com" -> http://example.com/. Empty if it can't be opened.
  function address() {
    var text = $('site-url').value.trim();
    if (!/^[a-z][a-z0-9+.-]*:/i.test(text) || /^[^\/]*:\d/.test(text))
      text = 'http://' + text;
    // No spaces in the name of a server. Elsewhere they become %20.
    if (/^[a-z]+:\/*[^\/?#]*\s/i.test(text))
      return '';
    try {
      var url = new URL(text).href;
      return /^(https?|ftp|file|chrome):/i.test(url) ? url : '';
    } catch (e) {
      return '';
    }
  }

  function showIcon() {
    $('site-icon').src =
        icon || 'chrome://favicon/' + (address() || 'about:blank');
    $('site-icon').className = icon ? 'big' : '';
    $('site-icon-reset').hidden = !icon;
  }

  function fail(text) {
    $('site-error').textContent = text;
    $('site-error').hidden = !text;
  }

  function close() {
    box.hidden = true;
  }

  function build() {
    box = make('div', document.body);
    box.id = 'site-box';
    var form = make('form', box);
    make('h1', form).id = 'site-title';
    [['site-name', T('Name:')], ['site-url', T('URL:')]].forEach(function(row) {
      var line = make('label', form);
      make('span', line, row[1]);
      var input = make('input', line);
      input.id = row[0];
      input.type = 'text';
      input.spellcheck = false;
    });
    var line = make('div', form);
    line.className = 'site-icon-row';
    make('span', line, T('Icon:'));
    make('div', line).appendChild(document.createElement('img')).id =
        'site-icon';
    var choose = make('button', line, T('Choose a picture...'));
    choose.type = 'button';
    choose.onclick = function() {
      choosePicture(128, false, function(data) {
        fail('');
        icon = data;
        showIcon();
      }, function() { fail(T('That file is not a picture.')); });
    };
    var reset = make('button', line, T('Reset'));
    reset.id = 'site-icon-reset';
    reset.type = 'button';
    reset.onclick = function() {
      icon = '';
      showIcon();
    };
    make('div', form).id = 'site-error';
    var buttons = make('div', form);
    buttons.className = 'site-buttons';
    var cancel = make('button', buttons, T('Cancel'));
    cancel.type = 'button';
    cancel.onclick = close;
    make('button', buttons, T('OK')).type = 'submit';

    $('site-url').onchange = showIcon;
    form.onsubmit = function(e) {
      e.preventDefault();
      var url = address();
      if (!url) {
        fail(T('Enter the address of a page.'));
        $('site-url').select();
        return;
      }
      var name = $('site-name').value.trim() ||
          url.replace(/^https?:\/\/(www\.)?/, '').replace(/\/$/, '');
      close();
      saveSite(editing, {title: name, url: url, icon: icon}, page);
    };
    // The page has keys of its own.
    box.onkeydown = function(e) {
      e.stopPropagation();
      if (e.key == 'Escape')
        close();
    };
  }

  // Opens the box for a site, or for a new one on page number `on_page`.
  window.showSiteBox = function(site, on_page) {
    if (!box)
      build();
    editing = site;
    icon = site ? site.icon || '' : '';
    page = on_page;
    $('site-title').textContent = site ? T('Edit page') : T('Add page');
    $('site-name').value = site ? site.title : '';
    $('site-url').value = site ? site.url : '';
    fail('');
    showIcon();
    box.hidden = false;
    $(site ? 'site-name' : 'site-url').select();
  };

  document.addEventListener('DOMContentLoaded', function() {
    var menu = new cr.ui.Menu;
    cr.ui.decorate(menu, cr.ui.Menu);
    var add = make('button', menu);
    cr.ui.decorate(add, cr.ui.MenuItem);
    add.textContent = T('Add page...');
    var on_page = 0;
    add.addEventListener('activate', function() {
      showSiteBox(null, on_page);
    });
    document.body.appendChild(menu);
    // Apps have a menu of their own, and that one stops the event.
    $('page-list').addEventListener('contextmenu', function(e) {
      var apps = e.target.closest('.apps-page');
      if (!apps)
        return;
      on_page = ntp.getAppsPageIndex(apps);
      cr.ui.contextMenuHandler.showMenu(e, menu);
      e.preventDefault();
    });
  });
})();
