// Switch looks while this page is open: it looks every second whether its own
// file is a different one now, and then opens the new tab page again.
(function() {
  var before = null;
  function look() {
    if (document.hidden)
      return;
    // Not fetch(): that can't read chrome:// addresses.
    var request = new XMLHttpRequest();
    request.onloadend = function() {
      // Empty: this look has no page of its own, like Chrome 5.
      var now = request.responseText;
      if (before === null) {
        before = now;
      } else if (now !== before) {
        clearInterval(timer);
        chrome.tabs.getCurrent(function(tab) {
          chrome.tabs.update(tab.id, {url: 'chrome://newtab/'});
        });
      }
    };
    request.open('GET', 'index.html?' + Date.now());
    request.send();
  }
  var timer = setInterval(look, 1000);
  look();
})();
