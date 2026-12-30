// chrome://eras: choose a look, change its details, add new ones.

// What isn't in an era.json. The built-in ones have none.
var KNOWN = {
  '5': ['Chrome 5', '2010. Blue, page and wrench menus.'],
  '14': ['Chrome 14', '2011. The wrench menu with buttons, sync in the menu.'],
  '25': ['Chrome 25', '2013. Gray, one menu, apps on the new tab page.'],
  '47': ['Chrome 47', '2015. Flat menus, users in the title bar.'],
  '66': ['Chrome 66', '2018. Material Design.'],
  '0-2': ['Chrome 0.2', '2008. The very first beta.'],
  '1': ['Chrome 1', '2008. The first real version.'],
  '2': ['Chrome 2', '2009. Full screen, remove sites from the new tab page.'],
  '3': ['Chrome 3', '2009. The first with themes.'],
  '4': ['Chrome 4', '2010. Extensions and bookmark sync.'],
};

// The same choices as in chrome://flags, in the same order.
var LOOKS = [
  ['classic-brand', 'Name and logo', ['Chromium', 'Google Chrome']],
  ['window-frame', 'Window frame', ['Windows\' own (Aero Glass)', 'Classic blue', 'Flat (Windows 10)']],
  ['classic-avatar', 'User picture', ['Always', 'Never']],
  ['classic-menus', 'Menus', ['Old', 'Today\'s, with the old look', 'Today\'s']],
  ['classic-zoom', 'Zoom', ['Icon and bubble', 'Only the bubble', 'Nothing']],
  ['classic-tooltips', 'Tooltips', ['Windows\'', 'Today\'s']],
  ['classic-tab-preview', 'Tab preview', ['Always', 'Never']],
  ['classic-notifications', 'Notifications', ['Windows\'']],
  ['classic-pdf', 'PDF toolbar', ['Today\'s']],
  ['classic-devtools', 'Developer tools', ['Old', 'Today\'s']],
];

// The pages that can come from another look. The names are those of the flag
// #classic-pages. The first two have no version of today.
var PAGES = [
  ['new-tab', 'New tab'],
  ['incognito', 'New incognito tab'],
  ['history', 'History'],
  ['downloads', 'Downloads'],
  ['bookmarks', 'Bookmarks'],
  ['extensions', 'Extensions'],
  ['settings', 'Settings'],
  ['help', 'About'],
  ['flags', 'Experiments'],
  ['print', 'Print'],
  ['errors', 'Errors and warnings'],
];

var callbacks = {};
var lastId = 0;

// The browser's answers come in here.
window.cr = {
  webUIResponse: function(id, success, answer) {
    var callback = callbacks[id];
    delete callbacks[id];
    if (success && callback)
      callback(answer);
  },
};

function ask(message, callback) {
  var id = message + '_' + ++lastId;
  callbacks[id] = callback;
  chrome.send(message, [id]);
}

function element(tag, className, text) {
  var node = document.createElement(tag);
  if (className)
    node.className = className;
  if (text)
    node.textContent = text;
  return node;
}

function showMessage(text, isError) {
  var message = document.getElementById('message');
  message.textContent = text;
  message.className = isError ? 'error' : '';
  message.hidden = !text;
}

function makePicture(era, title) {
  var picture = element('span', 'picture');
  var image = element('img');
  image.alt = '';
  image.onerror = function() {
    picture.textContent = title.replace(/^Chrome /, '');
  };
  image.src = 'preview/' + encodeURIComponent(era.name) + '.png';
  picture.appendChild(image);
  return picture;
}

function choose(name) {
  chrome.send('setLook', ['classic-era', name]);
  markCurrent(name);
}

function markCurrent(name) {
  document.querySelectorAll('.era').forEach(function(card) {
    var is = card.dataset.name == name;
    card.classList.toggle('current', is);
    card.setAttribute('aria-pressed', is);
  });
}

function showEras(eras, current) {
  var list = document.getElementById('eras');
  list.textContent = '';
  // Chrome 0.2 before 1. The browser puts names after numbers.
  eras.sort(function(a, b) { return (b.name == '0-2') - (a.name == '0-2'); });
  eras.forEach(function(era) {
    var known = KNOWN[era.name] || [];
    var title = titleOf(era);
    var card = element('button', 'era');
    card.dataset.name = era.name;
    card.appendChild(makePicture(era, title));
    card.appendChild(element('span', 'name', title));
    card.appendChild(element('span', 'about', era.about || known[1] || ''));
    card.onclick = function() { choose(era.name); };
    list.appendChild(card);
  });
  markCurrent(current);
}

// Only file names and English: they're for whoever makes the era.
function showList(id, title, texts) {
  var box = document.getElementById(id);
  box.textContent = '';
  box.hidden = !texts || !texts.length;
  if (box.hidden)
    return;
  box.appendChild(element('b', '', title));
  var list = box.appendChild(element('ul'));
  texts.forEach(function(text) { list.appendChild(element('li', '', text)); });
}

function showLooks(looks) {
  var table = document.getElementById('looks');
  table.textContent = '';
  LOOKS.forEach(function(look) {
    var row = table.insertRow();
    var label = element('label', '', T(look[1]));
    label.htmlFor = look[0];
    row.insertCell().appendChild(label);
    var select = element('select');
    select.id = look[0];
    [T('Like the look')].concat(look[2].map(T)).forEach(function(text, i) {
      select.add(new Option(text, i));
    });
    select.value = looks[look[0]] || 0;
    select.onchange = function() {
      chrome.send('setLook', [look[0], Number(select.value)]);
    };
    row.insertCell().appendChild(select);
  });
}

function titleOf(era) {
  return era.title || (KNOWN[era.name] || [])[0] || era.name;
}

// `text` is the flag: "new-tab=47,history=5".
function showPages(eras, text) {
  var chosen = {};
  (text || '').split(/[ ,]+/).filter(Boolean).forEach(function(choice) {
    var parts = choice.split('=');
    chosen[parts[0]] = parts[1];
  });

  function save() {
    chrome.send('setLook', ['classic-pages', Object.keys(chosen).map(
        function(page) { return page + '=' + chosen[page]; }).join(',')]);
  }

  var table = document.getElementById('pages');
  table.textContent = '';
  PAGES.forEach(function(page, i) {
    var row = table.insertRow();
    var label = element('label', '', T(page[1]));
    label.htmlFor = 'page-' + page[0];
    row.insertCell().appendChild(label);
    var select = element('select');
    select.id = 'page-' + page[0];
    select.add(new Option(T('Like the look'), ''));
    eras.forEach(function(era) {
      select.add(new Option(titleOf(era), era.name));
    });
    if (i >= 2)
      select.add(new Option(T('Today\'s'), 'modern'));
    select.value = chosen[page[0]] || '';
    select.onchange = function() {
      if (select.value)
        chosen[page[0]] = select.value;
      else
        delete chosen[page[0]];
      save();
    };
    row.insertCell().appendChild(select);
  });
  document.getElementById('same-pages').onclick = function() {
    chosen = {};
    table.querySelectorAll('select').forEach(function(select) {
      select.value = '';
    });
    save();
  };
}

function refresh(callback) {
  ask('getEras', function(answer) {
    showEras(answer.eras, answer.current);
    showPages(answer.eras, answer.pages);
    showLooks(answer.looks);
    showList('problems', 'Mistakes in the files of this look', answer.problems);
    showList('notes', 'Left out of its menus', answer.notes);
    if (callback)
      callback();
  });
}

function importEra() {
  // Its pages can do what this one can.
  if (!confirm(T('An era can have pages of its own, and those can do a lot in ' +
                 'your browser, like read your history. Only add eras from ' +
                 'people you trust.')))
    return;
  showMessage('');
  ask('importEra', function(answer) {
    if (answer.error)
      showMessage(T(answer.error), true);
    if (!answer.name)
      return;
    // The browser sees new folders by itself, after a moment.
    setTimeout(function() {
      refresh(function() { showMessage(T('Added:') + ' ' + answer.name); });
    }, 1500);
  });
}

document.addEventListener('DOMContentLoaded', function() {
  T.page(document.documentElement);
  document.getElementById('import').onclick = importEra;
  refresh();
});
