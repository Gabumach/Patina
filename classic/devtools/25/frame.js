// The page around old developer tools. When they're docked, today's browser
// gives DevTools the whole window and puts the web page on top of it, where
// DevTools wants it. The old ones only know their own part. So this page has
// the whole window, and they're in a frame at the bottom or on the right.
(function() {
'use strict';
const PREFIX = document.documentElement.dataset.settings;
const MIN = 120;
const DIVIDER = 4;
const inner = document.getElementById('tools');
const splitter = document.getElementById('splitter');
const queue = [];
let tools = null;  // {message, event, dock}: what the old page gives us.
let side = localStorage.getItem(PREFIX + 'side') || 'bottom';
const canDock = new URLSearchParams(location.search).get('can_dock') === 'true';
if (!canDock)
  side = 'undocked';
let chunks = '';
let chunksLeft = 0;

function toTools(name, args) {
  if (tools)
    tools[name].apply(null, args);
  else
    queue.push([name, args]);
}

// What the browser calls. Everything else that it may call does nothing.
window.InspectorFrontendAPI = new Proxy({
  dispatchMessage(message) {
    toTools('message', [message]);
  },
  dispatchMessageChunk(chunk, size) {
    if (size) {
      chunks = '';
      chunksLeft = size;
    }
    chunks += chunk;
    chunksLeft -= chunk.length;
    if (chunksLeft <= 0) {
      const message = chunks;
      chunks = '';
      toTools('message', [message]);
    }
  },
}, {
  get(object, name) {
    return object[name] || ((...args) => toTools('event', [name, args]));
  }
});

function size() {
  const all = side === 'right' ? innerWidth : innerHeight;
  const wanted = +localStorage.getItem(PREFIX + 'size-' + side) || (side === 'right' ? 500 : 320);
  return Math.max(MIN, Math.min(wanted, all - MIN));
}

function layout() {
  document.body.className = side;
  let page = {x: 0, y: 0, width: 0, height: 0};
  if (side === 'bottom') {
    page = {x: 0, y: 0, width: innerWidth, height: innerHeight - size() - DIVIDER};
    inner.style.cssText = `left:0;top:${page.height + DIVIDER}px;width:100%;height:${size()}px`;
    splitter.style.cssText = `left:0;top:${page.height}px;width:100%;height:${DIVIDER}px;cursor:ns-resize`;
  } else if (side === 'right') {
    page = {x: 0, y: 0, width: innerWidth - size() - DIVIDER, height: innerHeight};
    inner.style.cssText = `left:${page.width + DIVIDER}px;top:0;width:${size()}px;height:100%`;
    splitter.style.cssText = `left:${page.width}px;top:0;width:${DIVIDER}px;height:100%;cursor:ew-resize`;
  } else {
    inner.style.cssText = 'left:0;top:0;width:100%;height:100%';
    return;
  }
  InspectorFrontendHost.setInspectedPageBounds(page);
}

splitter.addEventListener('pointerdown', event => {
  splitter.setPointerCapture(event.pointerId);
  event.preventDefault();
});
splitter.addEventListener('pointermove', event => {
  if (!splitter.hasPointerCapture(event.pointerId))
    return;
  localStorage.setItem(
      PREFIX + 'size-' + side, side === 'right' ? innerWidth - event.clientX : innerHeight - event.clientY);
  layout();
});
addEventListener('resize', layout);

// What the old page uses.
window.ClassicFrame = {
  prefix: PREFIX,
  canDock,
  side: () => side,
  setSide(newSide) {
    if (!canDock || newSide === side)
      return;
    const wasUndocked = side === 'undocked';
    side = newSide;
    localStorage.setItem(PREFIX + 'side', side);
    const done = () => {
      layout();
      tools.dock(side);
    };
    if (wasUndocked || side === 'undocked')
      InspectorFrontendHost.setIsDocked(side !== 'undocked', done);
    else
      done();
  },
  // The height that the old page wants for itself, when it's dragged there.
  setSize(pixels) {
    localStorage.setItem(PREFIX + 'size-' + side, pixels);
    layout();
  },
  connect(newTools) {
    tools = newTools;
    tools.dock(side);
    for (const [name, args] of queue.splice(0))
      tools[name].apply(null, args);
  },
  // Coordinates are of the frame.
  menu(x, y, items) {
    const rect = inner.getBoundingClientRect();
    InspectorFrontendHost.showContextMenuAtPoint(x + rect.x, y + rect.y, items, document);
  },
};

layout();
InspectorFrontendHost.setIsDocked(side !== 'undocked', () => {
  layout();
  InspectorFrontendHost.loadCompleted();
});
// Chrome told its tools the color of its toolbar.
inner.src = 'tools.html?dockSide=' + side +
    '&toolbarColor=rgba(223,223,223,1)&textColor=rgba(0,0,0,1)';
})();
