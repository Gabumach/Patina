// A page that Chromium doesn't have: draws a strip that you can save as a picture.
K.start('STUDIO', 'studio');
const PLACES = [['#19a7e0', '#0f86ba', '#7ed957'], ['#ff8a3d', '#e86f1f', '#6a35c9'], ['#3c2a78', '#2a1c58', '#111'], ['#ffd400', '#ffb300', '#e8251f'], ['#ff7ab8', '#e85a9b', '#19a7e0'], ['#fff', '#d8e4ea', '#8a93a3']];
const TALK = [['Did you close my tab?', 'Which one? There were ninety.', 'THE MUSIC ONE.'], ['I found a bug!', 'Where?!', 'It says it is a feature.'],
              ['Have you tried turning it off and on again?', 'I am the internet.', 'So... yes?'], ['It works on my machine.', 'Then we ship your machine.', 'NOOO!'],
              ['One more era, and then sleep.', 'You said that in 2008.', 'And it was true!']];
const SOUND = ['', 'POW!', 'GASP!', 'BOOM!', 'ZZZ', 'CLICK!'], W = 330, H = 320, MOODS = ['talking', 'happy', 'angry', 'ko'];
let panels, cast;
const NAMES = ['Ada', 'Max', 'Zed', 'Kit', 'Ivy', 'Bo', 'Uma', 'Rex', 'Joy', 'Gus', 'Pip', 'Lou'];
const any = (list) => list[Math.floor(Math.random() * list.length)];
function newCast() {
  const first = any(NAMES), second = any(NAMES.filter((n) => n != first));
  return [first + Math.random(), second + Math.random()];
}
function shuffle() {
  const talk = any(TALK);
  cast = newCast();
  panels = talk.map((text, i) => ({text, place: Math.floor(Math.random() * PLACES.length), who: i % 2, sound: i == 2 ? any(SOUND.slice(1)) : '', mood: i == 2 ? 'angry' : 'talking'}));
  try { localStorage.kaboomStrip = ''; } catch (e) {}
  draw();
}
function lines(text) {
  const out = [''];
  for (const word of text.split(/\s+/)) {
    if (out.at(-1) && (out.at(-1) + ' ' + word).length > 20) out.push(word);
    else out[out.length - 1] = (out.at(-1) + ' ' + word).trim();
  }
  return out.slice(0, 5);
}
function draw() {
  const ink = {stroke: '#111', 'stroke-width': 4, 'stroke-linejoin': 'round'};
  const svg = K.svg('svg', {xmlns: K.SVG, viewBox: `0 0 ${W * 3 + 40} ${H + 20}`, width: W * 3 + 40, height: H + 20}, K.svg('rect', {width: W * 3 + 40, height: H + 20, fill: '#fffaeb'}));
  panels.forEach((p, i) => {
    const [sky, dot, ground] = PLACES[p.place], x = 10 + i * (W + 10), clip = 'clip' + i, g = K.svg('g', {'clip-path': `url(#${clip})`});
    const on = (e, action) => { e.dataset.do = '1'; e.addEventListener('click', () => { action(); draw(); }); return e; };
    const back = K.svg('g', {}, K.svg('rect', {width: W, height: H, fill: sky}));
    for (let y = 0; y < H - 60; y += 14) for (let q = (y / 14 % 2) * 7; q < W; q += 14) back.append(K.svg('circle', {cx: q, cy: y, r: (4.6 * (1 - y / H)).toFixed(1), fill: dot}));
    back.append(K.svg('path', {d: `M-5 ${H - 50} Q${W / 2} ${H - 80} ${W + 5} ${H - 50} V${H + 5} H-5 Z`, fill: ground, ...ink}));
    g.append(on(back, () => { p.place = (p.place + 1) % PLACES.length; }));
    for (const who of [0, 1]) {
      const talks = p.who == who, hero = K.hero(cast[who], {mood: talks ? p.mood : 'happy', width: 128});
      hero.removeAttribute('class');
      hero.setAttribute('x', who ? W - 146 : 18); hero.setAttribute('y', H - 172);
      g.append(on(hero, () => { if (talks) p.mood = MOODS[(MOODS.indexOf(p.mood) + 1) % MOODS.length]; else p.who = who; }));
    }
    const text = lines(p.text), h = text.length * 22 + 20, tip = p.who ? W - 90 : 90;
    const bubble = K.svg('g', {}, K.svg('path', {d: `M${tip - 14} ${h + 6} L${tip} ${h + 32} L${tip + 12} ${h + 6}`, fill: '#fff', ...ink}), K.svg('rect', {x: 22, y: 14, width: W - 44, height: h, rx: 20, fill: '#fff', ...ink}),
        K.svg('path', {d: `M${tip - 13} ${h + 11} H${tip + 11}`, stroke: '#fff', 'stroke-width': 8}));
    text.forEach((line, n) => bubble.append(K.svg('text', {x: W / 2, y: 40 + n * 22, 'text-anchor': 'middle', 'font-family': 'Comic Sans MS', 'font-size': 18, 'font-weight': 'bold'}, line)));
    g.append(on(bubble, () => { p.text = (prompt('What do they say?', p.text) ?? p.text).slice(0, 110); }));
    if (p.sound) {
      const burst = K.burst(p.sound, undefined, undefined, 150);
      burst.removeAttribute('class'); burst.setAttribute('x', W / 2 - 75); burst.setAttribute('y', H - 104); burst.setAttribute('height', 90);
      g.append(on(burst, () => { p.sound = SOUND[(SOUND.indexOf(p.sound) + 1) % SOUND.length]; }));
    }
    svg.append(K.svg('g', {transform: `translate(${x} 10)`}, K.svg('clipPath', {id: clip}, K.svg('rect', {width: W, height: H})), g, K.svg('rect', {width: W, height: H, fill: 'none', ...ink, 'stroke-width': 6, 'pointer-events': 'none'})));
  });
  document.getElementById('strip').replaceChildren(svg);
}
function save() {
  const image = new Image(), svg = document.querySelector('#strip svg');
  image.onload = () => {
    const canvas = K.el('canvas', {width: svg.viewBox.baseVal.width * 2, height: svg.viewBox.baseVal.height * 2});
    canvas.getContext('2d').drawImage(image, 0, 0, canvas.width, canvas.height);
    K.el('a', {href: canvas.toDataURL('image/png'), download: 'my comic.png'}).click();
  };
  image.src = 'data:image/svg+xml,' + encodeURIComponent(new XMLSerializer().serializeToString(svg));
}
for (const [text, action] of [['Shuffle everything', shuffle], ['New characters', () => { cast = newCast(); draw(); }],
                              ['Add a sound', () => { const p = panels.find((p) => !p.sound); if (p) { p.sound = any(SOUND.slice(1)); draw(); } }], ['Save as a picture', save]]) {
  document.getElementById('tools').append(Object.assign(K.el('button', {}, text), {onclick: action}));
}
shuffle();
