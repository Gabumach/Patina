// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Chrome 66 made the page with a template each time. Today there are hundreds of
// experiments, so this makes every row once and then changes only what's
// different. The looks (class names, texts) are the old page's.

// The ones that belong to the old looks come first.
var FIRST = ['classic-era', 'classic-pages', 'classic-brand', 'window-frame', 'classic-avatar',
             'classic-menus', 'classic-tooltips',
             'classic-tab-preview', 'classic-notifications', 'classic-pdf', 'classic-zoom',
             'classic-devtools', 'classic-flash',
             'classic-controls',
             'classic-drm', 'classic-user-scripts', 'force-gdi', '360ee-optimizations'];

var rows = {};  // By internal name: {element, data as text}.

// The browser's answers come in here.
var waiting = {};
var cr = {
  webUIResponse: function(id, ok, answer) {
    var callback = waiting[id];
    delete waiting[id];
    if (ok && callback)
      callback(answer);
  }
};

function ask(name, callback) {
  var id = name + '_' + Math.random();
  waiting[id] = callback;
  chrome.send(name, [id]);
}

function make(tag, className, text) {
  var element = document.createElement(tag);
  if (className)
    element.className = className;
  if (text !== undefined)
    element.textContent = text;
  return element;
}

function request() {
  // chrome://flags/deprecated has a list of its own.
  var deprecated = /^\/deprecated/.test(location.pathname);
  ask(deprecated ? 'requestDeprecatedFeatures' : 'requestExperimentalFeatures',
      show);
}

function change(name, args) {
  chrome.send(name, args);
  request();
}

// The browser asks for a restart only when an experiment goes on or off, so a new
// text switches it off and on again. No text: off.
function changeText(message, experiment, value) {
  var name = experiment.internal_name;
  chrome.send('enableExperimentalFeature', [name, 'false']);
  chrome.send(message, [name, value]);
  if (value)
    chrome.send('enableExperimentalFeature', [name, 'true']);
  request();
}

// Every look there is: the built-in ones and the folders in classic/eras.
function makeLooks(experiment) {
  var select = make('select', 'experiment-select');
  var now = experiment.enabled ? experiment.string_value : '';
  select.add(new Option('Default', '', false, !now));
  // 0-2 is Chrome 0.2: a folder of an era can't have a dot in its name.
  var number = function(name) {
    return /^\d/.test(name) ? Number(name.replace('-', '.')) : Infinity;
  };
  '$era{all}'.split(',').sort(function(a, b) {
    return number(a) == number(b) ? 0 : number(a) - number(b);
  }).forEach(function(name) {
    select.add(new Option(/^\d/.test(name) ? 'Chrome ' + name.replace('-', '.') :
                                             name, name, false, name == now));
  });
  select.onchange = function() {
    changeText('setStringFlag', experiment, select.value);
  };
  return select;
}

function makeRow(experiment, supported) {
  var name = experiment.internal_name;
  var row = make('div', 'experiment');
  row.id = name;
  var box = row.appendChild(make('div', 'flex-container ' +
      (experiment.is_default ? 'experiment-default' : 'experiment-switched')));
  var about = box.appendChild(make('div', 'flex'));
  var title = about.appendChild(make('h3', 'experiment-name', experiment.name));
  if (!experiment.is_default)
    title.title = T('Experiment enabled');
  var text = about.appendChild(make('p'));
  text.append(make('span', '', experiment.description), ' \u2013 ',
      make('span', 'platforms', experiment.supported_platforms.join(', ')));
  (experiment.links || []).forEach(function(url) {
    var a = about.appendChild(make('p')).appendChild(make('a', '', url));
    a.href = url;
    a.target = '_blank';
  });
  var address = about.appendChild(make('a', 'permalink', '#' + name));
  address.href = '#' + name;
  row.parts = [title, text.firstChild, address];

  var actions = box.appendChild(make('div', 'flex experiment-actions'));
  if (!supported) {
    actions.textContent = T('Not available on your platform.');
    return row;
  }

  // 156: some experiments want a text, like a list of sites.
  var field;
  if (name == 'classic-era') {
    actions.appendChild(makeLooks(experiment));
    return row;
  } else if (experiment.origin_list_value !== undefined) {
    field = make('textarea', 'experiment-field');
    field.value = experiment.origin_list_value;
  } else if (experiment.string_value !== undefined) {
    field = make('input', 'experiment-field');
    field.value = experiment.string_value;
  }
  if (field) {
    field.onchange = function() {
      changeText(field.localName == 'input' ? 'setStringFlag' :
                     'setOriginListFlag', experiment, field.value.trim());
    };
    about.appendChild(field);
  }

  var select = actions.appendChild(make('select', 'experiment-select'));
  if (experiment.options) {
    experiment.options.forEach(function(option) {
      select.add(new Option(option.description, '', false, option.selected));
    });
  } else {
    select.add(new Option(T('Disabled'), '', false, !experiment.enabled));
    select.add(new Option(T('Enabled'), '', false, experiment.enabled));
  }
  select.setAttribute('aria-label', experiment.name);
  select.onchange = function() {
    change('enableExperimentalFeature', experiment.options ?
        [name + '@' + select.selectedIndex, 'true'] :
        [name, String(select.selectedIndex == 1)]);
  };
  return row;
}

function show(data) {
  var first = !document.querySelector('.experiment');
  [[data.supportedFeatures, 'available'], [data.unsupportedFeatures, 'unavailable']]
      .forEach(function(part) {
    var list = document.getElementById(part[1]);
    // Changed ones were on top when the page was opened.
    var place = function(experiment) {
      return ((FIRST.indexOf(experiment.internal_name) + 1) ||
              FIRST.length + 1) + (experiment.is_default ? FIRST.length + 1 : 0);
    };
    if (first)
      part[0].sort(function(a, b) { return place(a) - place(b); });
    part[0].forEach(function(experiment) {
      var now = JSON.stringify(experiment);
      var old = rows[experiment.internal_name];
      if (old && old.data == now)
        return;
      var row = makeRow(experiment, part[1] == 'available');
      if (old) {
        // Keep the keyboard where it was.
        var had = old.element.contains(document.activeElement);
        old.element.replaceWith(row);
        var control = row.querySelector('select, textarea, input');
        if (had && control)
          control.focus();
      } else {
        list.appendChild(row);
      }
      rows[experiment.internal_name] = {element: row, data: now};
    });
  });
  document.getElementById('needs-restart')
      .classList.toggle('show', !!data.needsRestart);
  search();
  if (first) {
    document.getElementById('body-container').style.visibility = 'visible';
    goToHash();
  }
}

// The first place where the text is gets yellow.
function mark(part, text) {
  part.textContent = part.textContent;
  var at = text ? part.textContent.toLowerCase().indexOf(text) : -1;
  if (at < 0)
    return false;
  var found = part.firstChild.splitText(at);
  found.splitText(text.length);
  var yellow = make('mark');
  found.replaceWith(yellow);
  yellow.appendChild(found);
  return true;
}

var searched = '';
function search() {
  var text = document.getElementById('search').value.trim().toLowerCase();
  document.body.classList.toggle('searching', !!text);
  if (!text && !searched)
    return;
  searched = text;
  document.querySelectorAll('.tab-content').forEach(function(list) {
    var found = 0;
    list.querySelectorAll('.experiment').forEach(function(row) {
      var is = !text;
      row.parts.forEach(function(part, n) {
        // The names in addresses have no spaces.
        is = mark(part, is && text ? '' : n == 2 ? text.replace(/\s/g, '-') : text) ||
            is;
      });
      row.hidden = !is;
      found += is;
    });
    list.querySelector('.no-match').hidden = found > 0;
  });
}

function openTab(tab) {
  document.querySelectorAll('.tab').forEach(function(one) {
    one.parentNode.classList.toggle('selected', one == tab);
    one.setAttribute('aria-selected', one == tab);
  });
}

// chrome://flags/#force-gdi goes to that one.
function goToHash() {
  var old = document.querySelector('.referenced');
  if (old)
    old.classList.remove('referenced');
  var row = rows[decodeURIComponent(location.hash.substr(1))];
  if (!row)
    return;
  document.getElementById('search').value = '';
  search();
  openTab(row.element.closest('li').querySelector('.tab'));
  row.element.classList.add('referenced');
  row.element.scrollIntoView();
}

document.addEventListener('DOMContentLoaded', function() {
  var field = document.getElementById('search');
  var timer = 0;
  field.oninput = function() {
    clearTimeout(timer);
    timer = setTimeout(search, 150);
  };
  document.querySelector('.clear-search').onclick = function() {
    field.value = '';
    search();
    field.focus();
  };
  document.addEventListener('keyup', function(e) {
    if (e.key == '/' && !/INPUT|TEXTAREA/.test(e.target.tagName))
      field.focus();
    else if (e.key == 'Escape')
      field.blur();
  });
  document.querySelectorAll('.tab').forEach(function(tab) {
    tab.onclick = function() {
      openTab(tab);
      return false;
    };
  });
  document.getElementById('experiment-reset-all').onclick = function() {
    change('resetAllFlags', []);
  };
  document.querySelector('.experiment-restart-button').onclick = function() {
    chrome.send('restartBrowser');
  };
  navigator.userAgentData.getHighEntropyValues(['uaFullVersion'])
      .then(function(values) {
        document.getElementById('version').textContent = values.uaFullVersion;
      });
  window.onhashchange = goToHash;
  request();
});
