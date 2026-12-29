// chrome://downloads: chrome.downloads, with treasure chests.
K.start('THE LOOT', 'downloads');
const list = document.getElementById('list'), quiet = () => chrome.runtime?.lastError;
const all = K.el('button', {}, 'Clear all');
all.onclick = () => chrome.downloads.erase({state: 'complete'}, () => chrome.downloads.erase({state: 'interrupted'}, show));
const folder = K.el('button', {}, 'Open downloads folder');
folder.onclick = () => chrome.downloads.showDefaultFolder();
document.getElementById('side').append(folder, all);

function chest(open) {
  const line = {stroke: '#111', 'stroke-width': 4, 'stroke-linejoin': 'round'};
  return K.svg('svg', {viewBox: '0 0 90 80', width: 84, height: 75},
      open ? K.svg('polygon', {points: K.spikes(45, 30, 42, 28, 11, K.random('chest')), fill: '#ffd400', ...line}) : '',
      K.svg('path', {d: open ? 'M12 40 L6 20 Q45 0 84 20 L78 40 Z' : 'M10 42 Q10 18 45 18 Q80 18 80 42 Z', fill: '#c26a2c', ...line}),
      K.svg('rect', {x: 10, y: 42, width: 70, height: 32, fill: '#e08a42', ...line}),
      K.svg('rect', {x: 38, y: 36, width: 14, height: 18, fill: '#ffd400', ...line}));
}
const size = (b) => { let u = 0; while (b >= 1024 && u < 4) { b /= 1024; u++; } return (u && b < 100 ? b.toFixed(1) : Math.round(b)) + ' ' + ['B', 'KB', 'MB', 'GB', 'TB'][u]; };
const SAFE = ['safe', 'accepted'];

function item(d) {
  const name = (d.filename || d.finalUrl || d.url).split(/[\\/]/).pop() || 'something';
  const going = d.state == 'in_progress', done = d.state == 'complete' && d.exists !== false;
  const danger = going && d.danger && !SAFE.includes(d.danger);
  const box = K.el('div', {className: 'item panel' + (danger ? ' danger' : '') + (done || going ? '' : ' gone')});
  const buttons = K.el('div');
  const add = (text, action) => { const b = K.el('button', {}, text); b.onclick = action; buttons.append(b); };
  box.append(chest(done), K.el('div', {className: 'name'}, name));
  let text;
  if (danger) {
    text = 'IT\'S A TRAP? This file may harm your computer.';
    add('Throw it away', () => chrome.downloads.cancel(d.id, () => { quiet(); chrome.downloads.erase({id: d.id}, show); }));
    add('Keep it anyway...', () => chrome.downloads.acceptDanger(d.id, quiet));
  } else if (going) {
    text = (d.paused ? 'Taking a break: ' : 'Charging: ') + size(d.bytesReceived) + (d.totalBytes > 0 ? ' of ' + size(d.totalBytes) : '');
    const bar = K.el('div');
    bar.style.width = d.totalBytes > 0 ? 100 * d.bytesReceived / d.totalBytes + '%' : '100%';
    box.append(K.el('div', {className: 'power'}, bar));
    if (d.paused) add('Resume', () => chrome.downloads.resume(d.id, quiet));
    else add('Pause', () => chrome.downloads.pause(d.id, quiet));
    add('Cancel', () => chrome.downloads.cancel(d.id, quiet));
  } else {
    text = done ? 'Got it! ' + size(d.fileSize > 0 ? d.fileSize : d.bytesReceived) + ', ' + new Date(d.endTime || d.startTime).toLocaleString() :
           d.state == 'complete' ? 'Somebody took it: deleted or moved.' : 'It got away: ' + (d.error || 'interrupted').toLowerCase().replace(/_/g, ' ') + '.';
    if (done) {
      add('Open', () => chrome.downloads.open(d.id, quiet));
      add('Show in folder', () => chrome.downloads.show(d.id));
    }
    add('Remove from list', () => chrome.downloads.erase({id: d.id}, show));
  }
  box.append(K.el('div', {}, text), K.el('div', {className: 'url quiet', title: d.url}, d.url), buttons);
  return box;
}
let timer = 0;
function show() {
  chrome.downloads.search({orderBy: ['-startTime'], limit: 100}, (items) => {
    list.replaceChildren(...items.map(item));
    document.getElementById('none').hidden = items.length > 0;
    clearTimeout(timer);
    if (items.some((d) => d.state == 'in_progress' && !d.paused)) timer = setTimeout(show, 700);
  });
}
for (const e of ['onCreated', 'onErased', 'onChanged']) chrome.downloads[e].addListener(show);
show();
