// ClaimState.tsx -- STATUS TRIAL: where each claim stands, as a dot and a word.
//
// The word comes from the server (utils/ClaimState.h); this only gives it a
// look. A reply that is waiting is amber, never red: it is not a loss. A
// hollow dot is "still going", so colour is never the only difference.
import React from "react";
import type { GraphEdge } from "./graphLayout";
import { isChallengeEdge } from "./graphLayout";

const LOOK: Record<string, { color: string; hollow?: boolean; means: string }> = {
  "Reply waiting": { color: "var(--warn)", means: "Someone challenged it and nobody has replied to that yet" },
  "Open": { color: "var(--warn)", hollow: true, means: "Challenged, and still being argued" },
  "Answered": { color: "var(--accent)", means: "Challenged, and each challenge has been answered" },
  "Not challenged": { color: "var(--text-3)", means: "Nobody has challenged it" },
  "Agreed": { color: "var(--settled)", means: "Both sides hold it" },
  "Conceded": { color: "var(--concede)", means: "The person who said it gave it up" },
};
export const stateLook = (word: string) => LOOK[word] ?? LOOK["Not challenged"]!;

export const StateMark: React.FC<{ word: string; id?: string }> = ({ word, id }) => {
  const look = stateLook(word);
  return (
    <span
      data-claim-state={id}
      title={look.means}
      style={{ display: "inline-flex", alignItems: "center", gap: "0.3rem", whiteSpace: "nowrap", color: "var(--text-2)", fontWeight: 600 }}
    >
      <span
        aria-hidden="true"
        style={{
          width: 9, height: 9, borderRadius: "50%", boxSizing: "border-box", flexShrink: 0,
          border: `2px solid ${look.color}`, background: look.hollow ? "transparent" : look.color,
        }}
      />
      {word}
    </span>
  );
};

// A challenge can be aimed at a step (how one claim leads to another) and not at
// a claim. Both ends say so: the claim whose step it is, and the challenger.
export const STEP_CHALLENGED = "Step challenged";
export const CHALLENGES_STEP = "Challenges the step, not the claim";
export function stepNotes(edges: GraphEdge[]): Record<string, string[]> {
  const out: Record<string, string[]> = {};
  const add = (id: string, words: string) => {
    const list = (out[id] ??= []);
    if (!list.includes(words)) list.push(words);
  };
  for (const e of edges) {
    if (!isChallengeEdge(e.type) || !e.targetRelationId || e.targetRelationId <= 0) continue;
    const attacked = edges.filter((x) => x.relationId === e.targetRelationId);
    if (attacked.length === 0) continue;
    add(e.source, CHALLENGES_STEP);
    for (const a of attacked) add(a.source, STEP_CHALLENGED);
  }
  return out;
}

export const StepNote: React.FC<{ words: string }> = ({ words }) => (
  <span
    data-step-note
    title={words === STEP_CHALLENGED
      ? "What is disputed is whether this claim leads where it is used. This does not mean the claim itself is challenged."
      : "It disputes how one claim leads to another, not the claim itself"}
    style={{ display: "inline-flex", alignItems: "center", gap: "0.3rem", color: "var(--challenge)", fontWeight: 600 }}
  >
    <span aria-hidden="true" style={{ width: 13, borderTop: "2px dashed var(--challenge)", flexShrink: 0 }} />
    {words}
  </span>
);

// One line naming the dots, only those this debate uses.
export const StateLegend: React.FC<{ words: string[]; steps?: boolean }> = ({ words, steps }) => {
  const used = Object.keys(LOOK).filter((w) => words.includes(w));
  if (used.length === 0) return null;
  return (
    // Its own line under the controls.
    <div style={{ flexBasis: "100%", display: "flex" }}>
      <div
        data-state-legend
        style={{
          marginLeft: "auto", display: "flex", flexWrap: "wrap", justifyContent: "flex-end",
          // Readable over a card: on a phone the map runs under it.
          background: "var(--surface-card)", borderRadius: "var(--radius-sm)", padding: "0.1rem 0.25rem",
          gap: "0.1rem 0.75rem", fontSize: "11.5px",
        }}
      >
        {used.map((w) => <StateMark key={w} word={w} />)}
        {steps && <StepNote words="Step: how one claim leads to another" />}
      </div>
    </div>
  );
};
