// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// What Chrome 47 has and main.js, from Chrome 25, doesn't: a menu for the
// folders on the left. "Recent" is gone.
(function() {
  var button = $('folders-button');
  button.textContent = T('Folders');

  // The commands are for what has the focus. This is before the menu opens.
  button.parentNode.addEventListener('mousedown', function() {
    tree.focus();
    updateEditingCommands();
    document.querySelectorAll('#folders-menu > [command]').forEach(
        function(item) {
      document.querySelector(item.getAttribute('command')).canExecuteChange();
    });
  }, true);

  // By then, the button has the focus.
  document.addEventListener('command', function(e) {
    if (e.target == button) {
      e.stopImmediatePropagation();
      tree.focus();
      e.command.execute(tree);
    }
  }, true);

  var add = tree.add;
  tree.add = function(item) {
    if (item != recentTreeItem)
      add.call(this, item);
  };
})();
