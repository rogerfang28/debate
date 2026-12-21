// The address bar. The server says where each page lives (Page.url_path: "/" for
// home, "/debate/<id>" inside a debate); this keeps the bar in step and turns an
// address typed or pasted into the bar, or reached by Back/Forward, into the
// same message a click would send. Nothing here decides who may read what: an
// address only sends what a visitor could send by clicking.
import postClientMessageToCPP from "../backendCommunicator/postClientMessageToCPP.ts";

// eslint-disable-next-line @typescript-eslint/no-explicit-any
type PageData = { [key: string]: any };

const DEBATE_PATH = /^\/debate\/(\d+)(?:\/claim\/(\d+))?\/?$/;

/** The debate an address names, or null. "/debate/89", "/debate/89/" and "/debate/89/claim/5" -> 89. */
export function debateIdIn(path: string): number | null {
  const m = DEBATE_PATH.exec(path);
  return m ? Number(m[1]) : null;
}

/** The claim an address focuses on, or null. "/debate/89/claim/5" -> 5. */
export function claimIdIn(path: string): number | null {
  const m = DEBATE_PATH.exec(path);
  return m && m[2] ? Number(m[2]) : null;
}

/** Where a page lives, as the server said. Empty when it didn't say. */
export function pathOf(page: PageData | null): string {
  return (page?.urlPath as string) || "";
}

/** Whether a page is the one an address asks for. */
export function pageMatches(page: PageData | null, path: string): boolean {
  const id = debateIdIn(path);
  if (id !== null) {
    const claim = claimIdIn(path);
    return pathOf(page) === `/debate/${id}` + (claim !== null ? `/claim/${claim}` : "");
  }
  return pathOf(page) === "/";
}

/**
 * Ask the server for the page an address names: a debate opens on its Brief,
 * as the home page's "Read the brief" does, and a claim in it on that claim's
 * part of the Brief; anything else goes home. Returns
 * the server's page, or null if it didn't answer.
 */
export async function openPath(path: string, fromPageId: string): Promise<PageData | null> {
  const id = debateIdIn(path);
  const claim = claimIdIn(path);
  const componentId =
    id === null ? "homeTab_home" : claim !== null ? `openFocus_link_${id}_${claim}` : `openBrief_link_${id}`;
  return postClientMessageToCPP({
    componentId,
    eventType: "onClick",
    data: { _pageId: fromPageId || "home" },
    timestamp: Date.now(),
  });
}

/** Put the page's own address in the bar, as a new history entry. */
export function pushPathOf(page: PageData | null): void {
  const path = pathOf(page);
  if (!path || path === window.location.pathname) return;
  // An invite (?join=) belongs to the match it was for, not to the next page.
  const query = new URLSearchParams(window.location.search);
  query.delete("join");
  const rest = query.toString();
  window.history.pushState(null, "", path + (rest ? `?${rest}` : ""));
}
