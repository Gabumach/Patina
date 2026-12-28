// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Between Chrome 25's print window and the printing code of today
// (chrome/browser/ui/webui/print_preview/print_preview_handler.cc).

(function() {

var SAVE_AS_PDF = T('Save as PDF');
var PrinterType = {PDF: 1, LOCAL: 2};
var ScalingType = {DEFAULT: 0, FIT_TO_PAGE: 1};

// ---- Questions that the browser answers

var questions = {};
var questionCount = 0;

function ask(name) {
  var id = name + '_' + questionCount++;
  var args = [id].concat(Array.prototype.slice.call(arguments, 1));
  return new classic.Promise(function(resolve, reject) {
    questions[id] = {resolve: resolve, reject: reject};
    classic.send(name, args);
  });
}

cr.webUIResponse = function(id, isSuccess, answer) {
  var question = questions[id];
  delete questions[id];
  if (question)
    (isSuccess ? question.resolve : question.reject)(answer);
};

// ---- What the browser says by itself

var printers = [];
var disablesScaling = false;

var listeners = {
  'printers-added': function(type, added) {
    printers = printers.concat(added);
  },
  'page-layout-ready': function(layout, hasCustomPageSizeStyle) {
    onDidGetDefaultPageLayout(layout, hasCustomPageSizeStyle);
  },
  'page-count-ready': function(count, requestId) {
    onDidGetPreviewPageCount(count, requestId);
  },
  'page-preview-ready': function(pageIndex, previewUid, requestId) {
    onDidPreviewPage(pageIndex, previewUid, requestId);
  },
  'print-preset-options': function(isScalingDisabled) {
    if (isScalingDisabled && !disablesScaling) {
      disablesScaling = true;
      printScalingDisabledForSourcePDF();
    }
  }
};

cr.webUIListenerCallback = function(name) {
  if (listeners[name])
    listeners[name].apply(null, Array.prototype.slice.call(arguments, 1));
};

// ---- What a printer can do

var capabilities = {};  // {printer: Promise}

function getCapabilities(printer) {
  if (!capabilities[printer]) {
    capabilities[printer] = ask(
        'getPrinterCapabilities', printer,
        printer == SAVE_AS_PDF ? PrinterType.PDF : PrinterType.LOCAL)
        .then(function(answer) {
          return answer.capabilities.printer || {};
        });
  }
  return capabilities[printer];
}

function options(printer, name) {
  return printer[name] && printer[name].option || [];
}

function defaultOption(printer, name) {
  var all = options(printer, name);
  return all.filter(function(o) { return o.is_default; })[0] || all[0];
}

function isColor(option) {
  return /COLOR$/.test(option.type);
}

function findColor(printer, wanted) {
  return options(printer, 'color').filter(function(option) {
    return isColor(option) == wanted;
  })[0];
}

function canDuplex(printer) {
  return options(printer, 'duplex').some(function(option) {
    return option.type == 'LONG_EDGE';
  });
}

// ---- The print ticket

// Puts in what Chromium wants to know today, and Chrome 25 didn't.
function translateTicket(ticket, printer) {
  var color = findColor(printer, ticket.color == 2);
  var nativeColor = color ? parseInt(color.vendor_id, 10) : NaN;
  var dpi = defaultOption(printer, 'dpi') || {};
  var paper = defaultOption(printer, 'media_size') ||
      {width_microns: 210000, height_microns: 297000};
  var today = {
    pageRange: ticket.pageRange,
    mediaSize: paper,
    landscape: ticket.landscape,
    color: isNaN(nativeColor) ? ticket.color : nativeColor,
    headerFooterEnabled: ticket.headerFooterEnabled,
    marginsType: ticket.marginsType,
    pagesPerSheet: 1,
    previewModifiable: ticket.previewModifiable,
    scaleFactor: 100,
    scalingType: ticket.fitToPageEnabled ? ScalingType.FIT_TO_PAGE :
                                           ScalingType.DEFAULT,
    shouldPrintBackgrounds: false,
    shouldPrintSelectionOnly: false,
    collate: ticket.collate,
    copies: ticket.copies,
    deviceName: ticket.deviceName,
    dpiHorizontal: dpi.horizontal_dpi || 0,
    dpiVertical: dpi.vertical_dpi || 0,
    dpiDefault: dpi.is_default || false,
    duplex: ticket.duplex,
    printerType: ticket.deviceName == SAVE_AS_PDF ? PrinterType.PDF :
                                                    PrinterType.LOCAL,
    rasterizePDF: false
  };
  if (ticket.marginsCustom)
    today.marginsCustom = ticket.marginsCustom;
  return today;
}

// The last ticket of a preview: what "Print using system dialog" prints.
var lastTicket = null;

function print(ticket, showSystemDialog) {
  var store = printPreview.printTicketStore_;
  getCapabilities(ticket.deviceName).then(function(printer) {
    var today = translateTicket(ticket, printer);
    today.headerFooterEnabled = false;  // It's in the preview already.
    today.pageCount = store.getPageNumberSet().size;
    today.pageWidth = store.pageSize.width;
    today.pageHeight = store.pageSize.height;
    today.showSystemDialog = showSystemDialog;
    return ask('doPrint', JSON.stringify(today));
  }).then(function() {
    classic.send('dialogClose', []);
  }, function(error) {
    if (ticket.deviceName == SAVE_AS_PDF && !showSystemDialog) {
      fileSelectionCancelled();
    } else {
      console.error('Printing failed: ' + error);
      invalidPrinterSettings();
    }
  });
}

// ---- What the page asks for

classic.on({
  getInitialSettings: function() {
    ask('getInitialSettings').then(function(settings) {
      setInitialSettings({
        printAutomaticallyInKioskMode: settings.isInKioskAutoPrintMode,
        numberFormat: '123' + settings.thousandsDelimiter + '456' +
            settings.decimalDelimiter + '78',
        measurementSystem: settings.unitType,
        previewModifiable: settings.previewModifiable,
        initiatorTabTitle: settings.documentTitle,
        printerName: settings.printerName,
        // Not the browser's: that belongs to Chromium's own print window, which
        // wouldn't understand these.
        appState: localStorage.getItem('appState')
      });
    });
  },

  saveAppState: function(state) {
    localStorage.setItem('appState', state);
  },

  getPrinters: function() {
    printers = [];
    var done = function() {
      setPrinters(printers.map(function(printer) {
        return {
          deviceName: printer.deviceName,
          printerName: printer.printerName || printer.deviceName
        };
      }));
    };
    ask('getPrinters', PrinterType.LOCAL).then(done, done);
  },

  getPrinterCapabilities: function(name) {
    getCapabilities(name).then(function(printer) {
      var color = defaultOption(printer, 'color');
      var duplex = defaultOption(printer, 'duplex');
      updateWithPrinterCapabilities({
        printerId: name,
        disableColorOption:
            !findColor(printer, true) || !findColor(printer, false),
        setColorAsDefault: !!color && isColor(color),
        printerDefaultDuplexValue: canDuplex(printer) ? 0 : -1,
        setDuplexAsDefault: !!duplex && duplex.type != 'NO_DUPLEX',
        disableCopiesOption: !printer.copies,
        disableLandscapeOption: !printer.page_orientation
      });
    }, function() {
      delete capabilities[name];
      failedToGetPrinterCapabilities(name);
    });
  },

  getPreview: function(json) {
    var ticket = JSON.parse(json);
    lastTicket = ticket;
    var send = function(printer) {
      // A newer one came while we asked for the printer.
      if (lastTicket != ticket)
        return;
      var today = translateTicket(ticket, printer);
      today.isFirstRequest = ticket.isFirstRequest;
      today.requestID = ticket.requestID;
      // How many and on both sides doesn't change the preview.
      today.copies = 1;
      today.collate = true;
      ask('getPreview', JSON.stringify(today)).then(function(previewUid) {
        updatePrintPreview(previewUid, ticket.requestID);
      }, function(error) {
        if (error == 'SETTINGS_INVALID')
          invalidPrinterSettings();
        else if (error != 'CANCELLED')
          printPreviewFailed();
      });
    };
    getCapabilities(ticket.deviceName).then(send, function() {
      delete capabilities[ticket.deviceName];
      send({});
    });
  },

  print: function(json) {
    print(JSON.parse(json), false);
  },

  showSystemDialog: function() {
    // Today's printing code opens it for a finished preview.
    print(lastTicket, true);
  },

  hidePreview: function() { classic.send('hidePreview', []); },
  cancelPendingPrintRequest: function() {
    classic.send('cancelPendingPrintRequest', []);
  },
  closePrintPreviewTab: function() {
    classic.send('closePrintPreviewDialog', []);
  },
  DialogClose: function() { classic.send('dialogClose', []); },
  manageLocalPrinters: function() { classic.send('managePrinters', []); },

  // Counted how often Google Cloud Print was used.
  'metricsHandler:recordInHistogram': function() {},
  reportUiEvent: function() {}
});

// ---- The viewer in which the preview appears

// It's part of the browser, and a module, so it can only come later than the
// scripts of the page. The page waits for it.
classic.viewerReady = import('chrome://print/pdf/pdf_scripting_api.js')
    .then(function(viewer) {
      classic.createViewer = viewer.pdfCreateOutOfProcessPlugin;
    });

// The gray around the pages. The viewer asks for it when it starts.
window.classicViewerBackground = 0xffcccccc;

})();
