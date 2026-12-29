// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Goes into every error page by itself (era_error_pages.cc), before its own
// scripts: the bridge between a page that looks like an old one and what
// today's Chrome tells it and lets it do. An old page asked for its texts with
// i18n-content="heading" and sent commands with domAutomationController. Here
// that's data-text="heading" and data-do="goBack":
//
//   <h1 data-text="heading"></h1>        filled in by classic.fill({heading})
//   <p data-html="summary"></p>          the same, with tags in it
//   <div data-if="summary">...</div>     only there if there's a summary
//   <button data-do="proceed">           one of `commands` below
//   <img data-logo="chrome">             only there if that's the browser's name
//
// classic.data has everything today's page would get. To see it, write
// `classic.data` in the console of an error page.
(() => {
  'use strict';

  // The warnings: components/security_interstitials/, see
  // security_interstitial_page_controller.h.
  const warning = (name) => () => window.certificateErrorPageController?.[name]();
  // Network errors: chrome/renderer/net/net_error_page_controller.h.
  const network = (name) => () => window.errorPageController?.[name]();

  // 156 only lets you continue half a second after the page got the focus, so
  // that no other page can trick you into clicking there. Keep it.
  const WAIT_BEFORE_PROCEED = 500;
  let focused = performance.now();
  window.addEventListener('focus', () => {
    focused = performance.now();
  });

  const commands = {
    goBack: warning('dontProceed'),
    proceed() {
      if (performance.now() - focused >= WAIT_BEFORE_PROCEED) {
        warning('proceed')();
      }
    },
    // What the big button does on 156's page.
    main() {
      const {type, bad_clock, overridable} = classic.data;
      if (bad_clock) {
        warning('openDateSettings')();
      } else if (/^(CAPTIVE_PORTAL|SUPERVISED_USER)/.test(type)) {
        warning('openLogin')();
      } else if (type === 'SSL' && !overridable) {
        warning('reload')();
      } else {
        warning('dontProceed')();
      }
    },
    learnMore: warning('openHelpCenter'),
    diagnostic: warning('openDiagnostic'),
    reportError: warning('reportPhishingError'),
    openedMore: warning('showMoreSection'),
    showCertificate: warning('showCertificateViewer'),
    sendReports: warning('doReport'),
    dontSendReports: warning('dontReport'),
    privacy: warning('openReportingPrivacy'),
    whitepaper: warning('openWhitepaper'),
    reload: network('reloadButtonClick'),
    diagnoseNetwork: network('diagnoseErrorsButtonClick'),
  };

  // The links in 156's own texts.
  const LINKS = {
    'proceed-link': 'proceed',
    'dont-proceed-link': 'goBack',
    'learn-more-link': 'learnMore',
    'diagnostic-link': 'diagnostic',
    'report-error-link': 'reportError',
    'view-certificate-link': 'showCertificate',
    'privacy-link': 'privacy',
    'whitepaper-link': 'whitepaper',
    'diagnose-link': 'diagnoseNetwork',
  };

  const escape = (text) =>
      String(text ?? '')
          .replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);

  // Only what texts need. Scripts can't get in, whatever a text says. (Not
  // innerHTML: chrome://interstitials doesn't allow it.)
  const HTML = {
    sanitizer: {
      elements: ['a', 'b', 'br', 'div', 'em', 'i', 'li', 'p', 'span', 'strong',
                 'ul'],
      attributes: ['class', 'href', 'id'],
      dataAttributes: true,
    },
  };

  const classic = window.classic = {
    commands,

    get data() {
      return window.loadTimeDataRaw ?? {};
    },

    // A text with its gaps filled in: "$1", or "{hostName}" from `names`.
    // Everything that's put in is only ever text, never tags.
    text(text, values = [], names = {}) {
      names = {
        productName: classic.data.classicProduct,
        failedUrl: classic.data.classicUrl,
        hostName: classic.data.classicHost,
        ...names,
      };
      return text.replace(
          /\$(\d)|\{(\w+)\}/g,
          (all, number, name) => escape(number ? values[number - 1] : names[name]));
    },

    fill(values) {
      for (const e of document.querySelectorAll('[data-text]')) {
        e.textContent = values[e.dataset.text] ?? '';
      }
      for (const e of document.querySelectorAll('[data-html]')) {
        e.setHTML(values[e.dataset.html] || '', HTML);
      }
      for (const e of document.querySelectorAll('[data-if]')) {
        const value = values[e.dataset.if];
        e.hidden = !value || value.length === 0;
      }
      // Of the name that's chosen in chrome://flags. None for an era's own.
      for (const e of document.querySelectorAll('[data-logo]')) {
        e.hidden = e.dataset.logo !== classic.data.classicBrand;
      }
      document.title = values.title ?? '';
    },

    // Certificate errors that old Chrome had a text for: {title, headLine,
    // description, more}. Undefined for all others.
    certificate(texts) {
      const {type, errorCode, bad_clock, primaryButtonText, subject,
             expirationDate, currentDate, classicHost: host} = classic.data;
      // Today's Chrome has special pages for a wrong clock and for software
      // that reads along (no button there). They say more than the old one.
      if (type !== 'SSL' || bad_clock || !primaryButtonText) {
        return undefined;
      }
      let id = {
        ERR_CERT_COMMON_NAME_INVALID: 'COMMON_NAME_INVALID',
        ERR_CERT_AUTHORITY_INVALID: 'AUTHORITY_INVALID',
        ERR_CERT_CONTAINS_ERRORS: 'CONTAINS_ERRORS',
        ERR_CERT_NO_REVOCATION_MECHANISM: 'NO_REVOCATION_MECHANISM',
        ERR_CERT_UNABLE_TO_CHECK_REVOCATION: 'UNABLE_TO_CHECK_REVOCATION',
        ERR_CERT_REVOKED: 'REVOKED_CERT',
        ERR_CERT_INVALID: 'INVALID_CERT',
        ERR_CERT_WEAK_SIGNATURE_ALGORITHM: 'WEAK_SIGNATURE_ALGORITHM',
        ERR_CERT_WEAK_KEY: 'WEAK_KEY',
      }[errorCode?.replace('net::', '')];
      if (errorCode?.endsWith('ERR_CERT_DATE_INVALID')) {
        id = Date.parse(expirationDate) > Date.parse(currentDate) ?
            'NOT_YET_VALID' :
            'EXPIRED';
      }
      if (!texts[`${id}_TITLE`]) {
        return undefined;
      }
      const named = id === 'COMMON_NAME_INVALID';
      const now = new Date().toLocaleString(
          undefined, {dateStyle: 'full', timeStyle: 'medium'});
      const more = ['EXTRA_INFO_2', 'DETAILS_EXTRA_INFO_2', 'EXTRA_INFO_3']
                       .map((part) => texts[`${id}_${part}`])
                       .filter(Boolean)
                       .map((text) => classic.text(
                                text, named ? [subject, host] : [host, host]));
      return {
        headLine: texts[`${id}_TITLE`],
        description: classic.text(
            texts[`${id}_DETAILS`],
            named ? [host, subject, host] : [host, host, now]),
        more: more.length ? [texts.EXTRA_INFO_1, ...more] : [],
      };
    },

    // All other warnings, with 156's own texts.
    warning() {
      const d = classic.data;
      const certificate = d.type === 'SSL' || d.type === 'BLOCKED_INTERCEPTION';
      return {
        title: d.tabTitle,
        headLine: d.heading,
        description: d.primaryParagraph,
        more: [
          d.explanationParagraph,
          // "You can proceed here" isn't needed: there's a button for it.
          certificate && !d.overridable && d.finalParagraph,
        ].filter(Boolean),
        mainButton: d.hide_primary_button ? '' : d.primaryButtonText,
        proceedButton: /^(LOOKALIKE|INSECURE_FORM|HTTPS_ONLY|ENTERPRISE_WARN)$/
                               .test(d.type) || d.billing ?
            d.proceedButtonText :
            '',
      };
    },
  };

  // "This webpage is not available": calls show() with
  // {url, name: 'ERR_NAME_NOT_RESOLVED', number: 105, http, isPost, today}, and
  // again when Chrome has found out more. `today` has 156's own texts.
  classic.onNetworkError = (show) => {
    let found = {};
    const update = () => {
      const d = {...classic.data, ...found};
      const http = !!d.classicHttp;
      let name = d.errorCode ?? '';
      let number = Math.abs(d.classicNumber ?? 0);
      if (name.startsWith('DNS_PROBE_')) {
        // Today's Chrome looks for the reason why it couldn't find the server.
        [name, number] = name.endsWith('_NO_INTERNET') ?
            ['ERR_INTERNET_DISCONNECTED', 106] :
            ['ERR_NAME_NOT_RESOLVED', 105];
      }
      const notFound = http && number === 404;
      if (notFound) {
        // Both old versions said it like this.
        [name, number] = ['ERR_FILE_NOT_FOUND', 6];
      }
      show({
        url: d.classicUrl ?? '',
        name,
        number: name ? number : 0,
        http: http && !notFound,
        isPost: name === 'ERR_CACHE_MISS' && !d.reloadButton,
        today: {
          heading: d.heading?.msg,
          summary: d.summary?.msg,
          suggestions: (d.suggestionsSummaryList ?? []).map((s) => s.summary),
        },
      });
    };
    document.addEventListener('DOMContentLoaded', update);
    window.updateForDnsProbe = (strings) => {
      found = strings;
      update();
    };
  };

  document.addEventListener('click', (e) => {
    const target = e.target.closest?.('[data-do], a[href="#"], a[id]');
    if (!target) {
      return;
    }
    const command = commands[target.dataset.do ?? LINKS[target.id]];
    if (command || target.getAttribute('href')?.startsWith('#')) {
      e.preventDefault();
    }
    command?.();
  });

  // 156: typing this on a certificate or malware page continues anyway, also
  // where there's no button for it.
  let typed = '';
  document.addEventListener('keypress', (e) => {
    if (!classic.data.type || classic.data.disableKeyboardOverride) {
      return;
    }
    const phrase = atob('dGhpc2lzdW5zYWZl');
    typed = (typed + e.key).slice(-phrase.length);
    if (typed === phrase) {
      warning('proceed')();
    }
  });
})();
