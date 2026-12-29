// A page that Chromium doesn't have. Every open tab is a character. chrome.tabs
// tells who is there, and does what the buttons say.
K.start('THE CAST', 'cast');
const windows = document.getElementById('windows');

function actor(tab) {
  const host = K.host(tab.url || ''), ko = tab.status == 'unloaded' || tab.discarded;
  const box = K.el('div', {className: 'actor panel' + (tab.active ? ' active' : ''), title: tab.url || ''});
  const button = (text, title, action) => {
    const b = K.el('button', {title}, text);
    b.onclick = (e) => { e.stopPropagation(); action(); };
    return b;
  };
  const mute = tab.mutedInfo && tab.mutedInfo.muted;
  box.append(K.el('div', {className: 'bubble'}, K.short(tab.audible ? '♫ ' + (tab.title || host) : ko ? 'Zzz... ' + (tab.title || host) : tab.title || host, 46)),
      K.hero(host, {mood: ko ? 'ko' : tab.audible ? 'talking' : tab.active ? 'happy' : K.pick(K.random(host), ['happy', 'angry']), width: 122, icon: K.icon(tab.url)}),
      K.el('div', {className: 'tools'},
          button(mute ? 'Speak!' : 'Hush!', mute ? 'Turn its sound on' : 'Mute this tab', () => chrome.tabs.update(tab.id, {muted: !mute}).then(show)),
          button('K.O.!', 'Close this tab', () => {
            box.append(Object.assign(K.burst('POW!', undefined, undefined, 150), {style: 'left: 6px; position: absolute; top: 70px'}));
            setTimeout(() => box.classList.add('out'), 260);
            setTimeout(() => chrome.tabs.remove(tab.id), 600);
          })));
  box.onclick = () => {
    chrome.tabs.update(tab.id, {active: true});
    chrome.windows.update(tab.windowId, {focused: true});
  };
  return box;
}
async function show() {
  const list = await chrome.windows.getAll({populate: true});
  windows.replaceChildren(...list.filter((w) => w.tabs && w.tabs.length).flatMap((w, i) => [
    K.el('h2', {}, (w.incognito ? 'In disguise' : 'Stage ' + (i + 1)) + ' ', K.el('span', {className: 'quiet'}, '(' + w.tabs.length + (w.tabs.length == 1 ? ' tab)' : ' tabs)'))),
    K.el('div', {className: 'group'}, ...w.tabs.map(actor))]));
}
let timer = 0;
const soon = () => { clearTimeout(timer); timer = setTimeout(show, 150); };
for (const e of ['onCreated', 'onRemoved', 'onUpdated', 'onActivated', 'onMoved', 'onAttached']) chrome.tabs[e].addListener(soon);
show();
