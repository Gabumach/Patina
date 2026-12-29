// What all pages of this era share: the menu at the top, bursts, and the
// characters. Everything is drawn here, there are no picture files.
const K = {
  PAGES: [['newtab', 'Cover'], ['history', 'Previously...'], ['downloads', 'The loot'],
          ['cast', 'The cast'], ['arcade', 'Arcade'], ['studio', 'Studio'], ['kaboom', 'How it\'s made']],
  SVG: 'http://www.w3.org/2000/svg',

  // K.el('div', {className: 'panel'}, 'text', another)
  el(tag, values, ...inside) {
    const e = Object.assign(document.createElement(tag), values);
    e.append(...inside);
    return e;
  },
  svg(tag, values, ...inside) {
    const e = document.createElementNS(K.SVG, tag);
    for (const [name, value] of Object.entries(values || {})) e.setAttribute(name, value);
    e.append(...inside);
    return e;
  },
  // The same text always gives the same numbers.
  random(text) {
    let seed = 7;
    for (const c of String(text)) seed = (seed * 31 + c.codePointAt(0)) >>> 0;
    return () => {
      seed = (seed + 0x6D2B79F5) >>> 0;
      let t = Math.imul(seed ^ (seed >>> 15), 1 | seed);
      t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
      return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
    };
  },
  pick: (random, list) => list[Math.floor(random() * list.length)],

  spikes(cx, cy, rx, ry, count, random) {
    const points = [];
    for (let i = 0; i < count * 2; i++) {
      const k = (i % 2 ? .7 : 1) * (1 - random() * .14), a = Math.PI * i / count;
      points.push((cx + Math.cos(a) * rx * k).toFixed(1) + ',' + (cy + Math.sin(a) * ry * k).toFixed(1));
    }
    return points.join(' ');
  },
  burst(text, color = '#e8251f', textColor = '#ffd400', width = 200) {
    const size = Math.min(60, 250 / Math.max(3, text.length));
    return K.svg('svg', {viewBox: '0 0 200 110', width, class: 'pop'},
        K.svg('polygon', {points: K.spikes(100, 55, 96, 52, 14, K.random(text)), fill: color,
                          stroke: '#111', 'stroke-width': 4, 'stroke-linejoin': 'round'}),
        K.svg('text', {x: 100, y: 57, 'text-anchor': 'middle', 'dominant-baseline': 'middle',
                       'font-family': 'Arial Black, Impact', 'font-size': size, fill: textColor, stroke: '#111',
                       'stroke-width': 7, 'paint-order': 'stroke', 'stroke-linejoin': 'round',
                       transform: 'rotate(-6 100 55)'}, text));
  },

  // A character for a site: always the same one for the same name. `mood`:
  // happy, angry, ko or talking.
  hero(name, {mood = 'happy', width = 120, icon} = {}) {
    const random = K.random(name), pick = (...list) => K.pick(random, list);
    const skin = pick('#ffd400', '#19a7e0', '#7ed957', '#ff8a3d', '#ff7ab8', '#b48cff', '#ffffff', '#4fd8c8');
    const suit = pick('#e8251f', '#19a7e0', '#6a35c9', '#1f8f3a', '#111', '#ff8a3d');
    const cape = pick('#e8251f', '#ffd400', '#6a35c9', '#19a7e0');
    const line = {stroke: '#111', 'stroke-width': 4, 'stroke-linejoin': 'round', 'stroke-linecap': 'round'};
    const shape = (tag, values) => K.svg(tag, {...line, ...values});
    const parts = [];
    // The cape, the body, the arms.
    parts.push(shape('path', {d: `M42 82 L${8 + random() * 14} 156 L32 146 L60 158 L88 146 L${98 + random() * 14} 156 L78 82 Z`, fill: cape}));
    parts.push(shape('path', {d: 'M42 84 L78 84 L84 158 L36 158 Z', fill: suit}));
    parts.push(pick(true, false) ? shape('path', {d: 'M43 90 Q14 100 20 122 L36 118 M77 90 Q106 100 100 122 L84 118', fill: 'none', 'stroke-width': 9}) :
                                   shape('path', {d: 'M43 90 L16 74 M77 90 L106 66', fill: 'none', 'stroke-width': 9}));
    // Ears, horns or an antenna.
    const top = pick('horns', 'ears', 'antenna', 'hair', 'none');
    if (top == 'horns') parts.push(shape('path', {d: 'M32 30 L22 6 L48 20 M88 30 L98 6 L72 20', fill: '#fff'}));
    if (top == 'ears') parts.push(shape('path', {d: 'M30 34 L26 6 L52 18 Z M90 34 L94 6 L68 18 Z', fill: skin}));
    if (top == 'antenna') parts.push(shape('path', {d: 'M60 20 L60 6', fill: 'none'}), shape('circle', {cx: 60, cy: 6, r: 5, fill: cape}));
    // The head.
    parts.push(pick(
        shape('rect', {x: 28, y: 17, width: 64, height: 62, rx: 9, fill: skin}),
        shape('ellipse', {cx: 60, cy: 48, rx: 37, ry: 33, fill: skin}),
        shape('path', {d: 'M24 78 L32 18 L90 14 L98 78 Z', fill: skin}),
        shape('polygon', {points: '60,10 97,34 90,74 60,84 30,74 23,34', fill: skin})));
    if (top == 'hair') parts.push(shape('path', {d: 'M28 30 L34 8 L46 18 L58 2 L68 17 L84 6 L92 30 Q60 18 28 30 Z', fill: '#111'}));
    // Eyes, maybe with a mask.
    const count = pick(1, 2, 2, 2, 3), eyes = count == 1 ? [60] : count == 2 ? [46, 74] : [40, 60, 80];
    if (mood != 'ko' && random() < .6) parts.push(shape('path', {d: 'M24 38 Q60 26 96 38 L92 54 Q76 60 60 50 Q44 60 28 54 Z', fill: suit == skin ? '#111' : suit}));
    for (const x of eyes) {
      if (mood == 'ko') {
        parts.push(shape('path', {d: `M${x - 6} 38 l12 12 m0 -12 l-12 12`, fill: 'none'}));
        continue;
      }
      parts.push(shape('ellipse', {cx: x, cy: 45, rx: count == 1 ? 14 : 8.5, ry: count == 1 ? 12 : 9, fill: '#fff', 'stroke-width': 3}));
      parts.push(K.svg('circle', {cx: x + 2, cy: 46, r: 3.6, fill: '#111'}));
      if (mood == 'angry') parts.push(shape('path', {d: `M${x - 9} ${x < 60 ? 32 : 38} L${x + 9} ${x < 60 ? 38 : 32}`, fill: 'none', 'stroke-width': 5}));
    }
    parts.push(mood == 'talking' ? shape('path', {d: 'M46 62 Q60 60 76 61 Q72 78 60 77 Q49 76 46 62 Z', fill: '#e8251f'}) :
               mood == 'happy' ? pick(shape('path', {d: 'M46 63 Q60 76 76 62', fill: 'none'}), shape('path', {d: 'M44 62 L78 61 Q74 75 60 75 Q48 75 44 62 Z', fill: '#fff'})) :
                                 shape('path', {d: 'M47 72 Q60 60 74 71', fill: 'none'}));
    // The site's icon on the chest.
    parts.push(shape('circle', {cx: 60, cy: 112, r: 15, fill: '#fff'}));
    if (icon) parts.push(K.svg('image', {href: icon, x: 50, y: 102, width: 20, height: 20}));
    else parts.push(K.svg('text', {x: 60, y: 119, 'text-anchor': 'middle', 'font-family': 'Arial Black', 'font-size': 19}, String(name).replace(/^www\./, '').charAt(0).toUpperCase()));
    return K.svg('svg', {viewBox: '0 0 120 160', width, height: width * 4 / 3, class: 'hero'}, ...parts);
  },
  icon: (url) => 'chrome://favicon/size/32/' + url,
  host(url) {
    try {
      const u = new URL(url);
      return (u.hostname || u.protocol.replace(':', '')).replace(/^www\./, '');
    } catch (e) {
      return 'somewhere';
    }
  },
  isWeb: (url) => /^(https?|ftp|file):/i.test(url || ''),
  short: (text, length = 60) => text.length > length ? text.slice(0, length - 1) + '…' : text,

  // The top of every page.
  start(title, page) {
    const nav = K.el('div', {id: 'nav'});
    for (const [host, text] of K.PAGES) {
      nav.append(K.el('a', {href: 'chrome://' + host + '/', className: host == page ? 'here' : ''}, text));
    }
    document.body.prepend(nav, K.el('div', {id: 'top'}, K.el('h1', {}, title), K.el('div', {id: 'side'})));
  },
};
