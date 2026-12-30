// The words on this page.
var templateData = T.all({
  "title": "New Tab",
  "apps": "Apps",
  "mostvisited": "Most visited",
  "restorethumbnails": "Restore all removed thumbnails",
  "restoreThumbnailsShort": "Restore all",
  "recentlyclosed": "Recently closed",
  "foreignsessions": "Other devices",
  "closedwindowsingle": "1 Tab",
  "closedwindowmultiple": "$1 Tabs",
  "attributionintro": "Theme created by",
  "thumbnailremovednotification": "Thumbnail removed.",
  "undothumbnailremove": "Undo",
  "removethumbnailtooltip": "Don't show on this page",
  "pinthumbnailtooltip": "Keep on this page",
  "unpinthumbnailtooltip": "Don't keep on this page",
  "close": "Close",
  "appsettings": "Settings",
  "appuninstall": "Uninstall",
  "appoptions": "Options",
  "appcreateshortcut": "Create shortcut",
  "applaunchtypepinned": "Open as pinned tab",
  "applaunchtyperegular": "Open as regular tab",
  "applaunchtypewindow": "Open as window",
  "applaunchtypefullscreen": "Open full screen",
  "web_store_title": "Web Store",
  "web_store_url": "https://chromewebstore.google.com/",
  "serverpromo": "",
  "customlogo": "false",
  "syncispresent": "false",
  "hasattribution": "false",
  "bookmarkbarattached": "false",
  "anim": "true",
  "fontfamily": "Arial, sans-serif",
  "fontsize": "84%",
  "textdirection": "ltr",
  // Most visited is open.
  "shown_sections": 64
});

(function() {
  var saved = localStorage.getItem('shown_sections_14');
  if (saved)
    templateData['shown_sections'] = Number(saved);
})();
