# Chrome 5's developer tools

The files are those that Chromium 5 had inside, with their own names again. They are
from WebKit and Chromium (BSD, the notices are in the files and in LICENSE). No build:
change a file, close the developer tools and open them again.

- `devtools_app.html`, `frame.js`: ours. The page that the browser opens. It puts the old
  one at the bottom or in its own window.
- `bridge.js`: ours. Chrome 5 didn't have a DevTools protocol, its page called the browser
  directly. The first half is the same as in `../25`, the second half answers these calls.
- `tools.html`: the old `devtools.html`.

Not there any more, because the web lost it: Web SQL databases. The timeline shows its
records when you stop recording.
