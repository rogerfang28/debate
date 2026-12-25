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

/** The about page's address (the home page's About tab). */
export const ABOUT_PATH = "/about";

export function isAboutPath(path: string): boolean {
  return path.replace(/\/+$/, "") === ABOUT_PATH;
}

/** A person's profile: "/person/12" -> 12, else null. */
const PERSON_PATH = /^\/person\/(\d+)\/?$/;

/** A member's profile by handle: "/user/@roger" -> "roger", else null. */
const USER_PATH = /^\/user\/@([A-Za-z0-9_.-]+)\/?$/;
export function handleIn(path: string): string | null {
  const m = USER_PATH.exec(path);
  return m ? m[1] : null;
}
export function personIdIn(path: string): number | null {
  const m = PERSON_PATH.exec(path);
  return m ? Number(m[1]) : null;
}

/** The New debate page's address. */
export const NEW_PATH = "/new";

export function isNewPath(path: string): boolean {
  return path.replace(/\/+$/, "") === NEW_PATH;
}

/** Whether a page is the one an address asks for. */
export function pageMatches(page: PageData | null, path: string): boolean {
  if (isAboutPath(path)) return pathOf(page) === ABOUT_PATH;
  if (isNewPath(path)) return pathOf(page) === NEW_PATH;
  // Handles ignore case: /user/@Roger is /user/@roger.
  const handle = handleIn(path);
  if (handle !== null) return pathOf(page).toLowerCase() === `/user/@${handle}`.toLowerCase();
  const person = personIdIn(path);
  if (person !== null) return pathOf(page) === `/person/${person}`;
  const id = debateIdIn(path);
  if (id !== null) {
    const claim = claimIdIn(path);
    return pathOf(page) === `/debate/${id}` + (claim !== null ? `/claim/${claim}` : "");
  }
  return pathOf(page) === "/";
}

/**
 * Ask the server for the page an address names ("/new" is "+ New debate": a
 * guest gets the sign-in modal for it): a debate opens on its Brief,
 * as the home page's "Read the brief" does, and a claim in it on that claim's
 * part of the Brief; anything else goes home. Returns
 * the server's page, or null if it didn't answer.
 */
export async function openPath(path: string, fromPageId: string): Promise<PageData | null> {
  // "+ New debate" is a hub button: from any other page (a debate the
  // server remembers a signed-in reader was on), go to the hub first.
  if (isNewPath(path) && fromPageId && fromPageId !== "home") {
    const hub = await openPath("/", fromPageId);
    if (!hub) return null;
    fromPageId = (hub.pageId as string) || "home";
  }
  const id = debateIdIn(path);
  const claim = claimIdIn(path);
  const componentId =
    isAboutPath(path) ? "homeTab_about" : isNewPath(path) ? "startDebateButton"
    : personIdIn(path) !== null ? `openProfile_link_${personIdIn(path)}`
    : handleIn(path) !== null ? `openProfile_handle_${handleIn(path)}` : id === null ? "homeTab_home" : claim !== null ? `openFocus_link_${id}_${claim}` : `openBrief_link_${id}`;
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

/**
 * Whether `page`, just opened for the address `path`, is what it names. As
 * pageMatches, and a member's /person/<id> comes back as their /user/@handle
 * (only after opening it: before, any profile on screen would pass).
 */
export function openedAs(page: PageData | null, path: string): boolean {
  if (pageMatches(page, path)) return true;
  return personIdIn(path) !== null && handleIn(pathOf(page)) !== null;
}
