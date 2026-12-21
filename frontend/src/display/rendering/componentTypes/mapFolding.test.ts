// mapFolding.test.ts -- opening and folding claims on the map.
//
// Run with `npm run test:folding` (esbuild bundles it for Node, as
// graphLayout.test.ts is). Exit code is the verdict.
import {
  treeFromEdges, firstView, foldedView, openClaim, foldClaim, openPath, pathTo, reachable, markerOf,
} from "./mapFolding";

// 1 <- 2 <- 3 <- 4          (a single line under 2)
// 1 <- 5 <- {6, 7}; 7 <- 8  (5 branches)
const edges = [
  { id: "a", source: "2", target: "1", relationId: 1 },
  { id: "b", source: "5", target: "1", relationId: 2 },
  { id: "c", source: "3", target: "2", relationId: 3 },
  { id: "d", source: "4", target: "3", relationId: 4 },
  { id: "e", source: "6", target: "5", relationId: 5 },
  { id: "f", source: "7", target: "5", relationId: 6 },
  { id: "g", source: "8", target: "7", relationId: 7 },
  // Five more under 6, so the debate is too big to be shown whole at first.
  ...["9", "10", "11", "12", "13"].map((id, i) => ({ id: "h" + id, source: id, target: "6", relationId: 8 + i })),
];
// What the server's rule shows on opening each claim (branch::OpensOf).
const opens = { "1": ["2", "3", "4", "5"], "2": ["3", "4"], "3": ["4"], "5": ["6", "7", "8"], "7": ["8"] };

let failures = 0;
const check = (what: string, ok: boolean) => {
  if (!ok) {
    failures++;
    console.error(`FAIL: ${what}`);
  }
};
const same = (a: Set<string>, b: string[]) => a.size === b.length && b.every((x) => a.has(x));

const tree = treeFromEdges(edges as any);
const first = firstView(tree, opens, "1", false);
check("a main claim opens by the rule", same(first, ["1", "2", "3", "4", "5"]));
check("a topic opens to its subdebates only", same(firstView(tree, opens, "1", true), ["1", "2", "5"]));
check("a branching claim is folded, with what is under it", JSON.stringify(markerOf(first, tree, "5")) === JSON.stringify({ hidden: 8, open: false }));
check("an open claim says so", markerOf(first, tree, "2")?.open === true);
check("a claim with nothing under it has no marker", markerOf(first, tree, "4") === null);

const opened = openClaim(first, tree, opens, "5");
check("opening shows what the rule shows", same(opened, ["1", "2", "3", "4", "5", "6", "7", "8"]));
const small = treeFromEdges(edges.slice(0, 7) as any);
check("a small debate opens whole", same(firstView(small, opens, "1", false), ["1", "2", "3", "4", "5", "6", "7", "8"]));
check("fold all folds a small debate to its main claim", same(foldedView(small, opens, "1", false), ["1"]));
check("fold all takes a larger one back to how it opens", same(foldedView(tree, opens, "1", false), [...first]));
const folded = foldClaim(opened, tree, "2");
check("folding hides everything under it", same(folded, ["1", "2", "5", "6", "7", "8"]));
check("folding one leaves the others open", folded.has("8"));
check("what a folded claim hid comes back hidden",
  same(reachable(new Set(["1", "3", "4", "5"]), tree, "1"), ["1", "5"]));
check("the path down to a claim", pathTo(tree, "8").join(",") === "1,5,7,8");
check("an address opens the way down",
  same(openPath(firstView(tree, opens, "1", true), tree, opens, ["1", "5", "7"]), ["1", "2", "5", "6", "7", "8"]));

if (failures > 0) {
  console.error(`${failures} failed`);
  (globalThis as any).process.exit(1);
}
console.log("mapFolding: all checks pass");
