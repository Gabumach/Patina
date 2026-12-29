// chrome://history as a comic strip: chrome.history, one picture for every visit.
K.start('PREVIOUSLY...', 'history');
const days = document.getElementById('days'), none = document.getElementById('none'), more = document.getElementById('more');
const search = K.el('input', {type: 'search', placeholder: 'Search the archives', ariaLabel: 'Search history'});
document.getElementById('side').append(search, ' ', K.el('a', {className: 'button', href: 'chrome://settings/clearBrowserData'}, 'Clear history...'));
const SCENES = ['At $1, our hero met', 'Meanwhile, at $1:', '$1. Suddenly:', '$1, across town:', 'And then, at $1:', '$1. Nobody expected'];
const STEP = 60;
let count = STEP, asked = 0;

function scene(item) {
  const host = K.host(item.url), random = K.random(item.id + host), time = new Date(item.lastVisitTime);
  const remove = K.el('button', {title: 'Remove from history'}, 'X');
  remove.onclick = async () => {
    await chrome.history.deleteUrl({url: item.url});
    show();
  };
  return K.el('div', {className: 'scene panel'},
      K.el('span', {className: 'caption'}, K.pick(random, SCENES).replace('$1', time.toLocaleTimeString(undefined, {hour: 'numeric', minute: '2-digit'}))), remove,
      K.el('a', {className: 'bubble', href: item.url, title: item.url}, K.el('span', {}, item.title || host)),
      K.hero(host, {mood: K.pick(random, ['talking', 'happy', 'angry']), width: 100, icon: K.icon(item.url)}),
      K.el('span', {className: 'site'}, host));
}
async function show() {
  const mine = ++asked;
  const list = await chrome.history.search({text: search.value, startTime: 0, maxResults: count});
  if (mine != asked) return;
  days.textContent = '';
  let last = '', strip;
  for (const item of list.sort((a, b) => b.lastVisitTime - a.lastVisitTime)) {
    const day = new Date(item.lastVisitTime).toLocaleDateString(undefined, {weekday: 'long', day: 'numeric', month: 'long'});
    if (day != last) {
      last = day;
      strip = K.el('div', {className: 'strip'});
      days.append(K.el('h2', {}, day), strip);
    }
    strip.append(scene(item));
  }
  none.hidden = list.length > 0;
  none.textContent = search.value ? 'Not in this universe.' : 'No story yet. Every hero starts somewhere.';
  more.hidden = list.length < count;
}
search.oninput = () => { count = STEP; show(); };
more.onclick = () => { count += STEP; show(); };
show();
