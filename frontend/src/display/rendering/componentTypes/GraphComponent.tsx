import React, { useEffect, useLayoutEffect, useRef, useState, useCallback, useMemo } from "react";
import * as d3 from "d3";
import { BaseComponentProps } from "./TextComponent";
import handleEvent from "../../events/handleEvent";
import type { GraphNode, GraphEdge } from "./graphLayout";
import {
  layoutDebate,
  isSupportEdge,
  isChallengeEdge,
  JUNCTION_HEIGHT,
  JUNCTION_DOT_RADIUS,
  JUNCTION_CHAR_WIDTH,
  JUNCTION_PADDING_X,
} from "./graphLayout";
import { focusOf, navigationFor, placeConnectionCards, lineKey, CONCEDES_LABEL, SUBDEBATE_LABEL } from "./connectionCards";
import type { CardTarget } from "./connectionCards";
import {
  treeFromEdges, firstView, foldedView, openClaim, foldClaim, openPath, pathTo, reachable, markerOf,
} from "./mapFolding";
import type { Opens } from "./mapFolding";
// OUTLINE TRIAL: the Debate tab as an outline (OutlineView.tsx).
import OutlineView, { outlineRows } from "./OutlineView";
// STATUS TRIAL: each claim's state as a dot and a word (ClaimState.tsx).
import { StateLegend, stateLook, stepNotes } from "./ClaimState";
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

// ── Color / shape mappings ────────────────────────────────────────────

// Theme tokens (index.css). Every node is the raised surface; its border
// says where it stands: green held true, red held false, the accent for the
// main claim, a quiet line otherwise. A CHALLENGE claim is orange, body and
// border, so "this is a challenge" never looks like "this is held false".
// The fill is opaque on purpose -- nodes are drawn over the line ends and
// hide them.
const STATUS_COLORS: Record<string, { fill: string; stroke: string }> = {
  TRUE_CLAIM:     { fill: "var(--panel-2)", stroke: "var(--settled)" },
  FALSE_CLAIM:    { fill: "var(--panel-2)", stroke: "var(--open)" },
  UNDETERMINED:  { fill: "var(--panel-2)", stroke: "var(--line-strong)" },
};

const DEFAULT_NODE_COLOR = { fill: "var(--panel-2)", stroke: "var(--accent)" };
const ROOT_STROKE = "var(--accent)";
const CURRENT_STROKE = "var(--warn)";

// The colour of a claim's status, as the node's "Status:" line and the
// legend show it: green true, red false, grey undetermined. The connection
// cards wear this, so a card says at a glance where its claim stands.
function statusColorOf(node: GraphNode): string {
  return node.status === "TRUE_CLAIM" ? "var(--settled)" :
    node.status === "FALSE_CLAIM" ? "var(--open)" :
    "var(--text-3)";
}

// A node's border when nothing is highlighting it: a challenge is orange
// whatever its status, a concession fuchsia, a group and the main claim wear
// the accent (the main claim until it is settled), and anything else shows its
// status.
// `challengeOrange` false (CHALLENGE COLOUR TRIAL, the simple layout): a
// challenge's border shows its status like any other claim's; its body is orange.
function restingStroke(node: GraphNode, challengeOrange = true): string {
  const colors = STATUS_COLORS[node.status || ""] || DEFAULT_NODE_COLOR;
  if (node.type === "challenge" && challengeOrange) return "var(--challenge)";
  if (node.type === "concession") return "var(--concede)";
  if (node.type === "group") return ROOT_STROKE;
  if (node.isRoot && (node.status || "UNDETERMINED") === "UNDETERMINED") return ROOT_STROKE;
  return colors.stroke;
}

const EDGE_COLORS: Record<string, string> = {
  challenges: "var(--challenge)",
  counters:   "var(--challenge)",
  NORMAL:     "var(--text-3)",
  PARENT_CHILD: "var(--text-3)",
  CHALLENGE:  "var(--challenge)",
};

// ── Per-author color badge ─────────────────────────────────────────────
// Deterministic (not order-of-appearance) so a given username always gets
// the same color across reloads/debates, independent of node status color.

const AUTHOR_PALETTE = [
  "#60a5fa", "#f472b6", "#facc15", "#34d399",
  "#a78bfa", "#fb923c", "#22d3ee", "#f87171",
];

function hashString(s: string): number {
  let hash = 0;
  for (let i = 0; i < s.length; i++) {
    hash = (hash << 5) - hash + s.charCodeAt(i);
    hash |= 0;
  }
  return Math.abs(hash);
}

function colorForAuthor(username: string): string {
  if (!username) return "var(--text-3)";
  return AUTHOR_PALETTE[hashString(username) % AUTHOR_PALETTE.length];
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

const NODE_WIDTH = 160;
const NODE_HEIGHT = 80;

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
// Fly-to is a mode: on, a click flies to the claim, lights its connections
// and draws the edge cards; off, a click only selects, as the graph always
// did. The choice is the viewer's, kept in their browser.
const FLY_STORAGE_KEY = "debate.graphFly";
// The key (what the colours and the dashed line mean, and whose colour is
// whose) is folded behind a button so it never covers the graph; the reader
// opens it when they need it, and their browser remembers which way it was.
const KEY_STORAGE_KEY = "debate.graphKey";
const readKeyOpen = (): boolean => {
  try {
    return localStorage.getItem(KEY_STORAGE_KEY) === "open";
  } catch {
    return false;
  }
};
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
const readFlyMode = (): boolean => {
  try {
    return localStorage.getItem(FLY_STORAGE_KEY) !== "off";
  } catch {
    return true;
  }
};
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


// ══════════════════════════════════════════════════════════════════════
// EXPERIMENT: SEMANTIC ZOOM  ── everything for it is fenced by these
// banners, so it can be removed by deleting the fenced blocks and the two
// call sites they mention. Nothing outside them changed behaviour.
//
// The problem: at the zoom needed to fit a real debate, a node is ~55x28
// css px and its text renders at ~3.8px. No font size fixes that -- a box
// that small cannot hold a sentence. So instead of shrinking text, change
// WHAT a node shows at each scale.
//
// Safe to drop text because reading already lives elsewhere: the side
// panel shows the selected claim in full, and hovering any node shows a
// tooltip. Zoomed out the graph becomes a map you navigate; zoomed in it
// becomes a document you read.
//
// Toggle lives in the graph controls (⌸). Default ON so the difference is
// visible; flip SEMANTIC_ZOOM_DEFAULT to false to ship the old look.
// ══════════════════════════════════════════════════════════════════════
const SEMANTIC_ZOOM_DEFAULT = true;

type DetailTier = "map" | "compact" | "full";

// Thresholds are in FINAL on-screen scale, so they mean the same thing
// regardless of viewBox size.
function tierForScale(scale: number): DetailTier {
  if (scale < 0.5) return "map";
  if (scale < 0.85) return "compact";
  return "full";
}
// ══════════════════════ END EXPERIMENT (constants) ════════════════════

const ROOT_WIDTH = 180;
const ROOT_HEIGHT = 88;
const CHARS_PER_LINE = 20;
const MAX_LINES = 3;
const LINE_HEIGHT = 12;
// FULL CLAIM TRIAL: a simple-layout debate with no short labels shows each
// claim whole, on a card as wide as its slot allows and as tall as it needs.
const FULL_CLAIM_WIDTH = 180;
const FULL_CLAIM_CHARS = 27;

// ── Text wrapping helper ──────────────────────────────────────────────

function wrapText(text: string, maxCharsPerLine: number, maxLines: number): string[] {
  // Split into words, then force-break any word longer than a line on its
  // own (e.g. a continuous run with no spaces) into fixed-size chunks so it
  // still wraps instead of overflowing the node.
  const rawWords = text.split(/\s+/).filter(Boolean);
  const words: string[] = [];
  for (const word of rawWords) {
    if (word.length <= maxCharsPerLine) {
      words.push(word);
    } else {
      for (let i = 0; i < word.length; i += maxCharsPerLine) {
        words.push(word.slice(i, i + maxCharsPerLine));
      }
    }
  }

  const lines: string[] = [];
  let current = "";
  let wordIndex = 0;

  for (; wordIndex < words.length; wordIndex++) {
    const word = words[wordIndex];
    const test = current ? `${current} ${word}` : word;
    if (test.length > maxCharsPerLine && current) {
      lines.push(current);
      current = word;
      if (lines.length === maxLines) {
        wordIndex++;
        break;
      }
    } else {
      current = test;
    }
  }
  if (lines.length < maxLines && current) {
    lines.push(current);
    wordIndex = words.length;
  }

  if (wordIndex < words.length && lines.length > 0) {
    const last = lines[lines.length - 1];
    lines[lines.length - 1] =
      last.length > maxCharsPerLine - 1 ? last.slice(0, maxCharsPerLine - 1) + "…" : last + "…";
  }

  return lines.slice(0, maxLines);
}

// ── Component ─────────────────────────────────────────────────────────

const DebateGraph: React.FC<DebateGraphProps> = ({ component, className, style, onNodeClick }) => {
  const svgRef = useRef<SVGSVGElement>(null);
  const containerRef = useRef<HTMLDivElement>(null);
  const [dims, setDims] = useState({ width: 800, height: 600 });

  // ═══════════ EXPERIMENT: SEMANTIC ZOOM (state) ═══════════
  const [semanticZoom, setSemanticZoom] = useState(SEMANTIC_ZOOM_DEFAULT);
  const [flyMode, setFlyMode] = useState(readFlyMode);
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
  // Only the TIER is kept in state, not the raw scale: re-rendering 22 nodes
  // on every wheel tick would be wasteful, and nothing here cares about the
  // exact number -- only which of three bands it falls in.
  const [detailTier, setDetailTier] = useState<DetailTier>("full");
  // The scale itself is needed to counter-scale text. Quantised so a wheel
  // gesture re-renders a handful of times rather than on every tick.
  const [zoomScale, setZoomScale] = useState(1);
  // ═══════════ END EXPERIMENT (state) ═══════════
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
  const [tooltip, setTooltip] = useState<{ text: string; x: number; y: number } | null>(null);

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
  // FULL CLAIM TRIAL: each card's height, by claim; null where labels are used.
  const fullClaimHeights = useMemo<Map<string, number> | null>(() => {
    if (!simpleMap || Object.keys(simpleMap.labels).length > 0) return null;
    return new Map(allNodes.map((n) => {
      const part = simpleMap.parts[n.id];
      const under = 1 + (simpleMap.states[n.id] ? 1 : 0) + (part?.size ? 1 : 0) + (steps[n.id]?.length ?? 0);
      const lines = wrapText(n.text, FULL_CLAIM_CHARS, Infinity).length;
      return [n.id, Math.max(NODE_HEIGHT, (lines + under) * LINE_HEIGHT + 32)] as const;
    }));
  }, [component, simpleMap, steps]);
  const [optionsOpen, setOptionsOpen] = useState(false);
  // OUTLINE TRIAL: where the simple layout is on, the Debate tab opens as an
  // outline; "View: Outline | Map" flips it, and the reader's pick is kept.
  const [outlinePicked, setOutlinePicked] = useState<boolean>(() => {
    try {
      return localStorage.getItem(VIEW_STORAGE_KEY) !== "map";
    } catch {
      return true;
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

  // Claims given up by their author (a CONCEDE move): claim id -> who.
  const concededBy = useMemo<Record<string, string>>(() => {
    try {
      return JSON.parse(((component as any).attributes || {})["data-conceded"] || "{}");
    } catch {
      return {};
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
  const leadColor = (lead: number | undefined) =>
    (lead ?? 0) > 0 ? "var(--accent)" : (lead ?? 0) < 0 ? "var(--challenge)" : "var(--text-3)";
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

  // ── Unique authors present, in first-seen order, for the legend ──
  const uniqueAuthors = useMemo(() => {
    const seen = new Set<string>();
    const list: string[] = [];
    for (const n of nodes) {
      if (n.type !== "group" && n.creatorUsername && !seen.has(n.creatorUsername)) {
        seen.add(n.creatorUsername);
        list.push(n.creatorUsername);
      }
    }
    return list;
  }, [nodes]);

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
    fullClaimHeights ? (id) => (fullClaimHeights.get(id) ?? NODE_HEIGHT) - NODE_HEIGHT : undefined
  ), [nodes, edges, fullClaimHeights]);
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
  // Below this on-screen scale a node is a few pixels wide and its label is
  // dropped entirely, so the graph shows shapes and no words. Measured: a
  // 22-claim debate in a 314px pane fits at 0.10, which renders nothing
  // readable at all.
  // ON-SCREEN scale, not transform scale. Those are different numbers: the
  // SVG's viewBox is wider than the pane it renders into, so a transform of
  // 0.35 came out as 0.153 on screen -- one truncated word per node. Measured
  // on a 22-claim debate: 0.15 gives "Fauci...", 0.8 gives "Fauci's May 2021
  // testimony that NIH...". 0.6 is the compromise -- several words per node
  // with a useful number of nodes still in view.
  const MIN_READABLE_SCALE = 0.6;

  // Opening view. Deliberately NOT fit-to-view.
  //
  // Fitting everything is the right behaviour for the Fit button, where the
  // user asked to see the whole shape. It is the wrong behaviour on arrival: a
  // large debate fits only by shrinking past the point where any label can be
  // drawn, so the first thing a reader sees is twenty-two blank boxes. Reading
  // six claims and panning beats seeing twenty-two illegibly.
  //
  // So this fits if the result would be readable, and otherwise opens at a
  // readable scale anchored on the root, which is where the argument starts.
  const openReadable = useCallback(() => {
    const svg = d3.select(svgRef.current);
    const zoom = zoomRef.current;
    const rootEl = svg.select<SVGGElement>("g.graph-root").node();
    if (!svg.node() || !zoom || !rootEl) return;

    const bounds = rootEl.getBBox();
    if (!bounds.width || !bounds.height) return;

    const padding = 40;
    const fitScale = Math.min(
      (dims.width - padding * 2) / bounds.width,
      (dims.height - padding * 2) / bounds.height,
      1.5
    );

    const elForFit = svgRef.current;
    const vbForFit = elForFit?.viewBox?.baseVal;
    const fitRatio =
      vbForFit && vbForFit.width ? elForFit!.getBoundingClientRect().width / vbForFit.width : 1;
    if (fitScale * fitRatio >= MIN_READABLE_SCALE) {
      fitToViewRef.current(0);
      return;
    }

    // Too big to fit legibly: anchor on the root claim instead. Centring the
    // whole bounding box would put the middle of a wide tree on screen, which
    // is rarely where the argument begins.
    //
    // Converted out of on-screen units into the transform's own, because the
    // two differ by however much the viewBox is scaled into the pane.
    const el = svgRef.current;
    const vb = el?.viewBox?.baseVal;
    const ratio = vb && vb.width ? el!.getBoundingClientRect().width / vb.width : 1;
    const scale = ratio > 0 ? MIN_READABLE_SCALE / ratio : MIN_READABLE_SCALE;
    const root = positionedNodes.find((n) => n.isRoot) ?? positionedNodes[0];
    if (!root) return;
    const tx = dims.width / 2 - (root.x ?? 0) * scale;
    const ty = dims.height / 3 - (root.y ?? 0) * scale;
    zoom.transform(svg, d3.zoomIdentity.translate(tx, ty).scale(scale));
  }, [dims.width, dims.height, positionedNodes]);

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
      (dims.height - padding * 2) / bounds.height,
      1.5 // never zoom IN past readable on a small debate
    );
    const tx = dims.width / 2 - (bounds.x + bounds.width / 2) * scale;
    const ty = dims.height / 2 - (bounds.y + bounds.height / 2) * scale;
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
  }, [dims.width, dims.height, cancelFlight]);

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
  }, [cameraKey, nodeSet]);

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
        background: "var(--surface-card)",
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
      >
        <defs>
          {/* Glow filter for selected / current nodes */}
          <filter id={`${component.id}-glow`} x="-50%" y="-50%" width="200%" height="200%">
            <feGaussianBlur stdDeviation="4" result="coloredBlur" />
            <feMerge>
              <feMergeNode in="coloredBlur" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>
          {/* Arrow markers */}
          <marker
            id={`${component.id}-arrow`}
            markerWidth="10"
            markerHeight="7"
            refX="9"
            refY="3.5"
            orient="auto"
          >
            <polygon points="0 0, 10 3.5, 0 7" fill="var(--text-3)" />
          </marker>
          <marker
            id={`${component.id}-arrow-challenge`}
            markerWidth="10"
            markerHeight="7"
            refX="9"
            refY="3.5"
            orient="auto"
          >
            <polygon points="0 0, 10 3.5, 0 7" fill="var(--challenge)" />
          </marker>
          <marker
            id={`${component.id}-arrow-support`}
            markerWidth="10"
            markerHeight="7"
            refX="9"
            refY="3.5"
            orient="auto"
          >
            <polygon points="0 0, 10 3.5, 0 7" fill="var(--settled)" />
          </marker>
        </defs>

        <g className="graph-root">
          {/* ── Relation lines. All lines first, so every node -- claim box or
              pill -- is drawn on top of them and hides the line ends. That is
              what makes arrowheads unnecessary: rows carry the direction. */}
          {relationGroups.map((group) => {
            const isChallenge = isChallengeEdge(group.type);
            // A concession's link wears the concession's colour.
            const color = isChallenge
              ? EDGE_COLORS.challenges
              : group.label === CONCEDES_LABEL
                ? "var(--concede)"
                : group.label === SUBDEBATE_LABEL
                ? EDGE_COLORS.NORMAL
                : isSupportEdge(group.type)
                ? EDGE_COLORS.PARENT_CHILD
                : EDGE_COLORS.NORMAL;
            // The selected claim's connections light up: the accent, or a
            // brighter red for a challenge. Restyling only; nothing moves.
            const concedes = group.label === CONCEDES_LABEL;
            const litColor = isChallenge ? EDGE_COLORS.challenges : concedes ? "var(--concede)" : "var(--accent)";
            const lit = (end: string) => !!focus?.litLines.has(lineKey(group.key, end));
            // A hovered connection's lines get a halo under them.
            const halo = (end: string, x1: number, y1: number, x2: number, y2: number) =>
              hotLines.has(lineKey(group.key, end)) && (
                <line
                  key={`halo-${end}`}
                  x1={x1} y1={y1} x2={x2} y2={y2}
                  stroke="var(--accent-hover)"
                  strokeWidth={9}
                  strokeOpacity={0.35}
                  strokeLinecap="round"
                  style={{ pointerEvents: "none" }}
                />
              );
            // A lit line is a way to its connection, like the card: a wide,
            // invisible hit line over it outlines the connection on hover and
            // flies there on a press. The pill's segment is shared by all its
            // sources; with more than one, a press selects the argument (pill).
            const hit = (end: string, x1: number, y1: number, x2: number, y2: number) => {
              const ids = focus?.claimsOn.get(lineKey(group.key, end));
              if (!ids || ids.length === 0) return null;
              const goTo = ids.length === 1 ? ids[0] : group.selectable ? group.key : null;
              return (
                <line
                  key={`hit-${end}`}
                  x1={x1} y1={y1} x2={x2} y2={y2}
                  stroke="transparent"
                  strokeWidth={14}
                  style={{ cursor: goTo ? "pointer" : "default", pointerEvents: "stroke" }}
                  onPointerEnter={() => setHoverIds(ids)}
                  onPointerLeave={() => setHoverIds([])}
                  onClick={(e) => {
                    e.stopPropagation();
                    if (goTo) selectAndFly(goTo);
                  }}
                />
              );
            };
            return (
              <g key={`lines-${group.key}`}>
                {group.sources.map((source) =>
                  halo(source.id, source.x ?? 100, source.y ?? 100, group.x, group.y))}
                {halo("out", group.x, group.y, group.tx, group.ty)}
                {/* Every source feeds INTO the pill: a plain segment, the same
                    for evidence into a support and a challenger into a challenge. */}
                {group.sources.map((source) => (
                  <line
                    key={source.id}
                    x1={source.x ?? 100}
                    y1={source.y ?? 100}
                    x2={group.x}
                    y2={group.y}
                    stroke={lit(source.id) ? litColor : color}
                    strokeWidth={lit(source.id) || concedes ? 2.5 : 1.5}
                    strokeOpacity={lit(source.id) || concedes ? 1 : 0.7}
                  />
                ))}
                {/* The pill's own segment, into whatever it is about: a claim,
                    or another pill. Dashed for a challenge. */}
                <line
                  x1={group.x}
                  y1={group.y}
                  x2={group.tx}
                  y2={group.ty}
                  stroke={lit("out") ? litColor : color}
                  strokeWidth={(isChallenge || concedes ? 2.5 : 1.5) + (lit("out") ? 1 : 0)}
                  strokeOpacity={lit("out") || concedes ? 1 : 0.7}
                  strokeDasharray={isChallenge ? "6,3" : "none"}
                />
                {group.sources.map((source) =>
                  hit(source.id, source.x ?? 100, source.y ?? 100, group.x, group.y))}
                {hit("out", group.x, group.y, group.tx, group.ty)}
              </g>
            );
          })}

          {/* ── Pills (relation nodes) ─────────────────────────────── */}
          {relationGroups.map((group) => {
            const isChallenge = isChallengeEdge(group.type);
            // A concession's link wears the concession's colour.
            const color = isChallenge
              ? EDGE_COLORS.challenges
              : group.label === CONCEDES_LABEL
                ? "var(--concede)"
                : group.label === SUBDEBATE_LABEL
                ? EDGE_COLORS.NORMAL
                : isSupportEdge(group.type)
                ? EDGE_COLORS.PARENT_CHILD
                : EDGE_COLORS.NORMAL;
            // ═══ EXPERIMENT: SEMANTIC ZOOM ─ basis labels vanish on the map ═══
            // A concession's pill stays: it is the turn in the argument.
            const concedes = group.label === CONCEDES_LABEL;
            // LINK PILLS TRIAL: the simple layout shows them too, as the old one does.
            // To take them off it again: `((semanticZoom && detailTier === "map") || simpleMap)`.
            const label = (semanticZoom && detailTier === "map") && !concedes ? "" : group.label;
            const jw = label.length * JUNCTION_CHAR_WIDTH + JUNCTION_PADDING_X * 2;
            // A selected pill wears the same solid yellow outline a current
            // claim does. Its own colour (support/challenge) stays in the text.
            const isSelectedJunction = selectedId === group.key;
            const junctionStroke = isSelectedJunction ? CURRENT_STROKE : color;
            const junctionStrokeWidth = isSelectedJunction ? 3 : 1.5;
            const ringW = (label ? jw : JUNCTION_DOT_RADIUS * 2) + 10;
            const ringH = (label ? JUNCTION_HEIGHT : JUNCTION_DOT_RADIUS * 2) + 10;

            return (
              <g
                key={group.key}
                transform={`translate(${group.x},${group.y})`}
                className="graph-junction"
                opacity={focus && !focus.litGroups.has(group.key) && !isSelectedJunction ? (concedes ? 0.85 : 0.45) : 1}
                style={{ cursor: group.selectable ? "pointer" : "default", transition: "opacity 150ms" }}
                onClick={(e) => {
                  if (group.selectable) handleJunctionClick(group.key, e);
                }}
              >
                {/* Hit area. A pill is ~20px tall and shrinks with the zoom;
                    without padding it is unclickable at Fit. Transparent, not
                    "none": it must catch the click and draw nothing. */}
                <rect
                  x={-jw / 2 - 8}
                  y={-JUNCTION_HEIGHT / 2 - 8}
                  width={jw + 16}
                  height={JUNCTION_HEIGHT + 16}
                  fill="transparent"
                />
                {/* Undercut for the viewer: this argument carries nothing for
                    them until the challenge against it is answered. */}
                {group.undercutForViewer && (
                  <rect
                    x={-ringW / 2}
                    y={-ringH / 2}
                    width={ringW}
                    height={ringH}
                    rx={ringH / 2}
                    fill="none"
                    stroke={EDGE_COLORS.challenges}
                    strokeWidth={2}
                    strokeDasharray="4,3"
                  />
                )}
                {label ? (
                  <>
                    <rect
                      x={-jw / 2}
                      y={-JUNCTION_HEIGHT / 2}
                      width={jw}
                      height={JUNCTION_HEIGHT}
                      rx={JUNCTION_HEIGHT / 2}
                      fill={concedes ? "var(--concede)" : "var(--bg)"}
                      stroke={junctionStroke}
                      strokeWidth={junctionStrokeWidth}
                    />
                    <text
                      textAnchor="middle"
                      dominantBaseline="central"
                      fontSize={9}
                      fontWeight={concedes ? 700 : 600}
                      fill={concedes ? "var(--bg)" : color}
                      style={{ pointerEvents: "none", letterSpacing: "0.03em" }}
                    >
                      {label}
                    </text>
                  </>
                ) : (
                  // No basis chosen: a plain dot. Still a node -- it has to be,
                  // so sources converge on it and so it can be a target.
                  <circle
                    r={JUNCTION_DOT_RADIUS}
                    fill="var(--bg)"
                    stroke={junctionStroke}
                    strokeWidth={junctionStrokeWidth}
                  />
                )}
              </g>
            );
          })}

          {/* ── Nodes ─────────────────────────────────────────────── */}
          {positionedNodes.map((node) => {
            const cx = node.x ?? 100;
            const cy = node.y ?? 100;
            const fullHeight = fullClaimHeights?.get(node.id);
            const w = fullHeight ? FULL_CLAIM_WIDTH : node.isRoot ? ROOT_WIDTH : NODE_WIDTH;
            const h = fullHeight ?? (node.isRoot ? ROOT_HEIGHT : NODE_HEIGHT);
            const isSelected = node.id === selectedId;
            // Selecting a pill also focuses the claim it argues for (so the
            // panel and modal have it), but only ONE thing should wear the
            // highlight -- the pill. The claim's own colours stay.
            const linkSelected = !!selectedId && selectedId.startsWith("r");
            const isCurrent = node.isCurrent && !linkSelected;
            const colors = STATUS_COLORS[node.status || ""] || DEFAULT_NODE_COLOR;
            // CHALLENGE COLOUR TRIAL: on the simple layout the orange body says
            // "a challenge" and the border is left to its status.
            const isChallenge = node.type === "challenge";
            // Challenge (root) claims get an orange-tinted body and border; the
            // current/selected highlight still takes precedence when active.
            // A concession has its own tint and weight; a claim given up keeps
            // its body but wears a broken fuchsia border.
            const isConcession = node.type === "concession";
            const isConceded = !!concededBy[node.id];
            const fill = isChallenge ? "var(--challenge-panel)" : isConcession ? "var(--concede-panel)" : colors.fill;
            const stroke = isCurrent ? CURRENT_STROKE : isConceded ? "var(--concede)" : restingStroke(node, !simpleMap);
            const strokeWidth = isCurrent ? 4 : isSelected || isChallenge || isConcession || isConceded ? 3 : 2;
            // ═══════════ EXPERIMENT: SEMANTIC ZOOM (per-node detail) ═══════════
            // `tier` is "full" whenever the experiment is off, so every branch
            // below collapses to the original behaviour.
            // The simple layout's labels are short and never cut: full detail.
            const tier: DetailTier = semanticZoom && !simpleMap ? detailTier : "full";

            // Text is COUNTER-SCALED below "full": the font grows as the graph
            // shrinks, so a label stays about the same size on screen however
            // far you zoom out. Simply hiding text made the zoomed-out view
            // legible-by-omission, which is not the same as useful -- you could
            // see the shape of the argument but not what any of it said.
            //
            // The trade is characters, not pixels: bigger glyphs in a fixed
            // node mean fewer of them, so the label shortens as you zoom out
            // rather than becoming unreadable.
            const effScale = semanticZoom ? Math.max(zoomScale, 0.05) : 1;
            // The cap matters: counter-scaling only works while the glyphs
            // still fit the node, and the node is shrinking too. Past 6x the
            // box is a few screen pixels wide and no font size rescues it.
            const fontScale = tier === "full" ? 1 : Math.min(1 / effScale, 6);
            const bodyFontSize = 10 * fontScale;
            // Once the counter-scale is capped out, the on-screen size starts
            // falling again. Below ~7px the label is noise rather than
            // information, so drop it and let colour and shape carry the view.
            const labelLegible = tier === "full" || bodyFontSize * effScale >= 7;
            // 0.55em is about the average glyph width for this face.
            const charsThatFit = Math.max(
              4,
              Math.floor((node.isRoot ? ROOT_WIDTH : NODE_WIDTH) / (bodyFontSize * 0.55)) - 1
            );
            const cardText = simpleMap?.labels[node.id] ?? node.text;
            const simplePart = simpleMap?.parts[node.id];
            const simpleState = simpleMap?.states[node.id]; // STATUS TRIAL
            const lines = !labelLegible
              ? []
              : tier === "full"
                ? wrapText(cardText, fullHeight ? FULL_CLAIM_CHARS : CHARS_PER_LINE, fullHeight ? Infinity : MAX_LINES)
                : wrapText(cardText, charsThatFit, 2);
            // ═══════════ END EXPERIMENT (per-node detail) ═══════════
            // Center the whole block (sentence + creator + status) based on
            // this node's actual line count, instead of reserving fixed
            // room for MAX_LINES -- keeps everything close together
            // regardless of how long the sentence is.
            const sentenceGap = 4;
            const lineH = tier === "full" ? LINE_HEIGHT : LINE_HEIGHT * fontScale;
            const contentHeight =
              tier === "full"
                ? lines.length * LINE_HEIGHT + sentenceGap +
                  (simpleMap ? 1 + (simpleState ? 1 : 0) + (simplePart?.size ? 1 : 0) + (steps[node.id]?.length ?? 0) : 2) * LINE_HEIGHT
                : lines.length * lineH;
            const sentenceTop = -contentHeight / 2 + lineH * 0.8;
            const creatorY = sentenceTop + (lines.length - 1) * LINE_HEIGHT + sentenceGap + LINE_HEIGHT;
            const statusY = creatorY + LINE_HEIGHT;
            const statusLabel =
              node.status === "TRUE_CLAIM" ? "Status: True" :
              node.status === "FALSE_CLAIM" ? "Status: False" :
              "Status: Undetermined";
            const statusColor = statusColorOf(node);

            // Claims unrelated to the selection step back.
            const dimmed = !!focus && !isSelected && !focus.connectedIds.has(node.id);
            return (
              <g
                key={node.id}
                className="graph-node"
                data-claim-id={node.id}
                opacity={dimmed ? (isConcession || isConceded ? 0.85 : 0.45) : 1}
                style={{ cursor: "pointer", transition: "opacity 150ms" }}
                transform={`translate(${cx},${cy})`}
                onClick={(e) => handleNodeClick(node, e)}
                onPointerEnter={(e) => {
                  const rect = containerRef.current?.getBoundingClientRect();
                  setTooltip({
                    text: node.text,
                    x: e.clientX - (rect?.left ?? 0),
                    y: e.clientY - (rect?.top ?? 0),
                  });
                  if (links?.connectedIds.has(node.id)) setHoverIds([node.id]);
                }}
                onPointerLeave={() => {
                  setTooltip(null);
                  if (hot.has(node.id)) setHoverIds([]);
                }}
              >
                {/* Hovered connection: outlined, as its card and line are */}
                {hot.has(node.id) && (
                  <rect
                    x={-w / 2 - 6}
                    y={-h / 2 - 6}
                    width={w + 12}
                    height={h + 12}
                    rx={13}
                    ry={13}
                    fill="none"
                    stroke="var(--accent-hover)"
                    strokeWidth={2.5}
                    style={{ pointerEvents: "none" }}
                  />
                )}
                {/* Glow ring */}
                {(isSelected || isCurrent) && (
                  <rect
                    x={-w / 2 - 8}
                    y={-h / 2 - 8}
                    width={w + 16}
                    height={h + 16}
                    rx={14}
                    ry={14}
                    fill="none"
                    stroke={isCurrent ? CURRENT_STROKE : colors.stroke}
                    strokeWidth="2"
                    strokeOpacity="0.4"
                    filter={`url(#${component.id}-glow)`}
                  />
                )}
                {/* Node body */}
                <rect
                  x={-w / 2}
                  y={-h / 2}
                  width={w}
                  height={h}
                  rx={10}
                  ry={10}
                  fill={fill}
                  stroke={stroke}
                  strokeWidth={strokeWidth}
                  strokeDasharray={isConceded && !isCurrent ? "6,3" : undefined}
                />
                {/* Claim sentence (wrapped, up to MAX_LINES), top-anchored */}
                <text
                  textAnchor="middle"
                  fill="var(--text-primary)"
                  fontSize={bodyFontSize}
                  fontWeight="500"
                  style={{ pointerEvents: "none", userSelect: "none" }}
                >
                  {lines.map((line, i) => (
                    <tspan key={i} x={0} y={sentenceTop + i * lineH}>
                      {line}
                    </tspan>
                  ))}
                </text>
                {/* Author badge — colored dot + initial, top-left corner.
                    Separate visual channel from the status color (node fill/
                    border) so the two don't compete for the same signal. */}
                {node.creatorUsername && !subdebates[node.id] && !simpleMap && (
                  <g style={{ pointerEvents: "none" }}>
                    <circle
                      cx={-w / 2 + 12}
                      cy={-h / 2 + 12}
                      r={7}
                      fill={colorForAuthor(node.creatorUsername)}
                      stroke="var(--surface-card)"
                      strokeWidth={1.5}
                    />
                    <text
                      x={-w / 2 + 12}
                      y={-h / 2 + 12}
                      textAnchor="middle"
                      dominantBaseline="central"
                      fontSize="8"
                      fontWeight="700"
                      fill="var(--bg)"
                      style={{ userSelect: "none" }}
                    >
                      {node.creatorUsername.charAt(0).toUpperCase()}
                    </text>
                  </g>
                )}
                {/* Conceded, or the concession itself: a tag straddling the
                    top edge, so either reads at any zoom. */}
                {(isConceded || isConcession) && (() => {
                  // A subdebate whose own claim was given up: say who won with it.
                  const won = isConceded && subdebateScores[node.id]?.won ? ` · ${subdebateScores[node.id].leadWords}` : "";
                  const label = isConceded ? `Conceded by ${concededBy[node.id]}${won}` : "Concession";
                  const tagW = label.length * 4.6 + 14;
                  return (
                    <g style={{ pointerEvents: "none" }} transform={`translate(0, ${-h / 2})`}>
                      <rect x={-tagW / 2} y={-7} width={tagW} height={14} rx={7} ry={7}
                        fill="var(--concede)" />
                      <text textAnchor="middle" dominantBaseline="central" fontSize="8" fontWeight="700"
                        fill="var(--bg)" style={{ userSelect: "none" }}>
                        {label}
                      </text>
                    </g>
                  );
                })()}
                {/* Where it stands: a pill straddling the top edge. On a subdebate
                    it is grey while open and the winning side's colour once its
                    claim is conceded; on a topic it counts its subdebates won,
                    open and never challenged. A conceded subdebate says it on its
                    Conceded tag. Drawn at a fixed size in map units, like the
                    box, so it shrinks with the map instead of keeping its size
                    on screen. */}
                {/* A part where the record runs one way: a second frame round
                    the card, and a pill naming the state of the record in
                    words ("Start here · Answer agreed by both sides"). Folded,
                    a tag above the card's right edge says the key reply is
                    inside. Shape and words, not colour alone. */}
                {!isConceded && oneSided[node.id]?.state === "one" && (() => {
                  const part = oneSided[node.id];
                  const pillFont = 8;
                  const pillH = 14;
                  const label = `◆ Start here · ${part.short || part.label}`;
                  const pillW = label.length * pillFont * 0.56 + 16;
                  const folded = !!part.deciding && !shown.has(part.deciding);
                  const tag = "◆ Key reply folded inside";
                  const tagW = tag.length * 7.5 * 0.56 + 12;
                  return (
                    <g style={{ pointerEvents: "none" }}>
                      <title>{`Start here: ${part.label}${part.waiting ? `. ${part.waiting}.` : "."}`}</title>
                      <rect x={-w / 2 - 5} y={-h / 2 - 5} width={w + 10} height={h + 10} rx={13} ry={13}
                        fill="none" stroke="var(--settled)" strokeWidth={1.5} data-onesided-frame={node.id} />
                      <g transform={`translate(0, ${-h / 2})`}>
                        <rect x={-pillW / 2} y={-pillH / 2} width={pillW} height={pillH} rx={pillH / 2} ry={pillH / 2}
                          fill="var(--panel-2)" stroke="var(--settled)" strokeWidth={1.25} />
                        <text textAnchor="middle" dominantBaseline="central" fontSize={pillFont} fontWeight="700"
                          fill="var(--text)" style={{ userSelect: "none" }} data-onesided-pill={node.id}>
                          {label}
                        </text>
                      </g>
                      {folded && (
                        <g transform={`translate(${w / 2 - tagW}, ${-h / 2 - 22})`}>
                          <rect x={0} y={0} width={tagW} height={12} rx={6} ry={6}
                            fill="var(--panel)" stroke="var(--line-strong)" strokeWidth={1} />
                          <text x={tagW / 2} y={6} textAnchor="middle" dominantBaseline="central" fontSize={7.5}
                            fontWeight="600" fill="var(--text-2)" style={{ userSelect: "none" }} data-onesided-folded={node.id}>
                            {tag}
                          </text>
                        </g>
                      )}
                    </g>
                  );
                })()}
                {/* The reply that does the work in a part marked above: a
                    dashed frame and a "Key reply" tag on its top edge. */}
                {keyReplyOf[node.id] && (() => {
                  const label = "◆ Key reply";
                  const tagW = label.length * 8 * 0.6 + 14;
                  return (
                    <g style={{ pointerEvents: "none" }}>
                      <rect x={-w / 2 - 5} y={-h / 2 - 5} width={w + 10} height={h + 10} rx={13} ry={13}
                        fill="none" stroke="var(--settled)" strokeWidth={2} strokeDasharray="5,3" />
                      <g transform={`translate(${-w / 2 + 10 + tagW / 2}, ${-h / 2 - 5})`}>
                        <rect x={-tagW / 2} y={-7} width={tagW} height={14} rx={7} ry={7}
                          fill="var(--settled)" />
                        <text textAnchor="middle" dominantBaseline="central" fontSize="8" fontWeight="700"
                          fill="var(--bg)" style={{ userSelect: "none" }} data-key-reply={node.id}>
                          {label}
                        </text>
                      </g>
                    </g>
                  );
                })()}
                {!isConceded && oneSided[node.id]?.state !== "one" && ((subdebateScores[node.id] && !simpleMap) || groupLeads[node.id]) && (() => {
                  const pillFont = 8;
                  const pillH = 14;
                  // The simple layout says a part's state on the card itself.
                  const score = simpleMap ? undefined : subdebateScores[node.id];
                  if (score) {
                    const label = score.leadWords ?? "";
                    if (!label) return null;
                    const pillW = label.length * pillFont * 0.6 + 14;
                    return (
                      <g style={{ pointerEvents: "none" }} transform={`translate(0, ${-h / 2})`}>
                        <rect x={-pillW / 2} y={-pillH / 2} width={pillW} height={pillH} rx={pillH / 2} ry={pillH / 2}
                          fill={isAgreed(score.leadWords) ? "var(--settled)" : leadColor(score.lead)} />
                        <text textAnchor="middle" dominantBaseline="central" fontSize={pillFont} fontWeight="700"
                          fill="var(--bg)" style={{ userSelect: "none" }}>
                          {label}
                        </text>
                      </g>
                    );
                  }
                  const g = groupLeads[node.id];
                  const parts = groupParts(g);
                  const plain = `Subdebates: ${parts.map((part) => part.text).join(" · ")}`;
                  const pillW = plain.length * pillFont * 0.56 + 14;
                  return (
                    <g style={{ pointerEvents: "none" }} transform={`translate(0, ${-h / 2})`}>
                      <rect x={-pillW / 2} y={-pillH / 2} width={pillW} height={pillH} rx={pillH / 2} ry={pillH / 2}
                        fill="var(--panel-2)" stroke="var(--line-strong)" strokeWidth={1} />
                      <text textAnchor="middle" dominantBaseline="central" fontSize={pillFont} fontWeight="700"
                        fill="var(--text)" style={{ userSelect: "none" }}>
                        {"Subdebates: "}
                        {parts.map((part, i) => (
                          <tspan key={part.text} fill={part.color ?? "var(--text)"}>{(i > 0 ? " · " : "") + part.text}</tspan>
                        ))}
                      </text>
                    </g>
                  );
                })()}
                {/* A subdebate: what has become of each side's claims, along the
                    box's bottom edge. Two bars, for the topic (blue tick) over
                    against it (orange tick), each as shares of its own side, so
                    the side with more claims doesn't draw a bigger bar. The tag
                    under them says it in numbers. All of it is a fixed size in
                    map units, like the box, so it shrinks with the map. */}
                {subdebateScores[node.id] && !simpleMap && (() => {
                  const score = subdebateScores[node.id];
                  const barH = 3;
                  const gap = 1;
                  const tick = 4;
                  const barW = w - 16 - tick - gap;
                  const barX = -w / 2 + 8 + tick + gap;
                  const row = (side: SubdebateSide, y: number, tickColor: string) => {
                    let x = barX;
                    const unanswered = side.unanswered ?? 0;
                    // Answered but challenged again is pale; no reply at all is solid.
                    const parts: [number, string, number][] = [
                      [side.defended, "var(--settled)", 1],
                      [side.challenged - unanswered, "var(--open)", 0.5],
                      [unanswered, "var(--open)", 1],
                      [side.conceded, "var(--concede)", 1],
                      [side.untouched, "var(--text-3)", 1],
                    ];
                    return (
                      <>
                        <rect x={-w / 2 + 8} y={y} width={tick} height={barH} fill={tickColor} />
                        {side.claims === 0
                          ? <rect x={barX} y={y} width={barW} height={barH} fill="var(--panel)" />
                          : parts.map(([count, color, opacity], i) => {
                              const width = (barW * count) / side.claims;
                              const rect = count > 0 ? <rect key={i} x={x} y={y} width={width} height={barH} fill={color} fillOpacity={opacity} /> : null;
                              x += width;
                              return rect;
                            })}
                      </>
                    );
                  };
                  const barsTop = h / 2 - barH - gap / 2;
                  const barsBottom = h / 2 + barH + gap / 2;
                  const tagFont = 8;
                  const tagLineH = 11;
                  const sideWords = (side: SubdebateSide) =>
                    `${side.defended} defended, ${side.challenged} challenged` +
                    `${(side.unanswered ?? 0) > 0 ? ` (${side.unanswered} no reply)` : ""}` +
                    `${side.conceded > 0 ? `, ${side.conceded} conceded` : ""}`;
                  const forLine = `For ${sideWords(score.for)}`;
                  const againstLine = `Against ${sideWords(score.against)}`;
                  const tagW = Math.max(forLine.length, againstLine.length) * tagFont * 0.56 + 12;
                  const tagH = 2 * tagLineH + 4;
                  const tagTop = barsBottom + gap;
                  return (
                    <g style={{ pointerEvents: "none" }}>
                      {row(score.for, barsTop, "var(--accent)")}
                      {row(score.against, barsTop + barH + gap, "var(--challenge)")}
                      <g>
                        <rect x={-tagW / 2} y={tagTop} width={tagW} height={tagH} rx={8}
                          fill="var(--panel-2)" stroke="var(--line-strong)" strokeWidth={1} />
                        <text textAnchor="middle" fontSize={tagFont} fontWeight="700" fill="var(--text)" style={{ userSelect: "none" }}>
                          <tspan x={0} y={tagTop + 2 + tagLineH * 0.8} fill="var(--accent-hover)">{forLine}</tspan>
                          <tspan x={0} y={tagTop + 2 + tagLineH * 1.8} fill="var(--challenge)">{againstLine}</tspan>
                        </text>
                      </g>
                    </g>
                  );
                })()}
                {/* Created by / Status — only at "full".
                    ═══ EXPERIMENT: SEMANTIC ZOOM ═══
                    At 8px these are the first things to become illegible, and
                    both are already carried by other channels: the author by
                    the coloured badge above, the status by the node's own
                    fill and border. Dropping them loses no information at a
                    scale where they could not be read anyway. */}
                {tier === "full" && simpleMap && (
                  <>
                    <text textAnchor="middle" y={creatorY} fill="var(--text-muted)" fontSize="8"
                      style={{ pointerEvents: "none" }} data-simple-by={node.id}>
                      {`By: ${node.creatorUsername || `#${node.id}`}`}
                    </text>
                    {/* STATUS TRIAL: the dot and word the outline shows. */}
                    {simpleState && (() => {
                      const look = stateLook(simpleState);
                      return (
                        <g style={{ pointerEvents: "none" }} data-simple-state={node.id}>
                          <circle cx={-simpleState.length * 2.35 - 4} cy={statusY - 3} r={2.9}
                            fill={look.hollow ? "none" : look.color} stroke={look.color} strokeWidth={1.4} />
                          <text textAnchor="middle" x={3} y={statusY} fontSize="8.5" fontWeight="700" fill="var(--text-2)">
                            {simpleState}
                          </text>
                        </g>
                      );
                    })()}
                    {(steps[node.id] ?? []).map((words, i) => (
                      <text key={words} textAnchor="middle" fontSize="8.5" fontWeight="700" fill="var(--challenge)"
                        y={creatorY + ((simpleState ? 1 : 0) + (simplePart?.size ? 1 : 0) + 1 + i) * LINE_HEIGHT}
                        style={{ pointerEvents: "none" }} data-simple-step={node.id}>
                        {words}
                      </text>
                    ))}
                    {simplePart?.size && (
                      <text textAnchor="middle" y={statusY + LINE_HEIGHT} fill="var(--text-muted)" fontSize="8"
                        style={{ pointerEvents: "none" }} data-simple-size={node.id}>
                        {simplePart.size}
                      </text>
                    )}
                  </>
                )}
                {tier === "full" && !simpleMap && (
                  <>
                    <text
                      textAnchor="middle"
                      y={creatorY}
                      fill="var(--text-muted)"
                      fontSize="8"
                      style={{ pointerEvents: "none" }}
                    >
                      {subdebates[node.id] ? subdebates[node.id][0] : `By: ${node.creatorUsername || `#${node.id}`}`}
                    </text>
                    <text
                      textAnchor="middle"
                      y={statusY}
                      fill={subdebates[node.id] ? "var(--text-2)" : statusColor}
                      fontSize="8"
                      fontWeight="600"
                      style={{ pointerEvents: "none" }}
                    >
                      {subdebates[node.id] ? subdebates[node.id][1] : statusLabel}
                    </text>
                  </>
                )}
                {/* Open or fold: on the right edge, "+N" for the claims folded
                    under it, "−" once its replies show. The only way to open
                    or fold a claim: pressing it neither selects nor moves the
                    camera. A claim with nothing under it has none. */}
                {markers.has(node.id) && (() => {
                  const m = markers.get(node.id)!;
                  const label = m.open ? "−" : `+${m.hidden}`;
                  const mw = Math.max(28, label.length * 8.5 + 14);
                  const mh = 24;
                  // About a fingertip on screen whatever the zoom, but never so
                  // wide it reaches the next claim.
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
                      <title>{m.open ? "Fold away the replies under this claim" : `Open: ${m.hidden} claim${m.hidden === 1 ? "" : "s"} under this`}</title>
                      {/* A bigger target than the pill, for a finger */}
                      <circle r={hitR} fill="transparent" />
                      <rect x={-mw / 2} y={-mh / 2} width={mw} height={mh} rx={mh / 2} ry={mh / 2}
                        fill={m.open ? "var(--panel-2)" : "var(--accent)"}
                        stroke={m.open ? "var(--line-strong)" : "var(--accent)"} strokeWidth={1.5} />
                      <text textAnchor="middle" dominantBaseline="central" fontSize={m.open ? 16 : 12} fontWeight="700"
                        fill={m.open ? "var(--text)" : "var(--bg)"} style={{ userSelect: "none", pointerEvents: "none" }}>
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

      {/* Tooltip */}
      {tooltip && (
        <div
          className="graph-tooltip"
          style={{
            position: "absolute",
            left: tooltip.x + 12,
            top: tooltip.y - 10,
            background: "var(--surface-elevated)",
            border: "1px solid var(--border-default)",
            borderRadius: "var(--radius-md)",
            padding: "0.5rem 0.75rem",
            fontSize: "0.8125rem",
            color: "var(--text-primary)",
            maxWidth: "280px",
            pointerEvents: "none",
            zIndex: 100,
            boxShadow: "var(--shadow-lg)",
          }}
        >
          {tooltip.text}
        </div>
      )}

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

      {/* The map's switches: Focus and Side cards, each on its own, and
          opening or folding the whole map at once. */}
      {allNodes.length > 0 && (
        <div
          data-fold-controls
          ref={controlsRef}
          style={{
            position: "absolute",
            // Top right: the Key is top left, and the chat bar and the zoom
            // controls take the bottom on a phone. Wraps on a narrow map.
            top: "0.75rem",
            right: "0.75rem",
            // The simple layout has no Key button to leave room for.
            maxWidth: simpleMap ? "calc(100% - 1.5rem)" : "calc(100% - 6.5rem)",
            display: "flex",
            flexWrap: "wrap",
            justifyContent: "flex-end",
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
                <button
                  key={v.id}
                  type="button"
                  data-view-choice={v.id}
                  aria-pressed={v.on}
                  onClick={() => pickOutline(v.id === "outline")}
                  style={{
                    whiteSpace: "nowrap",
                    height: "28px",
                    padding: "0 0.65rem",
                    borderRadius: "9999px",
                    border: `1px solid ${v.on ? "var(--accent)" : "var(--border-default)"}`,
                    background: v.on ? "var(--accent)" : "var(--surface-elevated)",
                    color: v.on ? "var(--bg, #fff)" : "var(--text-secondary)",
                    fontWeight: v.on ? 700 : 400,
                    cursor: "pointer",
                    fontSize: "12px",
                    boxShadow: "var(--shadow-lg)",
                  }}
                >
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
            <button
              key={t.id}
              data-map-switch={t.id}
              aria-pressed={t.on}
              title={t.title}
              onClick={t.act}
              style={{
                whiteSpace: "nowrap",
                height: "28px",
                padding: "0 0.65rem",
                borderRadius: "9999px",
                border: `1px solid ${t.on ? "var(--accent)" : "var(--border-default)"}`,
                background: t.on ? "var(--accent-soft)" : "var(--surface-elevated)",
                color: t.on ? "var(--accent-hover)" : "var(--text-secondary)",
                cursor: "pointer",
                fontSize: "12px",
                boxShadow: "var(--shadow-lg)",
              }}
            >
              {t.on ? "✓ " : ""}{t.words}
            </button>
          ))}
          {allNodes.length > 1 && [
            { id: "open", words: dims.width >= 420 && !simpleMap ? "Open everything" : "Open all", act: openEverything, off: everythingOpen },
            { id: "fold", words: dims.width >= 420 && !simpleMap ? "Fold everything" : "Fold all", act: foldEverything, off: false },
          ].map((b) => (
            <button
              key={b.id}
              data-fold-all={b.id}
              disabled={b.off}
              onClick={b.act}
              style={{
                whiteSpace: "nowrap",
                height: "28px",
                padding: "0 0.65rem",
                borderRadius: "9999px",
                border: "1px solid var(--border-default)",
                background: "var(--surface-elevated)",
                color: b.off ? "var(--text-3)" : "var(--text-secondary)",
                cursor: b.off ? "default" : "pointer",
                fontSize: "12px",
                boxShadow: "var(--shadow-lg)",
              }}
            >
              {b.words}
            </button>
          ))}
          {/* The simple layout: everything else behind one Options control
              (the map's own switches, so not on the outline). */}
          {simpleMap && !outlineShowing && (
            <button
              type="button"
              data-map-options
              aria-expanded={optionsOpen}
              onClick={() => setOptionsOpen((was) => !was)}
              style={{
                whiteSpace: "nowrap",
                height: "28px",
                padding: "0 0.65rem",
                borderRadius: "9999px",
                border: `1px solid ${optionsOpen ? "var(--accent)" : "var(--border-default)"}`,
                background: optionsOpen ? "var(--accent-soft)" : "var(--surface-elevated)",
                color: optionsOpen ? "var(--accent-hover)" : "var(--text-secondary)",
                cursor: "pointer",
                fontSize: "12px",
                boxShadow: "var(--shadow-lg)",
              }}
            >
              Options {optionsOpen ? "▴" : "▾"}
            </button>
          )}
          {simpleMap && <StateLegend words={Object.values(simpleMap.states)} steps={Object.keys(steps).length > 0} />}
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
                { id: "reset", words: "Reset zoom", on: false, act: () => {
                    const svg = d3.select(svgRef.current);
                    const zoom = zoomRef.current;
                    if (!svg.node() || !zoom) return;
                    cancelFlight();
                    svg.transition().duration(300).call(zoom.transform, d3.zoomIdentity.translate(0, 0).scale(1));
                  } },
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

      {/* Controls (in the simple layout, under Options) */}
      <div
        style={{
          display: simpleMap ? "none" : "flex",
          position: "absolute",
          bottom: "0.75rem",
          right: "0.75rem",
          gap: "0.375rem",
          zIndex: 3,
        }}
      >
        {/* ═══════════ EXPERIMENT: SEMANTIC ZOOM (toggle) ═══════════
            Delete this button to remove the control; the feature then sits
            permanently at SEMANTIC_ZOOM_DEFAULT. */}
        <button
          onClick={() => setSemanticZoom((v) => !v)}
          className="graph-zoom-btn"
          title={
            semanticZoom
              ? `Semantic zoom ON (${detailTier}) — click for classic view`
              : "Semantic zoom OFF — click to simplify nodes when zoomed out"
          }
          style={{
            width: "28px",
            height: "28px",
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
            background: semanticZoom ? "var(--accent-soft)" : "var(--surface-elevated)",
            border: `1px solid ${semanticZoom ? "var(--accent)" : "var(--border-default)"}`,
            borderRadius: "var(--radius-sm)",
            cursor: "pointer",
            color: semanticZoom ? "var(--accent-hover)" : "var(--text-secondary)",
            fontSize: "0.8125rem",
          }}
        >
          ⌸
        </button>
        {/* ═══════════ END EXPERIMENT (toggle) ═══════════ */}
        <button
          onClick={() => {
            const svg = d3.select(svgRef.current);
            const zoom = zoomRef.current;
            if (!svg.node() || !zoom) return;
            cancelFlight();
            svg
              .transition()
              .duration(300)
              .call(zoom.transform, d3.zoomIdentity.translate(0, 0).scale(1));
          }}
          className="graph-zoom-btn"
          title="Reset zoom to 100%"
          style={{
            width: "28px",
            height: "28px",
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
            background: "var(--surface-elevated)",
            border: "1px solid var(--border-default)",
            borderRadius: "var(--radius-sm)",
            cursor: "pointer",
            color: "var(--text-secondary)",
            fontSize: "0.8125rem",
          }}
        >
          ⟲
        </button>
        <button
          onClick={() => fitToView()}
          className="graph-zoom-btn"
          title="Fit whole debate in view"
          style={{
            width: "28px",
            height: "28px",
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
            background: "var(--surface-elevated)",
            border: "1px solid var(--border-default)",
            borderRadius: "var(--radius-sm)",
            cursor: "pointer",
            color: "var(--text-secondary)",
            fontSize: "0.8125rem",
          }}
        >
          ⊞
        </button>
      </div>

      {/* Key: a button, and the legend under it while open */}
      {!simpleMap && <button
        type="button"
        onClick={toggleKey}
        className="graph-zoom-btn"
        aria-expanded={keyOpen}
        title={keyOpen ? "Hide the key" : "Show what the colours and lines mean"}
        style={{
          position: "absolute",
          top: "0.75rem",
          left: "0.75rem",
          height: "28px",
          padding: "0 0.6rem",
          gap: "0.35rem",
          background: keyOpen ? "var(--accent-soft)" : "var(--surface-elevated)",
          border: `1px solid ${keyOpen ? "var(--accent)" : "var(--border-default)"}`,
          borderRadius: "var(--radius-sm)",
          color: keyOpen ? "var(--accent-hover)" : "var(--text-secondary)",
          fontSize: "0.75rem",
        }}
      >
        <span aria-hidden="true">{keyOpen ? "▾" : "▸"}</span>
        Key
      </button>}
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
              left: "calc(0.75rem + 72px)",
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
      {keyOpen && (
      <div
        style={{
          position: "absolute",
          top: "calc(0.75rem + 32px)",
          left: "0.75rem",
          maxWidth: "min(28rem, calc(100% - 1.5rem))",
          display: "flex",
          flexWrap: "wrap",
          gap: "0.5rem",
          fontSize: "0.6875rem",
          color: "var(--text-muted)",
          background: "var(--panel)",
          padding: "0.375rem 0.5rem",
          borderRadius: "var(--radius-sm)",
          border: "1px solid var(--border-subtle)",
        }}
      >
        <span style={{ display: "flex", alignItems: "center", gap: "0.25rem" }}>
          <span style={{ width: 8, height: 8, borderRadius: "50%", background: "var(--settled)", display: "inline-block" }} />
          True
        </span>
        <span style={{ display: "flex", alignItems: "center", gap: "0.25rem" }}>
          <span style={{ width: 8, height: 8, borderRadius: "50%", background: "var(--open)", display: "inline-block" }} />
          False
        </span>
        <span style={{ display: "flex", alignItems: "center", gap: "0.25rem" }}>
          <span style={{ width: 8, height: 8, borderRadius: "50%", background: "var(--text-3)", display: "inline-block" }} />
          Undetermined
        </span>
        <span style={{ display: "flex", alignItems: "center", gap: "0.25rem" }}>
          <span style={{ width: 12, height: 0, borderTop: "2px dashed var(--challenge)", display: "inline-block" }} />
          Challenge
        </span>
        <span style={{ display: "flex", alignItems: "center", gap: "0.25rem" }}>
          <span style={{ width: 12, height: 0, borderTop: "2px solid var(--concede)", display: "inline-block" }} />
          Concession
        </span>
        <span style={{ display: "flex", alignItems: "center", gap: "0.25rem" }}>
          <span style={{ width: 12, height: 0, borderTop: `2px solid ${EDGE_COLORS.NORMAL}`, display: "inline-block" }} />
          Subdebate
        </span>
        <span style={{ flexBasis: "100%" }}>
          A subdebate's bars: <span style={{ color: "var(--accent-hover)" }}>blue</span> is the side for the topic,{" "}
          <span style={{ color: "var(--challenge)" }}>orange</span> the side against it. Each bar is that side's own claims:{" "}
          <span style={{ color: "var(--settled)" }}>defended</span>, <span style={{ color: "var(--open)" }}>being challenged</span> (solid where nobody has
          replied, pale where a reply was challenged again), <span style={{ color: "var(--concede)" }}>conceded</span>, grey never
          challenged. Numbers are for–against. The pill on top says where it stands: won, once its own claim is conceded;
          otherwise open, with how many challenges nobody has answered yet.
        </span>
        {uniqueAuthors.length > 0 && (
          <span
            style={{
              width: 1,
              alignSelf: "stretch",
              background: "var(--border-subtle)",
              margin: "0 0.125rem",
            }}
          />
        )}
        {uniqueAuthors.map((author) => (
          <span key={author} style={{ display: "flex", alignItems: "center", gap: "0.25rem" }}>
            <span
              style={{
                width: 8,
                height: 8,
                borderRadius: "50%",
                background: colorForAuthor(author),
                display: "inline-block",
              }}
            />
            {author}
          </span>
        ))}
      </div>
      )}
    </div>
  );
};

export default DebateGraph;
