# Chrome 25's developer tools

The files are those that Chromium 25 had inside, with their own names again. They are
from WebKit (BSD, the notices are in the files and in LICENSE). No build: change a file,
close the developer tools and open them again.

- `devtools_app.html`, `frame.js`: ours. The page that the browser opens. It puts the old
  one at the bottom, on the right or in its own window.
- `bridge.js`: ours. Turns the old page's commands into those of today's browser, and
  today's events into the old ones.
- `tools.html`: the old `devtools.html`, which now loads every panel at once.
- `DevTools.js`: settings have names of their own (`classicStorage`), and panels aren't
  loaded with `eval()`.

Not there any more, because the web lost them: Web SQL, the application cache and CSS
regions. The timeline shows its records when you stop recording. Scripts of workers
aren't shown.
