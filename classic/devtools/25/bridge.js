// Between Chrome 25's developer tools and today's browser. The old page speaks
// version 1.0 of the DevTools protocol. Here each of its commands that is gone
// or different becomes today's, and today's events become the old ones. What
// isn't here is the same as it was.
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

function emit(method, params) {
  if (InspectorBackend._domainDispatchers[method.split('.')[0]])
    InspectorBackend.dispatch({method, params: params || {}});
}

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
  else if (InspectorBackend._eventArgs[data.method] && InspectorBackend._domainDispatchers[data.method.split('.')[0]])
    emit(data.method, data.params);
}

async function fromPage(text) {
  const {id, method, params} = JSON.parse(text);
  let result = {};
  let error;
  try {
    result = await (commands[method] ? commands[method](params || {}) : send(method, params));
  } catch (e) {
    if (e instanceof Error)
      console.error(method, e);
    // This number is the one that the page doesn't complain about.
    error = {code: -32000, message: (e && e.message) || String(e)};
  }
  InspectorBackend.dispatch(error ? {id, error} : {id, result: result || {}});
}

// The browser window ----------------------------------------------------------

const files = new Map();

window.InspectorFrontendHost = {
  platform: () => 'windows',
  port: () => 'unknown',
  hiddenPanels: () => '',
  localizedStringsURL: () => undefined,
  canInspectWorkers: () => true,
  loaded: () => setTimeout(() => InspectorFrontendAPI.loadCompleted(), 0),
  bringToFront: () => host.bringToFront(),
  closeWindow: () => host.closeWindow(),
  requestSetDockSide: side => frame.setSide(side),
  setAttachedWindowHeight: height => frame.setSize(height),
  moveWindowBy() {},
  setInjectedScriptForOrigin: (origin, script) => host.setInjectedScriptForOrigin(origin, script),
  inspectedURLChanged(url) {
    parent.document.title = 'Developer Tools - ' + url;
    host.inspectedURLChanged(url);
  },
  copyText: text => host.copyText(text),
  openInNewTab: url => host.openInNewTab(url),
  canSave: () => true,
  save: (url, content, forceSaveAs) => host.save(url, content, forceSaveAs, false),
  append: (url, content) => host.append(url, content),
  close() {},
  sendMessageToBackend: fromPage,
  recordActionTaken() {},
  recordPanelShown() {},
  recordSettingChanged() {},
  loadResourceSynchronously(url) {
    const request = new XMLHttpRequest();
    try {
      request.open('GET', url, false);
      request.send();
    } catch {
    }
    return request.responseText;
  },
  setZoomFactor() {},
  showContextMenu(event, items) {
    frame.menu(event.clientX, event.clientY, items);
  },
};

addEventListener('DOMContentLoaded', () => {
  frame.connect({
    message: fromBrowser,
    dock(side) {
      InspectorFrontendAPI.dispatch(['setDockSide', side]);
      if (!frame.canDock)
        InspectorFrontendAPI.dispatch(['setDockingUnavailable', true]);
    },
    event(name, args) {
      if (name === 'contextMenuItemSelected')
        WebInspector.contextMenuItemSelected(args[0]);
      else if (name === 'contextMenuCleared')
        WebInspector.contextMenuCleared();
      else if (['savedURL', 'appendedToURL', 'enterInspectElementMode'].includes(name))
        InspectorFrontendAPI.dispatch([name, ...args]);
      else if (name === 'setInspectedTabId')
        WebInspector.setInspectedTabId(args[0]);
      else if (name === 'showPanel')
        WebInspector.showPanel(args[0] === 'sources' ? 'scripts' : args[0]);
      else if (name === 'reloadInspectedPage')
        PageAgent.reload(!!args[0]);
    },
  });
});
})();
