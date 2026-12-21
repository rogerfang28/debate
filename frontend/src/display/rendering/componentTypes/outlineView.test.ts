// outlineView.test.ts -- the outline trial's line order (OutlineView.tsx).
//
// Run with `npm run test:outline`. Exit code is the verdict. Delete with the
// trial.
import { outlineRows } from "./OutlineView";
import { treeFromEdges, firstView, openClaim } from "./mapFolding";

// 1 <- 2 (support) <- 3 (challenge); 1 <- 5 (concedes) <- {6, 7}
// 4 replies to both 2 and 5; it hangs from 2, its first parent.
const edges = [
  { id: "a", source: "2", target: "1", relationId: 1, type: "PARENT_CHILD" },
  { id: "b", source: "5", target: "1", relationId: 2, type: "PARENT_CHILD", basis: "CONCEDES" },
  { id: "c", source: "3", target: "2", relationId: 3, type: "CHALLENGE" },
  { id: "d", source: "4", target: "2", relationId: 4, type: "PARENT_CHILD" },
  { id: "e", source: "6", target: "5", relationId: 5, type: "PARENT_CHILD" },
  { id: "f", source: "7", target: "5", relationId: 6, type: "CHALLENGE" },
  { id: "g", source: "4", target: "5", relationId: 7, type: "PARENT_CHILD" },
];
const opens = { "1": ["2", "5"], "2": ["3", "4"], "5": ["6", "7", "4"] };

let failures = 0;
const check = (what: string, ok: boolean) => {
  if (!ok) {
    failures++;
    console.error(`FAIL: ${what}`);
  }
};
const line = (rows: { id: string; depth: number; role: string }[]) =>
  rows.map((r) => `${r.id}@${r.depth}${r.role ? ":" + r.role : ""}`).join(" ");

const tree = treeFromEdges(edges as any);
const first = firstView(tree, opens, "1", false);
const all = new Set(["1", "2", "3", "4", "5", "6", "7"]);

check("top to bottom, each reply under what it answers, in the map's order",
  line(outlineRows(all, tree, "1", edges as any)) ===
    "1@0 2@1:support 3@2:challenge 4@2:support 5@1:concede 6@2:support 7@2:challenge");
check("a claim with two parents shows once, under its first",
  outlineRows(all, tree, "1", edges as any).filter((r) => r.id === "4").length === 1);
check("only what the map shows",
  line(outlineRows(first, tree, "1", edges as any)) === line(outlineRows(first, tree, "1", edges as any).filter((r) => first.has(r.id))));
check("opening a claim adds its replies in place",
  line(outlineRows(openClaim(new Set(["1", "2", "5"]), tree, opens, "2"), tree, "1", edges as any)) ===
    "1@0 2@1:support 3@2:challenge 4@2:support 5@1:concede");
check("nothing when the top claim is not shown", outlineRows(new Set(["2"]), tree, "1", edges as any).length === 0);

if (failures > 0) {
  console.error(`${failures} failed`);
  (globalThis as any).process.exit(1);
}
console.log("outlineView: all checks pass");
