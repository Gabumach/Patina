// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The old page drew everything again after each click. Today there are hundreds
// of experiments, so this makes every row once and then changes only what's
// different. The looks (class names, texts) are the old page's.

var TEXT = {
  enable: 'Enable',
  disable: 'Disable',
  notSupported: 'Sorry, this experiment is not available on your platform.',
};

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

function link(text, name, enable) {
  var a = make('a', enable ? 'experiment-enable-link' :
                             'experiment-disable-link', text);
  a.href = '#';
  a.onclick = function() {
    change('enableExperimentalFeature', [name, String(enable)]);
    return false;
  };
  return a;
}

function makeRow(experiment, supported) {
  var name = experiment.internal_name;
  var on = experiment.options || experiment.enabled === undefined ?
      !experiment.is_default : experiment.enabled;

  var row = make('div', 'experiment');
  row.id = name;
  var table = row.appendChild(make('table'));
  var tr = table.insertRow();
  tr.className = !supported ? 'experiment-unsupported' :
      on ? 'experiment-enabled' : 'experiment-disabled';
  var td = tr.insertCell();

  var text = td.appendChild(make('div', 'experiment-text'));
  text.appendChild(make('span', 'experiment-name', experiment.name));
  text.appendChild(document.createTextNode(
      ' ' + experiment.supported_platforms.join(', ')));
  text.appendChild(make('div', '', experiment.description));
  (experiment.links || []).forEach(function(url) {
    var a = text.appendChild(make('div')).appendChild(make('a', '', url));
    a.href = url;
    a.target = '_blank';
  });

  // 156: some experiments want a text, like a list of sites.
  var field;
  if (name == 'classic-era') {
    text.appendChild(make('div')).appendChild(makeLooks(experiment));
  } else if (experiment.origin_list_value !== undefined) {
    field = make('textarea', 'experiment-field');
    field.value = experiment.origin_list_value;
    field.onchange = function() {
      changeText('setOriginListFlag', experiment, field.value.trim());
    };
  } else if (experiment.string_value !== undefined) {
    field = make('input', 'experiment-field');
    field.value = experiment.string_value;
    field.onchange = function() {
      changeText('setStringFlag', experiment, field.value.trim());
    };
  }
  if (field) {
    field.disabled = !supported;
    text.appendChild(make('div')).appendChild(field);
  }

  var actions = make('div', 'experiment-actions');
  if (!supported) {
    actions.textContent = TEXT.notSupported;
  } else if (experiment.options) {
    var select = text.appendChild(make('div'))
        .appendChild(make('select', 'experiment-select'));
    experiment.options.forEach(function(option) {
      select.add(new Option(option.description, '', false, option.selected));
    });
    select.onchange = function() {
      change('enableExperimentalFeature',
             [name + '@' + select.selectedIndex, 'true']);
    };
  } else if (name != 'classic-era') {
    actions.appendChild(on ? link(TEXT.disable, name, false) :
                             link(TEXT.enable, name, true));
  }
  if (actions.firstChild)
    td.appendChild(actions);

  row.words = [name, experiment.name, experiment.description]
      .join(' ').toLowerCase();
  return row;
}

function show(data) {
  var list = document.getElementById('experiments');
  var first = !list.firstChild;
  [[data.supportedFeatures, true], [data.unsupportedFeatures, false]]
      .forEach(function(part) {
    var place = function(experiment) {
      return (FIRST.indexOf(experiment.internal_name) + 1) || FIRST.length + 1;
    };
    part[0].sort(function(a, b) { return place(a) - place(b); });
    part[0].forEach(function(experiment) {
      var now = JSON.stringify(experiment);
      var old = rows[experiment.internal_name];
      if (old && old.data == now)
        return;
      var row = makeRow(experiment, part[1]);
      if (old) {
        // Keep the keyboard where it was.
        var had = old.element.contains(document.activeElement);
        list.replaceChild(row, old.element);
        var control = row.querySelector('select, textarea, input, a[href="#"]');
        if (had && control)
          control.focus();
      } else {
        list.appendChild(row);
      }
      rows[experiment.internal_name] = {element: row, data: now};
    });
  });
  document.querySelector('.needs-restart').hidden = !data.needsRestart;
  search();
  if (first) {
    document.getElementById('body-container').style.visibility = 'visible';
    goToHash();
  }
}

function search() {
  var words = document.getElementById('search').value.toLowerCase()
      .split(/\s+/).filter(Boolean);
  var found = 0;
  for (var name in rows) {
    var row = rows[name].element;
    row.hidden = !words.every(function(word) {
      return row.words.indexOf(word) >= 0;
    });
    if (!row.hidden)
      ++found;
  }
  document.querySelector('.no-experiments').hidden = found > 0;
}

// chrome://flags/#force-gdi goes to that one.
function goToHash() {
  var old = document.querySelector('.experiment-found');
  if (old)
    old.classList.remove('experiment-found');
  var row = rows[decodeURIComponent(location.hash.substr(1))];
  if (!row)
    return;
  document.getElementById('search').value = '';
  search();
  row.element.classList.add('experiment-found');
  row.element.scrollIntoView();
}

document.addEventListener('DOMContentLoaded', function() {
  document.getElementById('search').oninput = search;
  document.getElementById('reset').onclick = function() {
    change('resetAllFlags', []);
  };
  document.querySelector('.experiment-restart-button').onclick = function() {
    chrome.send('restartBrowser');
  };
  window.onhashchange = goToHash;
  request();
});
