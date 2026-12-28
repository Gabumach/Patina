// Nine dials. The ones you haven't chosen yourself are your most visited pages.
const COUNT = 9;
let dials = [];
try {
  dials = JSON.parse(localStorage.speedDials || '[]');
} catch (e) {
}

function save() {
  localStorage.speedDials = JSON.stringify(dials);
  show();
}

function change(i) {
  const old = dials[i] && dials[i].url || '';
  let url = prompt('Address for this dial. Nothing: back to a most visited page.', old);
  if (url === null) {
    return;
  }
  url = url.trim();
  if (url && !/^[a-z-]+:/i.test(url)) {
    url = 'http://' + url;
  }
  dials[i] = /^(https?|file|chrome):/i.test(url) && URL.canParse(url) ? {url} : null;
  save();
}

function makeDial(page, i) {
  const dial = document.createElement('a');
  const picture = document.createElement('div');
  const title = document.createElement('span');
  dial.className = page ? 'dial' : 'dial empty';
  picture.className = 'picture';
  title.className = 'title';
  if (page) {
    dial.href = page.url;
    const icon = document.createElement('img');
    icon.src = 'chrome://favicon/size/32/' + page.url;
    picture.append(icon);
    // The picture of the page, if the browser has one.
    const thumb = new Image();
    thumb.onload = () => {
      if (thumb.width > 1) {
        icon.remove();
        picture.style.backgroundImage = 'url("' + thumb.src.replace(/"/g, '%22') + '")';
      }
    };
    thumb.src = 'chrome://thumb/' + page.url;
    title.textContent = page.title || new URL(page.url).host || page.url;
  } else {
    dial.href = '#';
    dial.onclick = (e) => {
      e.preventDefault();
      change(i);
    };
    picture.textContent = '+';
    title.textContent = '\u00a0';
  }
  dial.oncontextmenu = (e) => {
    e.preventDefault();
    change(i);
  };
  dial.append(picture, title);
  return dial;
}

// The browser's list of most visited pages, see getMostVisited below.
let visited = [];

function show() {
  const own = new Set(dials.filter(Boolean).map((d) => d.url));
  const rest = visited.filter((s) => s.url && !own.has(s.url));
  const list = document.getElementById('dials');
  list.textContent = '';
  for (let i = 0; i < COUNT; i++) {
    list.append(makeDial(dials[i] || rest.shift(), i));
  }
}

// The answer to chrome.send('getMostVisited').
function mostVisitedPages(sites) {
  visited = sites.filter((s) => !s.filler);
  show();
}

document.addEventListener('DOMContentLoaded', () => {
  show();
  chrome.send('getMostVisited');
});
