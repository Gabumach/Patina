// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The browser's half of Chromium's own chrome://history does the work.
var handler;
var term = '';
var results = [];
var finished = true;
var loading = false;
var selected = new Set();

var bar = md.toolbar({
  title: T('History'),
  search: T('Search history'),
  onsearch: function(text) {
    term = text;
    query();
  },
  menu: function() {
    md.drawer(T('History'), [
      {text: T('$brand{short} history'), selected: true, action: function() {}},
      {text: T('Tabs from other devices'), action: function() {
        location.href = 'chrome://history/syncedTabs';
      }},
      null,
      {text: T('Clear browsing data'), icon: 'open', action: function() {
        handler.openClearBrowsingDataDialog();
      }},
    ]);
  },
});
var days = md.main.appendChild(md.make('div'));
days.id = 'days';

function query(more) {
  if (loading && more)
    return;
  loading = true;
  var asked = term;
  (more ? handler.queryHistoryContinuation() :
          handler.queryHistory(asked, 150, null, true, false))
      .then(function(answer) {
        // Typed on in the meantime: another answer is coming.
        if (asked != term)
          return;
        loading = false;
        finished = !answer.results.info || answer.results.info.finished;
        if (!more) {
          results = [];
          selected.clear();
        }
        results = results.concat(answer.results.value);
        show();
      }, md.quiet);
}

// All the times of a visit: deleting needs them.
function times(entry) {
  var all = entry.allTimestamps;
  return [].concat.apply(
      [], all instanceof Map ? Array.from(all.values()) : Object.values(all));
}

function remove(entries) {
  handler.removeVisits(entries.map(function(entry) {
    return {url: entry.url, timestamps: times(entry)};
  })).then(function() {
    results = results.filter(function(entry) {
      return entries.indexOf(entry) < 0;
    });
    selected.clear();
    show();
  }, md.quiet);
}

// The words that were looked for are bold.
function addMarked(element, text) {
  var at = term ? text.toLowerCase().indexOf(term.toLowerCase()) : -1;
  if (at < 0) {
    element.append(text);
    return;
  }
  element.append(text.substr(0, at),
                 md.make('b', '', text.substr(at, term.length)),
                 text.substr(at + term.length));
}

function row(entry) {
  var visit = md.make('div', 'visit');
  var box = md.check('box', selected.has(entry), function(on) {
    selected[on ? 'add' : 'delete'](entry);
    showSelection();
  });
  box.setAttribute('aria-label', entry.title || entry.url);
  var title = md.make('div', 'title');
  md.favicon(title, entry.url);
  var link = title.appendChild(md.make('a'));
  link.href = entry.url;
  link.title = entry.title || entry.url;
  addMarked(link, entry.title || entry.url);
  visit.append(
      box,
      // "12:09 PM": today there is a narrow space in it.
      md.make('span', 'time', term ? entry.dateShort :
          entry.dateTimeOfDay.replace('\u202f', ' ')),
      title, md.make('span', 'site', entry.domain));
  if (entry.starred) {
    var star = md.iconButton('star', T('Remove bookmark'), function() {
      handler.removeBookmark(entry.url);
      entry.starred = false;
      star.remove();
    });
    star.classList.add('star');
    visit.appendChild(star);
  }
  visit.appendChild(md.make('span', 'space'));
  var more = md.iconButton('more', T('Actions'), function() {
    md.menu(more, [
      [T('More from this site'), function() {
        md.searchField.value = term = entry.domain;
        query();
      }],
      [T('Remove from history'), function() { remove([entry]); }],
    ]);
  });
  visit.appendChild(more);
  return visit;
}

function show() {
  days.textContent = '';
  if (!results.length) {
    days.appendChild(md.make('div', 'empty', term ? T('No search results found') :
        T('Your browsing history appears here')));
  }
  var card, day, last;
  results.forEach(function(entry) {
    var its = term ? 'found' : entry.dateRelativeDay;
    if (its != day) {
      day = its;
      last = null;
      card = days.appendChild(md.make('div', 'card'));
      card.appendChild(md.make('h2', '', term ?
          T('Found $1 $2 for \'$3\'')
              .replace('$1', results.length + (finished ? '' : '+'))
              .replace('$2', results.length == 1 ? T('search result') : T('search results'))
              .replace('$3', function() { return term; }) :
          its));
    }
    // More than 20 minutes between two visits.
    if (!term && last && last.time - entry.time > 20 * 60 * 1000)
      card.appendChild(md.make('div', 'gap'));
    card.appendChild(row(entry));
    last = entry;
  });
  showSelection();
  more();
}

function showSelection() {
  var old = document.getElementById('selection');
  if (old)
    old.remove();
  if (!selected.size)
    return;
  var box = md.make('div');
  box.id = 'selection';
  box.append(
      md.iconButton('close', T('Cancel'), function() {
        selected.clear();
        show();
      }),
      md.make('span', '', selected.size + ' selected'),
      md.button(T('Cancel'), function() {
        selected.clear();
        show();
      }),
      md.button(T('Delete'), function() {
        md.dialog(T('Remove selected items'), [md.make('div', '',
            T('Are you sure you want to delete these pages from your history?'))],
            [[T('Cancel')], [T('Remove'), function() {
              remove(Array.from(selected));
            }, 'main']]);
      }));
  document.body.appendChild(box);
}

function more() {
  if (!finished && !loading &&
      md.main.scrollTop + md.main.clientHeight > md.main.scrollHeight - 500)
    query(true);
}
md.main.onscroll = more;

import('chrome://resources/cr_components/history/history.mojom-webui.js')
    .then(function(history) {
      handler = history.PageHandler.getRemote();
      var page = new history.PageCallbackRouter();
      handler.setPage(page.$.bindNewPipeAndPassRemote());
      page.onHistoryDeleted.addListener(function() { query(); });
      var asked = new URLSearchParams(location.search).get('q') ||
          decodeURIComponent((location.hash.match(/[#&]q=([^&]*)/) || [])[1] || '');
      md.searchField.value = term = asked;
      query();
    });
