import React, { useEffect, useLayoutEffect, useRef, useState, useCallback, useMemo } from "react";
import * as d3 from "d3";
import { BaseComponentProps } from "./TextComponent";
import handleEvent from "../../events/handleEvent";
import type { GraphNode, GraphEdge } from "./graphLayout";
import { layoutDebate, isChallengeEdge } from "./graphLayout";
import { focusOf, navigationFor, placeConnectionCards, lineKey, CONCEDES_LABEL } from "./connectionCards";
import type { CardTarget } from "./connectionCards";
import {
  treeFromEdges, firstView, foldedView, openClaim, foldClaim, openPath, pathTo, reachable, markerOf,
} from "./mapFolding";
import type { Opens } from "./mapFolding";
// OUTLINE TRIAL: the Debate tab as an outline (OutlineView.tsx).
import OutlineView, { outlineRows } from "./OutlineView";
// STATUS TRIAL: each claim's state as a dot and a word (ClaimState.tsx).
import { stateLook, stepNotes } from "./ClaimState";
// The map redesign (Roger, Dec 24): readable cards, one signal each, the step
// as a visible "so" (mapCards.ts).
import {
  CARD_W, EDGE_W, PAD_X, PAD_Y, TEXT_FONT, TEXT_LH, META_FONT, META_LH, META_GAP, TEXT_W, SO_R, WORD_PILL_H,
  CARD_SPACING, BASE_CARD_H, measureCard, wrapToWidth, textWidth, jointWord, STEP_WORDS, CLAIM_CHALLENGE_WORDS, forgetMeasures,
} from "./mapCards";
import type { CardLook } from "./mapCards";
const VIEW_STORAGE_KEY = "debate.mapViewTrial";

interface DebateGraphProps extends BaseComponentProps {
  component: BaseComponentProps["component"] & {
    nodes?: GraphNode[];
    edges?: GraphEdge[];
    selectedNodeId?: string;
    selectedEdgeId?: string;
  };
  onNodeClick?: (node: GraphNode) => void;
}

// The colour of a claim's status, for the side cards (connectionCards.ts):
// green true, red false, grey undetermined.
function statusColorOf(node: GraphNode): string {
  return node.status === "TRUE_CLAIM" ? "var(--settled)" :
    node.status === "FALSE_CLAIM" ? "var(--open)" :
    "var(--text-3)";
}

// What has become of one side's claims in a subdebate (SubdebateTally.h).
interface SubdebateSide {
  claims: number;
  defended: number;
  challenged: number;
  // Of those being challenged, how many have had no reply at all.
  unanswered?: number;
  conceded: number;
  untouched: number;
}


// ── The camera, remembered ────────────────────────────────────────────
//
// Every click re-renders the page from a fresh server tree, and a remount
// (a tab switch, Brief and back) starts the graph from scratch. The reader's
// pan and zoom are theirs, so they are kept here, outside React, per graph:
// keyed by the GRAPH component's id and the root claim's id, which together
// name one debate's map (claim ids are unique across debates).
//
// A stored camera is reused only while the set of claims drawn is the one it
// was taken over. When claims are added or removed the graph refits once, and
// that becomes the stored camera. A selection, a status change or a poll
// changes no node ids, so it never moves the camera.
type Camera = { nodeSet: string; transform: d3.ZoomTransform };
const cameras = new Map<string, Camera>();

// ── Fly-to ────────────────────────────────────────────────────────────
//
// Selecting a claim flies the camera to it. The claim the camera last went to
// is remembered per graph, beside the camera, so the server's echo of a click
// (the same selection, re-rendered) does not fly again, while a selection made
// elsewhere -- the Brief's "Open in debate", the text view -- does, including
// across a remount.
const flownTo = new Map<string, string>();
// What the reader has open on a debate's map, kept in their browser under this
// prefix and the debate's top claim. Addresses already opened this page load,
// so a re-render does not open again what the reader has since folded.
const OPEN_STORAGE_PREFIX = "debate.mapOpen.";
const focusOpened = new Set<string>();
// How far the drawing is shifted, per map, so a claim the reader opens or
// folds stays where it was while the rest re-flows around it.
const layoutOffsets = new Map<string, { dx: number; dy: number }>();
const REFLOW_MS = 380;
// Past this many claims a re-flow jumps instead of gliding.
const REFLOW_MAX_NODES = 220;
const FLY_MS = 450;
// The selected claim's connections as cards at the pane's edge: a switch of
// its own, apart from Focus. Off until the reader asks for it, so the first
// view is plain.
const CARDS_STORAGE_KEY = "debate.graphCards";
const readSideCards = (): boolean => {
  try {
    return localStorage.getItem(CARDS_STORAGE_KEY) === "on";
  } catch {
    return false;
  }
};
// Focus: selecting a claim flies the camera to it and dims what is not
// connected to it. On unless the reader turned it off; their browser keeps
// the choice.
const FLY_STORAGE_KEY = "debate.graphFly";
const readFlyMode = (): boolean => {
  try {
    return localStorage.getItem(FLY_STORAGE_KEY) !== "off";
  } catch {
    return true;
  }
};
// The key (what the edges, the "so" and the lines mean) is folded behind a
// button so it never covers the map; the reader opens it when they need it,
// and their browser remembers which way it was.
const KEY_STORAGE_KEY = "debate.graphKey";
const readKeyOpen = (): boolean => {
  try {
    return localStorage.getItem(KEY_STORAGE_KEY) === "open";
  } catch {
    return false;
  }
};
// Semantic zoom: zoomed far out, a card shows fewer, bigger words. The ⌸
// button turns it off, and the cards then just shrink.
const SEMANTIC_ZOOM_DEFAULT = true;
// On-screen scale a flight lands at, converted into the transform's units
// the same way the opening view converts MIN_READABLE_SCALE. 1 is above the
// "full" semantic-zoom tier (0.85), so the node shows its sentence, author and
// status rather than a counter-scaled two-line gist. Never zooms OUT: a reader
// already closer than this stays where they are.
const FLY_READABLE_SCALE = 1;
const easeOutCubic = (t: number) => 1 - Math.pow(1 - t, 3);

// The layout is computed at one fixed width, not the pane's. Positions then
// depend on the debate alone, so a pane that changes width (the chat folded
// or opened) keeps every claim where the camera expects it; the pane just
// shows more or less around it.
const LAYOUT_WIDTH = 800;


// Zoomed far out (Fit all on a big debate) a card can't be read at 14px, so
// it shows fewer words, bigger, and drops its bottom line. On open the map is
// always at the readable scale.
type DetailTier = "map" | "compact" | "full";

// Thresholds are in FINAL on-screen scale, so they mean the same thing
// regardless of viewBox size.
function tierForScale(scale: number): DetailTier {
  if (scale < 0.5) return "map";
  if (scale < 0.85) return "compact";
  return "full";
}
// ══════════════════════ END EXPERIMENT (constants) ════════════════════

// ── Component ─────────────────────────────────────────────────────────

const DebateGraph: React.FC<DebateGraphProps> = ({ component, className, style, onNodeClick }) => {
  const svgRef = useRef<SVGSVGElement>(null);
  const containerRef = useRef<HTMLDivElement>(null);
  const [dims, setDims] = useState({ width: 800, height: 600 });

  const [sideCards, setSideCards] = useState(readSideCards);
  const toggleSideCards = useCallback(() => {
    setSideCards((v) => {
      try {
        localStorage.setItem(CARDS_STORAGE_KEY, v ? "off" : "on");
      } catch {
        // storage blocked: the choice lasts for this page
      }
      return !v;
    });
  }, []);
  // Only the TIER is kept in state, not the raw scale: re-rendering 22 nodes
  // on every wheel tick would be wasteful, and nothing here cares about the
  // exact number -- only which of three bands it falls in.
  const [detailTier, setDetailTier] = useState<DetailTier>("full");
  // The scale itself is needed to counter-scale text. Quantised so a wheel
  // gesture re-renders a handful of times rather than on every tick.
  const [zoomScale, setZoomScale] = useState(1);
  const [semanticZoom, setSemanticZoom] = useState(SEMANTIC_ZOOM_DEFAULT);
  const [flyMode, setFlyMode] = useState(readFlyMode);
  const flyModeRef = useRef(flyMode);
  flyModeRef.current = flyMode;
  const toggleFlyMode = useCallback(() => {
    setFlyMode((v) => {
      try {
        localStorage.setItem(FLY_STORAGE_KEY, v ? "off" : "on");
      } catch {
        // storage blocked: the choice lasts for this page
      }
      return !v;
    });
  }, []);
  const [keyOpen, setKeyOpen] = useState(readKeyOpen);
  const toggleKey = useCallback(() => {
    setKeyOpen((v) => {
      try {
        localStorage.setItem(KEY_STORAGE_KEY, v ? "closed" : "open");
      } catch {
        // storage blocked: the choice lasts for this page
      }
      return !v;
    });
  }, []);
  const [selectedId, setSelectedId] = useState<string | null>(component.selectedNodeId || null);
  const selectedIdRef = useRef(selectedId);
  selectedIdRef.current = selectedId;
  // The server is the authority on what is selected. Local state exists only
  // so a click echoes before the round trip lands; without this sync a
  // selection made OUTSIDE the graph -- a claim clicked in the paragraph
  // tree -- left the graph believing the old pill was still selected, and
  // the claim's highlight suppressed along with it.
  useEffect(() => {
    setSelectedId(component.selectedNodeId || null);
  }, [component.selectedNodeId]);

  // ── Folding: the map opens folded, and the reader opens claims in place ──
  // (see mapFolding.ts). What opening a claim shows is the server's rule
  // (data-unfold), the one the focus Brief unfolds by. What is open is the
  // reader's own, kept in their browser per debate.
  const allNodes = component.nodes ?? [];
  const allEdges = component.edges ?? [];
  const attr = (name: string) => ((component as any).attributes || {})[name];
  const opens = useMemo<Opens>(() => {
    try {
      return JSON.parse(attr("data-unfold") || "{}");
    } catch {
      return {};
    }
  }, [component]);
  // Where the record runs one way (OneSided.h on the server, the Brief's
  // "Start here" list): each such part's card is marked, and the reply that
  // does the work inside it is picked out. Facts about the record, never a
  // verdict: the words come from the server.
  const oneSided = useMemo<Record<string, { state: "one" | "contested" | "last"; label: string; short: string; waiting: string; deciding: string }>>(() => {
    try {
      return JSON.parse(attr("data-onesided") || "{}");
    } catch {
      return {};
    }
  }, [component]);
  // The simple layout (data-simple, a trial on the server's say): each card
  // shows a short label written for it, who said it, and for the top of a part
  // its state word and size as printed; the lines lose their basis labels, and
  // the map's switches sit behind one Options control.
  const simpleMap = useMemo<{ labels: Record<string, string>; parts: Record<string, { state: string; size: string }>; states: Record<string, string> } | null>(() => {
    try {
      const raw = attr("data-simple");
      if (!raw) return null;
      const parsed = JSON.parse(raw);
      return { labels: parsed.labels ?? {}, parts: parsed.parts ?? {}, states: parsed.states ?? {} };
    } catch {
      return null;
    }
  }, [component]);
  // STATUS TRIAL: challenges aimed at a step, said on both cards.
  const steps = useMemo(() => stepNotes(allEdges), [component]);
  const [optionsOpen, setOptionsOpen] = useState(false);
  // OUTLINE TRIAL: where the simple layout is on, the Debate tab can show an
  // outline; "View: Outline | Map" flips it, and the reader's pick is kept.
  const [outlinePicked, setOutlinePicked] = useState<boolean>(() => {
    try {
      // The map first (Roger, Dec 25); the outline once the reader picks it.
      return localStorage.getItem(VIEW_STORAGE_KEY) === "outline";
    } catch {
      return false;
    }
  });
  const pickOutline = useCallback((on: boolean) => {
    setOutlinePicked(on);
    setOptionsOpen(false);
    try {
      localStorage.setItem(VIEW_STORAGE_KEY, on ? "outline" : "map");
    } catch {
      // storage blocked: the pick lasts for this page
    }
  }, []);
  const outlineShowing = !!simpleMap && outlinePicked;
  const controlsRef = useRef<HTMLDivElement>(null);
  const [controlsHeight, setControlsHeight] = useState(36);
  const keyReplyOf = useMemo(() => {
    const out: Record<string, string> = {};
    for (const [part, p] of Object.entries(oneSided)) {
      if (p.state === "one" && p.deciding) out[p.deciding] = part;
    }
    return out;
  }, [oneSided]);
  // A /debate/N/claim/M address: the path down to the claim, opened on arrival.
  const focusPath = useMemo<string[]>(() => {
    try {
      const f = JSON.parse(attr("data-focus") || "null");
      return f && Array.isArray(f.path) ? f.path.map(String) : [];
    } catch {
      return [];
    }
  }, [component]);
  const mapTree = useMemo(() => treeFromEdges(allEdges), [component]);
  const fullRootId = (allNodes.find((n) => n.isRoot) ?? allNodes[0])?.id ?? "";
  const rootIsTopic = useMemo(() => {
    try {
      return !!JSON.parse(attr("data-subdebates") || "{}")[fullRootId];
    } catch {
      return false;
    }
  }, [component, fullRootId]);
  const openKey = `${OPEN_STORAGE_PREFIX}${fullRootId}`;
  const [shownRaw, setShownRaw] = useState<Set<string> | null>(null);
  // Read once per debate: what this reader had open, else the first view.
  useEffect(() => {
    if (!fullRootId) return;
    let stored: string[] | null = null;
    try {
      const raw = localStorage.getItem(openKey);
      stored = raw ? JSON.parse(raw) : null;
    } catch {
      stored = null;
    }
    setShownRaw(Array.isArray(stored) ? new Set(stored.map(String)) : firstView(mapTree, opens, fullRootId, rootIsTopic));
    // Only when the debate changes; the claims within it follow below.
  }, [fullRootId]);
  const shown = useMemo(
    () => reachable(shownRaw ?? firstView(mapTree, opens, fullRootId, rootIsTopic), mapTree, fullRootId),
    [shownRaw, mapTree, opens, fullRootId, rootIsTopic]
  );
  // Set by the reader's own opening and folding: the camera stays put, and the
  // claim they pressed holds still while the rest re-flows around it.
  const anchorRef = useRef<string | null>(null);
  const keepCameraRef = useRef(false);
  const changeShown = useCallback(
    (next: Set<string>, anchor: string | null, keepCamera = true) => {
      anchorRef.current = anchor;
      keepCameraRef.current = keepCamera;
      setShownRaw(next);
      try {
        localStorage.setItem(openKey, JSON.stringify([...next]));
      } catch {
        // storage blocked: what is open lasts for this page
      }
    },
    [openKey]
  );
  // Arriving on a claim's address opens the way down to it, once per arrival.
  useEffect(() => {
    if (!shownRaw || focusPath.length === 0) return;
    const key = `${fullRootId}:${focusPath.join(",")}`;
    if (focusOpened.has(key)) return;
    focusOpened.add(key);
    changeShown(openPath(shown, mapTree, opens, focusPath), null, false);
  }, [shownRaw, focusPath.join(","), fullRootId]);
  // A claim selected elsewhere (the text view, the chat, the Brief) that is
  // folded away: open the way down to it, so the map can show it. Once per
  // selection: a reader who then folds it away on purpose keeps it folded.
  const revealedForRef = useRef<string | null>(null);
  useEffect(() => {
    const sel = component.selectedNodeId;
    if (!shownRaw || !sel || revealedForRef.current === sel) return;
    revealedForRef.current = sel;
    if (shown.has(sel) || !mapTree.parentOf.has(sel)) return;
    const path = pathTo(mapTree, sel);
    if (path[0] !== fullRootId) return;
    changeShown(openPath(shown, mapTree, opens, path.slice(0, -1)), null);
  }, [component.selectedNodeId, shownRaw]);
  const openOrFold = useCallback(
    (id: string, fold: boolean) =>
      changeShown(fold ? foldClaim(shown, mapTree, id) : openClaim(shown, mapTree, opens, id), id),
    [shown, mapTree, opens, changeShown]
  );
  const openEverything = useCallback(
    () => {
      const sel = selectedIdRef.current;
      changeShown(new Set(allNodes.map((n) => n.id)), sel && shown.has(sel) ? sel : fullRootId);
    },
    [allNodes, shown, fullRootId, changeShown]
  );
  // Back to the first view, fitted afresh: the reader may be far down a branch
  // that is about to fold away.
  const foldEverything = useCallback(
    () => changeShown(foldedView(mapTree, opens, fullRootId, rootIsTopic), null, false),
    [mapTree, opens, fullRootId, rootIsTopic, changeShown]
  );
  const everythingOpen = allNodes.every((n) => shown.has(n.id));
  // Each shown claim's marker: how much is folded under it, or that it is open.
  const markers = useMemo(() => {
    const out = new Map<string, { hidden: number; open: boolean }>();
    for (const id of shown) {
      const m = markerOf(shown, mapTree, id);
      if (m) out.set(id, m);
    }
    return out;
  }, [shown, mapTree]);
  // OUTLINE TRIAL: the shown claims as outline lines, and every claim by id.
  const outlineLines = useMemo(
    () => (outlineShowing ? outlineRows(shown, mapTree, fullRootId, allEdges) : []),
    [outlineShowing, shown, mapTree, fullRootId, component]
  );
  const allNodeById = useMemo(() => new Map(allNodes.map((n) => [n.id, n] as const)), [component]);
  useLayoutEffect(() => {
    const h = controlsRef.current?.offsetHeight;
    if (h && h !== controlsHeight) setControlsHeight(h);
  });
  const { nodes, edges } = useMemo(
    () => ({
      nodes: allNodes.filter((n) => shown.has(n.id)),
      edges: allEdges.filter((e) => shown.has(e.source) && shown.has(e.target)),
    }),
    [component, shown]
  );
  // An argument undercut for the viewer stays marked when its challenger is
  // folded away: folding never changes what the map says is true.
  const undercutKeys = useMemo(() => {
    const out = new Set<string>();
    const status = new Map(allNodes.map((n) => [n.id, n.status] as const));
    for (const e of allEdges) {
      if (e.targetRelationId && e.targetRelationId > 0 && isChallengeEdge(e.type) && status.get(e.source) === "TRUE_CLAIM") {
        out.add(`r${e.targetRelationId}`);
      }
    }
    return out;
  }, [component]);

  // The links someone says don't follow: their "so" turns amber, folded or not.
  const stepChallenged = useMemo(() => {
    const out = new Set<string>();
    for (const e of allEdges) {
      if (e.targetRelationId && e.targetRelationId > 0 && isChallengeEdge(e.type)) out.add(`r${e.targetRelationId}`);
    }
    return out;
  }, [component]);

  // Claims given up by their author (a CONCEDE move): claim id -> who.
  const concededBy = useMemo<Record<string, string>>(() => {
    try {
      return JSON.parse(((component as any).attributes || {})["data-conceded"] || "{}");
    } catch {
      return {};
    }
  }, [component]);
  // A 1v1 match: the reader's own moves not sent yet (data-pending, set only
  // by a match), drawn with a dashed border and "Not sent yet".
  const pendingIds = useMemo<Set<string>>(() => {
    try {
      return new Set<string>(JSON.parse(((component as any).attributes || {})["data-pending"] || "[]"));
    } catch {
      return new Set<string>();
    }
  }, [component]);

  // What each group shows in place of an author and a status.
  const subdebates = useMemo<Record<string, [string, string]>>(() => {
    try {
      return JSON.parse(((component as any).attributes || {})["data-subdebates"] || "{}");
    } catch {
      return {};
    }
  }, [component]);

  // How each subdebate is going, for its box and its card.
  const subdebateScores = useMemo<Record<string, {
    summary: string; label: string;
    // Who has won, against the topic: 1 for, -1 against, 0 nobody (only a concession wins).
    lead?: number; leadWords?: string; won?: boolean; group?: number;
    for: SubdebateSide; against: SubdebateSide;
  }>>(() => {
    try {
      return JSON.parse(((component as any).attributes || {})["data-subdebate-scores"] || "{}");
    } catch {
      return {};
    }
  }, [component]);
  // Where each group's subdebates stand, for the group's pill: won by a
  // concession (for or against the topic), agreed by both camps, still open,
  // or never challenged.
  const isAgreed = (words?: string) => (words ?? "").startsWith("Agreed by both sides");
  const groupLeads = useMemo(() => {
    const out: Record<string, { for: number; against: number; agreed: number; open: number; untouched: number }> = {};
    for (const s of Object.values(subdebateScores)) {
      if (!s.group) continue;
      const g = (out[String(s.group)] ??= { for: 0, against: 0, agreed: 0, open: 0, untouched: 0 });
      if (s.won && (s.lead ?? 0) > 0) g.for++;
      else if (s.won && (s.lead ?? 0) < 0) g.against++;
      else if (isAgreed(s.leadWords)) g.agreed++;
      else if (s.leadWords === "Not challenged") g.untouched++;
      else g.open++;
    }
    return out;
  }, [subdebateScores]);
  // The group pill's parts, in reading order, each with its colour.
  const groupParts = (g: { for: number; against: number; agreed: number; open: number; untouched: number }) => {
    const parts: { text: string; color?: string }[] = [];
    if (g.for > 0) parts.push({ text: `${g.for} won for`, color: "var(--accent-hover)" });
    if (g.against > 0) parts.push({ text: `${g.against} won against`, color: "var(--challenge)" });
    if (g.agreed > 0) parts.push({ text: `${g.agreed} agreed by both sides`, color: "var(--settled)" });
    if (g.open > 0) parts.push({ text: `${g.open} open` });
    if (g.untouched > 0) parts.push({ text: `${g.untouched} not challenged` });
    return parts;
  };
  // A card's line on a small map, where the full one would wrap: for–against.
  const shortScore = (id: string) => {
    const s = subdebateScores[id];
    if (!s) return undefined;
    const sum = (k: keyof SubdebateSide) => (s.for[k] ?? 0) + (s.against[k] ?? 0);
    if (sum("defended") + sum("challenged") + sum("conceded") === 0) return isAgreed(s.leadWords) ? s.leadWords : s.summary;
    const pair = (k: keyof SubdebateSide) => `${s.for[k] ?? 0}–${s.against[k] ?? 0}`;
    // Its state comes first and stands in for the defended pair, to keep one line.
    if (s.leadWords) {
      return `${s.leadWords} · Chal ${pair("challenged")}` +
        (sum("unanswered") > 0 ? `, no reply ${pair("unanswered")}` : "") +
        (sum("conceded") > 0 ? `, Con ${pair("conceded")}` : "");
    }
    return `Def ${pair("defended")}, Chal ${pair("challenged")}` +
      (sum("unanswered") > 0 ? `, no reply ${pair("unanswered")}` : "") +
      (sum("conceded") > 0 ? `, Con ${pair("conceded")}` : "");
  };

  // ── Each claim's state word: the card's edge, dot and word ──
  // The simple layout's own words first (a part's top keeps its part's word),
  // then every map's (data-states).
  const dataStates = useMemo<Record<string, string>>(() => {
    try {
      return JSON.parse(attr("data-states") || "{}");
    } catch {
      return {};
    }
  }, [component]);
  const stateOf = (id: string) => simpleMap?.states[id] ?? dataStates[id] ?? "Not challenged";
  // Its look: the colour of the edge and dot, and the bottom line's words.
  const edgeColorOf = (node: GraphNode) =>
    concededBy[node.id] ? "var(--concede)" : stateLook(stateOf(node.id)).color;
  const metaOf = (node: GraphNode): string => {
    const sub = subdebates[node.id];
    if (sub) return [sub[0], sub[1]].filter(Boolean).join(" · ");
    const word = pendingIds.has(node.id) ? "Not sent yet"
      : concededBy[node.id] ? `Conceded by ${concededBy[node.id]}` : stateOf(node.id);
    const name = node.creatorUsername || `#${node.id}`;
    // One signal: the state word. A subdebate's scoreboard stays in the Brief
    // and the side cards, not on its card.
    const size = simpleMap?.parts[node.id]?.size;
    return [word, node.type === "concession" ? `Concession by ${name}` : name, size].filter(Boolean).join(" · ");
  };
  const textOf = (node: GraphNode) => simpleMap?.labels[node.id] ?? node.text;
  // Every card, measured: its wrapped text and bottom line, and its height.
  // Bumped when web fonts finish loading, so cards are measured again in the
  // font they are drawn in.
  const [fontsTick, setFontsTick] = useState(0);
  useEffect(() => {
    const fonts = (document as any).fonts;
    if (!fonts) return;
    const again = () => { forgetMeasures(); setFontsTick((t) => t + 1); };
    fonts.ready?.then(again);
    fonts.addEventListener?.("loadingdone", again);
    return () => fonts.removeEventListener?.("loadingdone", again);
  }, []);
  const cardLooks = useMemo<Map<string, CardLook>>(
    () => new Map(allNodes.map((n) => [n.id, measureCard(textOf(n), metaOf(n))] as const)),
    [component, simpleMap, dataStates, concededBy, pendingIds, subdebates, fontsTick]
  );
  // The one small tag a card may carry. The main claim says so; a part where
  // the record runs one way says "Start here" with its state (OneSided.h,
  // the Brief's list); the reply that does the work in one says "Key reply".
  const tagOf = (node: GraphNode): { words: string; strong: boolean } | null => {
    const part = oneSided[node.id];
    if (part?.state === "one" && !concededBy[node.id]) {
      return { words: `Start here · ${part.short || part.label}`, strong: true };
    }
    if (node.isRoot) return { words: "Main claim", strong: true };
    if (keyReplyOf[node.id]) return { words: "Key reply", strong: false };
    return null;
  };

  // ── Track container size for responsive SVG ───────────────────────
  useEffect(() => {
    const el = containerRef.current;
    if (!el) return;

    const ro = new ResizeObserver((entries) => {
      for (const entry of entries) {
        const { width, height } = entry.contentRect;
        if (width > 0 && height > 0) {
          const next = { width: Math.round(width), height: Math.round(height) };
          // Same size, same object: no re-render, nothing downstream re-runs.
          setDims((prev) => (prev.width === next.width && prev.height === next.height ? prev : next));
        }
      }
    });
    ro.observe(el);
    return () => ro.disconnect();
  }, []);

  // ── Layout: claims and relations together (see layoutDebate) ──────
  const laidOut = useMemo(() => layoutDebate(
    nodes, edges, LAYOUT_WIDTH,
    (id) => (cardLooks.get(id)?.height ?? BASE_CARD_H) - BASE_CARD_H,
    CARD_SPACING
  ), [nodes, edges, cardLooks]);
  const layoutKey = `${component.id ?? "graph"}:${fullRootId}`;

  // ── Re-flow: opening or folding glides the claims to their new places ──
  // The drawing is shifted so the claim pressed stays put (layoutOffsets), and
  // for a moment each claim is drawn between where it was and where it goes.
  // A claim just opened starts from the claim above it.
  const drawnRef = useRef<Map<string, { x: number; y: number }>>(new Map());
  const reflowRef = useRef<{ from: Map<string, { x: number; y: number }>; raf: number } | null>(null);
  const [reflowT, setReflowT] = useState(1);
  const target = useMemo(() => {
    const prevDrawn = drawnRef.current;
    let offset = layoutOffsets.get(layoutKey) ?? { dx: 0, dy: 0 };
    const anchor = anchorRef.current;
    const rawAnchor = anchor ? laidOut.positionedNodes.find((n) => n.id === anchor) : undefined;
    const was = anchor ? prevDrawn.get(anchor) : undefined;
    if (rawAnchor && was) {
      offset = { dx: was.x - (rawAnchor.x ?? 0), dy: was.y - (rawAnchor.y ?? 0) };
      layoutOffsets.set(layoutKey, offset);
    }
    const { dx, dy } = offset;
    const positionedNodes = laidOut.positionedNodes.map((n) => ({ ...n, x: (n.x ?? 0) + dx, y: (n.y ?? 0) + dy }));
    const byId = new Map(positionedNodes.map((n) => [n.id, n] as const));
    const relationGroups = laidOut.relationGroups.map((g) => ({
      ...g,
      x: g.x + dx, y: g.y + dy, tx: g.tx + dx, ty: g.ty + dy,
      sources: g.sources.map((src) => byId.get(src.id) ?? src),
      undercutForViewer: g.undercutForViewer || undercutKeys.has(g.key),
    }));
    return { positionedNodes, relationGroups };
  }, [laidOut, layoutKey, undercutKeys]);
  // Start a glide when the reader's own open or fold changed the claims.
  useLayoutEffect(() => {
    const anchor = anchorRef.current;
    anchorRef.current = null;
    if (reflowRef.current) cancelAnimationFrame(reflowRef.current.raf);
    reflowRef.current = null;
    const from = new Map(drawnRef.current);
    if (
      !anchor ||
      from.size === 0 ||
      target.positionedNodes.length > REFLOW_MAX_NODES ||
      document.visibilityState === "hidden"
    ) {
      setReflowT(1);
      return;
    }
    const t0 = performance.now();
    const step = (now: number) => {
      const t = Math.min(1, Math.max(0, (now - t0) / REFLOW_MS));
      setReflowT(t);
      if (t < 1 && reflowRef.current) reflowRef.current.raf = requestAnimationFrame(step);
      else reflowRef.current = null;
    };
    reflowRef.current = { from, raf: requestAnimationFrame(step) };
    setReflowT(0);
  }, [target]);
  useEffect(() => () => {
    if (reflowRef.current) cancelAnimationFrame(reflowRef.current.raf);
  }, []);
  const { positionedNodes, relationGroups } = useMemo(() => {
    const glide = reflowRef.current;
    if (!glide || reflowT >= 1) return target;
    const e = easeOutCubic(reflowT);
    // Where a claim starts: where it was drawn, else where the nearest claim
    // above it was.
    const startOf = (id: string): { x: number; y: number } | undefined => {
      for (let cur: string | undefined = id, guard = 0; cur !== undefined && guard < 64; cur = mapTree.parentOf.get(cur), guard++) {
        const at = glide.from.get(cur);
        if (at) return at;
      }
      return undefined;
    };
    const lerp = (a: number, b: number) => a + (b - a) * e;
    const positionedNodes = target.positionedNodes.map((n) => {
      const s = startOf(n.id);
      return s ? { ...n, x: lerp(s.x, n.x ?? 0), y: lerp(s.y, n.y ?? 0) } : n;
    });
    const byId = new Map(positionedNodes.map((n) => [n.id, n] as const));
    const pillAt = new Map<string, { x: number; y: number }>();
    for (const g of target.relationGroups) {
      const s = glide.from.get(g.key) ?? startOf(g.targetId);
      pillAt.set(g.key, s ? { x: lerp(s.x, g.x), y: lerp(s.y, g.y) } : { x: g.x, y: g.y });
    }
    const relationGroups = target.relationGroups.map((g) => {
      const at = pillAt.get(g.key)!;
      const endNode = byId.get(g.targetId);
      const end = (g.targetRelationKey && pillAt.get(g.targetRelationKey)) ||
        (endNode ? { x: endNode.x ?? g.tx, y: endNode.y ?? g.ty } : { x: g.tx, y: g.ty });
      return { ...g, x: at.x, y: at.y, tx: end.x, ty: end.y, sources: g.sources.map((src) => byId.get(src.id) ?? src) };
    });
    return { positionedNodes, relationGroups };
  }, [target, reflowT, mapTree]);
  // Where everything is drawn now, for the next glide to start from.
  useLayoutEffect(() => {
    const m = new Map<string, { x: number; y: number }>();
    for (const n of positionedNodes) m.set(n.id, { x: n.x ?? 0, y: n.y ?? 0 });
    for (const g of relationGroups) m.set(g.key, { x: g.x, y: g.y });
    drawnRef.current = m;
  });

  // Which camera this is, and the set of claims it was taken over.
  const rootClaimId = (nodes.find((n) => n.isRoot) ?? nodes[0])?.id ?? "";
  const cameraKey = `${component.id ?? "graph"}:${rootClaimId}`;
  const nodeSet = useMemo(
    () => positionedNodes.map((n) => n.id).sort().join(","),
    [positionedNodes]
  );
  // Read by the zoom handler, which is attached once.
  const cameraKeyRef = useRef(cameraKey);
  const nodeSetRef = useRef(nodeSet);
  const hasGraph = nodes.length > 0 || edges.length > 0;

  // ── Zoom & pan ────────────────────────────────────────────────────
  //
  // The behaviour is kept in a ref so every caller drives the SAME one.
  // Previously the fit and reset buttons each constructed a throwaway
  // d3.zoom() and called .transform on it, which moves the picture but leaves
  // the ATTACHED behaviour still holding the old transform -- so the next drag
  // or wheel snapped back to wherever the graph used to be.
  const zoomRef = useRef<d3.ZoomBehavior<SVGSVGElement, unknown> | null>(null);
  // The flight in progress: its frame and where it lands. While one runs,
  // each frame's "end" stores the LANDING transform, so a remount mid-flight
  // comes back where the flight was going rather than halfway there.
  const flightRef = useRef<{ raf: number; target: d3.ZoomTransform } | null>(null);
  // Repositions the connection cards against the live camera. Called on every
  // zoom event (so every flight frame too) and after every render.
  const drawCardsRef = useRef<() => void>(() => {});

  const cancelFlight = useCallback(() => {
    if (flightRef.current) cancelAnimationFrame(flightRef.current.raf);
    flightRef.current = null;
  }, []);
  useEffect(() => cancelFlight, [cancelFlight]);

  useEffect(() => {
    const svg = d3.select(svgRef.current);
    if (!svg.node()) return;

    const zoom = d3
      .zoom<SVGSVGElement, unknown>()
      // The floor used to be 0.2, which is not far enough out to fit a real
      // debate: a 22-claim tree spans ~2600px in a ~460px pane and needs about
      // 0.15. Fit-to-view computed a scale the zoom behaviour then refused to
      // hold, so the graph sprang back on the next interaction.
      .scaleExtent([0.02, 3])
      // The reader's own drag or wheel takes the camera back from a flight.
      .on("start", (event: { sourceEvent?: Event | null }) => {
        if (event.sourceEvent) cancelFlight();
      })
      .on("zoom", (event) => {
        svg.select("g.graph-root").attr("transform", event.transform.toString());
        drawCardsRef.current();
        // ═══ EXPERIMENT: SEMANTIC ZOOM ─ report the tier, not the scale ═══
        // Multiplied by the viewBox-to-css ratio so the thresholds are in real
        // on-screen scale rather than viewBox units.
        const el = svgRef.current;
        const vb = el?.viewBox?.baseVal;
        const ratio = vb && vb.width ? el!.getBoundingClientRect().width / vb.width : 1;
        const effective = event.transform.k * ratio;
        const next = tierForScale(effective);
        setDetailTier((prev) => (prev === next ? prev : next));
        // 2% steps. Quantising at all is what keeps a drag from re-rendering
        // every node on every frame; quantising COARSELY, though, is a lie at
        // low zoom -- 5% steps rounded 0.118 down to 0.10, a 15% error, which
        // was enough to push a legible label under the drop threshold.
        const quantised = Math.round(effective * 50) / 50;
        setZoomScale((prev) => (prev === quantised ? prev : quantised));
        // ═══ END EXPERIMENT ═══
      })
      // Every pan or zoom that finishes -- the reader's, or the Fit and
      // Reset buttons' -- is the camera to come back to.
      .on("end", (event: { transform: d3.ZoomTransform }) => {
        if (!nodeSetRef.current) return;
        const transform = flightRef.current ? flightRef.current.target : event.transform;
        cameras.set(cameraKeyRef.current, { nodeSet: nodeSetRef.current, transform });
      });

    zoomRef.current = zoom;
    svg.call(zoom);
    // Attached once the svg exists: a graph that first arrives empty has none.
  }, [hasGraph]);

  // Fit the whole graph into the pane. Shared by the button and the auto-fit
  // below so there is one definition of "fitted".
  // Opening view: always readable (Roger, Dec 24). The map opens at the scale
  // where a card's text is its real 14px, with the main claim at the top
  // middle of the pane. A debate bigger than the pane scrolls; Fit all zooms
  // out to show the whole shape.
  const openReadable = useCallback(() => {
    const svg = d3.select(svgRef.current);
    const zoom = zoomRef.current;
    if (!svg.node() || !zoom) return;
    const el = svgRef.current;
    const vb = el?.viewBox?.baseVal;
    const ratio = vb && vb.width ? el!.getBoundingClientRect().width / vb.width : 1;
    const scale = ratio > 0 ? 1 / ratio : 1;
    const root = positionedNodes.find((n) => n.isRoot) ?? positionedNodes[0];
    if (!root) return;
    const rootTop = (root.y ?? 0) - (cardLooks.get(root.id)?.height ?? BASE_CARD_H) / 2;
    const tx = dims.width / 2 - (root.x ?? 0) * scale;
    // Under the controls' buttons (not an open Options menu), with room for
    // the main claim's tag.
    const bar = controlsRef.current;
    const barTop = bar?.getBoundingClientRect().top ?? 0;
    const buttonsBottom = bar
      ? Math.max(0, ...[...bar.children]
        .filter((c) => !(c as HTMLElement).hasAttribute("data-map-options-menu"))
        .map((c) => c.getBoundingClientRect().bottom - barTop))
      : controlsHeight;
    const ty = buttonsBottom + 40 - rootTop * scale;
    zoom.transform(svg, d3.zoomIdentity.translate(tx, ty).scale(scale));
  }, [dims.width, dims.height, positionedNodes, cardLooks, controlsHeight]);

  // Reset zoom: back to the opening view, readable with the main claim at
  // the top middle.
  const resetZoom = useCallback(() => {
    cancelFlight();
    openReadable();
  }, [cancelFlight, openReadable]);

  const fitToView = useCallback((duration = 400) => {
    const svg = d3.select(svgRef.current);
    const zoom = zoomRef.current;
    const rootNode = svg.select<SVGGElement>("g.graph-root").node();
    if (!svg.node() || !zoom || !rootNode) return;
    cancelFlight();

    // Measure in the SVG's own coordinate space. The element is rendered
    // responsively -- its viewBox is dims.width x dims.height regardless of how
    // many CSS pixels it occupies -- so the fit must be computed against the
    // viewBox, not against getBoundingClientRect.
    const bounds = rootNode.getBBox();
    if (!bounds.width || !bounds.height) return;

    const padding = 40;
    const scale = Math.min(
      (dims.width - padding * 2) / bounds.width,
      (dims.height - controlsHeight - 16 - padding * 2) / bounds.height,
      1 // never zoom IN past the cards' real size
    );
    const tx = dims.width / 2 - (bounds.x + bounds.width / 2) * scale;
    // Under the controls, then centred in what is left.
    const top = controlsHeight + 16;
    const ty = top + (dims.height - top) / 2 - (bounds.y + bounds.height / 2) * scale;
    const target = d3.zoomIdentity.translate(tx, ty).scale(scale);

    // Applied directly rather than through a transition.
    // svg.transition().call(zoom.transform, …) silently did nothing here, so
    // both buttons appeared dead. A transform that lands is worth more than one
    // that animates, and this is also what makes the auto-fit below safe to run
    // during the first paint.
    if (duration > 0) {
      svg.transition().duration(duration).call(zoom.transform, target);
    }
    zoom.transform(svg, target);
  }, [dims.width, dims.height, cancelFlight, controlsHeight]);

  // ── Fly to a claim ────────────────────────────────────────────────
  //
  // Animated by hand, one zoom.transform per frame, rather than through a d3
  // transition (see fitToView on those). Each frame is a real zoom event, so
  // the semantic-zoom tier and the off-screen cards follow the flight. The
  // centre and the scale are eased separately, so the claim travels in a
  // straight line to the middle of the pane while the zoom settles.
  const nodeById = useMemo(
    () => new Map(positionedNodes.map((n) => [n.id, n] as const)),
    [positionedNodes]
  );
  // A pill (relation) is a place on the map too: it can be selected, flown
  // to and have its connections lit, exactly like a claim.
  const groupByKey = useMemo(
    () => new Map(relationGroups.map((g) => [g.key, g] as const)),
    [relationGroups]
  );
  const positionOf = useCallback(
    (id: string): { x: number; y: number } | undefined => {
      const n = nodeById.get(id);
      if (n) return { x: n.x ?? 0, y: n.y ?? 0 };
      const g = groupByKey.get(id);
      return g ? { x: g.x, y: g.y } : undefined;
    },
    [nodeById, groupByKey]
  );
  const flyTo = useCallback(
    (id: string) => {
      const el = svgRef.current;
      const zoom = zoomRef.current;
      const node = positionOf(id);
      if (!el || !zoom || !node || !flyModeRef.current) return;
      const svg = d3.select(el);
      cancelFlight();
      svg.interrupt(); // a Fit or Reset transition still running would fight it

      const vb = el.viewBox?.baseVal;
      const ratio = vb && vb.width ? el.getBoundingClientRect().width / vb.width : 1;
      const readable = ratio > 0 ? FLY_READABLE_SCALE / ratio : FLY_READABLE_SCALE;
      const from = d3.zoomTransform(el);
      const k0 = from.k;
      const k1 = Math.min(3, Math.max(k0, readable));
      const w = dims.width, h = dims.height;
      const [c0x, c0y] = from.invert([w / 2, h / 2]);
      const c1x = node.x ?? 0, c1y = node.y ?? 0;
      const at = (cx: number, cy: number, k: number) =>
        d3.zoomIdentity.translate(w / 2 - cx * k, h / 2 - cy * k).scale(k);
      const target = at(c1x, c1y, k1);

      // A hidden page gets (almost) no animation frames; nobody would see the
      // flight anyway, so land at once instead of hanging halfway.
      if (document.visibilityState === "hidden") {
        zoom.transform(svg, target);
        return;
      }

      const t0 = performance.now();
      const step = (now: number) => {
        // A frame's timestamp can predate t0 (it is the frame's start).
        const t = Math.min(1, Math.max(0, (now - t0) / FLY_MS));
        const e = easeOutCubic(t);
        if (t >= 1) {
          // Cleared first, so this last frame's "end" stores the camera as-is.
          flightRef.current = null;
          zoom.transform(svg, target);
          if (nodeSetRef.current) {
            cameras.set(cameraKeyRef.current, { nodeSet: nodeSetRef.current, transform: target });
          }
          return;
        }
        flightRef.current = { raf: requestAnimationFrame(step), target };
        zoom.transform(
          svg,
          at(c0x + (c1x - c0x) * e, c0y + (c1y - c0y) * e, k0 + (k1 - k0) * e)
        );
      };
      flightRef.current = { raf: requestAnimationFrame(step), target };
      // Stored up front, for the same reason the frames store the target.
      if (nodeSetRef.current) {
        cameras.set(cameraKeyRef.current, { nodeSet: nodeSetRef.current, transform: target });
      }
    },
    [positionOf, dims.width, dims.height, cancelFlight]
  );
  const flyToRef = useRef(flyTo);
  flyToRef.current = flyTo;

  // ═══ EXPERIMENT: SEMANTIC ZOOM ─ resize also changes effective scale ═══
  // The tier and the counter-scale depend on zoom x (css width / viewBox
  // width). A pane resize moves that ratio WITHOUT firing a zoom event, so the
  // stored scale silently goes stale and the text is sized for the old pane --
  // which is how a label ended up rendered at 60px. Recomputed here whenever
  // the measured size changes.
  useEffect(() => {
    const el = svgRef.current;
    if (!el) return;
    const vb = el.viewBox?.baseVal;
    const ratio = vb && vb.width ? el.getBoundingClientRect().width / vb.width : 1;
    const effective = d3.zoomTransform(el).k * ratio;
    if (!effective || !isFinite(effective)) return;
    const next = tierForScale(effective);
    setDetailTier((prev) => (prev === next ? prev : next));
    const quantised = Math.round(effective * 50) / 50;
    setZoomScale((prev) => (prev === quantised ? prev : quantised));
  }, [dims.width, dims.height]);
  // ═══ END EXPERIMENT ═══

  // Held in a ref so the retry loop below can call the latest fitToView without
  // taking it as a dependency -- see the note on the effect's dep list.
  const fitToViewRef = useRef(fitToView);
  fitToViewRef.current = fitToView;
  const openReadableRef = useRef(openReadable);
  openReadableRef.current = openReadable;

  // Auto-fit when the graph's SHAPE changes -- on first render, and whenever
  // claims are added or removed.
  //
  // Without this the graph opens at 1:1 with the root at top-centre, so a real
  // debate is mostly off-screen and the only clue is a scrollbar-less blank
  // pane. Fit-to-view already existed as a button, but a view you must repair
  // before you can read it should not need a button.
  //
  // Keyed on the SET of node ids (and which debate), not the array, so
  // ordinary re-renders -- a status change, a selection, the poll while an AI
  // job runs -- leave the viewer's own pan and zoom alone. And when the graph
  // is mounted again over the same claims, the camera the reader left is put
  // back instead of a fresh fit (see `cameras`).
  useLayoutEffect(() => {
    if (!nodeSet) return;
    // Not until the pane has its measured size: the first render's 800x600
    // placeholder would open the map at the wrong scale and off centre.
    const pane = containerRef.current;
    if (!pane || Math.abs(pane.clientWidth - dims.width) > 1 || Math.abs(pane.clientHeight - dims.height) > 1) return;
    cameraKeyRef.current = cameraKey;
    const keepCamera = keepCameraRef.current;
    keepCameraRef.current = false;
    // The reader opened or folded a claim: the camera stays where it is (the
    // claim they pressed holds still), and becomes the camera for these claims.
    if (keepCamera && nodeSetRef.current && svgRef.current) {
      nodeSetRef.current = nodeSet;
      cameras.set(cameraKey, { nodeSet, transform: d3.zoomTransform(svgRef.current) });
      return;
    }
    nodeSetRef.current = nodeSet;
    cancelFlight();

    const stored = cameras.get(cameraKey);
    if (stored && stored.nodeSet === nodeSet) {
      const svg = d3.select(svgRef.current);
      const zoom = zoomRef.current;
      if (svg.node() && zoom) {
        // Fires the zoom handler, so the semantic-zoom tier follows.
        zoom.transform(svg, stored.transform);
        return;
      }
    }

    // New claims, or none remembered: fit once. The zoom's "end" stores it.
    //
    // Fit synchronously first. useLayoutEffect runs after the DOM is updated
    // but before paint, so the nodes are already laid out and getBBox() has
    // real numbers -- which means the graph is never painted unfitted.
    const rootNow = d3.select(svgRef.current).select<SVGGElement>("g.graph-root").node();
    const boxNow = rootNow?.getBBox();
    if (boxNow && boxNow.width > 0 && boxNow.height > 0) {
      openReadableRef.current();
      return;
    }


    // Retried across a few frames rather than fitted once.
    //
    // getBBox() returns zeroes until the nodes have actually been laid out, and
    // a single requestAnimationFrame is not reliably late enough -- the first
    // attempt measured an empty box, bailed, and never tried again, which is
    // why the graph still opened unfitted. Retrying until the box has a size
    // costs a few frames and removes the race entirely.
    let frame = 0;
    let raf = 0;
    const attempt = () => {
      const rootNode = d3
        .select(svgRef.current)
        .select<SVGGElement>("g.graph-root")
        .node();
      const measured = rootNode?.getBBox();
      if (measured && measured.width > 0 && measured.height > 0) {
        openReadableRef.current();
        return;
      }
      if (++frame < 10) raf = requestAnimationFrame(attempt);
    };
    raf = requestAnimationFrame(attempt);
    return () => cancelAnimationFrame(raf);
    // Deliberately keyed on the camera and the node set ALONE.
    //
    // With fitToView in the deps this effect re-ran on every unrelated render,
    // and each cleanup cancelled the pending frame before it could fire -- so
    // the fit was scheduled repeatedly and never once executed. fitToView is
    // read through a ref instead, so the retry survives re-renders.
  }, [cameraKey, nodeSet, dims.width, dims.height]);

  // ── Click handler — selects the claim server-side (SELECT_CLAIM), which
  // moves the "current claim" highlight to it on next render.
  const handleNodeClick = useCallback(
    (node: GraphNode, e: React.MouseEvent) => {
      // Always selects. It used to toggle the local echo off on a second
      // click, but the server keeps the claim selected either way, and with
      // connections lit from the selection the toggle left the graph showing
      // the current claim with none of its links.
      // Only selects: opening and folding are the marker's alone.
      setSelectedId(node.id);
      onNodeClick?.(node);
      // Recorded before the round trip, so the server's echo does not fly again.
      flownTo.set(cameraKey, node.id);
      flyTo(node.id);
      const syntheticId = `selectClaimNode_${node.id}`;
      handleEvent(e as any, { id: syntheticId }, "onClick", syntheticId);
    },
    [onNodeClick, cameraKey, flyTo]
  );

  // A card, an arrow key or Escape: select a claim or a pill the way a click
  // does (SELECT_CLAIM / SELECT_LINK), and fly to it.
  const selectAndFly = useCallback(
    (id: string) => {
      const node = nodeById.get(id);
      if (!node && !groupByKey.has(id)) return;
      setSelectedId(id);
      if (node) onNodeClick?.(node);
      flownTo.set(cameraKey, id);
      flyTo(id);
      const syntheticId = node ? `selectClaimNode_${id}` : `selectLinkNode_${id.slice(1)}`;
      handleEvent(null, { id: syntheticId }, "onClick", syntheticId);
    },
    [nodeById, groupByKey, onNodeClick, cameraKey, flyTo]
  );
  const selectAndFlyRef = useRef(selectAndFly);
  selectAndFlyRef.current = selectAndFly;

  // A selection that did not come from this graph -- the Brief's "Open in
  // debate", a claim picked in the text view -- flies the camera there when it
  // arrives. Runs after the camera effect above has restored or fitted, and
  // only once the pane has its measured size: the first render's 800x600
  // placeholder would centre the claim in the wrong place.
  useEffect(() => {
    const sel = component.selectedNodeId;
    if (!sel || !nodeSet || !(nodeById.has(sel) || groupByKey.has(sel))) return;
    const el = containerRef.current;
    if (!el || Math.abs(el.clientWidth - dims.width) > 1 || Math.abs(el.clientHeight - dims.height) > 1) return;
    const prev = flownTo.get(cameraKey);
    flownTo.set(cameraKey, sel);
    if (prev === sel) return;
    // First sight of this map, on its root: the opening view already anchors there.
    if (prev === undefined && sel === rootClaimId) return;
    flyToRef.current(sel);
  }, [component.selectedNodeId, cameraKey, nodeSet, nodeById, groupByKey, rootClaimId, dims.width, dims.height]);

  // ── What the selection is connected to ────────────────────────────
  const selectedClaimId = selectedId && nodeById.has(selectedId) ? selectedId : null;
  const focusId = selectedClaimId ?? (selectedId && groupByKey.has(selectedId) ? selectedId : null);
  // Two separate switches read this: Focus (fly to the claim, dim the rest,
  // light its lines) and Side cards (its connections as cards at the edge).
  const links = useMemo(
    () => (flyMode || sideCards ? focusOf(focusId, relationGroups) : null),
    [flyMode, sideCards, focusId, relationGroups]
  );
  const focus = flyMode ? links : null;

  // ── Hovering a connection ─────────────────────────────────────────
  // A connection shows in three places: the claim on the map, the line to
  // it, and its card at the pane edge. Hovering any one outlines all three,
  // so you can see where a card or a line goes before you press it -- and a
  // press on a line goes where its card goes.
  const [hoverIds, setHoverIds] = useState<string[]>([]);
  const hoverKey = hoverIds.join(",");
  useEffect(() => setHoverIds([]), [focusId]);
  const hot = useMemo(() => new Set(links ? hoverIds.filter((id) => links.connectedIds.has(id)) : []), [links, hoverKey]);
  const hotLines = useMemo(() => {
    const out = new Set<string>();
    for (const id of hot) for (const k of links?.linesTo.get(id) ?? []) out.add(k);
    return out;
  }, [links, hot]);
  const hoverCard = useCallback((id: string | null) => setHoverIds(id ? [id] : []), []);
  const hoverCardRef = useRef(hoverCard);
  hoverCardRef.current = hoverCard;

  // Off-screen cards, drawn against the LIVE camera. Everything the zoom
  // handler needs is read through this ref, since that handler is attached once.
  const cardsHostRef = useRef<HTMLDivElement>(null);
  drawCardsRef.current = () => {
    const host = cardsHostRef.current;
    const el = svgRef.current;
    const pane = containerRef.current;
    if (!host || !el || !pane) return;
    const sel = focusId ? positionOf(focusId) : undefined;
    const cardsFor = sideCards ? links : null;
    if (!sel || !cardsFor || pane.clientWidth === 0) {
      placeConnectionCards(host, null, [], { width: 0, height: 0 }, () => {});
      return;
    }
    const vb = el.viewBox?.baseVal;
    const ratio = vb && vb.width ? el.getBoundingClientRect().width / vb.width : 1;
    const t = d3.zoomTransform(el);
    const toPane = (n: { x?: number; y?: number }) => ({ x: t.applyX(n.x ?? 0) * ratio, y: t.applyY(n.y ?? 0) * ratio });
    const width = pane.clientWidth, height = pane.clientHeight;
    const targets: CardTarget[] = [];
    for (const c of cardsFor.connections) {
      const n = nodeById.get(c.id);
      if (!n) continue;
      // Every connection gets a card, in view or not: the cards are the
      // selected claim's list of links, each sitting at the pane edge in
      // its claim's direction, so the list stays put while you read.
      const p = toPane(n);
      // Its state leads the score line, as on the box's pill.
      const sub = subdebateScores[n.id];
      const g = groupLeads[n.id];
      const state = sub?.leadWords ? `${sub.leadWords} · ` : "";
      const groupLine = g ? `Subdebates: ${groupParts(g).map((part) => part.text).join(", ")}` : undefined;
      targets.push({ id: c.id, kind: c.kind, color: statusColorOf(n), who: n.type === "group" ? "" : n.creatorUsername || `#${n.id}`, text: n.text,
        score: sub ? state + sub.summary : groupLine, scoreShort: sub ? shortScore(n.id) : groupLine, ...p });
    }
    placeConnectionCards(host, toPane(sel), targets, { width, height }, (id) => selectAndFlyRef.current(id),
      (id) => hoverCardRef.current(id), hot);
  };
  useLayoutEffect(() => {
    drawCardsRef.current();
  });

  // ── Keyboard: walk the map ────────────────────────────────────────
  // Live while the pane has focus or the pointer is over it. Arrow keys and
  // Escape select through SELECT_CLAIM, like a click; F is the Fit button.
  const hoverRef = useRef(false);
  const keyHandlerRef = useRef<(e: KeyboardEvent) => void>(() => {});
  keyHandlerRef.current = (e: KeyboardEvent) => {
    const pane = containerRef.current;
    if (!pane || e.defaultPrevented || e.ctrlKey || e.metaKey || e.altKey) return;
    if (pane.clientWidth === 0) return; // the text view is showing
    if (outlineShowing) return; // OUTLINE TRIAL: the arrow keys scroll the outline
    const target = e.target as HTMLElement | null;
    if (target && (target.isContentEditable || /^(INPUT|TEXTAREA|SELECT)$/.test(target.tagName))) return;
    if (!hoverRef.current && !pane.contains(document.activeElement)) return;

    const current = focusId ?? rootClaimId;
    let next: string | undefined;
    if (e.key === "ArrowUp" || e.key === "ArrowDown" || e.key === "ArrowLeft" || e.key === "ArrowRight") {
      const nav = navigationFor(current, relationGroups, nodeById);
      next =
        e.key === "ArrowUp" ? nav.parent :
        e.key === "ArrowDown" ? nav.firstChild :
        e.key === "ArrowLeft" ? nav.prevSibling : nav.nextSibling;
      e.preventDefault(); // even at a dead end, the page should not scroll
    } else if (e.key === "Escape") {
      next = rootClaimId;
      e.preventDefault();
    } else if (e.key === "f" || e.key === "F") {
      e.preventDefault();
      fitToViewRef.current();
      return;
    } else {
      return;
    }
    if (next) selectAndFlyRef.current(next);
  };
  useEffect(() => {
    const onKey = (e: KeyboardEvent) => keyHandlerRef.current(e);
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
  }, []);

  // ── Junction click — selects the ARGUMENT server-side (SELECT_LINK). The
  // group key is `r<relationId>`; what goes to the server is the relation id,
  // which is also what the challenge handler takes if the user then challenges
  // it. Same local echo as a node click, so the ring moves before the round
  // trip lands.
  const handleJunctionClick = useCallback(
    (key: string, e: React.MouseEvent) => {
      e.stopPropagation();
      // Always selects, like a claim click: the server keeps the pill
      // selected either way.
      setSelectedId(key);
      flownTo.set(cameraKey, key);
      flyTo(key);
      const syntheticId = `selectLinkNode_${key.slice(1)}`;
      handleEvent(e as any, { id: syntheticId }, "onClick", syntheticId);
    },
    [cameraKey, flyTo]
  );

  // A control's look: a small rounded chip, lit when on.
  const chipStyle = (on: boolean, solid = false): React.CSSProperties => ({
    whiteSpace: "nowrap",
    height: "28px",
    padding: "0 0.65rem",
    borderRadius: "9999px",
    border: `1px solid ${on ? "var(--accent)" : "var(--border-default)"}`,
    background: on ? (solid ? "var(--accent)" : "var(--accent-soft)") : "var(--surface-elevated)",
    color: on ? (solid ? "#fff" : "var(--accent-hover)") : "var(--text-secondary)",
    fontWeight: on && solid ? 700 : 400,
    cursor: "pointer",
    fontSize: "12px",
    boxShadow: "var(--shadow-lg)",
  });
  // The key's lines: only the states on the cards drawn, in a fixed order.
  const LEGEND_ORDER = ["Reply waiting", "Open", "Answered", "Not challenged", "Agreed", "Conceded"];
  const legendWords = LEGEND_ORDER.filter((w) =>
    positionedNodes.some((n) => !concededBy[n.id] && stateOf(n.id) === w) ||
    (w === "Conceded" && positionedNodes.some((n) => concededBy[n.id])));
  const legendStep = relationGroups.some((g) => stepChallenged.has(g.key) || g.undercutForViewer);

  // ── No-data state ─────────────────────────────────────────────────
  if (nodes.length === 0 && edges.length === 0) {
    return (
      <div
        id={component.id}
        className={`node-graph ${className || ""}`}
        style={{
          ...style,
          background: "var(--surface-card)",
          border: "1px solid var(--border-subtle)",
          borderRadius: "var(--radius-lg)",
          padding: "var(--space-lg)",
          display: "flex",
          alignItems: "center",
          justifyContent: "center",
          minHeight: "120px",
        }}
      >
        <p style={{ color: "var(--text-muted)", fontSize: "0.875rem", margin: 0 }}>
          No graph data yet — add claims to see the debate map.
        </p>
      </div>
    );
  }


  return (
    <div
      id={component.id}
      className={`node-graph ${className || ""}`}
      style={{
        ...style,
        // The map is the page's own colour, so its cards stand up off it.
        background: "var(--bg)",
        border: "1px solid var(--border-subtle)",
        borderRadius: "var(--radius-lg)",
        overflow: "hidden",
        position: "relative",
        outline: "none",
      }}
      ref={containerRef}
      // Focusable, so the arrow keys work after a click on the map.
      tabIndex={0}
      onPointerEnter={() => { hoverRef.current = true; }}
      onPointerLeave={() => { hoverRef.current = false; }}
    >
      <svg
        ref={svgRef}
        width={dims.width}
        height={dims.height}
        viewBox={`0 0 ${dims.width} ${dims.height}`}
        style={{ display: "block", width: "100%", height: "100%" }}
        // A click on the empty map clears a card's path (a drag doesn't click).
      >
        <g className="graph-root">
          {/* ── Lines. All lines first, so the cards and joints on top hide
              their ends. A support is a quiet solid line; a challenge is a
              dashed amber one; a concession wears its own colour. */}
          {relationGroups.map((group) => {
            const isChallenge = isChallengeEdge(group.type);
            const concedes = group.label === CONCEDES_LABEL;
            const color = isChallenge ? "var(--open)" : concedes ? "var(--concede)" : "var(--line-strong)";
            // Focus dims the lines that don't touch the selection.
            const faded = (end: string) => !!focus && !focus.litLines.has(lineKey(group.key, end));
            const halo = (end: string, x1: number, y1: number, x2: number, y2: number) =>
              hotLines.has(lineKey(group.key, end)) && (
                <line key={`halo-${end}`} x1={x1} y1={y1} x2={x2} y2={y2} stroke="var(--accent-hover)"
                  strokeWidth={9} strokeOpacity={0.35} strokeLinecap="round" style={{ pointerEvents: "none" }} />
              );
            // With side cards on, a line is a way to its connection, like its card.
            const hit = (end: string, x1: number, y1: number, x2: number, y2: number) => {
              const ids = links?.claimsOn.get(lineKey(group.key, end));
              if (!ids || ids.length === 0) return null;
              const goTo = ids.length === 1 ? ids[0] : group.selectable ? group.key : null;
              return (
                <line key={`hit-${end}`} x1={x1} y1={y1} x2={x2} y2={y2} stroke="transparent" strokeWidth={14}
                  style={{ cursor: goTo ? "pointer" : "default", pointerEvents: "stroke" }}
                  onPointerEnter={() => setHoverIds(ids)}
                  onPointerLeave={() => setHoverIds([])}
                  onClick={(e) => {
                    e.stopPropagation();
                    if (goTo) selectAndFly(goTo);
                  }} />
              );
            };
            return (
              <g key={`lines-${group.key}`} style={{ pointerEvents: "none" }}>
                {group.sources.map((source) => halo(source.id, source.x ?? 0, source.y ?? 0, group.x, group.y))}
                {halo("out", group.x, group.y, group.tx, group.ty)}
                {group.sources.map((source) => (
                  <line key={source.id} x1={source.x ?? 0} y1={source.y ?? 0} x2={group.x} y2={group.y}
                    stroke={color} strokeWidth={2} strokeDasharray={isChallenge ? "6 5" : undefined}
                    opacity={faded(source.id) ? 0.4 : 1} style={{ transition: "opacity 150ms" }} />
                ))}
                <line x1={group.x} y1={group.y} x2={group.tx} y2={group.ty}
                  stroke={color} strokeWidth={2} strokeDasharray={isChallenge ? "6 5" : undefined}
                  opacity={faded("out") ? 0.4 : 1} style={{ transition: "opacity 150ms" }} />
                <g style={{ pointerEvents: "auto" }}>
                  {group.sources.map((source) => hit(source.id, source.x ?? 0, source.y ?? 0, group.x, group.y))}
                  {hit("out", group.x, group.y, group.tx, group.ty)}
                </g>
              </g>
            );
          })}

          {/* ── Joints: what each link is. A step is a round "so", amber once
              someone says it doesn't follow; another kind of support says its
              kind in plain words; a challenge says "doesn't follow" (at a
              step) or "challenges" (at a claim) on its dashed line. */}
          {relationGroups.map((group) => {
            const isChallenge = isChallengeEdge(group.type);
            const concedes = group.label === CONCEDES_LABEL;
            const isSelected = selectedId === group.key;
            const challenged = stepChallenged.has(group.key) || group.undercutForViewer;
            const faded = !!focus && !focus.litGroups.has(group.key) && !isSelected;
            const words = isChallenge
              ? (group.targetRelationKey ? STEP_WORDS : CLAIM_CHALLENGE_WORDS)
              : concedes ? "concedes" : jointWord(group.label);
            const ink = isChallenge || challenged ? "var(--open)" : concedes ? "var(--concede)" : "var(--text-2)";
            const ring = isSelected ? "var(--accent)" : challenged ? "var(--open)" : concedes ? "var(--concede)" : "var(--line-strong)";
            const fill = challenged ? "var(--open-soft)" : "var(--panel)";
            let shape: React.ReactNode;
            let hitW: number, hitH: number;
            if (isChallenge) {
              // A label on the dashed line, over a patch of the map's own colour.
              const lw = textWidth(words, 12, 600) + 12;
              hitW = lw; hitH = 20;
              shape = (
                <>
                  <rect x={-lw / 2} y={-10} width={lw} height={20} rx={4} fill="var(--bg)"
                    stroke={isSelected ? "var(--accent)" : "none"} strokeWidth={2} />
                  <text textAnchor="middle" dominantBaseline="central" fontSize={12} fontWeight={600} fill={ink}
                    style={{ userSelect: "none" }}>{words}</text>
                </>
              );
            } else if (words === "so") {
              hitW = hitH = SO_R * 2;
              shape = (
                <>
                  <circle r={SO_R} fill={fill} stroke={ring} strokeWidth={2} />
                  <text textAnchor="middle" dominantBaseline="central" fontSize={12.5} fontWeight={700} fill={ink}
                    style={{ userSelect: "none" }}>so</text>
                </>
              );
            } else {
              const pw = textWidth(words, 12, 600) + 20;
              hitW = pw; hitH = WORD_PILL_H;
              shape = (
                <>
                  <rect x={-pw / 2} y={-WORD_PILL_H / 2} width={pw} height={WORD_PILL_H} rx={WORD_PILL_H / 2}
                    fill={concedes ? "var(--concede-panel)" : fill} stroke={ring} strokeWidth={2} />
                  <text textAnchor="middle" dominantBaseline="central" fontSize={12} fontWeight={600} fill={ink}
                    style={{ userSelect: "none" }}>{words}</text>
                </>
              );
            }
            return (
              <g
                key={group.key}
                transform={`translate(${group.x},${group.y})`}
                className="graph-junction"
                data-joint={isChallenge ? (group.targetRelationKey ? "step-challenge" : "challenge") : words === "so" ? (challenged ? "so-challenged" : "so") : "word"}
                opacity={faded ? (concedes ? 0.85 : 0.45) : 1}
                style={{ cursor: group.selectable ? "pointer" : "default", transition: "opacity 150ms" }}
                onClick={(e) => {
                  e.stopPropagation();
                  if (group.selectable) handleJunctionClick(group.key, e);
                }}
              >
                {/* A bigger target than the shape, for a finger. */}
                <rect x={-hitW / 2 - 8} y={-hitH / 2 - 8} width={hitW + 16} height={hitH + 16} fill="transparent" />
                {shape}
              </g>
            );
          })}

          {/* ── Cards ─────────────────────────────────────────────── */}
          {positionedNodes.map((node) => {
            const cx = node.x ?? 0;
            const cy = node.y ?? 0;
            const look = cardLooks.get(node.id) ?? measureCard(textOf(node), metaOf(node));
            const w = CARD_W;
            const h = look.height;
            const x0 = -w / 2, y0 = -h / 2;
            const isSelected = node.id === selectedId && !(selectedId ?? "").startsWith("r");
            const isPending = pendingIds.has(node.id);
            // Focus dims what is not connected to the selection.
            const faded = !!focus && !isSelected && !focus.connectedIds.has(node.id);
            const edge = edgeColorOf(node);
            const state = stateLook(stateOf(node.id));
            const tag = tagOf(node);
            const textX = x0 + EDGE_W + PAD_X;
            // Zoomed far out: fewer words, bigger, and no bottom line.
            const far = semanticZoom && detailTier === "map";
            const farFont = Math.min(TEXT_FONT / Math.max(zoomScale, 0.05), TEXT_FONT * 3);
            const lines = far
              ? wrapToWidth(textOf(node), TEXT_W, farFont, 600, Math.max(1, Math.floor((h - PAD_Y * 2) / (farFont * 1.3))))
              : look.lines;
            const lineH = far ? farFont * 1.3 : TEXT_LH;
            const metaTop = y0 + PAD_Y + look.lines.length * TEXT_LH + META_GAP;
            const r = 10;
            const bodyPath = `M ${x0 + EDGE_W} ${y0} H ${x0 + w - r} A ${r} ${r} 0 0 1 ${x0 + w} ${y0 + r} ` +
              `V ${y0 + h - r} A ${r} ${r} 0 0 1 ${x0 + w - r} ${y0 + h} H ${x0 + EDGE_W} Z`;
            return (
              <g
                key={node.id}
                className="graph-node"
                data-claim-id={node.id}
                data-claim-state={stateOf(node.id)}
                opacity={faded ? (node.type === "concession" || concededBy[node.id] ? 0.85 : 0.45) : 1}
                style={{ cursor: "pointer", transition: "opacity 150ms" }}
                transform={`translate(${cx},${cy})`}
                onClick={(e) => handleNodeClick(node, e)}
                onPointerEnter={() => {
                  if (links?.connectedIds.has(node.id)) setHoverIds([node.id]);
                }}
                onPointerLeave={() => {
                  if (hot.has(node.id)) setHoverIds([]);
                }}
              >
                {hot.has(node.id) && (
                  <rect x={x0 - 6} y={y0 - 6} width={w + 12} height={h + 12} rx={14} fill="none"
                    stroke="var(--accent-hover)" strokeWidth={2.5} style={{ pointerEvents: "none" }} />
                )}
                {/* The edge is the card's state; the body sits over the rest. */}
                <rect x={x0} y={y0} width={w} height={h} rx={r} fill={edge} data-card-edge={node.id} />
                <path d={bodyPath} fill="var(--panel)" />
                <rect x={x0} y={y0} width={w} height={h} rx={r} fill="none"
                  stroke={isSelected ? "var(--accent)" : "var(--line)"} strokeWidth={isSelected ? 2 : 1}
                  strokeDasharray={isPending ? "5 4" : undefined} />
                <text fill="var(--text)" fontSize={far ? farFont : TEXT_FONT} fontWeight={600}
                  style={{ pointerEvents: "none", userSelect: "none" }}>
                  {lines.map((line, i) => (
                    <tspan key={i} x={textX} y={y0 + PAD_Y + lineH * 0.78 + i * lineH}>{line}</tspan>
                  ))}
                </text>
                {!far && (
                  <g style={{ pointerEvents: "none" }} data-card-meta={node.id}>
                    <circle cx={textX + 4} cy={metaTop + META_LH / 2} r={4}
                      fill={state.hollow ? "none" : edge} stroke={edge} strokeWidth={1.6} />
                    <text fill="var(--text-2)" fontSize={META_FONT} style={{ userSelect: "none" }}>
                      {look.meta.map((line, i) => (
                        <tspan key={i} x={textX + 14} y={metaTop + META_LH * 0.74 + i * META_LH}>{line}</tspan>
                      ))}
                    </text>
                  </g>
                )}
                {tag && (() => {
                  const tw = textWidth(tag.words, 11.5, 700) + 16;
                  return (
                    <g style={{ pointerEvents: "none" }} transform={`translate(${x0 + 12}, ${y0 - 10})`} data-card-tag={node.id}>
                      <rect width={tw} height={20} rx={10}
                        fill={tag.strong ? "var(--accent)" : "var(--panel)"}
                        stroke={tag.strong ? "none" : "var(--accent)"} strokeWidth={1.5} />
                      <text x={tw / 2} y={10} textAnchor="middle" dominantBaseline="central" fontSize={11.5} fontWeight={700}
                        fill={tag.strong ? "#fff" : "var(--accent-hover)"} style={{ userSelect: "none" }}>
                        {tag.words}
                      </text>
                    </g>
                  );
                })()}
                {/* Open or fold: on the right edge, "+N" for the claims folded
                    under it, "−" once its replies show. The only way to open
                    or fold a claim. A claim with nothing under it has none. */}
                {markers.has(node.id) && (() => {
                  const m = markers.get(node.id)!;
                  const label = m.open ? "−" : `+${m.hidden}`;
                  const mw = Math.max(28, label.length * 8.5 + 14);
                  const mh = 24;
                  const hitR = Math.min(34, Math.max(22, 22 / Math.max(zoomScale, 0.1)));
                  return (
                    <g
                      data-fold-marker={m.open ? "open" : "folded"}
                      transform={`translate(${w / 2}, 0)`}
                      style={{ cursor: "pointer" }}
                      role="button"
                      aria-label={m.open ? "Fold the replies under this claim" : `Open ${m.hidden} claim${m.hidden === 1 ? "" : "s"} under this claim`}
                      onPointerDown={(e) => e.stopPropagation()}
                      onClick={(e) => {
                        e.stopPropagation();
                        openOrFold(node.id, m.open);
                      }}
                    >
                      <circle r={hitR} fill="transparent" />
                      <rect x={-mw / 2} y={-mh / 2} width={mw} height={mh} rx={mh / 2} ry={mh / 2}
                        fill={m.open ? "var(--panel-2)" : "var(--accent)"}
                        stroke={m.open ? "var(--line-strong)" : "var(--accent)"} strokeWidth={1.5} />
                      <text textAnchor="middle" dominantBaseline="central" fontSize={m.open ? 16 : 12} fontWeight="700"
                        fill={m.open ? "var(--text)" : "#fff"} style={{ userSelect: "none", pointerEvents: "none" }}>
                        {label}
                      </text>
                    </g>
                  );
                })()}
              </g>
            );
          })}
        </g>
      </svg>

      {/* Off-screen connection cards. Filled by placeConnectionCards, never
          by React: they move with the camera on every frame. */}
      <div ref={cardsHostRef} className="graph-cards" />


      {/* OUTLINE TRIAL: the outline, over the map, when it is the view. */}
      {outlineShowing && simpleMap && (
        <OutlineView
          rows={outlineLines}
          nodeById={allNodeById}
          labels={simpleMap.labels}
          parts={simpleMap.parts}
          states={simpleMap.states}
          stepNotes={steps}
          markers={markers}
          selectedId={selectedId}
          topPad={controlsHeight + 20}
          onSelect={handleNodeClick}
          onOpenOrFold={openOrFold}
        />
      )}

      {/* The map's switches, top right: Focus and Side cards, and opening or
          folding the whole map. The simple layout keeps its switches behind
          one Options control. */}
      {allNodes.length > 0 && (
        <div
          data-fold-controls
          ref={controlsRef}
          style={{
            position: "absolute",
            top: "0.75rem",
            right: "0.75rem",
            // The Key button is top left, outside the simple layout.
            maxWidth: simpleMap ? "calc(100% - 1.5rem)" : "calc(100% - 6.5rem)",
            display: "flex",
            flexWrap: "wrap",
            justifyContent: "flex-end",
            alignItems: "flex-start",
            gap: "0.375rem",
            zIndex: 3,
          }}
        >
          {/* OUTLINE TRIAL: View: Outline | Map. */}
          {simpleMap && (
            <span data-view-pick style={{ display: "flex", alignItems: "center", gap: "0.25rem" }}>
              <span style={{ fontSize: "12px", color: "var(--text-muted)" }}>View:</span>
              {[
                { id: "outline", words: "Outline", on: outlinePicked },
                { id: "map", words: "Map", on: !outlinePicked },
              ].map((v) => (
                <button key={v.id} type="button" data-view-choice={v.id} aria-pressed={v.on}
                  onClick={() => pickOutline(v.id === "outline")} style={chipStyle(v.on, true)}>
                  {v.words}
                </button>
              ))}
            </span>
          )}
          {!simpleMap && [
            { id: "focus", words: "Focus", on: flyMode, act: toggleFlyMode,
              title: flyMode
                ? "Focus is on: selecting a claim flies to it and dims what is not connected to it. Click to turn off."
                : "Focus is off: selecting a claim only selects it. Click to fly to it and dim the rest." },
            { id: "cards", words: "Side cards", on: sideCards, act: toggleSideCards,
              title: sideCards
                ? "Side cards are on: the selected claim's connections show as cards at the edge. Click to hide them."
                : "Side cards are off. Click to show the selected claim's connections as cards at the edge." },
          ].map((t) => (
            <button key={t.id} type="button" data-map-switch={t.id} aria-pressed={t.on} title={t.title}
              onClick={t.act} style={chipStyle(t.on)}>
              {t.on ? "✓ " : ""}{t.words}
            </button>
          ))}
          {allNodes.length > 1 && [
            { id: "open", words: dims.width >= 420 && !simpleMap ? "Open everything" : "Open all", act: openEverything, off: everythingOpen },
            { id: "fold", words: dims.width >= 420 && !simpleMap ? "Fold everything" : "Fold all", act: foldEverything, off: false },
          ].map((b) => (
            <button key={b.id} type="button" data-fold-all={b.id} disabled={b.off} onClick={b.act}
              style={{ ...chipStyle(false), color: b.off ? "var(--text-3)" : "var(--text-secondary)", cursor: b.off ? "default" : "pointer" }}>
              {b.words}
            </button>
          ))}
          {simpleMap && !outlineShowing && (
            <button type="button" data-map-options aria-expanded={optionsOpen}
              onClick={() => setOptionsOpen((was) => !was)} style={chipStyle(optionsOpen)}>
              Options {optionsOpen ? "▴" : "▾"}
            </button>
          )}
          {simpleMap && !outlineShowing && optionsOpen && (
            <div
              data-map-options-menu
              style={{
                flexBasis: "100%",
                display: "flex",
                flexDirection: "column",
                alignItems: "stretch",
                gap: "0.25rem",
                marginLeft: "auto",
                width: "13rem",
                maxWidth: "13rem",
                padding: "0.4rem",
                background: "var(--panel)",
                border: "1px solid var(--border-default)",
                borderRadius: "var(--radius-sm)",
                boxShadow: "var(--shadow-lg)",
              }}
            >
              {[
                { id: "focus", words: "Focus", on: flyMode, act: toggleFlyMode },
                { id: "cards", words: "Side cards", on: sideCards, act: toggleSideCards },
                { id: "key", words: "Key", on: keyOpen, act: toggleKey },
                { id: "text", words: "Text view instead of map", on: false,
                  act: () => window.dispatchEvent(new CustomEvent("shell:view", { detail: "text" })) },
                { id: "reset", words: "Reset zoom", on: false, act: resetZoom },
                { id: "fit", words: "Fit whole debate in view", on: false, act: () => fitToView() },
              ].map((o) => (
                <button
                  key={o.id}
                  type="button"
                  data-map-option={o.id}
                  aria-pressed={o.on}
                  onClick={o.act}
                  style={{
                    textAlign: "left",
                    justifyContent: "flex-start",
                    height: "28px",
                    padding: "0 0.5rem",
                    borderRadius: "var(--radius-sm)",
                    border: "none",
                    background: o.on ? "var(--accent-soft)" : "transparent",
                    color: o.on ? "var(--accent-hover)" : "var(--text-secondary)",
                    cursor: "pointer",
                    fontSize: "12px",
                  }}
                >
                  {o.on ? "✓ " : ""}{o.words}
                </button>
              ))}
            </div>
          )}
        </div>
      )}

      {/* Zoom controls, bottom left: the "Ask the AI" bar takes the bottom
          right (in the simple layout they are under Options):
          semantic zoom on or off, reset, and fit the whole debate. */}
      {!simpleMap && !outlineShowing && allNodes.length > 0 && (
        <div data-zoom-controls style={{ position: "absolute", bottom: "0.75rem", left: "0.75rem", display: "flex", gap: "0.375rem", zIndex: 3 }}>
          {[
            { id: "semantic", glyph: "⌸", on: semanticZoom, act: () => setSemanticZoom((v) => !v),
              title: semanticZoom
                ? `Semantic zoom ON (${detailTier}) — click for classic view`
                : "Semantic zoom OFF — click to simplify cards when zoomed out" },
            { id: "reset", glyph: "⟲", on: false, act: resetZoom, title: "Reset zoom" },
            { id: "fit", glyph: "⊞", on: false, act: () => fitToView(), title: "Fit whole debate in view" },
          ].map((z) => (
            <button key={z.id} type="button" data-zoom={z.id} className="graph-zoom-btn" title={z.title} aria-label={z.title}
              aria-pressed={z.id === "semantic" ? z.on : undefined} onClick={z.act}
              style={{
                width: "28px",
                height: "28px",
                display: "flex",
                alignItems: "center",
                justifyContent: "center",
                background: z.on ? "var(--accent-soft)" : "var(--surface-elevated)",
                border: `1px solid ${z.on ? "var(--accent)" : "var(--border-default)"}`,
                borderRadius: "var(--radius-sm)",
                cursor: "pointer",
                color: z.on ? "var(--accent-hover)" : "var(--text-secondary)",
                fontSize: "0.8125rem",
              }}>
              {z.glyph}
            </button>
          ))}
        </div>
      )}

      {/* Key: a button top left (in the simple layout, under Options), and
          the key under it while open. */}
      {!simpleMap && !outlineShowing && allNodes.length > 0 && (
        <button type="button" data-map-key onClick={toggleKey} className="graph-zoom-btn" aria-expanded={keyOpen}
          title={keyOpen ? "Hide the key" : "Show what the colours and lines mean"}
          style={{
            position: "absolute",
            top: "0.75rem",
            left: "0.75rem",
            height: "28px",
            padding: "0 0.6rem",
            display: "flex",
            alignItems: "center",
            gap: "0.35rem",
            background: keyOpen ? "var(--accent-soft)" : "var(--surface-elevated)",
            border: `1px solid ${keyOpen ? "var(--accent)" : "var(--border-default)"}`,
            borderRadius: "var(--radius-sm)",
            color: keyOpen ? "var(--accent-hover)" : "var(--text-secondary)",
            fontSize: "0.75rem",
            cursor: "pointer",
            zIndex: 3,
          }}>
          <span aria-hidden="true">{keyOpen ? "▾" : "▸"}</span>
          Key
        </button>
      )}
      {keyOpen && !outlineShowing && allNodes.length > 0 && (
        <div
          data-map-legend
          style={{
            position: "absolute",
            left: "0.75rem",
            top: simpleMap ? "0.75rem" : "calc(0.75rem + 34px)",
            maxWidth: "min(16rem, calc(100% - 1.5rem))",
            display: "flex",
            flexDirection: "column",
            gap: "0.3rem",
            fontSize: "12px",
            color: "var(--text-2)",
            background: "var(--panel)",
            border: "1px solid var(--border-subtle)",
            padding: "0.4rem 0.55rem",
            borderRadius: "var(--radius-sm)",
            zIndex: 2,
            pointerEvents: "none",
          }}
        >
          {legendWords.map((word) => (
            <span key={word} style={{ display: "inline-flex", alignItems: "center", gap: "0.45rem" }}>
              <span aria-hidden="true" style={{ width: 4, height: 12, borderRadius: 2, flex: "none", background: stateLook(word).color }} />
              {word}
            </span>
          ))}
          <span style={{ display: "inline-flex", alignItems: "center", gap: "0.45rem" }}>
            <span aria-hidden="true" style={{ width: 14, height: 0, flex: "none", borderTop: "2px dashed var(--open)" }} />
            A challenge
          </span>
          {legendStep && (
            <span style={{ display: "inline-flex", alignItems: "center", gap: "0.45rem" }}>
              <span aria-hidden="true" style={{
                width: 14, height: 14, borderRadius: "50%", boxSizing: "border-box", flex: "none",
                border: "2px solid var(--open)", background: "var(--open-soft)",
              }} />
              Amber "so": someone says this step doesn't follow
            </span>
          )}
        </div>
      )}

      {/* The selected claim is a concession or was conceded: said up here too,
          where no connection card can cover it. */}
      {(() => {
        const selected = nodes.find((n) => n.id === selectedId);
        if (!selected || outlineShowing) return null;
        const words = concededBy[selected.id]
          ? `Conceded by ${concededBy[selected.id]}`
          : selected.type === "concession"
            ? `Concession by ${selected.creatorUsername || "its author"}`
            : "";
        if (!words) return null;
        return (
          <span
            className="graph-concession-chip"
            style={{
              position: "absolute",
              top: "0.75rem",
              left: simpleMap ? "0.75rem" : "calc(0.75rem + 72px)",
              height: "28px",
              display: "flex",
              alignItems: "center",
              padding: "0 0.65rem",
              borderRadius: "14px",
              background: "var(--concede)",
              color: "var(--bg)",
              fontSize: "0.75rem",
              fontWeight: 700,
              zIndex: 5,
              pointerEvents: "none",
            }}
          >
            {words}
          </span>
        );
      })()}
    </div>
  );
};

export default DebateGraph;
