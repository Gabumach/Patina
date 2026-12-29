// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var api = chrome.bookmarkManagerPrivate;
var root = null;
var byId = {};
var openFolder = '1';  // The bookmarks bar.
var term = '';
var selected = new Set();
var last = null;      // Shift+click starts here.
var folded = {};
var dragged = [];

try {
  folded = JSON.parse(localStorage.closedFolders || '{}');
} catch (e) {
}

var organize = md.iconButton('more', T('Organize'), function() {
  var folder = byId[openFolder];
  var may = !term && canChange(folder, true);
  md.menu(organize, [
    [T('Sort by name'), may && function() { api.sortChildren(openFolder); }],
    null,
    [T('Add new bookmark'), may && function() { edit(null, false); }],
    [T('Add new folder'), may && function() { edit(null, true); }],
    null,
    [T('Import bookmarks'), function() { api.import(md.quiet); }],
    [T('Export bookmarks'), function() { api.export(md.quiet); }],
  ]);
});
md.toolbar({
  title: T('Bookmarks'),
  search: T('Search bookmarks'),
  onsearch: function(text) {
    term = text;
    selected.clear();
    history.replaceState(null, '', term ? '/?q=' + encodeURIComponent(term) :
                                          '/?id=' + openFolder);
    show();
  },
  right: [organize],
});
var tree = md.main.appendChild(md.make('div'));
tree.id = 'tree';
var list = md.main.appendChild(md.make('div'));
list.id = 'list';

// ---- The bookmarks

function load() {
  chrome.bookmarks.getTree(function(nodes) {
    root = nodes[0];
    byId = {};
    (function add(node) {
      byId[node.id] = node;
      (node.children || []).forEach(add);
    })(root);
    if (!byId[openFolder])
      openFolder = root.children[0].id;
    Array.from(selected).forEach(function(id) {
      if (!byId[id])
        selected.delete(id);
    });
    show();
  });
}

var timer = 0;
function changed() {
  clearTimeout(timer);
  timer = setTimeout(load, 20);
}
['onCreated', 'onRemoved', 'onChanged', 'onMoved', 'onChildrenReordered',
 'onImportEnded'].forEach(function(event) {
  chrome.bookmarks[event].addListener(changed);
});

// The folders at the top belong to the browser.
function canChange(node, isParent) {
  return !!node && !node.unmodifiable && node != root &&
      (isParent || node.parentId != root.id);
}

function shown() {
  if (!term)
    return byId[openFolder].children;
  var words = term.toLowerCase().split(/\s+/);
  return Object.values(byId).filter(function(node) {
    var text = (node.title + ' ' + (node.url || '')).toLowerCase();
    return node != root && node.parentId != root.id &&
        words.every(function(word) { return text.includes(word); });
  });
}

function goTo(id) {
  openFolder = id;
  term = md.searchField.value = '';
  selected.clear();
  last = null;
  for (var at = byId[id]; at = byId[at.parentId];)
    delete folded[at.id];
  history.pushState(null, '', '/?id=' + id);
  list.scrollTop = 0;
  show();
}

window.onpopstate = function() {
  var asked = new URLSearchParams(location.search);
  term = md.searchField.value = asked.get('q') || '';
  if (byId[asked.get('id')])
    openFolder = asked.get('id');
  show();
};

function open(nodes, how) {
  nodes = [].concat.apply([], nodes.map(function(node) {
    return node.url ? [node] : how ? node.children.filter(function(child) {
      return child.url;
    }) : [];
  }));
  var urls = nodes.map(function(node) { return node.url; });
  if (!urls.length)
    return;
  if (how == 'window' || how == 'incognito') {
    chrome.windows.create({url: urls, incognito: how == 'incognito'}, md.quiet);
  } else if (!how && urls.length == 1) {
    // In this tab, like Chrome's own.
    chrome.tabs.update({url: urls[0]}, md.quiet);
  } else {
    urls.forEach(function(url) {
      chrome.tabs.create({url: url, active: false}, md.quiet);
    });
  }
}

function remove(ids) {
  ids = ids.filter(function(id) { return canChange(byId[id]); });
  if (!ids.length)
    return;
  api.removeTrees(ids, function() {
    md.quiet();
    md.message(ids.length == 1 ? T('Bookmark deleted') :
        T('$1 bookmarks deleted').replace('$1', ids.length), T('Undo'), function() {
      api.undo();
    });
  });
}

// `node`: null for a new one.
function edit(node, isFolder) {
  var name = md.field(T('Name'), node && node.title);
  var url = md.field('URL', node && node.url);
  md.dialog(node ? isFolder ? T('Rename folder') : T('Edit bookmark') :
                   isFolder ? T('Add folder') : T('Add bookmark'), isFolder ? [name] : [name, url],
      [[T('Cancel')], [T('Save'), function() {
        var data = {title: name.input.value};
        if (!isFolder) {
          var text = url.input.value.trim();
          if (!/^[a-z][a-z0-9+.-]*:/i.test(text))
            text = 'http://' + text;
          try {
            data.url = new URL(text).href;
          } catch (e) {
            url.input.focus();
            return false;
          }
        }
        if (node) {
          chrome.bookmarks.update(node.id, data, md.quiet);
        } else {
          data.parentId = openFolder;
          chrome.bookmarks.create(data, md.quiet);
        }
      }, 'main']]);
}

function showMenu(at, node) {
  if (!selected.has(node.id)) {
    selected = new Set([node.id]);
    markSelected();
  }
  var ids = Array.from(selected);
  var nodes = ids.map(function(id) { return byId[id]; });
  var single = nodes.length == 1;
  var may = nodes.every(function(one) { return canChange(one); });
  var many = !single || !node.url;
  md.menu(at, [
    [node.url ? T('Edit') : T('Rename'), single && may && function() {
      edit(node, !node.url);
    }],
    [T('Delete'), may && function() { remove(ids); }],
    null,
    [T('Cut'), may && function() { api.cut(ids, md.quiet); }],
    [single && node.url ? T('Copy URL') : T('Copy'), function() {
      api.copy(ids, md.quiet);
    }],
    [T('Paste'), !term && canChange(byId[openFolder], true) && function() {
      paste(ids);
    }],
    null,
    [many ? T('Open all bookmarks') : T('Open in new tab'), function() {
      open(nodes, 'tabs');
    }],
    [many ? T('Open all in new window') : T('Open in new window'), function() {
      open(nodes, 'window');
    }],
    [many ? T('Open all in incognito window') : T('Open in incognito window'),
     function() { open(nodes, 'incognito'); }],
  ]);
}

function paste(after) {
  api.canPaste(openFolder, function(can) {
    md.quiet();
    if (can)
      api.paste(openFolder, after, md.quiet);
  });
}

// ---- On the page

function markSelected() {
  list.querySelectorAll('.item').forEach(function(row) {
    row.classList.toggle('selected', selected.has(row.dataset.id));
  });
}

function select(id, e) {
  var ids = shown().map(function(node) { return node.id; });
  if (e.shiftKey && last && ids.indexOf(last) >= 0) {
    var range = [ids.indexOf(last), ids.indexOf(id)].sort(function(a, b) {
      return a - b;
    });
    selected = new Set(ids.slice(range[0], range[1] + 1));
  } else if (e.ctrlKey) {
    selected[selected.has(id) ? 'delete' : 'add'](id);
    last = id;
  } else {
    selected = new Set([id]);
    last = id;
  }
  markSelected();
}

function activate(node) {
  if (node.url)
    open([node]);
  else
    goTo(node.id);
}

function item(node) {
  var row = md.make('div', 'item');
  row.dataset.id = node.id;
  row.tabIndex = 0;
  if (node.url)
    md.favicon(row.appendChild(md.make('div', 'picture')), node.url);
  else
    row.appendChild(md.icon('folder'));
  row.append(md.make('span', 'name', node.title || node.url),
             md.make('span', 'url', node.url || ''),
             md.make('span', 'space'));
  var more = row.appendChild(md.iconButton('more', T('More actions'), function(e) {
    e.stopPropagation();
    showMenu(more, node);
  }));
  row.onclick = function(e) { select(node.id, e); };
  row.ondblclick = function() { activate(node); };
  row.onauxclick = function(e) {
    if (e.button == 1)
      open([node], 'tabs');
  };
  row.oncontextmenu = function(e) {
    e.preventDefault();
    showMenu(e, node);
  };
  makeDraggable(row, node);
  return row;
}

function folder(node, depth) {
  var its = node.children.filter(function(child) { return !child.url; });
  var row = md.make('div', 'folder' + (folded[node.id] ? '' : ' open') +
      (!term && node.id == openFolder ? ' selected' : ''));
  row.style.paddingInlineStart = depth * 36 + 'px';
  row.tabIndex = 0;
  row.dataset.id = node.id;
  var arrow = row.appendChild(md.make('div', 'arrow'));
  if (its.length) {
    arrow.appendChild(md.icon('right'));
    arrow.onclick = function(e) {
      e.stopPropagation();
      if (folded[node.id])
        delete folded[node.id];
      else
        folded[node.id] = 1;
      localStorage.closedFolders = JSON.stringify(folded);
      show();
    };
  }
  row.append(md.icon(!term && node.id == openFolder ? 'folderOpen' : 'folder'),
             md.make('span', '', node.title));
  row.title = node.title;
  row.onclick = function() { goTo(node.id); };
  row.onkeydown = function(e) {
    if (e.key == 'Enter')
      goTo(node.id);
  };
  makeDraggable(row, node);
  tree.appendChild(row);
  if (!folded[node.id])
    its.forEach(function(child) { folder(child, depth + 1); });
}

function show() {
  if (!root)
    return;
  tree.textContent = '';
  root.children.forEach(function(node) { folder(node, 0); });
  list.textContent = '';
  var nodes = shown();
  if (!nodes.length) {
    list.appendChild(md.make('div', 'empty', term ? T('No search results found') :
        T('This folder is empty')));
    return;
  }
  var card = list.appendChild(md.make('div', 'card'));
  nodes.forEach(function(node) { card.appendChild(item(node)); });
  markSelected();
}

list.onclick = function(e) {
  if (e.target == list) {
    selected.clear();
    markSelected();
  }
};

// ---- Dragging, inside this page

function makeDraggable(row, node) {
  row.draggable = canChange(node);
  var inList = row.classList.contains('item');
  row.ondragstart = function(e) {
    if (inList && !selected.has(node.id))
      select(node.id, {});
    dragged = inList ? shown().map(function(one) { return one.id; })
                           .filter(function(id) { return selected.has(id); }) :
                       [node.id];
    e.dataTransfer.effectAllowed = 'copyMove';
    if (node.url)
      e.dataTransfer.setData('text/uri-list', node.url);
    e.dataTransfer.setData('text/plain', node.url || node.title);
  };
  row.ondragend = function() { dragged = []; };

  function where(e) {
    var part = (e.clientY - row.getBoundingClientRect().top) / row.offsetHeight;
    if (!inList || !node.url && part > .25 && part < .75)
      return 'into';
    return term ? '' : part < .5 ? 'before' : 'after';
  }
  function allowed(e) {
    var to = where(e);
    var target = to == 'into' ? node : byId[node.parentId];
    if (!dragged.length || !to || !canChange(target, true))
      return '';
    // A folder can't go into itself.
    for (var at = target; at; at = byId[at.parentId]) {
      if (dragged.indexOf(at.id) >= 0)
        return '';
    }
    return to;
  }
  function clear() {
    row.classList.remove('drop-before', 'drop-after', 'drop-into');
  }
  row.ondragover = function(e) {
    clear();
    var to = allowed(e);
    if (to) {
      e.preventDefault();
      row.classList.add('drop-' + to);
    }
  };
  row.ondragleave = clear;
  row.ondrop = function(e) {
    clear();
    var to = allowed(e);
    if (!to)
      return;
    e.preventDefault();
    var ids = dragged;
    var next = to == 'into' ? null : to == 'before' ? node.id :
        (byId[node.parentId].children[
            byId[node.parentId].children.indexOf(node) + 1] || {}).id;
    var parent = to == 'into' ? node.id : node.parentId;
    // One after the other: each one changes the places of the rest. A place is
    // where it goes while the moved one is still at its old one.
    (function move(n) {
      if (n == ids.length)
        return;
      chrome.bookmarks.getChildren(parent, function(children) {
        var place = next ? children.findIndex(function(child) {
          return child.id == next;
        }) : children.length;
        chrome.bookmarks.move(ids[n], {parentId: parent, index: place},
            function() {
              md.quiet();
              move(n + 1);
            });
      });
    })(0);
  };
}

// ---- The keyboard

document.addEventListener('keydown', function(e) {
  if (/INPUT|SELECT/.test(e.target.tagName) || document.getElementById('shield'))
    return;
  var ids = shown().map(function(node) { return node.id; });
  var row = e.target.closest('.item');
  var handled = true;
  var key = e.key.toLowerCase();
  if (e.ctrlKey && key == 'a') {
    selected = new Set(ids);
    markSelected();
  } else if (e.ctrlKey && key == 'c' && selected.size) {
    api.copy(Array.from(selected), md.quiet);
  } else if (e.ctrlKey && key == 'x' && selected.size) {
    api.cut(Array.from(selected), md.quiet);
  } else if (e.ctrlKey && key == 'v' && !term) {
    paste(Array.from(selected));
  } else if (e.ctrlKey && key == 'z') {
    api.undo();
  } else if (e.ctrlKey && key == 'y') {
    api.redo();
  } else if (e.key == 'Delete') {
    remove(Array.from(selected));
  } else if (e.key == 'F2' && selected.size == 1) {
    var node = byId[Array.from(selected)[0]];
    if (canChange(node))
      edit(node, !node.url);
  } else if (e.key == 'Enter' && row) {
    activate(byId[row.dataset.id]);
  } else if (/^Arrow(Up|Down)$/.test(e.key) && list.contains(e.target)) {
    var step = e.key == 'ArrowUp' ? -1 : 1;
    var next = ids[row ? ids.indexOf(row.dataset.id) + step : 0];
    if (next) {
      select(next, e.ctrlKey ? {} : e);
      list.querySelector('[data-id="' + next + '"]').focus();
    }
  } else {
    handled = false;
  }
  if (handled)
    e.preventDefault();
});

var asked = new URLSearchParams(location.search);
openFolder = asked.get('id') || openFolder;
term = md.searchField.value = asked.get('q') || '';
load();
