// Pages can use what extensions can: chrome.history, chrome.downloads,
// chrome.bookmarks, chrome.tabs, chrome.windows, chrome.sessions, chrome.topSites
// and chrome.management. How they work: https://developer.chrome.com/docs/extensions/reference/api

document.title = document.getElementById('title').textContent = location.host;

function addLine(text, icon) {
  const line = document.createElement('div');
  if (icon) {
    const image = document.createElement('img');
    image.src = icon;
    image.width = image.height = 16;
    line.append(image);
  }
  line.append(text);
  document.getElementById('list').append(line);
}

// Three examples. Keep the one you need and make it look right.
async function start() {
  switch (location.host) {
    case 'downloads':
      for (const d of await chrome.downloads.search({orderBy: ['-startTime']})) {
        addLine(d.filename + ' (' + d.state + ')');
      }
      // Also: chrome.downloads.open(d.id), show(d.id), erase({id: d.id}),
      // pause, resume, cancel, removeFile, and onChanged to follow progress.
      break;

    case 'extensions':
      for (const e of await chrome.management.getAll()) {
        addLine(e.name + ' ' + e.version + (e.enabled ? '' : ' (off)'),
                e.icons ? e.icons[0].url : '');
      }
      // Also: chrome.management.setEnabled(e.id, true), uninstall(e.id). On this
      // page chrome.developerPrivate works too: load unpacked, reload, options.
      break;

    default:
      for (const h of await chrome.history.search({text: '', maxResults: 20})) {
        addLine(new Date(h.lastVisitTime).toLocaleString() + '  ' + (h.title || h.url),
                'chrome://favicon/' + h.url);
      }
      // Also: chrome.history.deleteUrl({url: h.url}), deleteRange, deleteAll.
  }
}
start();
