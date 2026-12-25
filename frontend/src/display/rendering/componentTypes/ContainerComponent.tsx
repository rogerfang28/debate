import React, { useEffect, useState } from "react";
import ComponentRenderer from "../ComponentRenderer";
import { BaseComponentProps } from "./TextComponent";
import handleEvent from "../../events/handleEvent";
import { RegionContext, readStored, writeStored } from "./shellContext";
import { childKeys } from "../childKeys";

// ---- Page layout: the server marks the parts, the client lays them out ----
//
// data-layout="shell" | "document" on a page's root: an app shell (header,
// then regions that fill the window and scroll on their own) or a document
// (header, then one scrolling reading column with the chat beside it).
// data-region="header" | "inspector" | "main" | "chat" | "page": which part
// of the layout a container is. The container whose children are the
// regions is the region grid. index.css has the geometry.
// data-section="<title>": a panel that folds under a quiet header.
// data-view="graph" | "text": the two ways the main region shows the
// argument; the region's bar picks one.
//
// Folds and the Graph | Text choice are the reader's business, kept in
// localStorage like the chat's fold, never sent to the server.

const GRID_REGIONS = new Set(["inspector", "main", "chat", "page"]);
const VIEW_KEY = "shell:view";

function dataAttributes(attributes: Record<string, string>): Record<string, string> {
  const out: Record<string, string> = {};
  for (const key of Object.keys(attributes)) {
    if (key.startsWith("data-")) out[key] = attributes[key];
  }
  return out;
}

// Keyed by id (see childKeys); `parentId` scopes the fallback for a child
// that has none.
const renderChildren = (nested: any[], parentId: string | undefined) => {
  const keys = childKeys(parentId, nested);
  return nested.map((child: any, idx: number) => (
    <ComponentRenderer key={keys[idx]} component={child} />
  ));
};

// data-menu="<label>": a button (an avatar with data-menu-initial, coloured
// by data-menu-tone, then the label) that opens the children as a dropdown
// (the header's account menu). Opening is the reader's business; a press
// on an item is that item's own event, and closes the menu.
const MenuPanel: React.FC<{ component: any; className?: string; style?: React.CSSProperties }> = ({
  component, className, style,
}) => {
  const nested = component.children || component.components || [];
  const attributes = component.attributes || {};
  const [open, setOpen] = useState(false);
  const ref = React.useRef<HTMLDivElement>(null);
  useEffect(() => {
    if (!open) return;
    const away = (e: MouseEvent) => {
      if (ref.current && !ref.current.contains(e.target as Node)) setOpen(false);
    };
    const key = (e: KeyboardEvent) => { if (e.key === "Escape") setOpen(false); };
    document.addEventListener("mousedown", away);
    document.addEventListener("keydown", key);
    return () => {
      document.removeEventListener("mousedown", away);
      document.removeEventListener("keydown", key);
    };
  }, [open]);
  const menuId = `${component.id || "menu"}Items`;
  return (
    <div id={component.id} ref={ref} className={className} style={{ ...style, position: "relative", overflow: "visible" }}>
      <button
        type="button"
        className="menu-trigger"
        aria-haspopup="menu"
        aria-expanded={open}
        aria-controls={menuId}
        onClick={() => setOpen((was) => !was)}
      >
        <span className={`avatar avatar-sm tone-${attributes["data-menu-tone"] || "0"}`} aria-hidden="true">
          {(Array.from(String(attributes["data-menu"] || "?"))[0] || "?").toUpperCase()}
        </span>
        <span className="menu-label">{attributes["data-menu"]}</span>
        <span className="menu-caret" aria-hidden="true">{"\u25BE"}</span>
      </button>
      {open && (
        <div id={menuId} role="menu" className="menu-pop" onClick={(e) => {
          if ((e.target as HTMLElement).closest("button")) setOpen(false);
        }}>
          {renderChildren(nested, component.id)}
        </div>
      )}
    </div>
  );
};

// A folding section: a caption and a chevron over the panel's body. Open by
// default only for "Who has not replied yet" -- the one thing a reader needs at a
// glance; the rest wait to be asked for.
const SectionPanel: React.FC<{ component: any; className?: string; style?: React.CSSProperties; title: string }> = ({
  component, className, style, title,
}) => {
  const nested = component.children || component.components || [];
  const key = `section:${title}:open`;
  // The server can ask for a section to start folded (data-section-start).
  const startOpen = title === "Who has not replied yet" && component.attributes?.["data-section-start"] !== "closed";
  const [open, setOpen] = useState<boolean>(
    () => readStored(key, startOpen ? "1" : "0") === "1"
  );
  const toggle = () =>
    setOpen((was) => {
      writeStored(key, was ? "0" : "1");
      return !was;
    });
  return (
    <div id={component.id} className={`section${open ? " open" : ""} ${className || ""}`} data-section={title}>
      <button type="button" className="section-head" onClick={toggle} aria-expanded={open}>
        <span className="caption">{title}</span>
        <span aria-hidden="true">{open ? "\u25BE" : "\u25B8"}</span>
      </button>
      {open && (
        <div className="section-body" style={style}>
          {renderChildren(nested, component.id)}
        </div>
      )}
    </div>
  );
};

// The main region: a bar with the Graph | Text toggle over the views, one
// shown at a time. Below 1100px the bar also opens the inspector drawer.
const MainRegion: React.FC<{ component: any; className?: string; style?: React.CSSProperties }> = ({
  component, className, style,
}) => {
  const nested = component.children || component.components || [];
  const [view, setView] = useState<string>(() => (readStored(VIEW_KEY, "graph") === "text" ? "text" : "graph"));
  const pick = (next: string) => {
    writeStored(VIEW_KEY, next);
    setView(next);
  };
  const hasText = nested.some((c: any) => c.attributes?.["data-view"] === "text");
  // The simple layout (data-simple): the Graph | Text choice lives in the
  // map's Options menu, which asks for a view with a "shell:view" event. The
  // bar keeps the toggle only while the text shows, as the way back.
  const simple = component.attributes?.["data-simple"] === "true";
  useEffect(() => {
    const onView = (e: Event) => {
      const next = (e as CustomEvent).detail;
      if (next === "graph" || next === "text") pick(next);
    };
    window.addEventListener("shell:view", onView);
    return () => window.removeEventListener("shell:view", onView);
  }, []);
  // The drawer's open state is a mark on <html>; the inspector reads it in CSS.
  useEffect(() => () => document.documentElement.removeAttribute("data-inspector-open"), []);
  return (
    <div id={component.id} className={`region main ${className || ""}`} data-region="main" data-show={view} style={style}>
      <div className="region-bar">
        {hasText && (!simple || view === "text") && (
          <div className="view-toggle" role="tablist">
            <button type="button" role="tab" aria-selected={view === "graph"} className={`pill${view === "graph" ? " on" : ""}`} onClick={() => pick("graph")}>
              Graph
            </button>
            <button type="button" role="tab" aria-selected={view === "text"} className={`pill${view === "text" ? " on" : ""}`} onClick={() => pick("text")}>
              Text
            </button>
          </div>
        )}
        {/* At the right end, clear of the drawer it opens over the left. */}
        <button
          type="button"
          className="btn sm drawer-toggle"
          onClick={() => document.documentElement.toggleAttribute("data-inspector-open")}
        >
          Selected claim
        </button>
      </div>
      <RegionContext.Provider value="main">{renderChildren(nested, component.id)}</RegionContext.Provider>
    </div>
  );
};

// Any other region. The inspector pins its first child (the selected claim)
// and scrolls the rest beneath it. The page region (document mode) is the
// scroller, and the server's css describes the reading column inside it.
function renderRegion(region: string, component: any, className: string | undefined, style: React.CSSProperties | undefined) {
  const nested = component.children || component.components || [];
  const cls = `region ${region} ${className || ""}`;
  let body: React.ReactNode;
  if (region === "page") {
    return (
      <div id={component.id} className={cls} data-region={region}>
        <RegionContext.Provider value={region}>
          <div className="region-col" style={style}>{renderChildren(nested, component.id)}</div>
        </RegionContext.Provider>
      </div>
    );
  }
  if (region === "inspector" && nested.length > 0) {
    body = (
      <>
        <div className="region-pin">{renderChildren(nested.slice(0, 1), component.id)}</div>
        {nested.length > 1 && <div className="region-scroll">{renderChildren(nested.slice(1), component.id)}</div>}
      </>
    );
  } else {
    body = renderChildren(nested, component.id);
  }
  return (
    <div id={component.id} className={cls} data-region={region} style={style}>
      <RegionContext.Provider value={region}>{body}</RegionContext.Provider>
    </div>
  );
}

// Two opt-in behaviours, chosen by the server through attributes:
//
// data-click="true": the whole container is one press, sent as an onClick
// from the container's own id (a card on the home shelf opens its debate).
// A press on a button or field inside it is that control's own, not the
// container's.
//
// data-fold="closed" | "open": the children sit under a show/hide header
// titled data-fold-title. Opening and closing is the reader's business, so it
// never goes to the server; the page keeps it while it is rebuilt.
const ContainerComponent: React.FC<BaseComponentProps> = ({ component, className, style }) => {
  // "own-style": the stylesheet lays it out (index.css .hub-*, .about-*).
  const isFlex = className?.includes('flex') || /(^|\s)own-style(\s|$)/.test(className || "");
  const isGrid = className?.includes('grid');
  // Support both "children" (from protobuf) and "components" (from pbtxt) for nesting
  const nested = component.children || component.components || [];
  const attributes = (component as any).attributes || {};
  const clickable = attributes["data-click"] === "true";
  const fold = attributes["data-fold"];

  const [open, setOpen] = useState<boolean>(fold === "open");
  const [hover, setHover] = useState<boolean>(false);

  const press = (e: React.MouseEvent | React.KeyboardEvent) => {
    const target = e.target as HTMLElement;
    if (target.closest("button, input, textarea, select, a")) return;
    handleEvent(e as any, component, "onClick", component.id || "unknown-container");
  };

  const region: string | undefined = attributes["data-region"];
  if (attributes["data-menu"]) {
    return <MenuPanel component={component} className={className} style={style} />;
  }
  if (attributes["data-section"]) {
    return <SectionPanel component={component} className={className} style={style} title={attributes["data-section"]} />;
  }
  if (region === "main") {
    return <MainRegion component={component} className={className} style={style} />;
  }
  if (region && GRID_REGIONS.has(region)) {
    return renderRegion(region, component, className, style);
  }
  // The container holding the regions is the grid they stand in.
  const regionGrid = nested.some((c: any) => GRID_REGIONS.has(c.attributes?.["data-region"]));
  // Laid out by index.css: no default flex column or clipping from here.
  const placed = regionGrid || !!attributes["data-layout"] || !!attributes["data-view"] || region === "header";

  // data-fold="hint": an explainer folded behind a small "?", opened in place.
  if (fold === "hint") {
    return (
      <div id={component.id} className={className} style={{ ...style, overflow: "visible" }}>
        <button
          type="button"
          onClick={() => setOpen((was) => !was)}
          aria-expanded={open}
          aria-label={open ? "Hide the explanation" : "What does this mean?"}
          title={open ? "Hide the explanation" : "What does this mean?"}
          style={{
            alignSelf: "flex-start",
            width: "20px",
            height: "20px",
            minWidth: "20px",
            padding: 0,
            borderRadius: "9999px",
            border: "1px solid var(--line-strong)",
            background: open ? "var(--panel-2)" : "transparent",
            color: "var(--text-3)",
            fontSize: "12px",
            fontWeight: 600,
            lineHeight: "18px",
            textAlign: "center",
            cursor: "pointer",
          }}
        >
          ?
        </button>
        {open && renderChildren(nested, component.id)}
      </div>
    );
  }

  if (fold === "open" || fold === "closed") {
    return (
      <div id={component.id} className={className} style={{ ...style, overflow: "visible" }}>
        <button
          type="button"
          onClick={() => setOpen((was) => !was)}
          aria-expanded={open}
          style={{
            display: "flex",
            alignItems: "center",
            gap: "var(--space-2)",
            background: "transparent",
            border: "none",
            borderTop: "1px solid var(--line)",
            borderRadius: 0,
            justifyContent: "flex-start",
            width: "100%",
            padding: "var(--space-3) 0 var(--space-1)",
            color: "var(--text-2)",
            fontSize: "12px",
            fontWeight: 600,
            cursor: "pointer",
            textAlign: "left",
          }}
        >
          <span aria-hidden="true">{open ? "▼" : "▶"}</span>
          <span>{attributes["data-fold-title"] || "More"}</span>
        </button>
        {open && renderChildren(nested, component.id)}
      </div>
    );
  }

  return (
    <div
      id={component.id}
      className={regionGrid ? `shell-regions ${className || ""}` : className}
      {...dataAttributes(attributes)}
      {...(clickable
        ? {
            role: "button",
            tabIndex: 0,
            onClick: press,
            onKeyDown: (e: React.KeyboardEvent) => {
              if (e.key === "Enter" || e.key === " ") {
                e.preventDefault();
                press(e);
              }
            },
            onMouseEnter: () => setHover(true),
            onMouseLeave: () => setHover(false),
          }
        : {})}
      style={{
        // A plain container is a column. Its gap is the server's to say
        // (LayoutGenerator's DefaultGaps, utils/Spacing.h); none is added here.
        ...(!isFlex && !isGrid && !placed ? {
          display: 'flex',
          flexDirection: 'column' as const,
        } : {}),
        ...style,
        ...(placed ? {} : { overflow: style?.overflow || 'hidden' }),
        ...(clickable
          ? {
              cursor: "pointer",
              transition: "box-shadow 120ms",
              // A ring rather than a border colour: the server sets the
              // border as a shorthand, which a longhand would fight.
              boxShadow: hover ? "0 0 0 1px var(--accent)" : "none",
            }
          : {}),
      }}
    >
      {renderChildren(nested, component.id)}
    </div>
  );
};

export default ContainerComponent;
