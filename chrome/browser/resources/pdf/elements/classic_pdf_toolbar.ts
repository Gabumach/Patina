// Copyright 2026 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview The buttons that the PDF viewer had in old Chromes. They lie
 * over the document and go away when nobody needs them. What to show comes from
 * `pdf_toolbar_style` of the era:
 *   25: a row of blue buttons and the number of the page next to the scrollbar.
 *   47: a dark toolbar and three round zoom buttons.
 *   66: the same with other buttons.
 */

import {loadTimeData} from 'chrome://resources/js/load_time_data.js';
import type {LoadTimeDataRaw} from 'chrome://resources/js/load_time_data.js';
import {isRTL} from 'chrome://resources/js/util.js';
import {CrLitElement} from 'chrome://resources/lit/v3_0/lit.rollup.js';
import type {PropertyValues} from 'chrome://resources/lit/v3_0/lit.rollup.js';

import type {Bookmark} from '../bookmark_type.js';
import {FittingType} from '../constants.js';

import {getCss} from './classic_pdf_toolbar.css.js';
import {getHtml} from './classic_pdf_toolbar_template.js';
import {ChangePageOrigin} from './viewer_bookmark.js';

/** How the mouse moved, from here or from the document's frame. */
export interface ClassicMouseMove {
  x: number;
  y: number;
  // In pixels per millisecond.
  speed: number;
}

// How long the toolbars stay, in milliseconds.
const HIDE_TIMEOUT = 2000;
const FORCE_HIDE_TIMEOUT = 1000;
// The mouse shows the toolbars if it's this fast or this near.
const SHOW_VELOCITY = 10;
const TOP_TOOLBAR_REVEAL_DISTANCE = 100;
const SIDE_TOOLBAR_REVEAL_DISTANCE_RIGHT = 150;
const SIDE_TOOLBAR_REVEAL_DISTANCE_BOTTOM = 250;

// The same for the row of buttons and the page number.
const ROW_FIRST_TIMEOUT = 6000;
const ROW_HIDE_TIMEOUT = 3000;
const INDICATOR_HIDE_TIMEOUT = 2000;

export class ClassicPdfToolbarElement extends CrLitElement {
  static get is() {
    return 'classic-pdf-toolbar';
  }

  static override get styles() {
    return getCss();
  }

  override render() {
    return getHtml.bind(this)();
  }

  static override get properties() {
    return {
      classicLook: {type: Number, reflect: true},
      docTitle: {type: String},
      docLength: {type: Number},
      pageNo: {type: Number},
      loadProgress: {type: Number},
      bookmarks: {type: Array},
      fittingType: {type: String},
      strings: {type: Object},
      scrollbarRight: {type: Number},
      scrollbarBottom: {type: Number},
      scrolledPart: {type: Number},

      shown: {type: Boolean},
      zoomShown: {type: Boolean},
      indicatorShown: {type: Boolean},
      bookmarksOpen: {type: Boolean},
      fitsToWidthNext: {type: Boolean},
      expanded_: {type: Object},
    };
  }

  accessor classicLook: number = 0;
  accessor docTitle: string = '';
  accessor docLength: number = 0;
  accessor pageNo: number = 1;
  accessor loadProgress: number = 0;
  accessor bookmarks: Bookmark[] = [];
  accessor fittingType: FittingType = FittingType.NONE;
  accessor strings: LoadTimeDataRaw|undefined;
  // The places that scrollbars take.
  accessor scrollbarRight: number = 0;
  accessor scrollbarBottom: number = 0;
  // 0 at the start of the document, 1 at its end.
  accessor scrolledPart: number = 0;

  // What the template shows.
  accessor shown: boolean = true;
  accessor zoomShown: boolean = true;
  accessor indicatorShown: boolean = true;
  accessor bookmarksOpen: boolean = false;
  accessor fitsToWidthNext: boolean = false;
  private accessor expanded_: Set<Bookmark> = new Set();

  private hideTimer_: number|null = null;
  private indicatorTimer_: number|null = null;
  private zoomOnlyTimer_: number|null = null;
  private isMouseNear_: boolean = false;
  private isFirstTime_: boolean = true;
  private isZoomOnly_: boolean = false;
  private isKeyboardUsed_: boolean = false;

  override connectedCallback() {
    super.connectedCallback();
    if (this.hasRow_()) {
      this.hideAfter_(ROW_FIRST_TIMEOUT);
      this.showIndicator_(ROW_FIRST_TIMEOUT);
    }
  }

  override disconnectedCallback() {
    super.disconnectedCallback();
    for (const timer
             of [this.hideTimer_, this.indicatorTimer_, this.zoomOnlyTimer_]) {
      if (timer !== null) {
        clearTimeout(timer);
      }
    }
  }

  override updated(changedProperties: PropertyValues<this>) {
    super.updated(changedProperties);

    if (changedProperties.has('loadProgress') && !this.hasRow_() &&
        this.isLoaded()) {
      this.hideAfter_(HIDE_TIMEOUT);
    }
    if (changedProperties.has('scrolledPart') &&
        changedProperties.get('scrolledPart') !== undefined &&
        !this.isFirstTime_) {
      this.showIndicator_(INDICATOR_HIDE_TIMEOUT);
    }
  }

  /** The mouse moved over the document or over these buttons. */
  handleMouseMove(move: ClassicMouseMove) {
    if (this.hasRow_()) {
      this.handleRowMouseMove_(move);
      return;
    }

    const isNearTop = move.y < TOP_TOOLBAR_REVEAL_DISTANCE;
    const isAtSide = isRTL() ?
        move.x < SIDE_TOOLBAR_REVEAL_DISTANCE_RIGHT :
        move.x > this.offsetWidth - SIDE_TOOLBAR_REVEAL_DISTANCE_RIGHT;
    const isNearSide = isAtSide &&
        move.y > this.offsetHeight - SIDE_TOOLBAR_REVEAL_DISTANCE_BOTTOM;

    this.isKeyboardUsed_ = false;
    this.isMouseNear_ = isNearTop || isNearSide;
    if (isNearTop || (!isNearSide && this.zoomOnlyTimer_ === null)) {
      this.isZoomOnly_ = false;
    }
    if (this.isMouseNear_ || move.speed > SHOW_VELOCITY) {
      this.zoomShown = true;
      if (!this.isZoomOnly_) {
        this.shown = true;
      }
    }
    this.hideAfter_(HIDE_TIMEOUT);
  }

  /** The mouse left. */
  handleMouseOut() {
    this.isMouseNear_ = false;
    if (!this.isFirstTime_ || !this.hasRow_()) {
      this.hideAfter_(this.hasRow_() ? ROW_HIDE_TIMEOUT : HIDE_TIMEOUT);
    }
  }

  /** Someone uses the keyboard to get to the buttons. */
  showForKeyboard() {
    this.isKeyboardUsed_ = true;
    this.shown = true;
    this.zoomShown = true;
  }

  /** Escape: closes the bookmarks or else everything. */
  hideOneLayer() {
    if (this.bookmarksOpen) {
      this.bookmarksOpen = false;
      return;
    }
    this.isKeyboardUsed_ = false;
    this.isMouseNear_ = false;
    this.hideIfAllowed_();
  }

  /** The document has been made to fit in this way from somewhere else. */
  forceFit(fittingType: FittingType) {
    this.fitsToWidthNext = fittingType !== FittingType.FIT_TO_WIDTH;
  }

  /** Does what the button does, for the keyboard too. */
  fitToggle() {
    const fitsToWidth = this.hasRow_() ?
        this.fittingType !== FittingType.FIT_TO_WIDTH :
        this.fitsToWidthNext;
    this.fit_(fitsToWidth ? FittingType.FIT_TO_WIDTH : FittingType.FIT_TO_PAGE);
  }

  // For the template.

  getText(id: string): string {
    return this.strings && loadTimeData.valueExists(id) ?
        loadTimeData.getString(id) :
        '';
  }

  canPrint(): boolean {
    return !!this.strings && loadTimeData.getBoolean('printingEnabled');
  }

  isLoaded(): boolean {
    return this.loadProgress >= 100;
  }

  isFitToPage(): boolean {
    return this.fittingType === FittingType.FIT_TO_PAGE;
  }

  isFitToWidth(): boolean {
    return this.fittingType === FittingType.FIT_TO_WIDTH;
  }

  isExpanded(bookmark: Bookmark): boolean {
    return this.expanded_.has(bookmark);
  }

  getProgressImage(): string {
    const step = Math.max(0, Math.min(8, Math.floor(this.loadProgress / 12.5)));
    const scale = window.devicePixelRatio > 1 ? 2 : 1;
    return `classic_images/progress_${step}_${scale}.png`;
  }

  onFitToPageClick() {
    this.fit_(FittingType.FIT_TO_PAGE);
  }

  onFitToWidthClick() {
    this.fit_(FittingType.FIT_TO_WIDTH);
  }

  onZoomInClick() {
    this.dispatchEvent(new CustomEvent('zoom-in'));
  }

  onZoomOutClick() {
    this.dispatchEvent(new CustomEvent('zoom-out'));
  }

  onRotateLeftClick() {
    this.dispatchEvent(new CustomEvent('rotate-left'));
  }

  onRotateRightClick() {
    this.dispatchEvent(new CustomEvent('rotate-right'));
  }

  onSaveClick() {
    this.dispatchEvent(new CustomEvent('classic-save'));
  }

  onPrintClick() {
    this.dispatchEvent(new CustomEvent('print'));
  }

  onBookmarksClick() {
    this.bookmarksOpen = !this.bookmarksOpen;
  }

  onExpandClick(e: Event, bookmark: Bookmark) {
    e.stopPropagation();
    const expanded = new Set(this.expanded_);
    if (!expanded.delete(bookmark)) {
      expanded.add(bookmark);
    }
    this.expanded_ = expanded;
  }

  onBookmarkClick(bookmark: Bookmark) {
    if (bookmark.page !== undefined && bookmark.page !== null) {
      if (bookmark.zoom) {
        this.fire('change-zoom', {zoom: bookmark.zoom});
      }
      if (typeof bookmark.x === 'number' && typeof bookmark.y === 'number') {
        this.dispatchEvent(new CustomEvent('change-page-and-xy', {
          detail: {
            page: bookmark.page,
            x: bookmark.x,
            y: bookmark.y,
            origin: ChangePageOrigin.BOOKMARK,
          },
        }));
      } else {
        this.goToPage_(bookmark.page, ChangePageOrigin.BOOKMARK);
      }
    } else if (bookmark.uri) {
      this.dispatchEvent(new CustomEvent(
          'navigate', {detail: {uri: bookmark.uri, newtab: true}}));
    }
  }

  onPageNumberMouseup(e: Event) {
    (e.target as HTMLInputElement).select();
  }

  onPageNumberInput(e: Event) {
    const input = e.target as HTMLInputElement;
    input.value = input.value.replace(/[^\d]/g, '');
  }

  onPageNumberChange(e: Event) {
    const input = e.target as HTMLInputElement;
    const page = Number.parseInt(input.value, 10);
    if (page > 0 && page <= this.docLength) {
      this.goToPage_(page - 1, ChangePageOrigin.PAGE_SELECTOR);
    } else {
      input.value = String(this.pageNo);
    }
    input.blur();
  }

  private goToPage_(page: number, origin: ChangePageOrigin) {
    this.dispatchEvent(
        new CustomEvent('change-page', {detail: {page, origin}}));
  }

  private fit_(fittingType: FittingType) {
    this.dispatchEvent(
        new CustomEvent('fit-to-changed', {detail: fittingType}));
    this.forceFit(fittingType);
    if (this.hasRow_() || fittingType !== FittingType.FIT_TO_PAGE) {
      return;
    }
    // The page is under the toolbar now, so away with it.
    this.shown = false;
    this.isZoomOnly_ = true;
    if (this.zoomOnlyTimer_ !== null) {
      clearTimeout(this.zoomOnlyTimer_);
    }
    this.zoomOnlyTimer_ = setTimeout(() => {
      this.zoomOnlyTimer_ = null;
    }, FORCE_HIDE_TIMEOUT);
  }

  private hasRow_(): boolean {
    return this.classicLook <= 25;
  }

  private handleRowMouseMove_(move: ClassicMouseMove) {
    const row = this.shadowRoot.querySelector<HTMLElement>('#row');
    if (!row) {
      return;
    }
    const rect = row.getBoundingClientRect();
    const isNear = move.x >= rect.left - window.innerWidth * 0.3 &&
        move.x <= rect.right + 30 && move.y >= rect.top - 30 &&
        move.y <= rect.bottom + 15;
    if (isNear) {
      this.isFirstTime_ = false;
      this.isMouseNear_ = true;
      this.shown = true;
      this.clearHideTimer_();
    } else if (!this.isFirstTime_) {
      this.isMouseNear_ = false;
      if (this.shown && this.hideTimer_ === null) {
        this.hideAfter_(ROW_HIDE_TIMEOUT);
      }
    }
  }

  private showIndicator_(time: number) {
    this.indicatorShown = true;
    if (this.indicatorTimer_ !== null) {
      clearTimeout(this.indicatorTimer_);
    }
    this.indicatorTimer_ = setTimeout(() => {
      this.indicatorTimer_ = null;
      this.indicatorShown = false;
    }, time);
  }

  private clearHideTimer_() {
    if (this.hideTimer_ !== null) {
      clearTimeout(this.hideTimer_);
      this.hideTimer_ = null;
    }
  }

  private hideAfter_(time: number) {
    this.clearHideTimer_();
    this.hideTimer_ = setTimeout(() => {
      this.hideTimer_ = null;
      this.isFirstTime_ = false;
      this.hideIfAllowed_();
    }, time);
  }

  private hideIfAllowed_() {
    if (this.isMouseNear_ || this.isKeyboardUsed_) {
      return;
    }
    if (!this.hasRow_() &&
        (this.bookmarksOpen || !this.isLoaded() ||
         this.shadowRoot.activeElement?.id === 'page-number')) {
      return;
    }
    (this.shadowRoot.activeElement as HTMLElement | null)?.blur();
    this.shown = false;
    this.zoomShown = false;
  }
}

declare global {
  interface HTMLElementTagNameMap {
    'classic-pdf-toolbar': ClassicPdfToolbarElement;
  }
}

customElements.define(ClassicPdfToolbarElement.is, ClassicPdfToolbarElement);
