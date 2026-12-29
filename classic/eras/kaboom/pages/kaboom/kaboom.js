// A page that Chromium doesn't have: what this era is made of.
K.start('HOW IT\'S MADE', 'kaboom');
document.getElementById('intro').append(K.hero('Kaboom', {mood: 'talking', width: 130}), K.el('div', {},
    K.el('p', {className: 'big'}, 'This is still Chromium. Really.'),
    K.el('p', {}, 'Nothing in the browser\'s code knows about comics. This look is a folder: a text file with numbers, some pictures and some web pages. Change a file and save it, and every open window changes with it. No restart, no building.'),
    K.el('p', {}, 'The folder is ', K.el('code', {}, 'classic/eras/kaboom'), '. Copy it, rename it, break it. ', K.el('a', {href: 'chrome://eras/'}, 'Back to a normal look'), ' is one click.')));
const PARTS = [
  ['Shapes and sizes', 'era.json', 'How wide and slanted the tabs are, where buttons go, that there is a Go button at all.'],
  ['Every picture', 'pictures/', 'Frame, tabs, arrows, stars, even what turns while a page loads. The Go button is as wide as its picture, so it says POW! Point at it.'],
  ['The name', 'brand/', 'The browser is called Kaboom, with an icon of its own in the taskbar.'],
  ['What menus say', 'translations/', 'Look at the main menu and right-click a tab.'],
  ['Pages it had', 'pages/history/', 'New tab, history and downloads are drawn again. They still do what they should.'],
  ['Pages it never had', 'pages/cast/', 'The cast, the arcade, the studio and this one. Make a folder and there is a new chrome:// address.'],
  ['Errors', 'pages/net-error/', 'Go to an address that does not exist. There is something to do while you wait.'],
  ['Sound and video', 'pages/player/', 'The player in every web page. Here is one:', 'audio'],
  ['Buttons in pages', 'pages/controls/', 'Every website\'s plain buttons and boxes:', 'controls'],
];
document.getElementById('parts').append(...PARTS.map(([name, file, text, extra]) => {
  const box = K.el('div', {className: 'part panel'}, K.el('b', {}, name), ' ', K.el('code', {}, file), K.el('div', {}, text));
  if (extra == 'audio') {
    // One second of a falling tone, so that the player has something to play.
    const rate = 8000, data = new Uint8Array(44 + rate * 2), view = new DataView(data.buffer);
    [...'RIFF'].forEach((x, i) => data[i] = x.charCodeAt(0)); [...'WAVEfmt '].forEach((x, i) => data[8 + i] = x.charCodeAt(0)); [...'data'].forEach((x, i) => data[36 + i] = x.charCodeAt(0));
    view.setUint32(4, 36 + rate * 2, true); view.setUint32(16, 16, true); view.setUint16(20, 1, true); view.setUint16(22, 1, true); view.setUint32(24, rate, true); view.setUint32(28, rate, true); view.setUint16(32, 1, true); view.setUint16(34, 8, true); view.setUint32(40, rate * 2, true);
    let phase = 0;
    for (let i = 0; i < rate * 2; i++) { phase += (700 - i / 30) / rate; data[44 + i] = 128 + (phase % 1 < .5 ? 22 : -22) * (1 - i / rate / 2); }
    box.append(Object.assign(K.el('audio', {controls: true}), {style: 'margin-top: 8px; width: 100%'}));
    box.querySelector('audio').src = 'data:audio/wav;base64,' + btoa(String.fromCharCode(...data.slice(0, 30000))) ;
  }
  if (extra == 'controls') {
    // In a frame without this page's own styles.
    box.append(K.el('iframe', {style: 'border: 0; height: 74px; margin-top: 8px; width: 100%', srcdoc: '<body style="margin:2px"><button>A button</button> <select><option>A list<option>Two</select><br><br><input value="Some text" size=12> <input type=checkbox checked> <input type=radio checked>'}));
  }
  return box;
}));
const source = document.getElementById('source');
for (const file of ['index.html', 'kaboom.js', 'kaboom.css', 'shared/kaboom.js', 'shared/kaboom.css']) {
  const button = K.el('button', {}, file);
  button.onclick = () => {
    const request = new XMLHttpRequest();
    request.open('GET', file);
    request.onload = () => { source.textContent = request.responseText; };
    request.send();
  };
  document.getElementById('files').append(button);
  if (file == 'kaboom.js') button.click();
}
