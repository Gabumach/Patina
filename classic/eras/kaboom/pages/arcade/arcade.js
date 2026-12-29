// A page that Chromium doesn't have: a game against pop-up windows.
K.start('POP-UP PATROL', 'arcade');
const canvas = document.getElementById('game'), c = canvas.getContext('2d'), W = canvas.width, H = canvas.height;
const INK = '#111', keys = new Set();
let best = Number(localStorage.kaboomBest) || 0, state = 'title', hero, shots, windows, words, score, lives, wait, time;
const ADS = ['YOU WON!!!', 'HOT DEAL', 'CLICK ME', 'FREE RAM', '1000000th!', 'WINNER', 'ACT NOW', 'SMILEYS!'], GOOD = ['Homework', 'Cat photos', 'Recipe', 'Mail'];
const HIT = ['POW!', 'BAM!', 'ZAP!', 'WHAM!', 'CRUNCH!', 'BLOCKED!'];
const any = (list) => list[Math.floor(Math.random() * list.length)];

function reset() {
  hero = {x: W / 2, cool: 0};
  shots = []; windows = []; words = [];
  score = 0; lives = 3; wait = 0; time = 0;
  state = 'play';
}
function say(text, x, y, color = '#e8251f') { words.push({text, x, y, color, life: .7, tilt: Math.random() * .5 - .25}); }
function shoot() {
  if (state != 'play') { if (state != 'pause') reset(); return; }
  if (hero.cool > 0) return;
  hero.cool = .22;
  shots.push({x: hero.x, y: H - 92});
}
function step(t) {
  time += t;
  hero.cool -= t;
  const move = (keys.has('ArrowRight') || keys.has('d')) - (keys.has('ArrowLeft') || keys.has('a'));
  hero.x = Math.max(36, Math.min(W - 36, hero.x + move * 560 * t));
  if (keys.has(' ')) shoot();
  if ((wait -= t) < 0) {
    wait = Math.max(.32, 1.25 - time / 70);
    const good = Math.random() < .2, w = 104 + Math.random() * 46;
    windows.push({good, text: any(good ? GOOD : ADS), w, h: 66, x: 10 + Math.random() * (W - w - 20), y: -70, v: 62 + Math.random() * 40 + time * 1.5, sway: Math.random() * 6});
  }
  for (const s of shots) s.y -= 760 * t;
  for (const w of windows) {
    w.y += w.v * t;
    w.x = Math.max(4, Math.min(W - w.w - 4, w.x + Math.sin(time * 2 + w.sway) * 40 * t));
    const s = shots.find((s) => s.x > w.x - 8 && s.x < w.x + w.w + 8 && s.y > w.y && s.y < w.y + w.h + 14);
    if (s) {
      s.y = -99;
      w.gone = true;
      score = Math.max(0, score + (w.good ? -30 : 10));
      say(w.good ? 'OOPS!' : any(HIT), w.x + w.w / 2, w.y + 33, w.good ? '#19a7e0' : '#e8251f');
    } else if (w.y > H - 70) {
      w.gone = true;
      if (w.good) { score += 5; say('+5', w.x + w.w / 2, H - 60, '#7ed957'); }
      else { lives--; say('CRASH!', w.x + w.w / 2, H - 80, '#ff8a3d'); }
    }
  }
  shots = shots.filter((s) => s.y > -20);
  windows = windows.filter((w) => !w.gone);
  for (const w of words) w.life -= t;
  words = words.filter((w) => w.life > 0);
  if (lives <= 0) {
    state = 'over';
    if (score > best) localStorage.kaboomBest = best = score;
  }
}
function box(x, y, w, h, fill, line = 4) { c.fillStyle = fill; c.fillRect(x, y, w, h); c.lineWidth = line; c.strokeStyle = INK; c.strokeRect(x, y, w, h); }
function text(t, x, y, size, fill, align = 'center', edge = size / 5) {
  c.font = `900 ${size}px "Arial Black", Impact`; c.textAlign = align; c.textBaseline = 'middle'; c.lineJoin = 'round';
  if (edge) { c.lineWidth = edge; c.strokeStyle = INK; c.strokeText(t, x, y); }
  c.fillStyle = fill; c.fillText(t, x, y);
}
const city = K.random('city'), houses = Array.from({length: 14}, (v, i) => ({x: i * 68 - 12, w: 60 + city() * 24, h: 60 + city() * 130}));
function burst(x, y, rx, ry, color, seed) {
  c.beginPath();
  K.spikes(x, y, rx, ry, 13, K.random(seed)).split(' ').forEach((p, i) => { const [a, b] = p.split(',').map(Number); i ? c.lineTo(a, b) : c.moveTo(a, b); });
  c.closePath(); c.fillStyle = color; c.fill(); c.lineWidth = 4; c.strokeStyle = INK; c.stroke();
}
function draw() {
  c.fillStyle = '#8fd8f5'; c.fillRect(0, 0, W, H);
  c.fillStyle = 'rgba(25, 167, 224, .5)';
  for (let y = 0; y < H; y += 14) for (let x = (y / 14 % 2) * 7; x < W; x += 14) { c.beginPath(); c.arc(x, y, 4.6 * (1 - y / H), 0, 7); c.fill(); }
  for (const h of houses) {
    box(h.x, H - 30 - h.h, h.w, h.h, '#6a6f8c', 3);
    c.fillStyle = '#ffd400';
    for (let y = H - 18 - h.h; y < H - 50; y += 24) for (let x = h.x + 10; x < h.x + h.w - 14; x += 18) c.fillRect(x, y, 8, 11);
  }
  box(-5, H - 30, W + 10, 40, '#ff8a3d');
  if (state == 'title') {
    burst(W / 2, 200, 330, 150, '#e8251f', 'title');
    text('POP-UP PATROL', W / 2, 190, 58, '#ffd400'); text('CLICK TO START', W / 2, 262, 26, '#fff');
    text('BEST ' + best, W / 2, 390, 28, '#fff');
    return;
  }
  for (const w of windows) {
    box(w.x, w.y, w.w, w.h, '#fff'); box(w.x, w.y, w.w, 18, w.good ? '#19a7e0' : '#e8251f', 3); box(w.x + w.w - 17, w.y + 3, 12, 12, '#fff', 2);
    text(w.text, w.x + w.w / 2, w.y + 42, Math.min(17, w.w / w.text.length * 1.4), w.good ? '#0f86ba' : '#ff8a3d', 'center', 4);
  }
  for (const s of shots) { c.beginPath(); c.ellipse(s.x, s.y, 5, 12, 0, 0, 7); c.fillStyle = '#ffd400'; c.fill(); c.lineWidth = 3; c.strokeStyle = INK; c.stroke(); }
  // Captain Tab.
  const x = hero.x, y = H - 30;
  c.lineWidth = 4; c.strokeStyle = INK; c.lineJoin = 'round';
  const shape = (points, fill) => { c.beginPath(); points.forEach(([a, b], i) => i ? c.lineTo(x + a, y + b) : c.moveTo(x + a, y + b)); c.closePath(); c.fillStyle = fill; c.fill(); c.stroke(); };
  shape([[-18, -36], [-34 - Math.sin(time * 9) * 4, 0], [34 + Math.sin(time * 9) * 4, 0], [18, -36]], '#e8251f');
  shape([[-26, 0], [-19, -58], [19, -58], [26, 0]], '#ffd400');
  shape([[-21, -48], [21, -48], [23, -32], [-23, -32]], INK);
  c.fillStyle = '#fff'; c.fillRect(x - 13, y - 44, 9, 7); c.fillRect(x + 4, y - 44, 9, 7);
  for (const w of words) {
    c.save(); c.translate(w.x, w.y); c.rotate(w.tilt); const k = Math.min(1, (.75 - w.life) * 9); c.scale(k, k);
    burst(0, 0, 78, 42, w.color, w.text); text(w.text, 0, 0, 24, '#fff'); c.restore();
  }
  text('SCORE ' + score, 14, 26, 24, '#ffd400', 'left'); text('BEST ' + Math.max(best, score), W / 2, 26, 20, '#fff'); text('♥'.repeat(Math.max(0, lives)), W - 14, 26, 30, '#e8251f', 'right');
  if (state == 'pause') { burst(W / 2, H / 2, 220, 90, '#19a7e0', 'pause'); text('PAUSE', W / 2, H / 2, 52, '#fff'); }
  if (state == 'over') { burst(W / 2, 220, 330, 150, INK, 'over'); text('THE END?', W / 2, 200, 60, '#ffd400', 'center', 0); text(score + ' POINTS. CLICK FOR A SEQUEL', W / 2, 262, 22, '#fff', 'center', 0); }
}
canvas.onmousemove = (e) => { if (hero && state == 'play') hero.x = Math.max(36, Math.min(W - 36, e.offsetX * W / canvas.clientWidth)); };
canvas.onmousedown = (e) => { canvas.focus(); if (e.button == 0) shoot(); };
onkeydown = (e) => {
  if (e.ctrlKey || e.altKey || e.metaKey) return;
  if (e.key == 'p' && state != 'title' && state != 'over') state = state == 'pause' ? 'play' : 'pause';
  if (e.key == ' ' || e.key.startsWith('Arrow')) e.preventDefault();
  if (e.key == ' ' && !e.repeat) shoot();
  keys.add(e.key);
};
onkeyup = (e) => keys.delete(e.key);
onblur = () => { keys.clear(); if (state == 'play') state = 'pause'; };
onfocus = () => { if (state == 'pause') state = 'play'; };
let last = performance.now();
(function frame(now) {
  if (state == 'play') step(Math.min(.05, Math.max(0, now - last) / 1000));
  last = now;
  draw();
  requestAnimationFrame(frame);
})(last);
