// mapFolding.ts -- which claims the map shows, as the reader opens and folds them.
//
// Pure: no React, no DOM. The map opens folded and the reader opens claims in
// place. What opening a claim shows is the server's (data-unfold: the focus
// Brief's own unfolding rule, see branch::OpensOf), so the map and the Brief
// unfold alike; this file only keeps track of what is open.
//
// The state is the set of claims shown. A claim is shown only while the claim
// it hangs from is, so folding a claim hides everything under it, and opening
// one adds what the rule shows under it.

import type { GraphEdge } from "./graphLayout";

// Claim -> the claims directly under it (the sources of the edges aimed at
// it), and claim -> the claim it first hangs from. In relation order, as the
// server's tree is.
export interface MapTree {
  children: Map<string, string[]>;
  parentOf: Map<string, string>;
}

export function treeFromEdges(edges: GraphEdge[]): MapTree {
  const sorted = [...edges].sort((a, b) => (a.relationId ?? 0) - (b.relationId ?? 0));
  const children = new Map<string, string[]>();
  const parentOf = new Map<string, string>();
  for (const e of sorted) {
    if (!e.source || !e.target || e.source === e.target) continue;
    const list = children.get(e.target) ?? [];
    if (!list.includes(e.source)) list.push(e.source);
    children.set(e.target, list);
    if (!parentOf.has(e.source)) parentOf.set(e.source, e.target);
  }
  return { children, parentOf };
}

// Everything under `id`, not counting it.
export function below(tree: MapTree, id: string): Set<string> {
  const out = new Set<string>();
  const todo = [id];
  while (todo.length) {
    const cur = todo.pop()!;
    for (const c of tree.children.get(cur) ?? []) {
      if (c !== id && !out.has(c)) {
        out.add(c);
        todo.push(c);
      }
    }
  }
  return out;
}

export type Opens = Record<string, string[]>;

// What opening `id` shows: the rule's claims, and always its direct replies.
function shownByOpening(tree: MapTree, opens: Opens, id: string): string[] {
  return [...(tree.children.get(id) ?? []), ...(opens[id] ?? [])];
}

export function openClaim(shown: Set<string>, tree: MapTree, opens: Opens, id: string): Set<string> {
  const next = new Set(shown);
  next.add(id);
  for (const c of shownByOpening(tree, opens, id)) next.add(c);
  return next;
}

export function foldClaim(shown: Set<string>, tree: MapTree, id: string): Set<string> {
  const next = new Set(shown);
  for (const c of below(tree, id)) next.delete(c);
  return next;
}

// Opens every claim on the way down to the last one, and that one too. One
// already open (its replies showing) is left as it is.
export function openPath(shown: Set<string>, tree: MapTree, opens: Opens, path: string[]): Set<string> {
  let next = shown;
  for (const id of path) {
    const kids = tree.children.get(id) ?? [];
    if (kids.length > 0 && !kids.every((c) => next.has(c))) next = openClaim(next, tree, opens, id);
  }
  return next;
}

// From the top down: the first claims of the chain above `id`, by first
// parents, ending with `id`.
export function pathTo(tree: MapTree, id: string): string[] {
  const path = [id];
  const seen = new Set(path);
  for (let p = tree.parentOf.get(id); p !== undefined && !seen.has(p); p = tree.parentOf.get(p)) {
    seen.add(p);
    path.push(p);
  }
  return path.reverse();
}

// A debate this small is shown whole when the map first opens: folding a
// handful of claims away hides more than it helps. Only the first view;
// opening and folding afterwards follow the rule as everywhere.
export const SHOW_WHOLE_UP_TO = 10;

// How the map opens: the topic and its subdebates when it has them, otherwise
// the main claim opened by the rule (so a single line opens fully), or all of
// it when the whole debate is small.
export function firstView(tree: MapTree, opens: Opens, rootId: string, rootIsTopic: boolean): Set<string> {
  const shown = new Set<string>([rootId]);
  if (rootIsTopic) {
    for (const c of tree.children.get(rootId) ?? []) shown.add(c);
    return shown;
  }
  const all = below(tree, rootId);
  if (all.size + 1 <= SHOW_WHOLE_UP_TO) return new Set([rootId, ...all]);
  return openClaim(shown, tree, opens, rootId);
}

// "Fold all": back to how the map opens, or, where that is already everything
// (a small debate), down to the main claim alone, so the button always folds.
export function foldedView(tree: MapTree, opens: Opens, rootId: string, rootIsTopic: boolean): Set<string> {
  const first = firstView(tree, opens, rootId, rootIsTopic);
  return first.size > below(tree, rootId).size ? new Set([rootId]) : first;
}

// Only what can be reached from the top through shown claims: a claim whose
// parent was folded (or which no longer exists) drops out.
export function reachable(shown: Set<string>, tree: MapTree, rootId: string): Set<string> {
  const out = new Set<string>([rootId]);
  const todo = [rootId];
  while (todo.length) {
    const cur = todo.pop()!;
    for (const c of tree.children.get(cur) ?? []) {
      if (shown.has(c) && !out.has(c)) {
        out.add(c);
        todo.push(c);
      }
    }
  }
  return out;
}

// What a shown claim's marker says: how many claims under it are folded away,
// and whether its own replies are showing (then it can be folded).
export function markerOf(shown: Set<string>, tree: MapTree, id: string): { hidden: number; open: boolean } | null {
  const kids = tree.children.get(id) ?? [];
  if (kids.length === 0) return null;
  const open = kids.every((c) => shown.has(c));
  let hidden = 0;
  if (!open) for (const c of below(tree, id)) if (!shown.has(c)) hidden++;
  return { hidden, open };
}
