// mapCards.ts -- what one card and one link joint on the map show (the map
// redesign Roger approved on Dec 24).
//
// Readable always: a card's text is a fixed 14px in a 280-wide card, and the
// card is as tall as its text needs. A debate too big to fit at that size
// scrolls; "Fit all" zooms out. Text is never shrunk to fit on open.
//
// One signal per card: a coloured left edge is its state (the server's word,
// utils/ClaimState.h), repeated as a dot and the word in its bottom line next
// to who said it. At most one small tag sits on a card.
//
// The step is a joint you can see: between a reason and what it is meant to
// support sits a round "so". When someone says the step doesn't follow, the
// "so" turns amber and their card's dashed line ends on it.

export const CARD_W = 280;
export const EDGE_W = 5;
export const PAD_X = 14;
export const PAD_Y = 12;
export const TEXT_FONT = 14;
export const TEXT_LH = 19.6;
export const META_FONT = 12.5;
export const META_LH = 17;
export const META_GAP = 8;
// Room on the right for the fold button, which sits on the card's edge.
export const FOLD_ROOM = 12;
// The text's width inside the card: the edge, padding either side, and the
// fold button's room.
export const TEXT_W = CARD_W - EDGE_W - PAD_X * 2 - FOLD_ROOM;
export const SO_R = 17;
export const WORD_PILL_H = 22;

// Gaps for layoutDebate (graphLayout.ts), sized for these cards. A card is
// measured as 80 tall plus its extra height, half above its centre and half
// below, so these are from an 80-tall card's centre.
export const CARD_SPACING = {
  claimSlot: CARD_W + 44,
  pillSlot: 150,
  claimToPill: 40 + 58,
  pillToClaim: 40 + 62,
  pillToPill: 70,
};
export const BASE_CARD_H = 80;

// ── Measuring text ────────────────────────────────────────────────────
let canvas: HTMLCanvasElement | null = null;
let family = "";
const widthCache = new Map<string, number>();
function fontFamily(): string {
  if (!family) {
    try {
      family = getComputedStyle(document.body).fontFamily || "sans-serif";
    } catch {
      family = "sans-serif";
    }
  }
  return family;
}
// Measured before the web font has loaded, every width is the fallback
// font's, and Inter is wider: text then ran past the card's edge. Cleared
// when the fonts arrive, so the next measure uses the real one.
export function forgetMeasures(): void {
  widthCache.clear();
}
// Width of `text` in px at `size` and `weight`. Without a DOM (tests) it
// guesses at 0.55em a character.
export function textWidth(text: string, size: number, weight: number): number {
  const key = `${weight}|${size}|${text}`;
  const hit = widthCache.get(key);
  if (hit !== undefined) return hit;
  let w = text.length * size * 0.55;
  try {
    canvas ??= document.createElement("canvas");
    const ctx = canvas.getContext("2d");
    if (ctx) {
      ctx.font = `${weight} ${size}px ${fontFamily()}`;
      w = ctx.measureText(text).width;
    }
  } catch {
    // no canvas: keep the guess
  }
  if (widthCache.size > 20000) widthCache.clear();
  widthCache.set(key, w);
  return w;
}

// Lines of `text` that fit `width` at this font. With `maxLines`, the last
// line ends in "…" when there was more.
export function wrapToWidth(text: string, width: number, size: number, weight: number, maxLines = Infinity): string[] {
  const words = text.split(/\s+/).filter(Boolean);
  const lines: string[] = [];
  let current = "";
  let i = 0;
  for (; i < words.length; i++) {
    const test = current ? `${current} ${words[i]}` : words[i];
    if (current && textWidth(test, size, weight) > width) {
      lines.push(current);
      current = words[i];
      if (lines.length === maxLines) break;
    } else {
      current = test;
    }
  }
  if (lines.length < maxLines && current) {
    lines.push(current);
    i = words.length;
  }
  if (i < words.length && lines.length > 0) {
    let last = lines[lines.length - 1];
    while (last.length > 1 && textWidth(`${last}…`, size, weight) > width) last = last.slice(0, -1);
    lines[lines.length - 1] = `${last.trimEnd()}…`;
  }
  return lines;
}

// ── What a card shows ─────────────────────────────────────────────────
export interface CardLook {
  lines: string[];       // the claim (or its short label), wrapped
  meta: string[];        // the bottom line(s), wrapped; the first starts with the dot
  height: number;
}
export function measureCard(text: string, metaText: string): CardLook {
  const lines = wrapToWidth(text, TEXT_W, TEXT_FONT, 600);
  // The dot and its gap come first on the bottom line.
  const meta = wrapToWidth(metaText, TEXT_W - 14, META_FONT, 400);
  const height = PAD_Y * 2 + lines.length * TEXT_LH + META_GAP + Math.max(1, meta.length) * META_LH;
  return { lines, meta, height };
}

// ── What a link's joint says ──────────────────────────────────────────
// A support's basis, in plain words. A step (a reason, or no basis named) is
// the round "so"; any other kind says what it is. Never the registry's own
// names (EVIDENTIAL, INFERENTIAL).
export function jointWord(basis: string): string {
  switch (basis) {
    case "":
    case "INFERENTIAL":
      return "so";
    case "EVIDENTIAL":
      return "evidence";
    case "AUTHORITY":
      return "on authority";
    case "DEFINITIONAL":
      return "by definition";
    case "NORMATIVE":
      return "value";
    case "AGREES":
      return "agrees";
    case "CONCEDES":
      return "concedes";
    case "SUBDEBATE":
      return "part";
    default:
      return basis.toLowerCase().replace(/_/g, " ");
  }
}
// A challenge's words on its dashed line: at a step, the step doesn't
// follow; at a claim, it challenges the claim.
export const STEP_WORDS = "doesn't follow";
export const CLAIM_CHALLENGE_WORDS = "challenges";
