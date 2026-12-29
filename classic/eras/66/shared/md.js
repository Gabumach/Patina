// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The parts of Material Design 1 that these pages are made of: the blue bar,
// menus, dialogs. The real pages used Polymer. This is just the DOM.
//
//   md.toolbar({title: 'History', search: 'Search history', onsearch: show});
//   md.main.append(md.make('div', 'card', 'Hello'));

var md = (function() {
  // 24 x 24, from Google's material-design-icons (Apache 2.0), like the ones in
  // Chromium.
  var ICONS = {
    menu: 'M3 18h18v-2H3v2zm0-5h18v-2H3v2zm0-7v2h18V6H3z',
    search: 'M15.5 14h-.79l-.28-.27C15.41 12.59 16 11.11 16 9.5 16 5.91 13.09 3 9.5 3S3 5.91 3 9.5 5.91 16 9.5 16c1.61 0 3.09-.59 4.23-1.57l.27.28v.79l5 4.99L20.49 19l-4.99-5zm-6 0C7.01 14 5 11.99 5 9.5S7.01 5 9.5 5 14 7.01 14 9.5 11.99 14 9.5 14z',
    more: 'M12 8c1.1 0 2-.9 2-2s-.9-2-2-2-2 .9-2 2 .9 2 2 2zm0 2c-1.1 0-2 .9-2 2s.9 2 2 2 2-.9 2-2-.9-2-2-2zm0 6c-1.1 0-2 .9-2 2s.9 2 2 2 2-.9 2-2-.9-2-2-2z',
    close: 'M19 6.41L17.59 5 12 10.59 6.41 5 5 6.41 10.59 12 5 17.59 6.41 19 12 13.41 17.59 19 19 17.59 13.41 12z',
    open: 'M19 19H5V5h7V3H5c-1.11 0-2 .9-2 2v14c0 1.1.89 2 2 2h14c1.1 0 2-.9 2-2v-7h-2v7zM14 3v2h3.59l-9.83 9.83 1.41 1.41L19 6.41V10h2V3h-7z',
    right: 'M10 7l5 5-5 5z',
    down: 'M7 10l5 5 5-5z',
    folderOpen: 'M20 6h-8l-2-2H4c-1.1 0-1.99.9-1.99 2L2 18c0 1.1.9 2 2 2h16c1.1 0 2-.9 2-2V8c0-1.1-.9-2-2-2zm0 12H4V8h16v10z',
    folder: 'M10 4H4c-1.1 0-1.99.9-1.99 2L2 18c0 1.1.9 2 2 2h16c1.1 0 2-.9 2-2V8c0-1.1-.9-2-2-2h-8l-2-2z',
    remove: 'M6 19c0 1.1.9 2 2 2h8c1.1 0 2-.9 2-2V7H6v12zM19 4h-3.5l-1-1h-5l-1 1H5v2h14V4z',
    refresh: 'M17.65 6.35C16.2 4.9 14.21 4 12 4c-4.42 0-7.99 3.58-7.99 8s3.57 8 7.99 8c3.73 0 6.84-2.55 7.73-6h-2.08c-.82 2.33-3.04 4-5.65 4-3.31 0-6-2.69-6-6s2.69-6 6-6c1.66 0 3.14.69 4.22 1.78L13 11h7V4l-2.35 2.35z',
    person: 'M12 12c2.21 0 4-1.79 4-4s-1.79-4-4-4-4 1.79-4 4 1.79 4 4 4zm0 2c-2.67 0-8 1.34-8 4v2h16v-2c0-2.66-5.33-4-8-4z',
    star: 'M12 17.27L18.18 21l-1.64-7.03L22 9.24l-7.19-.61L12 2 9.19 8.63 2 9.24l5.46 4.73L5.82 21z',
    file: 'M6 2c-1.1 0-1.99.9-1.99 2L4 20c0 1.1.89 2 1.99 2H18c1.1 0 2-.9 2-2V8l-6-6H6zm7 7V3.5L18.5 9H13z',
    warning: 'M1 21h22L12 2 1 21zm12-3h-2v-2h2v2zm0-4h-2v-4h2v4z',
  };

  function make(tag, className, text) {
    var element = document.createElement(tag);
    if (className)
      element.className = className;
    if (text !== undefined)
      element.textContent = text;
    return element;
  }

  function icon(name) {
    var NS = 'http://www.w3.org/2000/svg';
    var svg = document.createElementNS(NS, 'svg');
    svg.setAttribute('class', 'icon');
    svg.setAttribute('viewBox', '0 0 24 24');
    svg.appendChild(document.createElementNS(NS, 'path'))
        .setAttribute('d', ICONS[name]);
    return svg;
  }

  // `className`: "blue" for blue text, "main" for a blue button.
  function button(text, action, className) {
    var b = make('button', 'button ' + (className || ''), text);
    b.onclick = action;
    return b;
  }

  function iconButton(name, title, action) {
    var b = make('button', 'icon-button');
    b.title = title;
    b.setAttribute('aria-label', title);
    b.appendChild(icon(name));
    b.onclick = action;
    return b;
  }

  function check(className, checked, action) {
    var c = make('input', className);
    c.type = 'checkbox';
    c.checked = checked;
    c.onchange = function() { action(c.checked); };
    return c;
  }

  // The little picture of a site.
  function favicon(element, url) {
    element.style.backgroundImage =
        'image-set(url("chrome://favicon/size/16@1x/' + encodeURI(url) +
        '") 1x, url("chrome://favicon/size/16@2x/' + encodeURI(url) + '") 2x)';
  }

  // ---- Over the page: one thing at a time

  var closeOver = null;

  function over(element, isClear, onclose) {
    if (closeOver)
      closeOver();
    var before = document.activeElement;
    var shield = make('div', isClear ? 'clear' : '');
    shield.id = 'shield';
    closeOver = function() {
      closeOver = null;
      shield.remove();
      element.remove();
      if (before && before.isConnected)
        before.focus();
      if (onclose)
        onclose();
    };
    shield.onmousedown = shield.oncontextmenu = function(e) {
      e.preventDefault();
      if (isClear)
        closeOver();
    };
    document.body.append(shield, element);
    return closeOver;
  }

  document.addEventListener('keydown', function(e) {
    if (e.key == 'Escape' && closeOver) {
      e.preventDefault();
      closeOver();
    }
  });

  // `items`: [text, action] or [text, null] for a gray one, null for a line.
  // `at`: the button it belongs to, or an event of the mouse.
  function menu(at, items) {
    var box = make('div', 'menu');
    box.setAttribute('role', 'menu');
    items.forEach(function(item) {
      if (!item) {
        box.appendChild(make('hr'));
        return;
      }
      var entry = box.appendChild(make('button', '', item[0]));
      entry.setAttribute('role', 'menuitem');
      entry.disabled = !item[1];
      entry.onclick = function() {
        closeOver();
        item[1]();
      };
    });
    over(box, true);
    var rect = at.getBoundingClientRect ? at.getBoundingClientRect() :
        {left: at.clientX, right: at.clientX + box.offsetWidth, top: at.clientY};
    box.style.left = Math.max(0, Math.min(
        document.dir == 'rtl' ? rect.left : rect.right - box.offsetWidth,
        innerWidth - box.offsetWidth)) + 'px';
    box.style.top =
        Math.max(0, Math.min(rect.top, innerHeight - box.offsetHeight)) + 'px';
    box.onkeydown = function(e) {
      var step = {ArrowDown: 1, ArrowUp: -1}[e.key];
      if (!step)
        return;
      e.preventDefault();
      var all = Array.from(box.querySelectorAll('button:enabled'));
      var now = all.indexOf(document.activeElement);
      if (all.length)
        all[now < 0 && step < 0 ? all.length - 1 :
                (now + step + all.length) % all.length].focus();
    };
    box.tabIndex = -1;
    box.focus();
  }

  // `buttons`: [text, action, className]. An action that returns false keeps the
  // dialog open. Without an action it only closes.
  function dialog(title, body, buttons) {
    var box = make('div', 'dialog');
    box.setAttribute('role', 'dialog');
    box.setAttribute('aria-label', title);
    var inside = make('div', 'body');
    inside.append.apply(inside, [].concat(body));
    var row = make('div', 'buttons');
    var close;
    buttons.forEach(function(b) {
      row.appendChild(button(b[0], function() {
        if (!b[1] || b[1]() !== false)
          close();
      }, b[2]));
    });
    box.append(make('h2', '', title), inside, row);
    box.onkeydown = function(e) {
      if (e.key == 'Enter' && e.target.tagName == 'INPUT')
        row.lastElementChild.click();
    };
    close = over(box, false);
    (box.querySelector('input, select') || row.lastElementChild).focus();
    return close;
  }

  function field(name, value) {
    var label = make('label', '', name);
    var input = label.appendChild(make('input', 'field'));
    input.value = value || '';
    label.input = input;
    return label;
  }

  function drawer(title, entries) {
    var box = make('div');
    box.id = 'drawer';
    box.appendChild(make('h2', '', title));
    var close;
    entries.forEach(function(entry) {
      if (!entry) {
        box.appendChild(make('hr'));
        return;
      }
      var b = box.appendChild(make('button', entry.selected ? 'selected' : ''));
      if (entry.icon)
        b.appendChild(icon(entry.icon));
      b.append(entry.text);
      b.onclick = function() {
        close();
        entry.action();
      };
    });
    close = over(box, true);
    document.getElementById('shield').className = '';
    document.getElementById('shield').onmousedown = function() { close(); };
  }

  var messageTimer = 0;
  function message(text, buttonText, action) {
    clearTimeout(messageTimer);
    var old = document.getElementById('message');
    if (old)
      old.remove();
    var box = make('div', '', text);
    box.id = 'message';
    if (buttonText) {
      box.appendChild(button(buttonText, function() {
        box.remove();
        action();
      }));
    }
    document.body.appendChild(box);
    messageTimer = setTimeout(function() { box.remove(); }, 10000);
  }

  // `menu`: what the button on the left does. `right`: elements. `narrow`: from
  // this width on there's only an icon for searching.
  function toolbar(options) {
    var bar = make('div');
    bar.id = 'toolbar';
    var left = bar.appendChild(make('div', 'left'));
    if (options.menu)
      left.appendChild(iconButton('menu', 'Main menu', options.menu));
    left.appendChild(make('h1', '', options.title));
    if (options.search) {
      var box = bar.appendChild(make('label'));
      box.id = 'search';
      box.appendChild(icon('search'));
      var input = box.appendChild(make('input'));
      input.type = 'search';
      input.placeholder = options.search;
      var timer = 0;
      input.oninput = function() {
        box.classList.toggle('used', !!input.value);
        clearTimeout(timer);
        timer = setTimeout(function() {
          options.onsearch(input.value.trim());
        }, 150);
      };
      md.searchField = input;
      document.addEventListener('keydown', function(e) {
        if (e.key == 'f' && e.ctrlKey || e.key == '/' &&
            !/INPUT|SELECT|TEXTAREA/.test(document.activeElement.tagName)) {
          e.preventDefault();
          input.focus();
          input.select();
        }
      });
    }
    var small = matchMedia('(max-width: ' + (options.narrow || 900) + 'px)');
    small.onchange = function() {
      document.body.classList.toggle('narrow', small.matches);
    };
    small.onchange();
    var right = bar.appendChild(make('div', 'right'));
    right.append.apply(right, options.right || []);
    md.main = make('div');
    md.main.id = 'main';
    document.body.append(bar, md.main);
    return bar;
  }

  return {
    make: make, icon: icon, button: button, iconButton: iconButton,
    check: check, favicon: favicon, menu: menu, dialog: dialog, field: field,
    drawer: drawer, message: message, toolbar: toolbar,
    open: function(url) { chrome.tabs.create({url: url}); },
    // An error here is mostly "Cancel", and nothing to talk about.
    quiet: function(error) {
      error = error || chrome.runtime && chrome.runtime.lastError;
      if (error)
        console.warn(error.message);
    },
  };
})();
