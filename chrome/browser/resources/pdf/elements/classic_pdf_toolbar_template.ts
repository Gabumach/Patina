// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {html, nothing} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {Bookmark} from '../bookmark_type.js';

import type {ClassicPdfToolbarElement} from './classic_pdf_toolbar.js';

// The pictures of iron-icons and of the old viewer.
const ICONS = {
  add: 'M19 13h-6v6h-2v-6H5v-2h6V5h2v6h6v2z',
  arrow: 'M7 10l5 5 5-5z',
  bookmark:
      'M17 3H7c-1.1 0-1.99.9-1.99 2L5 21l7-3 7 3V5c0-1.1-.9-2-2-2z',
  bookmarkBorder:
      'M17 3H7c-1.1 0-1.99.9-1.99 2L5 21l7-3 7 3V5c0-1.1-.9-2-2-2zm0 15l-5-2.18L7 18V5h10v13z',
  chevron: 'M10 6L8.59 7.41 13.17 12l-4.58 4.59L10 18l6-6z',
  download:
      'M19 9h-4V3H9v6H5l7 7 7-7zM5 18v2h14v-2H5z',
  fullscreen:
      'M7 14H5v5h5v-2H7v-3zm-2-4h2V7h3V5H5v5zm12 7h-3v2h5v-5h-2v3zM14 5v2h3v3h2V5h-5z',
  fullscreenExit:
      'M5 16h3v3h2v-5H5v2zm3-8H5v2h5V5H8v3zm6 11h2v-3h3v-2h-5v5zm2-11V5h-2v5h5V8h-3z',
  print:
      'M19 8H5c-1.66 0-3 1.34-3 3v6h4v4h12v-4h4v-6c0-1.66-1.34-3-3-3zm-3 11H8v-5h8v5zm3-7c-.55 0-1-.45-1-1s.45-1 1-1 1 .45 1 1-.45 1-1 1zm-1-9H6v4h12V3z',
  remove: 'M19 13H5v-2h14v2z',
  rotateLeft:
      'M7.11 8.53L5.7 7.11C4.8 8.27 4.24 9.61 4.07 11h2.02c.14-.87.49-1.72 1.02-2.47zM6.09 13H4.07c.17 1.39.72 2.73 1.62 3.89l1.41-1.42c-.52-.75-.87-1.59-1.01-2.47zm1.01 5.32c1.16.9 2.51 1.44 3.9 1.61V17.9c-.87-.15-1.71-.49-2.46-1.03L7.1 18.32zM13 4.07V1L8.45 5.55 13 10V6.09c2.84.48 5 2.94 5 5.91s-2.16 5.43-5 5.91v2.02c3.95-.49 7-3.85 7-7.93s-3.05-7.44-7-7.93z',
  rotateRight:
      'M15.55 5.55L11 1v3.07C7.06 4.56 4 7.92 4 12s3.05 7.44 7 7.93v-2.02c-2.84-.48-5-2.94-5-5.91s2.16-5.43 5-5.91V10l4.55-4.45zM19.93 11c-.17-1.39-.72-2.73-1.62-3.89l-1.42 1.42c.54.75.88 1.6 1.02 2.47h2.02zM13 17.9v2.02c1.39-.17 2.74-.71 3.9-1.61l-1.44-1.44c-.75.54-1.59.89-2.46 1.03zm3.89-2.42l1.42 1.41c.9-1.16 1.45-2.5 1.62-3.89h-2.02c-.14.87-.48 1.72-1.02 2.48z',
  save:
      'M17 3H5c-1.11 0-2 .9-2 2v14c0 1.1.89 2 2 2h14c1.1 0 2-.9 2-2V7l-4-4zm-5 16c-1.66 0-3-1.34-3-3s1.34-3 3-3 3 1.34 3 3-1.34 3-3 3zm3-10H5V5h10v4z',
};

function icon(name: keyof typeof ICONS, size: number = 20) {
  return html`<svg viewBox="0 0 24 24" width="${size}" height="${size}">
  <path d="${ICONS[name]}"></path>
</svg>`;
}

function getBookmarksHtml(
    this: ClassicPdfToolbarElement, bookmarks: Bookmark[], depth: number):
    unknown {
  return bookmarks.map(item => html`
<div class="bookmark" style="padding-inline-start: ${20 * depth}px"
    @click="${() => this.onBookmarkClick(item)}">
  <button class="expand" tabindex="-1" ?open="${this.isExpanded(item)}"
      ?invisible="${item.children.length === 0}"
      @click="${(e: Event) => this.onExpandClick(e, item)}">
    ${icon('chevron', 16)}
  </button>
  <span title="${item.title}">${item.title}</span>
</div>
${this.isExpanded(item) ?
      getBookmarksHtml.call(this, item.children, depth + 1) : nothing}`);
}

function getRowHtml(this: ClassicPdfToolbarElement) {
  // clang-format off
  return html`
<div id="row" ?closed="${!this.shown}"
    style="right: ${this.scrollbarRight + 28}px;
        bottom: ${this.scrollbarBottom + 28}px">
  <button id="fit-page" title="${this.getText('tooltipFitToPage')}"
      ?pressed="${this.isFitToPage()}"
      @click="${this.onFitToPageClick}"></button>
  <button id="fit-width" title="${this.getText('tooltipFitToWidth')}"
      ?pressed="${this.isFitToWidth()}"
      @click="${this.onFitToWidthClick}"></button>
  <button id="row-zoom-out" title="${this.getText('tooltipZoomOut')}"
      @click="${this.onZoomOutClick}"></button>
  <button id="row-zoom-in" title="${this.getText('tooltipZoomIn')}"
      @click="${this.onZoomInClick}"></button>
  <button id="save" title="${this.getText('classicTooltipSave')}"
      @click="${this.onSaveClick}"></button>
  <button id="print" title="${this.getText('tooltipPrint')}"
      ?hidden="${!this.canPrint()}" @click="${this.onPrintClick}"></button>
</div>
<div id="indicator" ?closed="${!this.indicatorShown}"
    style="right: ${this.scrollbarRight}px;
        top: calc(${this.scrolledPart} * (100% - 47px))">
  ${this.pageNo}
</div>
<div id="round-progress" ?done="${this.isLoaded()}">
  <img src="${this.getProgressImage()}" alt="">
</div>`;
  // clang-format on
}

function getMaterialHtml(this: ClassicPdfToolbarElement) {
  const has47Buttons = this.classicLook === 47;
  // clang-format off
  const bookmarks = html`
<button id="bookmarks" title="${this.getText('bookmarks')}"
    ?hidden="${this.bookmarks.length === 0}" ?open="${this.bookmarksOpen}"
    @click="${this.onBookmarksClick}">
  ${icon(this.bookmarksOpen ? 'bookmark' : 'bookmarkBorder')}
  ${icon('arrow')}
</button>`;
  const print = html`
<button id="print-icon" class="icon-button" ?hidden="${!this.canPrint()}"
    title="${this.getText('tooltipPrint')}" @click="${this.onPrintClick}">
  ${icon('print')}
</button>`;
  return html`
<div id="toolbar" ?closed="${!this.shown}"
    style="right: ${this.scrollbarRight}px">
  <span id="title" title="${this.docTitle}">${this.docTitle}</span>
  <div id="page" ?invisible="${!this.isLoaded()}">
    <input id="page-number" type="text" .value="${String(this.pageNo)}"
        style="width: calc(${String(this.docLength).length}ch + 6px)"
        aria-label="${this.getText('labelPageNumber')}"
        @mouseup="${this.onPageNumberMouseup}"
        @input="${this.onPageNumberInput}"
        @change="${this.onPageNumberChange}">
    <span id="slash"> / </span>
    <span>${this.docLength}</span>
  </div>
  <div id="buttons" ?invisible="${!this.isLoaded()}">
    ${has47Buttons ? bookmarks : nothing}
    <button id="rotate-right" class="icon-button"
        title="${this.getText('classicTooltipRotateCW')}"
        @click="${this.onRotateRightClick}">
      ${icon('rotateRight')}
    </button>
    ${has47Buttons ? html`
      <button id="rotate-left" class="icon-button"
          title="${this.getText('tooltipRotateCCW')}"
          @click="${this.onRotateLeftClick}">
        ${icon('rotateLeft')}
      </button>` : nothing}
    <button id="save-icon" class="icon-button"
        title="${this.getText(
            has47Buttons ? 'classicTooltipSave' : 'tooltipDownload')}"
        @click="${this.onSaveClick}">
      ${icon(has47Buttons ? 'save' : 'download')}
    </button>
    ${print}
    ${has47Buttons ? nothing : bookmarks}
  </div>
  <div id="progress" ?done="${this.isLoaded()}"
      style="width: ${this.loadProgress}%"></div>
</div>
<div id="bookmark-list" ?hidden="${!this.shown || !this.bookmarksOpen}">
  <h1>${this.getText('bookmarks')}</h1>
  <div id="bookmark-scroller">
    ${getBookmarksHtml.call(this, this.bookmarks, 0)}
  </div>
</div>
<div id="zoom" ?closed="${!this.zoomShown}"
    style="right: ${this.scrollbarRight + 39}px;
        bottom: ${this.scrollbarBottom + 48}px">
  <button id="fit"
      title="${this.getText(
          this.fitsToWidthNext ? 'tooltipFitToWidth' : 'tooltipFitToPage')}"
      @click="${this.fitToggle}">
    ${icon(this.fitsToWidthNext ? 'fullscreen' : 'fullscreenExit')}
  </button>
  <button id="zoom-in" title="${this.getText('tooltipZoomIn')}"
      @click="${this.onZoomInClick}">
    ${icon('add')}
  </button>
  <button id="zoom-out" title="${this.getText('tooltipZoomOut')}"
      @click="${this.onZoomOutClick}">
    ${icon('remove')}
  </button>
</div>`;
  // clang-format on
}

export function getHtml(this: ClassicPdfToolbarElement) {
  return this.classicLook <= 25 ? getRowHtml.call(this) :
                                  getMaterialHtml.call(this);
}
