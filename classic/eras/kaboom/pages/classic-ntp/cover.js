// The browser's half is the same as for every other era: chrome.send() asks, and
// it answers with mostVisitedPages() and recentlyClosedTabs().
const $ = (id) => document.getElementById(id);
const today = new Date();
const issue = Math.floor((today - new Date(today.getFullYear(), 0, 0)) / 86400000);
document.title = 'Issue #' + issue;
K.start('', 'newtab');
$('top').remove();
$('price').append('ISSUE #' + issue, K.el('br'), today.toLocaleDateString(undefined, {day: 'numeric', month: 'short', year: 'numeric'}), K.el('br'), 'STILL FREE!');

const day = K.random(today.toDateString());
$('who').append(K.hero('hero' + day(), {mood: 'talking', width: 140}));
$('line').textContent = K.pick(day, ['Where to, citizen?', 'The internet needs us!', 'One more tab won\'t hurt...', 'Quick! To the address bar!', 'I sense a search coming.']);
$('bang').append(K.burst(K.pick(day, ['ZAP!', 'BOOM!', 'WHOOSH', 'CRASH!', 'ZOOM!']), '#19a7e0', '#fff', 170));

const LINES = ['Back again?', 'You called?', 'My hero!', 'Miss me?', 'At your service!', 'Again?!', 'Click me!', 'Together!', 'I was napping.', 'Finally!'];
function mostVisitedPages(list) {
  const sites = list.filter((s) => !s.filler && s.url).slice(0, 8);
  $('none').hidden = sites.length > 0;
  $('sites').replaceChildren(...sites.map((s) => {
    const host = K.host(s.url), random = K.random(host + today.toDateString());
    const remove = K.el('button', {title: 'Write this one out of the story'}, 'X');
    remove.onclick = (e) => {
      e.preventDefault();
      chrome.send('blacklistURLFromMostVisited', [s.url]);
    };
    return K.el('a', {className: 'site panel', href: s.url, title: s.title || s.url},
        K.el('span', {className: 'caption'}, s.title || host), remove,
        K.el('span', {className: 'bubble'}, K.pick(random, LINES)),
        K.hero(host, {mood: K.pick(random, ['happy', 'talking', 'angry']), width: 108, icon: K.icon(s.url)}));
  }));
}
function recentlyClosedTabs(list) {
  const tabs = (list || []).filter((t) => t.title && t.sessionId !== undefined).slice(0, 6);
  $('closed').hidden = !tabs.length;
  $('tabs').replaceChildren(...tabs.map((t) => {
    const button = K.el('button', {title: t.url || ''}, t.title);
    button.onclick = () => chrome.send('reopenTab', [String(t.sessionId)]);
    return button;
  }));
}
function themeChanged() {}

// An address or a search, like in the address bar.
$('box').onsubmit = (e) => {
  e.preventDefault();
  const text = $('query').value.trim();
  if (!text) return;
  if (/^(https?|chrome|file|ftp):\S+$/i.test(text)) location.href = text;
  else if (/^[^\s/]+\.[a-z]{2,}(:\d+)?(\/\S*)?$/i.test(text)) location.href = 'http://' + text;
  else location.href = 'https://www.google.com/search?q=' + encodeURIComponent(text);
};
chrome.send('getMostVisited');
chrome.send('getRecentlyClosedTabs');
