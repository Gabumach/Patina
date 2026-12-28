// Between Chrome 5's developer tools and today's browser. The first part is that of
// Chrome 25's (../25/bridge.js): it turns today's DevTools protocol into version 1.0.
// The second makes Chrome 5's calls of that, because it was older than the protocol.
(function() {
'use strict';
const frame = parent.ClassicFrame;
const host = parent.InspectorFrontendHost;
// The old page has its own Map.
const {Map, Set, Promise} = window;

// Things of the web that old pages use and Chromium has removed since.
Object.defineProperty(KeyboardEvent.prototype, 'keyIdentifier', {
  get() {
    const names = {
      ArrowUp: 'Up', ArrowDown: 'Down', ArrowLeft: 'Left', ArrowRight: 'Right', Escape: 'U+001B', Tab: 'U+0009',
      Backspace: 'U+0008', Delete: 'U+007F', ' ': 'U+0020'
    };
    if (names[this.key])
      return names[this.key];
    if (this.key.length > 1)
      return this.key;
    const code = this.keyCode >= 48 && this.keyCode <= 90 ? this.keyCode :
        {186: 186, 187: 187, 188: 188, 189: 189, 190: 190, 191: 191, 192: 192, 219: 219, 220: 220, 221: 221, 222: 222}[this.keyCode] ||
            this.key.charCodeAt(0);
    return 'U+' + code.toString(16).toUpperCase().padStart(4, '0');
  }
});

// The settings of this version, apart from those of today's DevTools.
window.classicStorage = new Proxy({}, {
  get(_, name) {
    if (name === 'removeItem')
      return key => localStorage.removeItem(frame.prefix + key);
    const value = localStorage.getItem(frame.prefix + String(name));
    return value === null ? undefined : value;
  },
  set(_, name, value) {
    localStorage.setItem(frame.prefix + name, value);
    return true;
  },
  has: (_, name) => localStorage.getItem(frame.prefix + String(name)) !== null,
  deleteProperty(_, name) {
    localStorage.removeItem(frame.prefix + name);
    return true;
  },
});

// Workers don't start from a frame in here, only from the page around it.
const PageWorker = parent.Worker;
window.Worker = function(url) {
  return new PageWorker(new URL(url, location).href);
};

// Sending ---------------------------------------------------------------------

let lastId = 0;
const waiting = new Map();

function send(method, params) {
  return new Promise((resolve, reject) => {
    const id = ++lastId;
    waiting.set(id, {resolve, reject});
    host.sendMessageToBackend(JSON.stringify({id, method, params: params || {}}));
  });
}
// For what may fail without anything being wrong.
const tryTo = (method, params) => send(method, params).catch(() => null);

// From the browser's clock to the seconds since 1970 that Chrome 25 had.
let clock = 0;
const time = seconds => clock ? seconds + clock : Date.now() / 1000;

// Pages and frames ------------------------------------------------------------

const frames = new Map();
let mainFrameId = '';

const TYPES = {Fetch: 'XHR', Media: 'Other', Manifest: 'Other', Ping: 'Other', TextTrack: 'Other', EventSource: 'XHR'};
const KNOWN = new Set(['Document', 'Stylesheet', 'Image', 'Font', 'Script', 'XHR', 'WebSocket', 'Other']);
const resourceType = type => TYPES[type] || (KNOWN.has(type) ? type : 'Other');

function rememberFrame(frame) {
  frames.set(frame.id, frame);
  if (!frame.parentId)
    mainFrameId = frame.id;
}

function oldFrameTree(tree) {
  rememberFrame(tree.frame);
  tree.frame.name = tree.frame.name || '';
  for (const resource of tree.resources || [])
    resource.type = resourceType(resource.type);
  (tree.childFrames || []).forEach(oldFrameTree);
  return tree;
}

const origins = () => [...new Set([...frames.values()].map(frame => frame.securityOrigin))].filter(
    origin => /^https?:|^file:|^chrome/.test(origin));

// Objects ---------------------------------------------------------------------

function oldObject(object) {
  if (!object)
    return object;
  if (object.unserializableValue) {
    object.description = object.unserializableValue;
    object.value = object.unserializableValue;
  }
  if (object.type === 'symbol' || object.type === 'bigint')
    object.type = 'string', object.value = object.description;
  // The old console opens objects by itself, it had no short form of them.
  delete object.preview;
  return object;
}

function oldResult(result) {
  const error = result.exceptionDetails;
  return {result: oldObject(error ? error.exception || {type: 'string', value: error.text} : result.result), wasThrown: !!error};
}

function silently(params) {
  const {doNotPauseOnExceptionsAndMuteConsole, ...rest} = params;
  return doNotPauseOnExceptionsAndMuteConsole ? {...rest, silent: true} : rest;
}

// Styles ----------------------------------------------------------------------

// Chrome 25 names a style with a style sheet and a number. Today it's a style
// sheet and a place in its text. The place moves when something before it
// changes.
const styles = new Map();
const sheets = new Map();
let lastStyle = 0;

function offsetOf(text, line, column) {
  let at = 0;
  for (; line > 0; --line)
    at = text.indexOf('\n', at) + 1;
  return at + column;
}

function oldStyle(style, id) {
  const written = (style.cssProperties || []).filter(property => property.range);
  const names = new Set(written.map(property => property.name));
  // Longhands of what is written are in there too. As in Chrome 25, they come
  // last, for the shorthands to open.
  const rest = (style.cssProperties || []).filter(property => !property.range && !names.has(property.name));
  if (style.styleSheetId && style.range) {
    id = id || {styleSheetId: style.styleSheetId, ordinal: ++lastStyle};
    styles.set(id.ordinal, {...style, written});
  }
  const winner = new Map();
  for (const property of written) {
    const old = winner.get(property.name);
    if (!property.disabled && property.parsedOk !== false && (!old || !old.important || property.important))
      winner.set(property.name, property);
  }
  return {
    styleId: id,
    cssProperties: [
      ...written.map(property => ({
        name: property.name,
        value: property.value,
        priority: property.important ? 'important' : '',
        parsedOk: property.parsedOk !== false,
        implicit: false,
        text: property.disabled ? property.text.replace(/^\/\*\s*|\s*\*\/$/g, '') : property.text,
        status: property.disabled ? 'disabled' : winner.get(property.name) === property ? 'active' : 'inactive',
        range: property.range,
      })),
      ...rest.map(property => ({
        name: property.name, value: property.value, priority: property.important ? 'important' : '',
        implicit: !!property.implicit, status: 'style',
      }))
    ],
    shorthandEntries: style.shorthandEntries || [],
    cssText: style.cssText,
    range: style.range,
    width: '',
    height: '',
  };
}

const rules = new Map();

function oldRule(rule) {
  const sheet = sheets.get(rule.styleSheetId) || {};
  const style = oldStyle(rule.style);
  const first = rule.selectorList.selectors[0];
  const last = rule.selectorList.selectors[rule.selectorList.selectors.length - 1];
  const range = first && first.range && {
    startLine: first.range.startLine, startColumn: first.range.startColumn, endLine: last.range.endLine,
    endColumn: last.range.endColumn
  };
  const id = rule.styleSheetId && range ? style.styleId : undefined;
  if (id)
    rules.set(id.ordinal, {styleSheetId: rule.styleSheetId, range, rule});
  return {
    ruleId: id,
    selectorList: {selectors: rule.selectorList.selectors.map(selector => selector.text), range},
    sourceURL: sheet.sourceURL || '',
    sourceLine: range ? range.startLine : 0,
    origin: rule.origin === 'injected' ? 'user' : rule.origin,
    style,
    media: (rule.media || []).map(media => ({
      text: media.text, source: media.source, sourceURL: media.sourceURL || '',
      sourceLine: media.range ? media.range.startLine : 0
    })),
  };
}

const oldMatches = matches => (matches || []).map(match => ({
  rule: oldRule(match.rule), matchingSelectors: match.matchingSelectors
}));

// Writes a new text into a style. Everything after it in that sheet moves.
async function setStyleText(id, text) {
  const style = styles.get(id.ordinal);
  if (!style)
    throw {code: -32000, message: 'No such style'};
  const old = style.range;
  const result = await send('CSS.setStyleTexts', {edits: [{styleSheetId: style.styleSheetId, range: old, text}]});
  const changed = result.styles[0];
  const lines = changed.range.endLine - old.endLine;
  const columns = changed.range.endColumn - old.endColumn;
  const isAfter = (line, column) => line > old.endLine || (line === old.endLine && column >= old.endColumn);
  const moved = range => range && {
    startLine: range.startLine + (isAfter(range.startLine, range.startColumn) ? lines : 0),
    startColumn: range.startColumn + (range.startLine === old.endLine && isAfter(range.startLine, range.startColumn) ? columns : 0),
    endLine: range.endLine + (isAfter(range.endLine, range.endColumn) ? lines : 0),
    endColumn: range.endColumn + (range.endLine === old.endLine && isAfter(range.endLine, range.endColumn) ? columns : 0),
  };
  for (const [ordinal, other] of styles) {
    if (ordinal !== id.ordinal && other.styleSheetId === style.styleSheetId) {
      other.range = moved(other.range);
      for (const property of other.written)
        property.range = moved(property.range);
    }
  }
  for (const rule of rules.values()) {
    if (rule.styleSheetId === style.styleSheetId)
      rule.range = moved(rule.range);
  }
  return {style: oldStyle(changed, id)};
}

// The text of a style with one property changed.
function editedText(id, index, change) {
  const style = styles.get(id.ordinal);
  if (!style)
    throw {code: -32000, message: 'No such style'};
  const text = style.cssText || '';
  const place = (line, column) => offsetOf(
      text, line - style.range.startLine, line === style.range.startLine ? column - style.range.startColumn : column);
  const property = style.written[index];
  // Not trimEnd(): the old page has another one with that name.
  const start = property ? place(property.range.startLine, property.range.startColumn) : text.replace(/\s+$/, '').length;
  const end = property ? place(property.range.endLine, property.range.endColumn) : start;
  let before = text.slice(0, start);
  let middle = change(property ? text.slice(start, end) : null);
  if (!property && before.trim()) {
    if (!/[;/]\s*$/.test(before))
      before += ';';
    middle = (/\n\s*/.exec(text) || [' '])[0] + middle;
  }
  return before + middle + text.slice(end);
}

// Storage ---------------------------------------------------------------------

function showStorages() {
  for (const origin of origins()) {
    for (const isLocalStorage of [true, false]) {
      const id = JSON.stringify({securityOrigin: origin, isLocalStorage});
      if (!showStorages.shown.has(id)) {
        showStorages.shown.add(id);
        emit('DOMStorage.addDOMStorage', {storage: {host: origin.replace(/^\w+:\/\//, ''), isLocalStorage, id}});
      }
    }
  }
}
showStorages.shown = new Set();

function storageChanged(params) {
  const id = JSON.stringify({securityOrigin: params.storageId.securityOrigin, isLocalStorage: params.storageId.isLocalStorage});
  if (showStorages.shown.has(id))
    emit('DOMStorage.domStorageUpdated', {storageId: id});
}

// Timeline --------------------------------------------------------------------

// Chrome 25 got a record for everything that happened, at once. Today there is
// one big recording at the end, of every thread.
let trace = null;

function recordData(event) {
  const args = event.args || {};
  const data = {...(args.data || {}), ...(args.beginData || {})};
  const script = {scriptName: data.url || data.scriptName, scriptLine: data.lineNumber || data.scriptLine};
  switch (event.name) {
    case 'EventDispatch':
      return ['EventDispatch', {type: data.type}];
    case 'UpdateLayoutTree':
      return ['RecalculateStyles', {}];
    case 'ScheduleStyleRecalculation':
    case 'InvalidateLayout':
      return [event.name, {}];
    case 'Layout':
      return ['Layout', {}];
    case 'Paint': {
      const clip = data.clip || [0, 0, 0, 0, 0, 0, 0, 0];
      return ['Paint', {x: clip[0], y: clip[1], width: clip[4] - clip[0], height: clip[5] - clip[1]}];
    }
    case 'ScrollLayer':
      return ['ScrollLayer', {}];
    case 'Decode Image':
    case 'ImageDecodeTask':
      return ['DecodeImage', {imageType: args.imageType || ''}];
    case 'Resize Image':
      return ['ResizeImage', {cached: false}];
    case 'Layerize':
    case 'Commit':
    case 'CompositeLayers':
      return ['CompositeLayers', {}];
    case 'ParseHTML':
      return ['ParseHTML', {startLine: data.startLine, endLine: (args.endData || {}).endLine}];
    case 'TimerInstall':
      return ['TimerInstall', {timerId: data.timerId, timeout: data.timeout, singleShot: data.singleShot}];
    case 'TimerRemove':
    case 'TimerFire':
      return [event.name, {timerId: data.timerId}];
    case 'XHRReadyStateChange':
      return ['XHRReadyStateChange', {url: data.url, readyState: data.readyState}];
    case 'XHRLoad':
      return ['XHRLoad', {url: data.url}];
    case 'EvaluateScript':
      return ['EvaluateScript', {url: data.url, lineNumber: data.lineNumber}];
    case 'MarkLoad':
    case 'MarkDOMContent':
      return [event.name, {isMainFrame: true}];
    case 'TimeStamp':
      return ['TimeStamp', {message: data.message || ''}];
    case 'ResourceSendRequest':
      return ['ResourceSendRequest', {requestId: data.requestId, url: data.url, requestMethod: data.requestMethod}];
    case 'ResourceReceiveResponse':
      return ['ResourceReceiveResponse', {requestId: data.requestId, statusCode: data.statusCode, mimeType: data.mimeType}];
    case 'ResourceReceivedData':
      return ['ResourceReceivedData', {requestId: data.requestId, encodedDataLength: data.encodedDataLength}];
    case 'ResourceFinish':
      return ['ResourceFinish', {requestId: data.requestId, didFail: data.didFail, networkTime: data.finishTime}];
    case 'FunctionCall':
      return ['FunctionCall', script];
    case 'MinorGC':
    case 'MajorGC':
      return ['GCEvent', {usedHeapSizeDelta: (args.usedHeapSizeBefore || 0) - (args.usedHeapSizeAfter || 0)}];
    case 'RequestAnimationFrame':
    case 'CancelAnimationFrame':
    case 'FireAnimationFrame':
      return [event.name, {id: data.id}];
  }
  return null;
}

function showTrace(events) {
  const starts = events.filter(event => event.name === 'TracingStartedInBrowser');
  const pages = new Set();
  for (const start of starts) {
    for (const frame of ((start.args || {}).data || {}).frames || [])
      pages.add(frame.processId);
  }
  const main = events.filter(
      event => event.name === 'thread_name' && event.args.name === 'CrRendererMain' && (!pages.size || pages.has(event.pid)))[0];
  if (!main)
    return;
  events = events.filter(event => event.pid === main.pid && event.tid === main.tid && event.ts && 'XBEIn'.includes(event.ph));
  events.sort((a, b) => a.ts - b.ts || (b.dur || 0) - (a.dur || 0));
  // The two clocks: this one started with the recording.
  const zero = events.length ? events[0].ts / 1000 : 0;
  const when = ts => trace.started + ts / 1000 - zero;
  const open = [];
  let heap = 0;
  for (const event of events) {
    while (open.length && event.ts >= open[open.length - 1].end)
      open.pop();
    if (event.name === 'UpdateCounters')
      heap = event.args.data.jsHeapSizeUsed;
    const known = recordData(event);
    if (!known)
      continue;
    const record = {type: known[0], data: known[1], startTime: when(event.ts), children: []};
    if (event.ph === 'X')
      record.endTime = when(event.ts + (event.dur || 0));
    if (heap)
      record.usedHeapSize = heap;
    const stack = ((event.args || {}).data || {}).stackTrace;
    if (stack) {
      record.stackTrace = stack.map(call => ({
        functionName: call.functionName, url: call.url, lineNumber: call.lineNumber, columnNumber: call.columnNumber
      }));
    }
    const inside = open[open.length - 1];
    if (inside)
      inside.record.children.push(record);
    else
      trace.records.push(record);
    if (event.ph === 'X')
      open.push({end: event.ts + (event.dur || 0), record});
  }
  for (const record of trace.records)
    emit('Timeline.eventRecorded', {record});
}

// Profiles --------------------------------------------------------------------

const profiles = new Map();
let lastProfile = 0;

function oldProfile(profile) {
  const step = (profile.endTime - profile.startTime) / 1000 / Math.max(1, (profile.samples || []).length);
  const nodes = new Map();
  for (const node of profile.nodes) {
    const call = node.callFrame;
    nodes.set(node.id, {
      functionName: call.functionName || '(anonymous function)', url: call.url, lineNumber: call.lineNumber + 1,
      totalTime: 0, selfTime: node.hitCount * step, numberOfCalls: 0, visible: true,
      callUID: [call.functionName, call.scriptId, call.lineNumber, call.columnNumber].join(':'), children: []
    });
  }
  for (const node of profile.nodes)
    nodes.get(node.id).children = (node.children || []).map(id => nodes.get(id));
  const add = node => node.totalTime = node.children.reduce((sum, child) => sum + add(child), node.selfTime);
  const head = nodes.get(profile.nodes[0].id);
  add(head);
  return {head};
}

function newProfile(typeId, title, data) {
  const uid = ++lastProfile;
  const header = {typeId, title: title.replace('%d', uid), uid};
  profiles.set(typeId + uid, {header, data});
  return header;
}

// Commands --------------------------------------------------------------------

const yes = async () => ({result: true});
const no = async () => ({result: false});
const nothing = async () => ({});
const rename = method => params => send(method, params);

const HIGHLIGHT = config => config || {contentColor: {r: 111, g: 168, b: 220, a: .66}, showInfo: true};

const pageScripts = [];

const commands = {
  // What this browser can do.
  'Page.canOverrideDeviceMetrics': yes,
  'Page.canOverrideGeolocation': yes,
  'Page.canOverrideDeviceOrientation': yes,
  'Page.canShowFPSCounter': async () => ({show: true}),
  'Page.getCompositingBordersVisible': no,
  'Page.getScriptExecutionStatus': async () => ({result: 'allowed'}),
  'Debugger.causesRecompilation': no,
  'Debugger.supportsSeparateScriptCompilationAndExecution': yes,
  'Debugger.canSetScriptSource': yes,
  'Profiler.causesRecompilation': no,
  'Profiler.isSampling': yes,
  'Profiler.hasHeapProfiler': yes,
  'Timeline.supportsFrameInstrumentation': no,
  'Timeline.canMonitorMainThread': no,

  // The page.
  async 'Page.getResourceTree'() {
    const {frameTree} = await send('Page.getResourceTree');
    oldFrameTree(frameTree);
    showStorages();
    return {frameTree};
  },
  'Page.reload': ({ignoreCache, scriptToEvaluateOnLoad}) => send('Page.reload', {ignoreCache, scriptToEvaluateOnLoad}),
  async 'Page.getCookies'() {
    const urls = [...frames.values()].map(frame => frame.url).filter(url => /^https?:/.test(url));
    const {cookies} = await send('Network.getCookies', {urls});
    for (const cookie of cookies)
      cookie.expires = cookie.session ? 0 : cookie.expires * 1000;
    return {cookies, cookiesString: ''};
  },
  'Page.deleteCookie': ({cookieName, domain}) => send(
      'Network.deleteCookies', /^https?:/.test(domain) ? {name: cookieName, url: domain} : {name: cookieName, domain}),
  async 'Page.searchInResources'({text, caseSensitive, isRegex}) {
    const {frameTree} = await send('Page.getResourceTree');
    const result = [];
    const look = async tree => {
      const files = [{url: tree.frame.url}, ...tree.resources.filter(file => /Script|Stylesheet|Document|XHR/.test(file.type))];
      for (const {url} of files) {
        const found = await tryTo('Page.searchInResource', {frameId: tree.frame.id, url, query: text, caseSensitive, isRegex});
        if (found && found.result.length)
          result.push({frameId: tree.frame.id, url, matchesCount: found.result.length});
      }
      for (const child of tree.childFrames || [])
        await look(child);
    };
    await look(frameTree);
    return {result};
  },
  'Page.setDeviceMetricsOverride': ({width, height}) => width && height ?
      send('Emulation.setDeviceMetricsOverride', {width, height, deviceScaleFactor: 0, mobile: false}) :
      send('Emulation.clearDeviceMetricsOverride'),
  'Page.setGeolocationOverride': rename('Emulation.setGeolocationOverride'),
  'Page.clearGeolocationOverride': rename('Emulation.clearGeolocationOverride'),
  'Page.setDeviceOrientationOverride': rename('DeviceOrientation.setDeviceOrientationOverride'),
  'Page.clearDeviceOrientationOverride': rename('DeviceOrientation.clearDeviceOrientationOverride'),
  'Page.setTouchEmulationEnabled': rename('Emulation.setTouchEmulationEnabled'),
  'Page.setEmulatedMedia': rename('Emulation.setEmulatedMedia'),
  'Page.setScriptExecutionDisabled': rename('Emulation.setScriptExecutionDisabled'),
  'Page.setShowPaintRects': rename('Overlay.setShowPaintRects'),
  'Page.setShowFPSCounter': rename('Overlay.setShowFPSCounter'),
  'Page.setCompositingBordersVisible': ({visible}) => send('Overlay.setShowDebugBorders', {show: visible}),
  'Network.setUserAgentOverride': rename('Emulation.setUserAgentOverride'),

  // The console and scripts. Its messages come from Runtime and Log today.
  async 'Console.enable'() {
    await send('Log.enable');
    await send('Runtime.enable');
    return {};
  },
  'Console.disable': nothing,
  async 'Console.clearMessages'() {
    await tryTo('Runtime.discardConsoleEntries');
    await tryTo('Log.clear');
    emit('Console.messagesCleared');
    return {};
  },
  'Console.setMonitoringXHREnabled': nothing,
  'Console.addInspectedNode': async ({nodeId}) => (await tryTo('DOM.setInspectedNode', {nodeId})) || {},
  'Console.addInspectedHeapObject': async ({heapObjectId}) =>
      (await tryTo('HeapProfiler.addInspectedHeapObject', {heapObjectId: String(heapObjectId)})) || {},
  'Runtime.enable': nothing,  // See Console.enable.
  'Runtime.run': rename('Runtime.runIfWaitingForDebugger'),
  'Runtime.evaluate': async params => oldResult(await send('Runtime.evaluate', silently(params))),
  'Runtime.callFunctionOn': async params => oldResult(await send('Runtime.callFunctionOn', silently(params))),
  'Debugger.evaluateOnCallFrame': async params => oldResult(await send('Debugger.evaluateOnCallFrame', silently(params))),
  async 'Runtime.getProperties'(params) {
    const {result, internalProperties} = await send('Runtime.getProperties', params);
    for (const property of result) {
      oldObject(property.value);
      if (property.wasThrown === undefined)
        property.wasThrown = false;
    }
    const parent = (internalProperties || []).find(property => property.name === '[[Prototype]]');
    if (parent && !result.some(property => property.name === '__proto__'))
      result.push({...parent, name: '__proto__', configurable: true, enumerable: false, writable: true, isOwn: true});
    return {result};
  },
  // Today's V8 looks for a place in the same function only, so a line that
  // starts with a function would stop after it.
  async 'Debugger.setBreakpointByUrl'(params) {
    const {url, lineNumber, columnNumber} = params;
    const script = url && !columnNumber && [...pageScripts].reverse().find(script => script.url === url &&
        script.startLine <= lineNumber && script.endLine >= lineNumber);
    const start = script && {scriptId: script.scriptId, lineNumber, columnNumber: lineNumber === script.startLine ? script.startColumn : 0};
    const found = start && await tryTo('Debugger.getPossibleBreakpoints', {start, end: {...start, lineNumber: lineNumber + 1, columnNumber: 0}});
    const place = found && found.locations[0];
    return send('Debugger.setBreakpointByUrl', {...params, ...(place && place.lineNumber === lineNumber && {columnNumber: place.columnNumber})});
  },
  async 'Debugger.compileScript'({expression, sourceURL}) {
    const {scriptId, exceptionDetails} = await send('Runtime.compileScript', {expression, sourceURL, persistScript: true});
    return exceptionDetails ? {syntaxErrorMessage: exceptionDetails.exception.description} : {scriptId};
  },
  async 'Debugger.runScript'({scriptId, contextId, objectGroup}) {
    return oldResult(await send('Runtime.runScript', {scriptId, executionContextId: contextId, objectGroup, includeCommandLineAPI: true}));
  },
  async 'Debugger.setScriptSource'({scriptId, scriptSource, preview}) {
    const result = await send('Debugger.setScriptSource', {scriptId, scriptSource, dryRun: !!preview});
    if (result.exceptionDetails)
      throw {code: -32000, message: result.exceptionDetails.text};
    return {callFrames: (result.callFrames || []).map(oldCall), result: {}};
  },
  async 'Debugger.restartFrame'({callFrameId}) {
    const result = await send('Debugger.restartFrame', {callFrameId, mode: 'StepInto'});
    return {callFrames: (result.callFrames || []).map(oldCall), result: {}};
  },
  async 'Debugger.getFunctionDetails'({functionId}) {
    const {result, internalProperties} = await send('Runtime.getProperties', {objectId: functionId, ownProperties: true});
    const place = (internalProperties || []).find(property => property.name === '[[FunctionLocation]]');
    const name = result.find(property => property.name === 'name');
    if (!place || !place.value.value)
      throw {code: -32000, message: 'No location'};
    return {details: {location: place.value.value, name: name && name.value ? name.value.value : ''}};
  },
  'Debugger.setOverlayMessage': rename('Overlay.setPausedInDebuggerMessage'),
  'Debugger.continueToLocation': ({location}) => send('Debugger.continueToLocation', {location}),

  // Elements.
  async 'DOM.getDocument'() {
    await send('DOM.enable');
    await send('Overlay.enable');
    return send('DOM.getDocument', {depth: 2});
  },
  'DOM.setInspectModeEnabled': ({enabled, highlightConfig}) => send(
      'Overlay.setInspectMode', {mode: enabled ? 'searchForNode' : 'none', highlightConfig: HIGHLIGHT(highlightConfig)}),
  'DOM.highlightNode': async ({nodeId, objectId, highlightConfig}) =>
      (await tryTo('Overlay.highlightNode', {nodeId, objectId, highlightConfig: HIGHLIGHT(highlightConfig)})) || {},
  'DOM.highlightRect': rename('Overlay.highlightRect'),
  'DOM.highlightFrame': async params => (await tryTo('Overlay.highlightFrame', params)) || {},
  'DOM.hideHighlight': rename('Overlay.hideHighlight'),
  async 'DOM.getEventListenersForNode'({nodeId}) {
    const listeners = [];
    const path = [];
    // This node, and those above it.
    for (let node = WebInspector.domAgent.nodeForId(nodeId); node; node = node.parentNode)
      path.push(node.id);
    for (const id of path) {
      const resolved = await tryTo('DOM.resolveNode', {nodeId: id});
      if (!resolved)
        continue;
      const {objectId} = resolved.object;
      const found = await tryTo('DOMDebugger.getEventListeners', {objectId});
      for (const listener of (found || {}).listeners || []) {
        listeners.push({
          type: listener.type, useCapture: listener.useCapture, isAttribute: false, nodeId: id,
          handlerBody: listener.handler ? listener.handler.description || '' : '',
          location: {scriptId: listener.scriptId, lineNumber: listener.lineNumber, columnNumber: listener.columnNumber},
        });
      }
      send('Runtime.releaseObject', {objectId});
    }
    return {listeners};
  },

  // Styles.
  async 'CSS.enable'() {
    await send('DOM.enable');
    return send('CSS.enable');
  },
  async 'CSS.getSupportedCSSProperties'() {
    return {cssProperties: window.classicCSSProperties};
  },
  async 'CSS.getMatchedStylesForNode'({nodeId}) {
    const result = await send('CSS.getMatchedStylesForNode', {nodeId});
    return {
      matchedCSSRules: oldMatches(result.matchedCSSRules),
      // Chrome 25 had numbers for these.
      pseudoElements: (result.pseudoElements || []).filter(entry => PSEUDO.includes(entry.pseudoType)).map(entry => ({
        pseudoId: PSEUDO.indexOf(entry.pseudoType) + 1, matches: oldMatches(entry.matches)
      })),
      inherited: (result.inherited || []).map(entry => ({
        inlineStyle: entry.inlineStyle && entry.inlineStyle.cssText ? oldStyle(entry.inlineStyle) : undefined,
        matchedCSSRules: oldMatches(entry.matchedCSSRules)
      })),
    };
  },
  async 'CSS.getInlineStylesForNode'({nodeId}) {
    const {inlineStyle, attributesStyle} = await send('CSS.getInlineStylesForNode', {nodeId});
    return {
      inlineStyle: inlineStyle && oldStyle(inlineStyle),
      attributesStyle: attributesStyle && attributesStyle.cssProperties.length ? oldStyle(attributesStyle) : undefined
    };
  },
  'CSS.setPropertyText': ({styleId, propertyIndex, text, overwrite}) => setStyleText(
      styleId, editedText(styleId, propertyIndex, old => overwrite || old === null ? text : text + ' ' + old)),
  'CSS.toggleProperty': ({styleId, propertyIndex, disable}) => setStyleText(
      styleId, editedText(styleId, propertyIndex, old => disable ? `/* ${old} */` : old.replace(/^\/\*\s*|\s*\*\/$/g, ''))),
  async 'CSS.setRuleSelector'({ruleId, selector}) {
    const known = rules.get(ruleId.ordinal);
    const result = await send('CSS.setRuleSelector', {styleSheetId: known.styleSheetId, range: known.range, selector});
    const {rule} = known;
    rule.selectorList = result.selectorList;
    // Its style is on another place now.
    const old = known.range;
    const last = result.selectorList.selectors[result.selectorList.selectors.length - 1].range;
    const shift = range => {
      if (range.startLine === old.endLine)
        range.startColumn += last.endColumn - old.endColumn;
      if (range.endLine === old.endLine)
        range.endColumn += last.endColumn - old.endColumn;
      range.startLine += last.endLine - old.endLine;
      range.endLine += last.endLine - old.endLine;
    };
    shift(rule.style.range);
    for (const property of rule.style.cssProperties)
      property.range && shift(property.range);
    return {rule: oldRule(rule)};
  },
  async 'CSS.addRule'({contextNodeId, selector}) {
    if (!commands.ownSheet || !sheets.has(commands.ownSheet))
      commands.ownSheet = (await send('CSS.createStyleSheet', {frameId: mainFrameId})).styleSheetId;
    const {text} = await send('CSS.getStyleSheetText', {styleSheetId: commands.ownSheet});
    const lines = text.split('\n');
    const place = {
      startLine: lines.length - 1, startColumn: lines[lines.length - 1].length, endLine: lines.length - 1,
      endColumn: lines[lines.length - 1].length
    };
    const {rule} = await send('CSS.addRule', {styleSheetId: commands.ownSheet, ruleText: selector + ' {}\n', location: place});
    return {rule: oldRule(rule)};
  },
  async 'CSS.getAllStyleSheets'() {
    return {headers: [...sheets.values()].map(sheet => ({
      styleSheetId: sheet.styleSheetId, frameId: sheet.frameId, sourceURL: sheet.sourceURL, origin: sheet.origin,
      title: sheet.title, disabled: sheet.disabled
    }))};
  },
  async 'CSS.getStyleSheet'({styleSheetId}) {
    const {text} = await send('CSS.getStyleSheetText', {styleSheetId});
    return {styleSheet: {styleSheetId, rules: [], text}};
  },
  'CSS.getNamedFlowCollection': async () => ({namedFlows: []}),
  'CSS.startSelectorProfiler': nothing,
  'CSS.stopSelectorProfiler': async () => ({profile: {totalTime: 0, data: []}}),

  // Storage.
  async 'DOMStorage.enable'() {
    await send('DOMStorage.enable');
    showStorages();
    return {};
  },
  'DOMStorage.getDOMStorageEntries': ({storageId}) => send('DOMStorage.getDOMStorageItems', {storageId: JSON.parse(storageId)}),
  async 'DOMStorage.setDOMStorageItem'({storageId, key, value}) {
    await send('DOMStorage.setDOMStorageItem', {storageId: JSON.parse(storageId), key, value});
    return {success: true};
  },
  async 'DOMStorage.removeDOMStorageItem'({storageId, key}) {
    await send('DOMStorage.removeDOMStorageItem', {storageId: JSON.parse(storageId), key});
    return {success: true};
  },
  async 'IndexedDB.requestDatabaseNamesForFrame'({frameId}) {
    const {securityOrigin} = frames.get(frameId);
    const result = await tryTo('IndexedDB.requestDatabaseNames', {securityOrigin});
    return {securityOriginWithDatabaseNames: {securityOrigin, databaseNames: result ? result.databaseNames : []}};
  },
  async 'IndexedDB.requestDatabase'({frameId, databaseName}) {
    const result = await send('IndexedDB.requestDatabase', {securityOrigin: frames.get(frameId).securityOrigin, databaseName});
    result.databaseWithObjectStores.intVersion = result.databaseWithObjectStores.version;
    result.databaseWithObjectStores.version = String(result.databaseWithObjectStores.version);
    return result;
  },
  'IndexedDB.requestData': ({frameId, ...params}) =>
      send('IndexedDB.requestData', {...params, securityOrigin: frames.get(frameId).securityOrigin}),
  'Database.enable': nothing,
  'Database.disable': nothing,
  'ApplicationCache.enable': nothing,
  'ApplicationCache.getFramesWithManifests': async () => ({frameIds: []}),
  'FileSystem.enable': nothing,
  'FileSystem.disable': nothing,
  'Memory.getDOMNodeCount': async () => ({domGroups: [], strings: {}}),
  'Worker.enable': nothing,
  'Worker.disable': nothing,
  'Worker.setAutoconnectToWorkers': nothing,
  'Canvas.enable': nothing,
  'Canvas.disable': nothing,

  // Timeline.
  async 'Timeline.start'() {
    trace = {records: [], events: [], started: Date.now()};
    await send('Tracing.start', {
      transferMode: 'ReportEvents',
      traceConfig: {
        includedCategories: [
          'devtools.timeline', 'disabled-by-default-devtools.timeline', 'disabled-by-default-devtools.timeline.stack',
          'v8.execute', 'v8', 'blink.user_timing'
        ],
        excludedCategories: ['*'],
      },
    });
    trace.started = Date.now();
    return {};
  },
  async 'Timeline.stop'() {
    const done = new Promise(resolve => trace.done = resolve);
    await send('Tracing.end');
    await done;
    return {};
  },
  'Timeline.setIncludeMemoryDetails': nothing,

  // Profiles.
  async 'Profiler.enable'() {
    await send('HeapProfiler.enable');
    return send('Profiler.enable');
  },
  async 'Profiler.start'() {
    await send('Profiler.start');
    emit('Profiler.setRecordingProfile', {isProfiling: true});
    return {};
  },
  async 'Profiler.stop'() {
    const {profile} = await send('Profiler.stop');
    const header = newProfile('CPU', 'org.webkit.profiles.user-initiated.%d', oldProfile(profile));
    emit('Profiler.addProfileHeader', {header});
    emit('Profiler.setRecordingProfile', {isProfiling: false});
    return {};
  },
  'Profiler.getProfileHeaders': async () => ({headers: [...profiles.values()].map(profile => profile.header)}),
  async 'Profiler.getProfile'({type, uid}) {
    const profile = profiles.get(type + uid);
    if (type === 'HEAP') {
      for (const chunk of profile.data)
        emit('Profiler.addHeapSnapshotChunk', {uid, chunk});
      emit('Profiler.finishHeapSnapshot', {uid});
      return {profile: profile.header};
    }
    return {profile: {...profile.header, ...profile.data}};
  },
  async 'Profiler.removeProfile'({type, uid}) {
    profiles.delete(type + uid);
    return {};
  },
  async 'Profiler.clearProfiles'() {
    profiles.clear();
    return {};
  },
  async 'Profiler.takeHeapSnapshot'() {
    commands.chunks = [];
    await send('HeapProfiler.takeHeapSnapshot', {reportProgress: true});
    const header = newProfile('HEAP', 'org.webkit.profiles.user-initiated.%d', commands.chunks);
    header.maxJSObjectId = -1;
    emit('Profiler.addProfileHeader', {header});
    return {};
  },
  'Profiler.collectGarbage': rename('HeapProfiler.collectGarbage'),
  async 'Profiler.getObjectByHeapObjectId'({objectId, objectGroup}) {
    const {result} = await send('HeapProfiler.getObjectByHeapObjectId', {objectId: String(objectId), objectGroup});
    return {result: oldObject(result)};
  },
  'Profiler.getHeapObjectId': rename('HeapProfiler.getHeapObjectId'),
};

const PSEUDO = ['first-line', 'first-letter', 'before', 'after', 'selection', 'first-line-inherited', 'scrollbar'];

// Events ----------------------------------------------------------------------

const oldStack = stack => stack ? stack.callFrames.map(call => ({
  functionName: call.functionName, url: call.url, lineNumber: call.lineNumber + 1, columnNumber: call.columnNumber + 1
})) : undefined;

const SCOPES = {block: 'closure', script: 'closure', eval: 'local', module: 'closure', 'wasm-expression-stack': 'local'};

function oldCall(call) {
  for (const scope of call.scopeChain)
    scope.type = SCOPES[scope.type] || scope.type;
  oldObject(call.this);
  return call;
}

function message(params) {
  emit('Console.messageAdded', {message: params});
}

const LEVELS = {warning: 'warning', error: 'error', debug: 'debug', assert: 'error'};
const METHODS = {
  dir: 'dir', dirxml: 'dirxml', trace: 'trace', startGroup: 'startGroup', startGroupCollapsed: 'startGroupCollapsed',
  endGroup: 'endGroup', assert: 'assert'
};
const SOURCES = {
  xml: 'xml', javascript: 'javascript', network: 'network', storage: 'html', appcache: 'other', rendering: 'html',
  security: 'other', deprecation: 'other', worker: 'worker', violation: 'other', intervention: 'other', recommendation: 'other'
};

// Cookies are in events of their own today.
const extra = new Map();
const extraOf = id => extra.get(id) || extra.set(id, {}).get(id);

function oldResponse(response, id) {
  if (!response)
    return response;
  if (response.timing)
    response.timing.requestTime = time(response.timing.requestTime);
  const {request, answer} = extraOf(id);
  if (request)
    response.requestHeaders = request;
  if (answer)
    response.headers = answer;
  return response;
}

const events = {
  'Runtime.consoleAPICalled'({type, args, stackTrace}) {
    if (type === 'clear')
      return emit('Console.messagesCleared');
    if (type === 'count' || type === 'timeEnd')
      type = 'log';
    args.forEach(oldObject);
    const call = (stackTrace && stackTrace.callFrames[0]) || {};
    message({
      source: 'console-api', type: METHODS[type] || 'log', level: LEVELS[type] || 'log',
      text: args.map(arg => arg.description || String(arg.value)).join(' '), url: call.url,
      line: call.lineNumber === undefined ? undefined : call.lineNumber + 1, repeatCount: 1, parameters: args,
      stackTrace: oldStack(stackTrace)
    });
  },
  'Runtime.exceptionThrown'({exceptionDetails: error}) {
    const text = (error.exception && error.exception.description) || '';
    message({
      source: 'javascript', type: 'log', level: 'error', text: error.text + (text ? ' ' + text.split('\n')[0] : ''),
      url: error.url || ((error.stackTrace || {callFrames: []}).callFrames[0] || {}).url, line: error.lineNumber + 1,
      repeatCount: 1, stackTrace: oldStack(error.stackTrace)
    });
  },
  'Log.entryAdded'({entry}) {
    message({
      source: SOURCES[entry.source] || 'other', type: 'log', level: LEVELS[entry.level] || 'log', text: entry.text, url: entry.url,
      line: entry.lineNumber, repeatCount: 1, networkRequestId: entry.networkRequestId, stackTrace: oldStack(entry.stackTrace)
    });
  },
  'Runtime.executionContextsCleared'() {
    if (events.started) {
      pageScripts.length = 0;
      emit('Debugger.globalObjectCleared');
      emit('Console.messagesCleared');
    }
  },
  'Runtime.executionContextCreated'({context}) {
    const data = context.auxData || {};
    events.started = true;
    emit('Runtime.executionContextCreated', {
      context: {id: context.id, name: context.name || context.origin, frameId: data.frameId, isPageContext: !!data.isDefault}
    });
  },
  'Overlay.inspectNodeRequested': async ({backendNodeId}) => {
    const {object} = await send('DOM.resolveNode', {backendNodeId});
    emit('Inspector.inspect', {object: oldObject(object), hints: {}});
    send('Overlay.setInspectMode', {mode: 'none', highlightConfig: HIGHLIGHT()});
    tryTo('Overlay.hideHighlight');
  },
  'Runtime.inspectRequested': ({object, hints}) => emit('Inspector.inspect', {object: oldObject(object), hints: hints || {}}),

  'Page.frameNavigated'({frame}) {
    if (!frame.parentId) {
      frames.clear();
      showStorages.shown.clear();
    }
    rememberFrame(frame);
    frame.name = frame.name || '';
    emit('Page.frameNavigated', {frame});
    setTimeout(showStorages, 0);
  },
  'Page.frameDetached'({frameId, reason}) {
    if (reason === 'swap')
      return;
    frames.delete(frameId);
    emit('Page.frameDetached', {frameId});
  },
  'Page.loadEventFired': ({timestamp}) => emit('Page.loadEventFired', {timestamp: time(timestamp)}),
  'Page.domContentEventFired': ({timestamp}) => emit('Page.domContentEventFired', {timestamp: time(timestamp)}),

  'Network.requestWillBeSent'(params) {
    clock = params.wallTime - params.timestamp;
    params.timestamp = params.wallTime;
    params.frameId = params.frameId || mainFrameId;
    params.initiator = {
      type: params.initiator.type === 'script' || params.initiator.type === 'parser' ? params.initiator.type : 'other',
      url: params.initiator.url, lineNumber: (params.initiator.lineNumber || 0) + 1, stackTrace: oldStack(params.initiator.stack)
    };
    oldResponse(params.redirectResponse, params.requestId);
    emit('Network.requestWillBeSent', params);
  },
  'Network.requestWillBeSentExtraInfo': ({requestId, headers}) => extraOf(requestId).request = headers,
  'Network.responseReceivedExtraInfo': ({requestId, headers}) => extraOf(requestId).answer = headers,
  'Network.responseReceived'(params) {
    params.frameId = params.frameId || mainFrameId;
    params.type = resourceType(params.type);
    params.timestamp = time(params.timestamp);
    oldResponse(params.response, params.requestId);
    emit('Network.responseReceived', params);
  },
  'Network.dataReceived'(params) {
    params.timestamp = time(params.timestamp);
    emit('Network.dataReceived', params);
  },
  'Network.loadingFinished'(params) {
    params.timestamp = time(params.timestamp);
    extra.delete(params.requestId);
    emit('Network.loadingFinished', params);
  },
  'Network.loadingFailed'(params) {
    params.timestamp = time(params.timestamp);
    extra.delete(params.requestId);
    emit('Network.loadingFailed', params);
  },

  'Debugger.scriptParsed'(params) {
    pageScripts.push(params);
    params.isContentScript = (params.executionContextAuxData || {}).type === 'isolated';
    params.sourceMapURL = params.sourceMapURL || undefined;
    emit('Debugger.scriptParsed', params);
  },
  'Debugger.scriptFailedToParse'() {},  // Also an exception, with its text.
  'Debugger.paused'(params) {
    const REASONS = {exception: 'exception', promiseRejection: 'exception', DOM: 'DOM', EventListener: 'EventListener', XHR: 'XHR', assert: 'assert'};
    emit('Debugger.paused', {
      callFrames: params.callFrames.map(oldCall), reason: REASONS[params.reason] || 'other', data: params.data || {}
    });
  },

  'CSS.styleSheetAdded'({header}) {
    sheets.set(header.styleSheetId, header);
  },
  'CSS.styleSheetRemoved'({styleSheetId}) {
    sheets.delete(styleSheetId);
  },

  'DOMStorage.domStorageItemsCleared': storageChanged,
  'DOMStorage.domStorageItemRemoved': storageChanged,
  'DOMStorage.domStorageItemAdded': storageChanged,
  'DOMStorage.domStorageItemUpdated': storageChanged,

  'Tracing.dataCollected'({value}) {
    if (trace)
      trace.events.push(...value);
  },
  'Tracing.tracingComplete'() {
    showTrace(trace.events);
    trace.events = [];
    trace.done();
  },
  'HeapProfiler.addHeapSnapshotChunk': ({chunk}) => commands.chunks.push(chunk),
  'HeapProfiler.reportHeapSnapshotProgress': ({done, total}) => emit('Profiler.reportHeapSnapshotProgress', {done, total}),
};

function fromBrowser(text) {
  const data = JSON.parse(text);
  if (data.id) {
    const {resolve, reject} = waiting.get(data.id);
    waiting.delete(data.id);
    data.error ? reject(data.error) : resolve(data.result || {});
    return;
  }
  if (events[data.method])
    events[data.method](data.params || {});
  else
    emit(data.method, data.params);
}

// Chrome 5's side ------------------------------------------------------------

// Chrome 5 had no protocol yet: its page called functions in the browser, and
// the browser called functions of WebInspector. Everything above speaks Chrome
// 25's protocol. From here on that becomes Chrome 5's functions.

const answer = (callId, ...args) => WebInspector.Callback.processCallback(callId, ...args);
const nodeOf = id => WebInspector.domAgent && WebInspector.domAgent._idToDOMNode && WebInspector.domAgent._idToDOMNode[id];

// Objects.

const isNodeList = object => /^(NodeList|HTMLCollection|HTMLAllCollection|HTMLOptionsCollection)$/.test(object.className);

function proxyType(object) {
  if (object.type !== 'object')
    return object.type;
  if (object.subtype === 'typedarray' || object.subtype === 'arraylike' || isNodeList(object))
    return 'array';
  return ['null', 'node', 'array', 'regexp', 'date', 'error'].includes(object.subtype) ? object.subtype : 'object';
}

function describe(object, type, short) {
  const text = object.description !== undefined ? object.description : String(object.value);
  switch (type) {
    case 'object':
    case 'node':
    case 'array':
      return object.className || 'Object';
    case 'null':
    case 'undefined':
      return type;
    case 'string':
      return !short ? object.value : '"' + (object.value.length > 100 ? object.value.slice(0, 100) + '\u2026' : object.value) + '"';
    case 'function':
      return !/^function[ (*]/.test(text) ? 'Function' : short ? /.*/.exec(text)[0].replace(/ +$/, '') : text;
  }
  return text;
}

// Today's object as one of Chrome 5's.
function proxy(object, short) {
  oldObject(object);
  const type = proxyType(object);
  const result = new WebInspector.ObjectProxy(0, object.objectId, [], describe(object, type, short), !!object.objectId);
  result.type = type;
  return result;
}

const call = (objectId, declaration, args, more) => send('Runtime.callFunctionOn', {
  objectId, functionDeclaration: String(declaration), arguments: args.map(value => ({value})), silent: true, ...more
}).then(result => result.result);

const idOfNode = async nodeId => (await send('DOM.resolveNode', {nodeId})).object.objectId;
// A number is a node. Then it's about its prototypes as well.
const idOfProxy = async object => typeof object.objectId === 'number' ? idOfNode(object.objectId) : object.objectId;

// Runs in the page. Getters are called, like Chrome 5 did.
function collectProperties(depth, chain) {
  let start = this;
  while (depth-- > 0 && start)
    start = Object.getPrototypeOf(start);
  const names = new Set();
  for (let object = start; object; object = chain ? Object.getPrototypeOf(object) : null)
    Object.getOwnPropertyNames(object).forEach(name => names.add(name));
  const result = Object.create(null);
  const add = (name, value) => Object.defineProperty(result, name, {value, enumerable: true});
  for (const name of names) {
    let value;
    try {
      value = this[name];
    } catch (e) {
      value = '[Exception: ' + e + ']';
    }
    add(name, value);
  }
  if (!chain && start && Object.getPrototypeOf(start))
    add('__proto__', Object.getPrototypeOf(start));
  return result;
}

function collectNames() {
  const result = {};
  for (let object = Object(this); object; object = Object.getPrototypeOf(object))
    Object.getOwnPropertyNames(object).forEach(name => result[name] = true);
  return result;
}

async function propertiesOf(objectId, short) {
  const {result} = await send('Runtime.getProperties', {objectId, ownProperties: true});
  return result.filter(property => property.value).map(
      property => new WebInspector.ObjectPropertyProxy(property.name, proxy(property.value, short)));
}

function evaluated(result) {
  const error = result.exceptionDetails;
  const object = error ? error.exception || {type: 'string', value: error.text} : result.result;
  if (error || object.subtype === 'error')
    return {value: String(object.description || object.value).split('\n')[0], isException: true};
  return {value: proxy(object)};
}

const COMMAND_LINE = ['$', '$$', '$x', '$0', '$1', '$2', '$3', '$4', 'dir', 'dirxml', 'keys', 'values', 'profile', 'profileEnd', 'monitorEvents', 'unmonitorEvents', 'inspect', 'copy', 'clear'];

// What Chrome 5 ran inside the page.
const injected = {
  async getPrototypes(nodeId) {
    const result = await call(await idOfNode(nodeId), function() {
      const names = [];
      for (let object = this; object; object = Object.getPrototypeOf(object)) {
        const own = Object.getOwnPropertyDescriptor(object, 'constructor');
        names.push(own && own.value ? own.value.name : Object.prototype.toString.call(object).slice(8, -1));
      }
      return names;
    }, [], {returnByValue: true});
    return result.value;
  },
  async getProperties(object, chain, short) {
    const collected = await call(await idOfProxy(object), collectProperties, [object.path.length, !!chain], {objectGroup: 'console'});
    const properties = await propertiesOf(collected.objectId, short);
    for (const property of properties)
      property.parentObjectProxy = object;
    return properties;
  },
  async setPropertyValue(object, name, expression) {
    const objectId = await idOfProxy(object);
    if (!expression) {
      await call(objectId, function(name) { delete this[name]; }, [name]);
      return true;
    }
    let {result, exceptionDetails} = await send('Runtime.evaluate', {expression: '(' + expression + ')', silent: true});
    if (exceptionDetails)
      result = {value: expression};
    const value = result.objectId ? {objectId: result.objectId} : result.unserializableValue ?
        {unserializableValue: result.unserializableValue} : {value: result.value};
    await send('Runtime.callFunctionOn', {
      objectId, functionDeclaration: 'function(name, value) { this[name] = value; }', arguments: [{value: name}, value], silent: true
    });
    return true;
  },
  evaluate: async (expression, objectGroup) =>
      evaluated(await send('Runtime.evaluate', {expression, objectGroup, includeCommandLineAPI: true, silent: true})),
  async getCompletions(expression, commandLine) {
    const names = {};
    const {result, exceptionDetails} = await send(
        'Runtime.evaluate', {expression: expression || 'this', includeCommandLineAPI: true, silent: true, throwOnSideEffect: true});
    if (!exceptionDetails && result.objectId)
      Object.assign(names, (await call(result.objectId, collectNames, [], {returnByValue: true})).value);
    else if (!exceptionDetails && result.type === 'string')
      Object.getOwnPropertyNames(String.prototype).concat('length').forEach(name => names[name] = true);
    if (commandLine)
      COMMAND_LINE.forEach(name => names[name] = true);
    return names;
  },
  async clearConsoleMessages() {
    await commands['Console.clearMessages']();
    return true;
  },
  async addInspectedNode(nodeId) {
    await tryTo('DOM.setInspectedNode', {nodeId});
    return true;
  },
  pushNodeToFrontend: async object => typeof object.objectId === 'number' ?
      object.objectId : (await send('DOM.requestNode', {objectId: object.objectId})).nodeId,
  getNodePropertyValue: async (nodeId, name) => name === 'outerHTML' ?
      (await send('DOM.getOuterHTML', {nodeId})).outerHTML :
      (await call(await idOfNode(nodeId), function(name) { return this[name]; }, [name], {returnByValue: true})).value,
  async setOuterHTML(nodeId, outerHTML) {
    const {parentNode, index} = nodeOf(nodeId);
    await send('DOM.setOuterHTML', {nodeId, outerHTML});
    const node = parentNode.children && parentNode.children[index];
    return node ? node.id : false;
  },
  // The path is the name and the place of every node on the way, from the document.
  async nodeByPath(path) {
    let node = WebInspector.domAgent.document;
    for (let i = 0; node && i < path.length; i += 2) {
      const children = await new Promise(resolve => WebInspector.domAgent.getChildNodesAsync(node, resolve));
      node = children && children[path[i + 1]];
      if (!node || node.nodeName !== path[i])
        return false;
    }
    return node ? node.id : false;
  },
  async performSearch(query) {
    const {searchId, resultCount} = await send('DOM.performSearch', {query});
    if (resultCount) {
      const {nodeIds} = await send('DOM.getSearchResults', {searchId, fromIndex: 0, toIndex: Math.min(resultCount, 1000)});
      WebInspector.addNodesToSearchResult(nodeIds.join(','));
    }
    tryTo('DOM.discardSearchResults', {searchId});
    return true;
  },
  searchCanceled: async () => true,
  openInInspectedWindow: async url => {
    host.openInNewTab(url);
    return true;
  },
  // The audits ask the page with functions of their own.
  async evaluateOnSelf(declaration, args) {
    const {result, exceptionDetails} = await send('Runtime.evaluate', {silent: true, expression: `(function() {
      const nodes = [];
      const self = {getNodeId: node => 'classic-node#' + (nodes.push(node) - 1)};
      return {nodes, result: JSON.stringify((${declaration}).apply(self, ${JSON.stringify(args || [])}))};
    })()`});
    if (exceptionDetails)
      throw new Error(exceptionDetails.exception.description);
    const all = {};
    for (const {name, value} of (await send('Runtime.getProperties', {objectId: result.objectId, ownProperties: true})).result)
      all[name] = value;
    let text = all.result.value;
    if (text === undefined)
      return null;
    if (text.includes('classic-node#')) {
      const nodes = (await send('Runtime.getProperties', {objectId: all.nodes.objectId, ownProperties: true})).result;
      const ids = new Map();
      for (const {name, value} of nodes) {
        if (value && value.objectId && name >= 0)
          ids.set(name, (await send('DOM.requestNode', {objectId: value.objectId})).nodeId);
      }
      text = text.replace(/"classic-node#(\d+)"/g, (_, index) => ids.get(index) || 0);
    }
    return JSON.parse(text);
  },
  executeSql: async () => ({code: 2}),
};

// Styles.

const ATTRIBUTES = {
  'background-color': ['bgcolor'], 'background-image': ['background'], 'text-align': ['align'], 'float': ['align'],
  'vertical-align': ['valign', 'align'], 'white-space': ['nowrap'], 'font-family': ['face'], 'font-size': ['size'],
  'list-style-type': ['type']
};
// The real text of a style, by the one that the old page makes up for it.
const styleTexts = new Map();
let styleQueue = Promise.resolve();
// One at a time: every change moves the places of what comes after it.
const inTurn = work => styleQueue = styleQueue.then(work, work);

const longhandsOf = property => property.longhandProperties || [];

function stylePayload(style, id) {
  const all = style.cssProperties || [];
  const written = all.filter(property => property.range);
  const list = written.length || style.range ? written : all;
  const properties = new Map();
  const shorthandValues = {};
  const disabled = [];
  const shorthandOf = new Set();
  const add = property => {
    const old = properties.get(property.name);
    if (old && old.priority && !property.priority)
      return;
    properties.delete(property.name);
    properties.set(property.name, property);
  };
  for (const property of list) {
    const priority = property.important ? 'important' : '';
    const value = property.value.replace(/\s*!\s*important\s*$/i, '');
    if (property.disabled) {
      disabled.push({name: property.name, value, priority});
    } else if (property.parsedOk !== false && (property.range || !shorthandOf.has(property.name))) {
      const longhands = longhandsOf(property);
      if (longhands.length > 1) {
        shorthandValues[property.name] = value;
        longhands.forEach(({name}) => shorthandOf.add(name));
        for (const {name, value} of longhands)
          add({name, value: value || '', priority, shorthand: property.name, implicit: !value || value === 'initial'});
      } else {
        // The browser's own styles only have the parts of a shorthand.
        const whole = property.range ? null : (style.shorthandEntries || []).find(({name}) => property.name.startsWith(name + '-'));
        if (whole)
          shorthandValues[whole.name] = whole.value;
        add({name: property.name, value, priority, shorthand: whole ? whole.name : '', implicit: !!property.implicit});
      }
    }
  }
  // The old page looks for properties in this list as well.
  disabled.properties = disabled.slice();
  const payload = {id, width: '', height: '', disabled, shorthandValues, properties: [...properties.values()]};
  if (id !== undefined)
    styleTexts.set(id + ' ' + new WebInspector.CSSStyleDeclaration(payload).styleTextWithShorthands(), style.cssText);
  return payload;
}

// Of a style that isn't known yet, and of one that is.
function newStyle(style) {
  const {styleId} = oldStyle(style);
  return stylePayload(style, styleId && styleId.ordinal);
}
const knownStyle = id => stylePayload(styles.get(id), id);

function rulePayload(rule, old) {
  old = old || oldRule(rule);
  const id = old.ruleId ? old.ruleId.ordinal : undefined;
  const inspector = rule.origin === 'inspector';
  return {
    id,
    selectorText: rule.selectorList.text,
    style: id === undefined ? stylePayload(rule.style) : knownStyle(id),
    isUserAgent: rule.origin === 'user-agent',
    isUser: rule.origin === 'injected',
    isViaInspector: inspector,
    sourceLine: old.sourceLine,
    parentStyleSheet: old.sourceURL && !inspector && !(sheets.get(rule.styleSheetId) || {}).isInline ? {href: old.sourceURL} : undefined,
  };
}

const matchedRules = (matches, authorOnly) => (matches || []).filter(
    ({rule}) => !authorOnly || rule.origin !== 'user-agent').map(({rule}) => rulePayload(rule));

const computedStyle = async nodeId => ({
  width: '', height: '', shorthandValues: {},
  properties: (await send('CSS.getComputedStyleForNode', {nodeId})).computedStyle.filter(({name}) => !name.startsWith('--')).map(
      ({name, value}) => ({name, value, priority: '', shorthand: '', implicit: false}))
});

function attributeStyles(node, style) {
  const result = {};
  for (const property of (style && style.cssProperties) || []) {
    const attribute = [property.name, ...(ATTRIBUTES[property.name] || [])].find(name => node.getAttribute(name) !== undefined) ||
        (/^border/.test(property.name) ? 'border' : property.name);
    const own = result[attribute] = result[attribute] || {width: '', height: '', shorthandValues: {}, properties: []};
    own.properties.push({name: property.name, value: property.value, priority: '', shorthand: '', implicit: false});
  }
  return result;
}

async function stylesOf(nodeId, authorOnly) {
  const found = await send('CSS.getMatchedStylesForNode', {nodeId});
  let parent;
  for (const entry of (found.inherited || []).slice().reverse()) {
    parent = {
      inlineStyle: entry.inlineStyle && entry.inlineStyle.cssText ? newStyle(entry.inlineStyle) : null,
      matchedCSSRules: matchedRules(entry.matchedCSSRules, authorOnly), parent
    };
  }
  return {
    computedStyle: await computedStyle(nodeId),
    inlineStyle: found.inlineStyle ? newStyle(found.inlineStyle) : null,
    styleAttributes: attributeStyles(nodeOf(nodeId), found.attributesStyle),
    matchedCSSRules: matchedRules(found.matchedCSSRules, authorOnly),
    pseudoElements: (found.pseudoElements || []).filter(entry => PSEUDO.includes(entry.pseudoType)).map(entry => ({
      pseudoId: PSEUDO.indexOf(entry.pseudoType) + 1, rules: matchedRules(entry.matches, authorOnly)
    })).filter(entry => entry.rules.length),
    parent,
  };
}

// Where a property is written in a style. The last one counts.
function indexOf(id, name) {
  const {written} = styles.get(id);
  const find = test => written.reduce((found, property, index) => test(property) ? index : found, -1);
  const exact = find(property => property.name === name);
  return exact >= 0 || !name ? exact : find(property => longhandsOf(property).some(longhand => longhand.name === name));
}

async function changeProperty(id, name, text) {
  const index = indexOf(id, name);
  const before = styles.get(id).cssText;
  const wanted = text ? text.replace(/[\s;]*$/, ';') : '';
  await setStyleText({ordinal: id}, editedText({ordinal: id}, index < 0 ? undefined : index, () => wanted));
  if (!text)
    return true;
  const at = index < 0 ? styles.get(id).written.length - 1 : index;
  const property = styles.get(id).written[at];
  if (property && property.parsedOk !== false && property.value)
    return true;
  await setStyleText({ordinal: id}, before);
  return false;
}

const matches = async (nodeId, selector) =>
    (await call(await idOfNode(nodeId), function(selector) { return this.matches(selector); }, [selector])).value === true;

async function changedRule(command, params, nodeId) {
  const {rule} = await commands[command](params);
  const known = rules.get(rule.ruleId.ordinal).rule;
  return [rulePayload(known, rule), await matches(nodeId, known.selectorList.text)];
}

// Resources.

const resources = new Map();
const hops = new Map();
let tracking = !!classicStorage.resourceTracking;
const TYPE_NUMBERS = {Document: 0, Stylesheet: 1, Image: 2, Font: 3, Script: 4, XHR: 5, Fetch: 5, EventSource: 5, Media: 6};

const REQUEST_FIELDS = ['url', 'host', 'path', 'lastPathComponent', 'documentURL', 'requestHeaders', 'requestMethod', 'requestFormData', 'mainResource', 'cached'];

const hopOf = requestId => requestId + (hops.get(requestId) || '');

function updateResource(id, change) {
  const resource = resources.get(id);
  if (!resource)
    return;
  Object.assign(resource.payload, change);
  if (!tracking && !resource.payload.mainResource)
    return;
  // Who changes one thing of the request has to say all of it.
  if (change.didRequestChange)
    REQUEST_FIELDS.forEach(name => change[name] = resource.payload[name]);
  WebInspector.updateResource(id, change);
}

function newResource(id, url, documentURL, loaderId, more) {
  let parts = {hostname: '', pathname: url};
  try {
    parts = new URL(url);
  } catch {
  }
  resources.set(id, {loaderId, payload: {url}});
  updateResource(id, {
    url, didRequestChange: true, host: parts.hostname, path: parts.pathname,
    lastPathComponent: parts.pathname.slice(parts.pathname.lastIndexOf('/') + 1) + (parts.search || ''), documentURL: documentURL || url,
    requestHeaders: {}, requestMethod: 'GET', requestFormData: '', mainResource: false, cached: false, ...more
  });
}

function responded(id, response, type, timestamp) {
  const headers = response.headers || {};
  const length = Object.keys(headers).find(name => name.toLowerCase() === 'content-length');
  updateResource(id, {
    didRequestChange: true, requestHeaders: response.requestHeaders || resources.get(id).payload.requestHeaders,
    cached: !!(response.fromDiskCache || response.fromPrefetchCache || resources.get(id).payload.cached),
    didResponseChange: true, mimeType: response.mimeType, statusCode: response.status, responseHeaders: headers,
    expectedContentLength: length ? +headers[length] : 0, suggestedFilename: '',
    didTypeChange: true, type: TYPE_NUMBERS[type] === undefined ? 7 : TYPE_NUMBERS[type],
    didTimingChange: true, responseReceivedTime: timestamp
  });
}

const finished = (id, timestamp, failed) => updateResource(
    id, {didCompletionChange: true, finished: true, failed: !!failed, didTimingChange: true, endTime: timestamp});

const mainResource = () => [...resources].find(([, resource]) => resource.payload.mainResource);

function mainTiming(change) {
  const main = mainResource();
  if (main)
    updateResource(main[0], {didTimingChange: true, ...change});
}

// For a page that was there before the developer tools.
async function addMainResource(frame) {
  if (mainResource())
    return;
  newResource('page', frame.url, frame.url, frame.loaderId, {mainResource: true});
  updateResource('page', {
    didResponseChange: true, mimeType: frame.mimeType, statusCode: 200, responseHeaders: {}, expectedContentLength: 0, didTypeChange: true,
    type: 0, didCompletionChange: true, finished: true, failed: false
  });
  resources.get('page').frameId = frame.id;
}

function titleFor(url) {
  parent.document.title = 'Developer Tools - ' + url;
  host.inspectedURLChanged(url);
}

function navigated(frame) {
  const keep = [...resources].filter(([, resource]) => resource.loaderId === frame.loaderId);
  resources.clear();
  RemoteToolsAgent.frameNavigate(frame.url);
  for (const [id, resource] of keep) {
    resources.set(id, resource);
    if (tracking || resource.payload.mainResource)
      WebInspector.updateResource(id, resource.payload);
  }
  addMainResource(frame);
  for (const script of scripts.values())
    addScript(script);
  titleFor(frame.url);
}

// The debugger. The old one spoke to V8 itself, in a language that's gone.

const scripts = new Map();
const debuggerAgent = () => devtools.tools.getDebuggerAgent();

function addScript(script) {
  const agent = debuggerAgent();
  agent.parsedScripts_[script.scriptId] =
      new devtools.ScriptInfo(script.scriptId, script.url, script.startLine, script.isContentScript ? 'injected' : 'page');
  if (agent.scriptsPanelInitialized_) {
    WebInspector.parsedScriptSource(script.scriptId, script.url, undefined, script.startLine + 1);
    agent.restoreBreakpoints_(script.scriptId, script.url);
  }
}

const SCOPE_NAMES = {global: 'isDocument', with: 'isWithBlock', catch: 'isWithBlock', closure: 'isClosure'};

function callFrame(frame, index) {
  let hasLocal = false;
  const chain = frame.scopeChain.map(scope => {
    const result = new WebInspector.ObjectProxy(0, scope.object.objectId, [], '', true);
    result.isScope = true;
    if (scope.type === 'local' && !hasLocal) {
      hasLocal = true;
      result.isLocal = true;
      result.thisObject = proxy(frame.this);
    } else {
      result[SCOPE_NAMES[scope.type] || 'isClosure'] = true;
    }
    return result;
  });
  const {scriptId, lineNumber} = frame.location;
  if (!debuggerAgent().parsedScripts_[scriptId]) {
    debuggerAgent().parsedScripts_[scriptId] = new devtools.ScriptInfo(scriptId, null, 0, 'unknown');
    WebInspector.parsedScriptSource(scriptId, null, null, 0);
  }
  const result = new devtools.CallFrame(index, 'function', frame.functionName || '(anonymous function)', scriptId, lineNumber + 1, chain);
  result.classicId = frame.callFrameId;
  return result;
}

function replaceAgents() {
  Object.assign(devtools.DebuggerAgent.prototype, {
    initUI() {
      if (this.scriptsPanelInitialized_)
        return;
      this.scriptsPanelInitialized_ = true;
      for (const script of scripts.values())
        addScript(script);
    },
    async resolveScriptSource(scriptId, callback) {
      const result = await tryTo('Debugger.getScriptSource', {scriptId});
      callback(result ? result.scriptSource : null);
    },
    pauseExecution: () => send('Debugger.pause'),
    setBreakpointsActivated(active) {
      this.breakpointsActivated_ = active;
      send('Debugger.setBreakpointsActive', {active});
    },
    setPauseOnExceptions(value) {
      this.pauseOnExceptions_ = value;
      send('Debugger.setPauseOnExceptions', {state: value ? 'uncaught' : 'none'});
    },
    async resolveScope(objectId, callback) {
      callback(await propertiesOf(objectId));
    },
    async evaluateInCallFrame(index, expression, callback) {
      callback(evaluated(await send('Debugger.evaluateOnCallFrame', {
        callFrameId: this.callFrames_[index].classicId, expression, objectGroup: 'console', includeCommandLineAPI: true, silent: true
      })));
    },
    async resolveCompletionsOnFrame(expression, index, callback) {
      const frame = this.callFrames_[index];
      const names = {};
      if (expression) {
        const {result, exceptionDetails} = await send('Debugger.evaluateOnCallFrame', {
          callFrameId: frame.classicId, expression, silent: true, throwOnSideEffect: true
        });
        if (!exceptionDetails && result.objectId)
          Object.assign(names, (await call(result.objectId, collectNames, [], {returnByValue: true})).value);
      } else {
        for (const scope of frame.scopeChain) {
          for (const {name} of scope.isDocument ? [] : await propertiesOf(scope.objectId))
            names[name] = true;
        }
      }
      callback(names, false);
    },
  });
  // The rest of it sends commands to V8.
  devtools.DebuggerAgent.sendCommand_ = async ({command_: command, seq_: number, arguments_: args}) => {
    if (command === 'setbreakpoint') {
      const place = {lineNumber: args.line, condition: args.condition || ''};
      const result = args.type === 'script' ?
          await commands['Debugger.setBreakpointByUrl']({url: args.target, ...place}) :
          await tryTo('Debugger.setBreakpoint', {location: {scriptId: args.target, lineNumber: args.line}, condition: place.condition});
      debuggerAgent().handleSetBreakpointResponse_({
        getRequestSeq: () => number, isSuccess: () => !!result, getBody: () => ({breakpoint: result.breakpointId})
      });
    } else if (command === 'clearbreakpoint') {
      tryTo('Debugger.removeBreakpoint', {breakpointId: args.breakpoint});
    } else if (command === 'continue') {
      const step = args && {in: 'stepInto', out: 'stepOut', next: 'stepOver'}[args.stepaction];
      tryTo('Debugger.' + (step || 'resume'));
    }
  };
  Object.assign(devtools.ProfilerAgent.prototype, {
    initializeProfiling() {},
    async startProfiling(modules) {
      if (modules & devtools.ProfilerAgent.ProfilerModules.PROFILER_MODULE_HEAP_SNAPSHOT) {
        commands.chunks = [];
        await send('HeapProfiler.takeHeapSnapshot', {reportProgress: false});
        WebInspector.panels.profiles.addSnapshot(oldSnapshot(JSON.parse(commands.chunks.join(''))));
        commands.chunks = [];
        return;
      }
      await send('Profiler.start');
      WebInspector.setRecordingProfile(true);
    },
    async stopProfiling() {
      const {profile} = await send('Profiler.stop');
      WebInspector.setRecordingProfile(false);
      const uid = ++lastProfile;
      const result = {
        ...oldProfile(profile), uid, title: UserInitiatedProfileName + '.' + uid, typeId: WebInspector.CPUProfileType.TypeId
      };
      InspectorBackend.addFullProfile(result);
      WebInspector.addProfileHeader(result);
      if (!WebInspector.panels.profiles.visibleView)
        WebInspector.panels.profiles.showProfile(result);
    },
  });
}

// Chrome 5's snapshots only had sums: how many objects each constructor made,
// and which ones hold them.
let lastSnapshot = 0;
const LOW_LEVELS = {
  code: 'CODE_TYPE', string: 'STRING_TYPE', 'concatenated string': 'STRING_TYPE', 'sliced string': 'STRING_TYPE',
  number: 'HEAP_NUMBER_TYPE', object: 'JS_OBJECT_TYPE', closure: 'JS_FUNCTION_TYPE', regexp: 'JS_REGEXP_TYPE', array: 'FIXED_ARRAY_TYPE'
};

function oldSnapshot({snapshot: {meta}, nodes, edges, strings}) {
  const field = name => meta.node_fields.indexOf(name);
  const [TYPE, NAME, SIZE, EDGES] = ['type', 'name', 'self_size', 'edge_count'].map(field);
  const width = meta.node_fields.length;
  const types = meta.node_types[TYPE];
  const edgeWidth = meta.edge_fields.length;
  const TO = meta.edge_fields.indexOf('to_node');
  const EDGE_TYPE = meta.edge_fields.indexOf('type');
  const weak = meta.edge_types[EDGE_TYPE].indexOf('weak');
  const entries = {};
  const lowlevels = {};
  const count = (list, name, size, more) => {
    const entry = list[name] = Object.prototype.hasOwnProperty.call(list, name) ? list[name] : {count: 0, size: 0, ...more};
    entry.count++;
    entry.size += size;
  };
  const constructor = at => {
    const type = types[nodes[at + TYPE]];
    if (type === 'object')
      return strings[nodes[at + NAME]].slice(0, 100) || 'Object';
    return {closure: 'Function', regexp: 'RegExp', string: 'String', 'concatenated string': 'String', 'sliced string': 'String', array: '(array)'}[type];
  };
  const names = [];
  for (let at = 0; at < nodes.length; at += width) {
    const name = constructor(at);
    const low = LOW_LEVELS[types[nodes[at + TYPE]]];
    if (low)
      count(lowlevels, low, nodes[at + SIZE], {type: low});
    names.push(name);
    if (name && name !== '(array)')
      count(entries, name, nodes[at + SIZE], {cons: name, retainers: {}});
  }
  let edge = 0;
  for (let at = 0; at < nodes.length; at += width) {
    const holder = names[at / width] || (types[nodes[at + TYPE]] === 'synthetic' ? '(roots)' : null);
    for (let i = 0; i < nodes[at + EDGES]; ++i, edge += edgeWidth) {
      const held = names[edges[edge + TO] / width];
      if (!holder || !held || held === '(array)' || edges[edge + EDGE_TYPE] === weak)
        continue;
      const {retainers} = entries[held];
      const retainer = retainers[holder] = Object.prototype.hasOwnProperty.call(retainers, holder) ?
          retainers[holder] : {cons: holder, count: 0, clusters: {}};
      retainer.count++;
    }
  }
  return {number: ++lastSnapshot, entries, clusters: {}, lowlevels, ticks: Date.now()};
}

// The timeline.

const RECORDS = {ResourceReceivedData: 'ResourceReceiveData', TimeStamp: 'MarkTimeline', MarkDOMContent: 'MarkDOMContentEventType', MarkLoad: 'MarkLoadEventType'};

function oldRecords(record) {
  const children = [].concat(...record.children.map(oldRecords));
  const type = WebInspector.TimelineAgent.RecordType[RECORDS[record.type] || record.type];
  // One that Chrome 5 didn't know: what's inside of it stays.
  if (type === undefined)
    return children;
  const data = {...record.data, identifier: record.data.requestId};
  if (type === WebInspector.TimelineAgent.RecordType.ResourceSendRequest) {
    const main = mainResource();
    data.isMainResource = !!main && main[0] === data.requestId;
  }
  return [{...record, type, data, children, totalHeapSize: record.usedHeapSize || 0, usedHeapSize: record.usedHeapSize || 0}];
}

// What the old page called in the browser. The first argument of most is the
// number of its question.
const storageId = id => JSON.parse(id);
const DOM = (method, more) => async (callId, nodeId, ...args) => {
  const done = await tryTo(method, {nodeId, ...more(...args)});
  answer(callId, !!done);
};
let isSearching = false;

const controller = {
  setInjectedScriptSource() {},
  saveFrontendSettings: json => classicStorage.settings = json,
  storeLastActivePanel: name => classicStorage.lastPanel = name,
  reloadPage: () => send('Page.reload'),
  clearMessages: () => commands['Console.clearMessages'](),
  releaseWrapperObjectGroup: (_, objectGroup) => tryTo('Runtime.releaseObjectGroup', {objectGroup}),

  enableResourceTracking(always) {
    if (always)
      classicStorage.resourceTracking = '1';
    if (!tracking) {
      tracking = true;
      WebInspector.resourceTrackingWasEnabled();
      send('Page.reload');
    }
  },
  disableResourceTracking(always) {
    if (always)
      delete classicStorage.resourceTracking;
    tracking = false;
    WebInspector.resourceTrackingWasDisabled();
  },
  async getResourceContent(callId, id) {
    const resource = resources.get(id);
    let result = !resource || resource.frameId ? null : await tryTo('Network.getResponseBody', {requestId: resource.requestId});
    if (!result && resource) {
      const content = await tryTo('Page.getResourceContent', {frameId: resource.frameId || mainFrameId, url: resource.payload.url});
      result = content && {body: content.content, base64Encoded: content.base64Encoded};
    }
    let text = result ? result.body : '';
    if (result && result.base64Encoded)
      text = new TextDecoder().decode(Uint8Array.from(atob(text), char => char.charCodeAt(0)));
    answer(callId, text);
  },
  async getCookies(callId) {
    const {cookies} = await commands['Page.getCookies']();
    answer(callId, cookies, '');
  },
  deleteCookie: (cookieName, domain) => commands['Page.deleteCookie']({cookieName, domain}),

  async getDOMStorageEntries(callId, id) {
    answer(callId, (await send('DOMStorage.getDOMStorageItems', {storageId: storageId(id)})).entries);
  },
  async setDOMStorageItem(callId, id, key, value) {
    answer(callId, !!(await tryTo('DOMStorage.setDOMStorageItem', {storageId: storageId(id), key, value})));
  },
  async removeDOMStorageItem(callId, id, key) {
    answer(callId, !!(await tryTo('DOMStorage.removeDOMStorageItem', {storageId: storageId(id), key})));
  },
  getDatabaseTableNames: callId => answer(callId, []),

  highlightDOMNode: nodeId => commands['DOM.highlightNode']({nodeId}),
  hideDOMNodeHighlight: () => tryTo('Overlay.hideHighlight'),
  enableSearchingForNode() {
    isSearching = true;
    commands['DOM.setInspectModeEnabled']({enabled: true});
    WebInspector.searchingForNodeWasEnabled();
  },
  disableSearchingForNode() {
    if (isSearching)
      commands['DOM.setInspectModeEnabled']({enabled: false});
    isSearching = false;
    WebInspector.searchingForNodeWasDisabled();
  },
  async getChildNodes(callId, nodeId) {
    await tryTo('DOM.requestChildNodes', {nodeId});
    const node = nodeOf(nodeId);
    if (node && !node.children)
      node._setChildrenPayload([]);
    answer(callId);
  },
  setAttribute: DOM('DOM.setAttributeValue', (name, value) => ({name, value})),
  removeAttribute: DOM('DOM.removeAttribute', name => ({name})),
  setTextNodeValue: DOM('DOM.setNodeValue', value => ({value})),
  async removeNode(callId, nodeId) {
    answer(callId, (await tryTo('DOM.removeNode', {nodeId})) ? nodeId : -1);
  },
  async changeTagName(callId, nodeId, name) {
    const result = await tryTo('DOM.setNodeName', {nodeId, name});
    answer(callId, result ? result.nodeId : -1);
  },
  copyNode: async nodeId => host.copyText((await send('DOM.getOuterHTML', {nodeId})).outerHTML),
  async getEventListenersForNode(callId, nodeId) {
    const {listeners} = await commands['DOM.getEventListenersForNode']({nodeId});
    answer(callId, nodeId, listeners.map(({type, useCapture, isAttribute, nodeId, handlerBody}) => ({
      type, useCapture, isAttribute, nodeId, listener: handlerBody
    })));
  },

  getStyles: (callId, nodeId, authorOnly) => inTurn(async () => answer(callId, await stylesOf(nodeId, authorOnly))),
  getComputedStyle: (callId, nodeId) => inTurn(async () => answer(callId, await computedStyle(nodeId))),
  getInlineStyle: (callId, nodeId) => inTurn(async () => {
    const {inlineStyle} = await send('CSS.getInlineStylesForNode', {nodeId});
    answer(callId, inlineStyle ? newStyle(inlineStyle) : null);
  }),
  async getAllStyles(callId) {
    const result = [];
    for (const {styleSheetId, origin, sourceURL, isInline} of sheets.values()) {
      const text = origin === 'regular' && await tryTo('CSS.getStyleSheetText', {styleSheetId});
      if (!text)
        continue;
      const sheet = new CSSStyleSheet();
      sheet.replaceSync(text.text);
      result.push({
        href: isInline ? '' : sourceURL,
        cssRules: [...sheet.cssRules].filter(rule => rule.selectorText).map(({selectorText, cssText}) => ({selectorText, cssText}))
      });
    }
    answer(callId, result);
  },
  applyStyleText: (callId, id, text, name) => inTurn(async () => {
    const isDone = await changeProperty(id, name, text);
    const names = text.split(';').map(part => part.split(':')[0].trim()).filter(Boolean);
    isDone ? answer(callId, true, knownStyle(id), names) : answer(callId, false);
  }),
  setStyleText: (callId, id, text) => inTurn(async () => {
    const real = styleTexts.get(id + ' ' + text);
    await setStyleText({ordinal: id}, real === undefined ? text : real);
    answer(callId, true);
  }),
  setStyleProperty: (callId, id, name, value) => inTurn(async () => {
    const isWritten = styles.get(id).written.some(property => property.name === name && !property.disabled);
    answer(callId, await changeProperty(id, isWritten ? name : '', name + ': ' + value));
  }),
  toggleStyleEnabled: (callId, id, name, disable) => inTurn(async () => {
    await commands['CSS.toggleProperty']({styleId: {ordinal: id}, propertyIndex: indexOf(id, name), disable});
    answer(callId, knownStyle(id));
  }),
  setRuleSelector: (callId, id, selector, nodeId) => inTurn(async () =>
      answer(callId, ...await changedRule('CSS.setRuleSelector', {ruleId: {ordinal: id}, selector}, nodeId))),
  addRule: (callId, selector, contextNodeId) => inTurn(async () =>
      answer(callId, ...await changedRule('CSS.addRule', {contextNodeId, selector}, contextNodeId))),

  async startTimelineProfiler() {
    await commands['Timeline.start']();
    WebInspector.timelineProfilerWasStarted();
  },
  async stopTimelineProfiler() {
    await commands['Timeline.stop']();
    WebInspector.timelineProfilerWasStopped();
  },
};

// What failed is answered with nothing, so that the old page goes on.
async function tryController(name, args) {
  if (!controller[name])
    return;
  try {
    await controller[name](...args);
  } catch (e) {
    console.error(name, (e && (e.stack || e.message)) || e);
    if (/^(get|apply|set|toggle|add|remove|change)/.test(name) && WebInspector.Callback._INSTANCE._callbacks[args[0]])
      answer(args[0], null);
  }
}

window.RemoteToolsAgent = {
  dispatchOnInspectorController: (_, name, args) => tryController(name, JSON.parse(args)),
  async dispatchOnInjectedScript(callId, scriptId, name, args) {
    let result;
    try {
      result = await injected[name](...JSON.parse(args));
    } catch (e) {
      if (e instanceof Error)
        console.error(name, e.stack);
      result = false;
    }
    answer(callId, result);
  },
};
window.RemoteDebuggerAgent = {getContextId() {}, processDebugCommands() {}};
window.RemoteDebuggerCommandExecutor = {DebuggerPauseScript() {}, DebuggerCommand() {}};
window.RemoteProfilerAgent = {getActiveProfilerModules() {}, getLogLines() {}};

// Events of Chrome 25, as calls of Chrome 5.

const SOURCE_NUMBERS = {html: 0, xml: 2, javascript: 3, 'console-api': 3, css: 4};
const TYPE_OF_MESSAGE = {dir: 1, trace: 2, startGroup: 3, startGroupCollapsed: 3, endGroup: 4, assert: 5};
const LEVEL_NUMBERS = {log: 1, warning: 2, error: 3, debug: 4};
let lastMessage = '';
let repeated = 1;

function forgetMessages() {
  lastMessage = '';
  WebInspector.console.clearMessages();
}

function nodePayload(node) {
  const children = node.contentDocument ? [node.contentDocument] : node.children;
  return {
    id: node.nodeId, nodeType: node.nodeType, nodeName: node.nodeName, localName: node.localName, nodeValue: node.nodeValue,
    attributes: node.attributes, childNodeCount: node.contentDocument ? 1 : node.childNodeCount || 0,
    children: children && children.map(nodePayload), documentURL: node.documentURL, publicId: node.publicId || '',
    systemId: node.systemId || '', internalSubset: node.internalSubset || ''
  };
}

async function showDocument() {
  const {root} = await commands['DOM.getDocument']();
  WebInspector.setDocument(nodePayload(root));
}

function changeAttributes(nodeId, change) {
  const node = nodeOf(nodeId);
  if (!node)
    return;
  const all = new Map(node.attributes.map(({name, value}) => [name, value]));
  change(all);
  WebInspector.attributesUpdated(nodeId, [].concat(...all));
}

const old = {
  'Console.messageAdded'({message: {source, type, level, text, url, line, parameters, stackTrace}}) {
    let args = parameters && parameters.length ? parameters.map(object => proxy(object)) : [text];
    if (type === 'trace')
      args = (stackTrace || []).map(call => call.functionName);
    const isPlain = !parameters || parameters.every(object => !object.objectId);
    const key = isPlain && !/Group/.test(type) ? JSON.stringify([source, type, level, text, url, line]) : '';
    if (key && key === lastMessage && WebInspector.console.previousMessage) {
      WebInspector.updateConsoleMessageRepeatCount(++repeated);
      return;
    }
    lastMessage = key;
    repeated = 1;
    WebInspector.addConsoleMessage({
      source: SOURCE_NUMBERS[source] === undefined ? 5 : SOURCE_NUMBERS[source], type: TYPE_OF_MESSAGE[type] || 0,
      level: LEVEL_NUMBERS[level] || 1, line: line || 0, url: url || '', groupLevel: WebInspector.console.groupLevel, repeatCount: 1
    }, ...args);
  },
  'Console.messagesCleared': forgetMessages,

  async 'Inspector.inspect'({object}) {
    if (object.subtype !== 'node')
      return;
    const {nodeId} = await send('DOM.requestNode', {objectId: object.objectId});
    isSearching = false;
    WebInspector.searchingForNodeWasDisabled();
    WebInspector.updateFocusedNode(nodeId);
  },

  async 'DOM.documentUpdated'() {
    WebInspector.setDocument(null);
    await showDocument();
  },
  'DOM.setChildNodes'({parentId, nodes}) {
    if (!parentId)
      nodes.forEach(node => WebInspector.setDetachedRoot(nodePayload(node)));
    else if (nodeOf(parentId) && !nodeOf(parentId).children)
      WebInspector.setChildNodes(parentId, nodes.map(nodePayload));
  },
  'DOM.childNodeCountUpdated': ({nodeId, childNodeCount}) => nodeOf(nodeId) && WebInspector.childNodeCountUpdated(nodeId, childNodeCount),
  'DOM.childNodeInserted'({parentNodeId, previousNodeId, node}) {
    const parent = nodeOf(parentNodeId);
    if (!parent)
      return;
    if (!parent.children && parent._childNodeCount) {
      WebInspector.childNodeCountUpdated(parentNodeId, parent._childNodeCount + 1);
      return;
    }
    WebInspector.childNodeInserted(parentNodeId, previousNodeId, nodePayload(node));
    const children = nodeOf(node.nodeId).children;
    if (children)
      WebInspector.domAgent._bindNodes(children);
  },
  'DOM.childNodeRemoved'({parentNodeId, nodeId}) {
    if (nodeOf(parentNodeId) && nodeOf(nodeId))
      WebInspector.childNodeRemoved(parentNodeId, nodeId);
  },
  'DOM.attributeModified': ({nodeId, name, value}) => changeAttributes(nodeId, all => all.set(name, value)),
  'DOM.attributeRemoved': ({nodeId, name}) => changeAttributes(nodeId, all => all.delete(name)),
  'DOM.inlineStyleInvalidated': ({nodeIds}) => nodeIds.forEach(async nodeId => {
    const result = await tryTo('DOM.getAttributes', {nodeId});
    if (result && nodeOf(nodeId))
      WebInspector.attributesUpdated(nodeId, result.attributes);
  }),
  'DOM.characterDataModified'({nodeId, characterData}) {
    const node = nodeOf(nodeId);
    if (!node)
      return;
    node._nodeValue = node.textContent = characterData;
    const outline = WebInspector.panels.elements.treeOutline;
    for (const shown of [node, node.parentNode]) {
      const element = shown && outline.findTreeElement(shown);
      if (element)
        element.updateTitle();
    }
  },

  'Page.frameNavigated'({frame}) {
    if (!frame.parentId)
      navigated(frame);
  },
  'Page.loadEventFired': ({timestamp}) => mainTiming({loadEventTime: timestamp}),
  'Page.domContentEventFired': ({timestamp}) => mainTiming({domContentEventTime: timestamp}),

  'Network.requestWillBeSent'({requestId, loaderId, frameId, documentURL, request, timestamp, type, redirectResponse}) {
    if (redirectResponse && resources.has(hopOf(requestId))) {
      responded(hopOf(requestId), redirectResponse, type, timestamp);
      finished(hopOf(requestId), timestamp);
      updateResource(hopOf(requestId), {didRequestChange: true, mainResource: false});
      hops.set(requestId, (hops.get(requestId) || '') + '+');
    }
    const id = hopOf(requestId);
    newResource(id, request.url, documentURL, loaderId, {
      requestHeaders: request.headers, requestMethod: request.method, requestFormData: request.postData || '',
      mainResource: requestId === loaderId && frameId === mainFrameId, didTimingChange: true, startTime: timestamp
    });
    resources.get(id).requestId = requestId;
  },
  'Network.requestServedFromCache': ({requestId}) => updateResource(hopOf(requestId), {didRequestChange: true, cached: true}),
  'Network.responseReceived'({requestId, response, type, timestamp}) {
    if (resources.has(hopOf(requestId)))
      responded(hopOf(requestId), response, type, timestamp);
  },
  'Network.dataReceived'({requestId, dataLength}) {
    const resource = resources.get(hopOf(requestId));
    if (resource)
      updateResource(hopOf(requestId), {didLengthChange: true, resourceSize: (resource.payload.resourceSize || 0) + dataLength});
  },
  'Network.loadingFinished': ({requestId, timestamp}) => finished(hopOf(requestId), timestamp),
  'Network.loadingFailed': ({requestId, timestamp}) => finished(hopOf(requestId), timestamp, true),

  'Debugger.globalObjectCleared': () => scripts.clear(),
  'Debugger.scriptParsed'(script) {
    // Without an address it's from the console, or one of ours.
    if (!script.url)
      return;
    scripts.set(script.scriptId, script);
    addScript(script);
  },
  'Debugger.paused'({callFrames, reason, data}) {
    const agent = debuggerAgent();
    agent.initUI();
    agent.callFrames_ = callFrames.map(callFrame);
    if (reason === 'exception') {
      const {scriptId, lineNumber} = callFrames[0].location;
      agent.createExceptionMessage_((scripts.get(scriptId) || {}).url, lineNumber + 1, String(data.description || data.value).split('\n')[0]);
    }
    WebInspector.currentPanel = WebInspector.panels.scripts;
    WebInspector.pausedScript(agent.callFrames_);
    agent.showPendingExceptionMessage_();
    host.bringToFront();
  },
  'Debugger.resumed'() {
    if (WebInspector.panels.scripts.paused)
      WebInspector.resumedScript();
  },

  'DOMStorage.addDOMStorage': ({storage}) => WebInspector.addDOMStorage({...storage, host: storage.host.replace(/:\d+$/, '')}),
  'DOMStorage.domStorageUpdated': ({storageId}) => WebInspector.updateDOMStorage(storageId),
  'Timeline.eventRecorded': ({record}) => oldRecords(record).forEach(record => WebInspector.addRecordToTimeline(record)),
};

function emit(method, params) {
  if (old[method])
    old[method](params || {});
}

// The browser window ----------------------------------------------------------

function connect() {
  frame.connect({
    message: fromBrowser,
    dock(side) {
      WebInspector.setAttachedWindow(side !== 'undocked');
    },
    event(name, args) {
      if (name === 'contextMenuItemSelected')
        WebInspector.contextMenuItemSelected(args[0]);
      else if (name === 'enterInspectElementMode')
        controller.enableSearchingForNode();
      else if (name === 'showPanel')
        WebInspector.currentPanel = WebInspector.panels[args[0] === 'sources' ? 'scripts' : args[0]] || WebInspector.currentPanel;
      else if (name === 'reloadInspectedPage')
        controller.reloadPage();
    },
  });
}

async function start() {
  WebInspector.populateFrontendSettings(classicStorage.settings || '{}');
  if (tracking)
    WebInspector.resourceTrackingWasEnabled();
  WebInspector.debuggerWasEnabled();
  WebInspector.profilerWasEnabled();
  connect();
  WebInspector.currentPanel = WebInspector.panels[classicStorage.lastPanel] || WebInspector.panels.elements;
  await Promise.all([
    send('Page.enable'), send('Network.enable'), commands['CSS.enable'](), send('Debugger.enable'), commands['Profiler.enable'](),
    send('DOMStorage.enable')
  ]);
  const {frameTree} = await commands['Page.getResourceTree']();
  addMainResource(frameTree.frame);
  titleFor(frameTree.frame.url);
  await showDocument();
  await commands['Console.enable']();
}

let isStarted = false;

window.InspectorFrontendHost = {
  platform: () => 'windows',
  port: () => 'unknown',
  hiddenPanels: () => '',
  localizedStringsURL: () => undefined,
  // The old page says so twice, the first time halfway.
  loaded() {
    if (!isStarted)
      setTimeout(start, 0);
    isStarted = true;
  },
  bringToFront: () => host.bringToFront(),
  closeWindow: () => host.closeWindow(),
  requestAttachWindow: () => frame.setSide('bottom'),
  requestDetachWindow: () => frame.setSide('undocked'),
  setAttachedWindowHeight: height => frame.setSize(height),
  moveWindowBy() {},
  inspectedURLChanged: titleFor,
  copyText: text => host.copyText(text),
  canAttachWindow: () => frame.canDock,
  addResourceSourceToFrame() {},
  showContextMenu(event, items) {
    event.preventDefault();
    frame.menu(event.clientX, event.clientY, items.map(
        ({id, label}) => id === undefined ? {type: 'separator'} : {type: 'item', id, label, enabled: true}));
  },
};

// An error today, if there's nothing to select.
const {setBaseAndExtent} = Selection.prototype;
Selection.prototype.setBaseAndExtent = function(base, from, extent, to) {
  const length = node => node.nodeType === Node.ELEMENT_NODE ? node.childNodes.length : node.data.length;
  setBaseAndExtent.call(this, base, Math.min(from, length(base)), extent, Math.min(to, length(extent)));
};

addEventListener('DOMContentLoaded', () => {
  replaceAgents();
  InspectorBackend.changeTagName = (...args) => tryController('changeTagName', args);
});
})();
