// Something to do until the page is back: click or space to jump over the 404s.
(() => {
  const canvas = document.querySelector('canvas'), c = canvas.getContext('2d'), W = 800, G = 168;
  let on = false, y = 0, v = 0, score = 0, best = 0, blocks = [], next = 0, speed = 300, last = 0, over = false;
  const jump = () => {
    if (!on) { on = true; over = false; y = v = score = 0; blocks = []; next = .4; speed = 300; last = performance.now(); requestAnimationFrame(frame); return; }
    if (y == 0) v = 640;
  };
  const text = (t, x, q, size, fill, align) => {
    c.font = `900 ${size}px "Arial Black", Impact`; c.textAlign = align; c.lineJoin = 'round'; c.lineWidth = size / 5; c.strokeStyle = '#111'; c.strokeText(t, x, q); c.fillStyle = fill; c.fillText(t, x, q);
  };
  function draw() {
    c.fillStyle = '#ffd400'; c.fillRect(0, 0, W, 200); c.fillStyle = '#ffb300';
    for (let q = 0; q < G; q += 14) for (let x = (q / 14 % 2) * 7; x < W; x += 14) { c.beginPath(); c.arc(x, q, 4 * (1 - q / 200), 0, 7); c.fill(); }
    c.fillStyle = '#7ed957'; c.fillRect(0, G, W, 40); c.lineWidth = 4; c.strokeStyle = '#111'; c.strokeRect(-5, G, W + 10, 50);
    for (const b of blocks) { c.fillStyle = '#e8251f'; c.lineWidth = 4; c.strokeStyle = '#111'; c.fillRect(b.x, G - b.h, b.w, b.h); c.strokeRect(b.x, G - b.h, b.w, b.h); text('404', b.x + b.w / 2, G - b.h / 2 + 5, 14, '#fff', 'center'); }
    const x = 90, q = G - y, shape = (points, fill) => { c.beginPath(); points.forEach(([a, b], i) => i ? c.lineTo(x + a, q + b) : c.moveTo(x + a, q + b)); c.closePath(); c.fillStyle = fill; c.fill(); c.lineWidth = 4; c.strokeStyle = '#111'; c.lineJoin = 'round'; c.stroke(); };
    shape([[-14, -34], [-40, -14 - (y ? 14 : 0)], [-32, 0], [-10, -8]], '#19a7e0'); shape([[-22, 0], [-16, -48], [16, -48], [22, 0]], '#fff'); shape([[-18, -40], [18, -40], [19, -26], [-19, -26]], '#111');
    c.fillStyle = '#fff'; c.fillRect(x - 5, q - 37, 8, 7); c.fillRect(x + 8, q - 37, 8, 7);
    text(Math.floor(score) + (best ? '  BEST ' + Math.floor(best) : ''), W - 14, 30, 20, '#fff', 'right');
    if (!on) text(over ? 'OOF! CLICK TO TRY AGAIN' : 'CLICK TO JUMP OVER THE 404s', W / 2, 90, 28, '#fff', 'center');
  }
  function frame(now) {
    if (!on) return;
    const t = Math.min(.04, Math.max(0, now - last) / 1000);
    last = now; score += t * 10; speed += t * 9;
    v -= 1900 * t; y = Math.max(0, y + v * t); if (!y) v = Math.max(0, v);
    if ((next -= t) < 0) { next = .75 + Math.random() * .9; blocks.push({x: W, w: 34 + Math.random() * 18, h: 30 + Math.random() * 30}); }
    for (const b of blocks) { b.x -= speed * t; if (b.x < 106 && b.x + b.w > 74 && y < b.h - 4) { on = false; over = true; best = Math.max(best, score); } }
    blocks = blocks.filter((b) => b.x > -80);
    draw();
    requestAnimationFrame(frame);
  }
  canvas.onmousedown = jump;
  addEventListener('keydown', (e) => { if (e.key == ' ' && !/^(BUTTON|A)$/.test(document.activeElement.tagName)) { e.preventDefault(); if (!e.repeat) jump(); } });
  draw();
})();
