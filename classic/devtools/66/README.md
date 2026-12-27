# The old developer tools

The DevTools of Chromium 75, from Chromium's own source (see LICENSE). They look like
those of Chrome 66, and talk to the browser almost like today's. No build: change a file
here, close the developer tools and open them again.

What was changed for today's browser is marked with "Classic:" in the code.

- Runtime.js: scripts come from script tags, because eval() isn't allowed any more.
- sdk/NetworkManager.js: requests are stopped with "Fetch" instead of the old
  "Network" commands. Overrides need it.
- main/Main.js: settings have names of their own, so today's DevTools keep theirs.
- InspectorBackendCommands.js, SupportedCSSProperties.js and accessibility/ARIAProperties.js
  are made by a build. The last two are today's lists.
- Left out: Audits (Lighthouse), the tests, and the pages for Node.js and workers.
  A file that isn't here is taken from today's DevTools.
