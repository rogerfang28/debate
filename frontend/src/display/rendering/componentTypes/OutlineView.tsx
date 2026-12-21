// OutlineView.tsx -- the Debate tab as a top-to-bottom outline (a trial).
//
// TRIAL, for Roger to keep or drop. It shows only where the map has the simple
// layout (data-simple, DEBATE_SIMPLE_BRIEF on the server), and the map offers
// "View: Outline | Map". To remove it: delete this file and the lines in
// GraphComponent.tsx marked "OUTLINE TRIAL".
//
// It draws nothing of its own about the debate: the map's folding (what is
// shown, the +N / − markers, Open all / Fold all), its short labels, part
// states and sizes, and its selection are all the map's, passed in. One claim
// per line, indented under the claim it replies to, in the map's order.

import React from "react";
import type { GraphEdge, GraphNode } from "./graphLayout";
import { isChallengeEdge } from "./graphLayout";
import type { MapTree } from "./mapFolding";
import { CONCEDES_LABEL } from "./connectionCards";
import { StateMark, StepNote } from "./ClaimState"; // STATUS TRIAL

export interface OutlineRow {
  id: string;
  depth: number;
  // How it answers the line above it: "support", "challenge" or "concede";
  // empty for the top claim.
  role: "" | "support" | "challenge" | "concede";
}

// The shown claims in reading order: depth first from the top claim, each
// claim under the claim it first hangs from (so it appears once), replies in
// the map's own order.
export function outlineRows(shown: Set<string>, tree: MapTree, rootId: string, edges: GraphEdge[]): OutlineRow[] {
  const rows: OutlineRow[] = [];
  if (!rootId || !shown.has(rootId)) return rows;
  const roleOf = (child: string, parent: string): OutlineRow["role"] => {
    const e = edges
      .filter((x) => x.source === child && x.target === parent)
      .sort((a, b) => (a.relationId ?? 0) - (b.relationId ?? 0))[0];
    if (!e) return "support";
    if (isChallengeEdge(e.type)) return "challenge";
    if ((e.basis ?? "").trim() === CONCEDES_LABEL) return "concede";
    return "support";
  };
  const seen = new Set<string>();
  const walk = (id: string, depth: number, role: OutlineRow["role"]) => {
    if (seen.has(id)) return;
    seen.add(id);
    rows.push({ id, depth, role });
    for (const c of tree.children.get(id) ?? []) {
      if (shown.has(c) && tree.parentOf.get(c) === id) walk(c, depth + 1, roleOf(c, id));
    }
  };
  walk(rootId, 0, "");
  return rows;
}

// The map's line colours: grey for support, the challenge colour (dashed on
// the map) for a challenge, the concession colour for a concession.
const ROLE_COLOR: Record<OutlineRow["role"], string> = {
  "": "var(--accent)",
  support: "var(--text-3)",
  challenge: "var(--challenge)",
  concede: "var(--concede)",
};
const ROLE_WORDS: Record<OutlineRow["role"], string> = {
  "": "The main claim",
  support: "Supports the line above",
  challenge: "Challenges the line above",
  concede: "Concedes to the line above",
};

// A small fixed step, and no deeper than this many steps, so a phone never
// scrolls sideways.
const INDENT_PX = 14;
const MAX_INDENT_STEPS = 6;

interface OutlineViewProps {
  rows: OutlineRow[];
  nodeById: Map<string, GraphNode>;
  labels: Record<string, string>;
  parts: Record<string, { state: string; size: string }>;
  states: Record<string, string>;
  stepNotes: Record<string, string[]>;
  markers: Map<string, { hidden: number; open: boolean }>;
  selectedId: string | null;
  topPad: number;
  onSelect: (node: GraphNode, e: React.MouseEvent) => void;
  onOpenOrFold: (id: string, fold: boolean) => void;
}

const OutlineView: React.FC<OutlineViewProps> = ({
  rows, nodeById, labels, parts, states, stepNotes, markers, selectedId, topPad, onSelect, onOpenOrFold,
}) => (
  <div
    data-outline
    role="tree"
    aria-label="The debate as an outline"
    style={{
      position: "absolute",
      inset: 0,
      zIndex: 2,
      overflowY: "auto",
      overflowX: "hidden",
      background: "var(--surface-card)",
      padding: `${topPad}px 0.75rem 1.5rem`,
    }}
  >
    {rows.map((row) => {
      const node = nodeById.get(row.id);
      if (!node) return null;
      const m = markers.get(row.id);
      const part = parts[row.id];
      const selected = selectedId === row.id;
      const color = ROLE_COLOR[row.role];
      const steps = Math.min(row.depth, MAX_INDENT_STEPS);
      return (
        <div
          key={row.id}
          role="treeitem"
          aria-level={row.depth + 1}
          aria-selected={selected}
          aria-expanded={m ? m.open : undefined}
          data-outline-row={row.id}
          data-outline-depth={row.depth}
          onClick={(e) => onSelect(node, e)}
          style={{
            display: "flex",
            alignItems: "flex-start",
            gap: "0.4rem",
            marginLeft: `${steps * INDENT_PX}px`,
            padding: "0.35rem 0.5rem",
            borderRadius: "var(--radius-sm)",
            borderLeft: row.depth > MAX_INDENT_STEPS ? "1px dotted var(--border-default)" : undefined,
            background: selected ? "var(--accent-soft)" : "transparent",
            outline: selected ? "1px solid var(--accent)" : "none",
            cursor: "pointer",
            minWidth: 0,
          }}
        >
          {/* Open or fold: the map's own marker. */}
          <span style={{ width: "2.1rem", flexShrink: 0, display: "flex", justifyContent: "flex-start" }}>
            {m && (
              <button
                type="button"
                data-outline-fold={row.id}
                aria-label={m.open ? "Fold the replies under this claim" : `Open ${m.hidden} claim${m.hidden === 1 ? "" : "s"} under this claim`}
                onClick={(e) => {
                  e.stopPropagation();
                  onOpenOrFold(row.id, m.open);
                }}
                style={{
                  minWidth: "1.9rem",
                  height: "1.35rem",
                  padding: "0 0.3rem",
                  borderRadius: "9999px",
                  border: "1px solid var(--border-default)",
                  background: m.open ? "transparent" : "var(--surface-elevated)",
                  color: "var(--text-secondary)",
                  fontSize: "11px",
                  fontWeight: 700,
                  cursor: "pointer",
                  lineHeight: 1,
                }}
              >
                {m.open ? "−" : `+${m.hidden}`}
              </button>
            )}
          </span>
          {/* Supports or challenges the line above, in the map's line colours. */}
          <span
            data-outline-role={row.role || "root"}
            title={ROLE_WORDS[row.role]}
            aria-label={ROLE_WORDS[row.role]}
            style={{
              flexShrink: 0,
              width: "0.85rem",
              height: 0,
              marginTop: "0.6rem",
              borderTop: `2px ${row.role === "challenge" ? "dashed" : "solid"} ${color}`,
            }}
          />
          <span style={{ flex: 1, minWidth: 0 }}>
            <span
              style={{
                display: "block",
                color: "var(--text)",
                fontSize: row.depth === 0 ? "15px" : "14px",
                fontWeight: row.depth === 0 || part ? 600 : 400,
                lineHeight: 1.35,
                overflowWrap: "anywhere",
              }}
            >
              {labels[row.id] ?? node.text}
            </span>
            <span
              style={{
                display: "flex",
                flexWrap: "wrap",
                gap: "0 0.5rem",
                fontSize: "12px",
                color: "var(--text-muted)",
                lineHeight: 1.35,
              }}
            >
              {states[row.id] && <StateMark word={states[row.id]!} id={row.id} />}
              {(stepNotes[row.id] ?? []).map((words) => <StepNote key={words} words={words} />)}
              <span data-outline-by={row.id}>
                {/* FULL CLAIM TRIAL: with no short label, the line is the claim itself. */}
                {`${labels[row.id] ? "" : "By: "}${node.creatorUsername || `#${node.id}`}`}
              </span>
              {part?.size && <span data-outline-size={row.id}>{part.size}</span>}
            </span>
          </span>
        </div>
      );
    })}
  </div>
);

export default OutlineView;
