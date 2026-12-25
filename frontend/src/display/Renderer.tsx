import React, { useEffect, useLayoutEffect, useState, useCallback, useRef } from "react";
import { PageRenderer } from "./rendering/PageRenderer.tsx";
import { snapshotScroll, restoreScroll, type ScrollSnapshot } from "./viewMemory.ts";
import postClientMessageToCPP from "../backendCommunicator/postClientMessageToCPP.ts";
import { fromJson } from "@bufbuild/protobuf";
import { PageSchema } from "../../../src/gen/ts/layout_pb.ts";
import { applyTheme, currentTheme } from "./theme.ts";
import { claimIdIn, debateIdIn, isAboutPath, isNewPath, openPath, openedAs, pageMatches, personIdIn, handleIn, pushPathOf } from "./route.ts";

// eslint-disable-next-line @typescript-eslint/no-explicit-any
declare global {
  interface Window {
    reloadPage?: () => Promise<void>;
    applyPageData?: (page: PageData) => void;
    googleLoginCallback?: (credential: string) => void;
  }
}

interface PageData {
  [key: string]: any;
}

// There is no login page. A request with no session (a first load, or just
// signed out) is signed in by the server as this browser's visitor -- every
// message carries the visitor name, see postClientMessageToCPP -- so what is
// painted is always the site itself. Signing in is the header's "Sign in" and
// the modal it opens.

// Developer chrome (the "Load File" button) is hidden unless the URL has
// ?dev=1 or localStorage has debateDevChrome=1. ?dev=1 also sets the flag, so
// it survives the page's own navigation; ?dev=0 clears it.
function devChromeEnabled(): boolean {
  try {
    const dev = new URLSearchParams(window.location.search).get("dev");
    if (dev === "1") window.localStorage.setItem("debateDevChrome", "1");
    if (dev === "0") window.localStorage.removeItem("debateDevChrome");
    return dev === "1" || window.localStorage.getItem("debateDevChrome") === "1";
  } catch {
    return false;
  }
}

const Renderer: React.FC = () => {
  const [devChrome] = useState<boolean>(devChromeEnabled);
  const [data, setData] = useState<PageData | null>(null);
  const [loading, setLoading] = useState<boolean>(false);
  const [error, setError] = useState<string | null>(null);
  const fileInputRef = useRef<HTMLInputElement>(null);
  const dataRef = useRef<PageData | null>(null);
  // An address that names a debate that doesn't exist: the page says so in
  // place of the site, with a way home. Holds the address that failed.
  const [notFound, setNotFound] = useState<string | null>(null);
  // While an address is being resolved, the bar is left as the visitor typed it.
  const holdAddress = useRef<boolean>(true);

  // Keep ref in sync with state for the async callback
  useEffect(() => {
    dataRef.current = data;
  }, [data]);

  // Every page the server sends says where it lives; put that in the bar so
  // the address can be copied as a link. Not while an address is resolving.
  useEffect(() => {
    if (data && !holdAddress.current && !notFound) pushPathOf(data);
  }, [data, notFound]);

  // The theme kept on the reader's account, when they picked one: it follows
  // them to a new browser (display/theme.ts).
  useEffect(() => {
    const theme = (data as PageData | null)?.theme;
    if (theme && theme !== currentTheme()) applyTheme(theme);
  }, [data]);

  // Every new page goes through here: where each scroller stands is noted
  // just before it is applied, and put back right after it renders (before
  // paint), so a re-render or the AI-job poll never moves what the reader
  // was looking at. See viewMemory.ts.
  const scrollSnap = useRef<ScrollSnapshot | null>(null);
  const showPage = useCallback((page: PageData) => {
    scrollSnap.current = snapshotScroll();
    setData(page);
  }, []);
  useLayoutEffect(() => {
    if (!scrollSnap.current) return;
    restoreScroll(scrollSnap.current);
    scrollSnap.current = null;
  }, [data]);

  const reloadPage = useCallback(async (): Promise<void> => {
    try {
      setLoading(true);
      setError(null);
      const info: PageData | null = await postClientMessageToCPP({});
      if (info) {
        showPage(info);
      }
    } catch (err: unknown) {
      console.error("reloadPage: Failed to load data", err);
      setError("Failed to refresh page");
    } finally {
      setLoading(false);
    }
  }, [showPage]);

  // Directly apply a page already returned by an event's own response --
  // avoids a redundant second full-page fetch (see applyPageData usage in
  // handleEvent.ts).
  const applyPageData = useCallback((page: PageData) => {
    showPage(page);
    setError(null);
  }, [showPage]);

  // Expose global reload/apply functions for handleEvent.ts
  useEffect(() => {
    window.reloadPage = reloadPage;
    window.applyPageData = applyPageData;
    return () => {
      window.reloadPage = undefined;
      window.applyPageData = undefined;
    };
  }, [reloadPage, applyPageData]);

  // Fetch page on mount only — subsequent refreshes are event-driven via reloadPage()
  useEffect(() => {
    let mounted = true;

    async function fetchData(): Promise<void> {
      if (!mounted) return;
      try {
        setLoading(true);
        // "pageLoad": opened or reloaded, so a sign-in left unfinished on an
        // earlier page is forgotten rather than shown again here.
        let info: PageData | null = await postClientMessageToCPP({ data: { pageLoad: "1" } });
        if (!mounted) return;
        // A shared /debate/<id> address: open that debate, unless the visitor
        // is already in it (a reload keeps whichever tab they were on). "/" is
        // an address too: the hub, not whichever debate the server remembers
        // a signed-in reader was last on.
        const path = window.location.pathname;
        const isHome = path === "/" || path === "";
        if (info && (isHome || debateIdIn(path) !== null || isAboutPath(path) || isNewPath(path) || personIdIn(path) !== null || handleIn(path) !== null) && !pageMatches(info, path)) {
          const opened = await openPath(path, (info.pageId as string) || "home");
          if (!mounted) return;
          if (opened && openedAs(opened, path)) info = opened;
          // A guest asked to sign in first: the page they are on, with the modal.
          else if (opened && isNewPath(path)) info = opened;
          else setNotFound(path);
        }
        if (info) {
          setData(info);
          setError(null);
        }
      } catch (err: unknown) {
        if (!mounted) return;
        console.warn("Renderer: Failed to load data", err);
        if (!dataRef.current) {
          setError("Connecting to server...");
        }
      } finally {
        if (mounted) {
          setLoading(false);
          holdAddress.current = false;
        }
      }
    }

    fetchData();

    return () => {
      mounted = false;
    };
  }, []);

  // Back and Forward: the bar has already moved, so fetch what it now names
  // and show it without adding another history entry.
  useEffect(() => {
    const onPop = async () => {
      const path = window.location.pathname;
      if (pageMatches(dataRef.current, path)) return;
      holdAddress.current = true;
      try {
        const page = await openPath(path, (dataRef.current?.pageId as string) || "home");
        if (page && openedAs(page, path)) {
          setNotFound(null);
          showPage(page);
        } else if (debateIdIn(path) !== null) {
          setNotFound(path);
        }
      } finally {
        holdAddress.current = false;
      }
    };
    window.addEventListener("popstate", onPop);
    return () => window.removeEventListener("popstate", onPop);
  }, [showPage]);

  const goHomeFromNotFound = useCallback(async () => {
    const page = await openPath("/", (dataRef.current?.pageId as string) || "home");
    setNotFound(null);
    if (page) showPage(page);
    window.history.replaceState(null, "", "/" + window.location.search);
  }, [showPage]);

  // ── Poll while a long-running AI job is in flight ─────────────────────
  // The summary runs on a detached thread on the server, so the response that
  // started it carries no result. Something has to come back and ask, or the
  // finished summary sits on the server until the user happens to click
  // something else.
  //
  // Keyed on a marker component the page itself emits (*SummaryPending)
  // rather than on a flag in this component: the UI is server-driven, so the
  // server is what knows whether work is outstanding, and this stays generic
  // enough for the next slow AI action to reuse.
  useEffect(() => {
    if (!data) return;
    // Cheap containment check first -- walking the tree on every render would
    // cost more than the string scan for a page this size.
    // Matches chatPending and generationSummaryPending -- any slow AI job
    // that names its marker this way gets polled without further wiring.
    if (!/"(?:[A-Za-z]+SummaryPending|chatPending|briefPending)"/.test(JSON.stringify(data))) return;

    const timer = setTimeout(() => {
      void reloadPage();
    }, 2000);
    return () => clearTimeout(timer);
  }, [data, reloadPage]);

  // ── A 1v1 match, while it is the other player's move ──────────────────
  // The server marks the page with "duelPending" only then, so a page the
  // player is typing on is never redrawn. Asked for quietly, and not at all
  // while the tab is hidden.
  useEffect(() => {
    if (!data || !JSON.stringify(data).includes('"duelPending"')) return;
    const timer = setInterval(async () => {
      if (document.hidden || document.documentElement.dataset.busy) return;
      const page: PageData | null = await postClientMessageToCPP({});
      // Not if a press was answered while this was on its way.
      if (page && dataRef.current === data && !document.documentElement.dataset.busy) showPage(page);
    }, 8000);
    return () => clearInterval(timer);
  }, [data, showPage]);

  // Load from JSON file
  const handleLoadFromFile = useCallback(() => {
    fileInputRef.current?.click();
  }, []);

  const handleFileChange = useCallback((e: React.ChangeEvent<HTMLInputElement>) => {
    const file = e.target.files?.[0];
    if (!file) return;

    const reader = new FileReader();
    reader.onload = (event) => {
      try {
        const jsonStr = event.target?.result as string;
        const jsonObj = JSON.parse(jsonStr);
        const page = fromJson(PageSchema, jsonObj);
        setData(page as unknown as PageData);
        setError(null);
      } catch (err: unknown) {
        console.error("Failed to parse JSON file", err);
        setError("Failed to parse JSON file: " + (err instanceof Error ? err.message : String(err)));
      }
    };
    reader.onerror = () => {
      setError("Failed to read file");
    };
    reader.readAsText(file);

    // Reset input so the same file can be selected again
    e.target.value = "";
  }, []);

  return (
    <div className="min-h-screen fade-in" style={{ background: 'var(--surface-bg)', color: 'var(--text-primary)' }}>
      {/* Load from file — developer chrome only (see devChromeEnabled), fixed bottom-right */}
      {devChrome && (<>
      <input
        ref={fileInputRef}
        type="file"
        accept=".json"
        style={{ display: 'none' }}
        onChange={handleFileChange}
      />

      <button
        onClick={handleLoadFromFile}
        className="fixed bottom-4 right-4 z-50 flex items-center gap-2 text-xs font-medium px-3 py-2 rounded-lg shadow-lg transition-opacity hover:opacity-80"
        style={{
          background: 'var(--surface-elevated)',
          border: '1px solid var(--border-default)',
          color: 'var(--text-secondary)',
        }}
        title="Load layout from JSON file"
      >
        <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
          <path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4M17 8l-5-5-5 5M12 3v12" />
        </svg>
        Load File
      </button>
      </>)}

      {loading && (
        <div
          className="fixed top-4 right-4 flex items-center gap-2 text-xs font-medium z-50 px-3 py-2 rounded-lg shadow-lg"
          style={{
            background: 'var(--surface-elevated)',
            border: '1px solid var(--border-default)',
            color: 'var(--text-secondary)',
          }}
        >
          <div
            className="w-3 h-3 rounded-full border-2 border-transparent animate-spin"
            style={{ borderTopColor: 'var(--accent-indigo)' }}
          />
          Refreshing…
        </div>
      )}

      {/* Loading state — no data yet */}
      {loading && !data && (
        <div className="flex flex-col items-center justify-center h-screen">
          <div className="flex flex-col items-center gap-4">
            <div
              className="animate-spin rounded-full h-10 w-10 border-2 border-transparent"
              style={{
                borderTopColor: 'var(--accent-indigo)',
                borderRightColor: 'var(--accent-indigo)',
              }}
            />
            <p className="text-sm" style={{ color: 'var(--text-muted)' }}>
              Loading page...
            </p>
          </div>
        </div>
      )}

      {/* Error state — no data yet */}
      {error && !data && (
        <div className="flex flex-col items-center justify-center h-screen">
          <div className="flex flex-col items-center gap-4 text-center">
            <div
              className="w-12 h-12 rounded-full flex items-center justify-center"
              style={{ background: 'var(--surface-card)', border: '1px solid var(--border-default)' }}
            >
              <svg width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="var(--text-muted)" strokeWidth="2">
                <path d="M12 2v4M12 18v4M4.93 4.93l2.83 2.83M16.24 16.24l2.83 2.83M2 12h4M18 12h4M4.93 19.07l2.83-2.83M16.24 7.76l2.83-2.83" />
              </svg>
            </div>
            <p className="text-sm" style={{ color: 'var(--text-secondary)' }}>{error}</p>
            <button onClick={reloadPage} className="text-xs px-4 py-2 rounded-md" style={{ background: 'var(--surface-card)', border: '1px solid var(--border-default)', color: 'var(--text-accent)' }}>
              Retry
            </button>
          </div>
        </div>
      )}

      {/* An address that names no debate anyone can open */}
      {notFound && (
        <div className="flex flex-col items-center justify-center h-screen gap-4 text-center px-4">
          <p className="text-base" style={{ color: 'var(--text-primary)' }}>
            {handleIn(notFound) !== null
              ? "Nobody has that handle. They may have changed it."
              : claimIdIn(notFound) !== null
              ? "That claim isn't in this debate, or the debate doesn't exist or isn't public."
              : "This debate doesn't exist or isn't public."}
          </p>
          <p className="text-sm" style={{ color: 'var(--text-muted)' }}>{notFound}</p>
          <button onClick={goHomeFromNotFound} className="text-sm px-4 py-2 rounded-md"
            style={{ background: 'var(--surface-card)', border: '1px solid var(--border-default)', color: 'var(--text-accent)' }}>
            Go to the home page
          </button>
        </div>
      )}

      {/* Data loaded — render page */}
      {data && !notFound && <PageRenderer page={data} />}

      {/* Waiting for data — no error, no loading, no data */}
      {!loading && !error && !data && (
        <div className="flex flex-col items-center justify-center h-screen gap-4">
          <p className="text-sm" style={{ color: 'var(--text-muted)' }}>Waiting for page data…</p>
        </div>
      )}
    </div>
  );
};

export default Renderer;
