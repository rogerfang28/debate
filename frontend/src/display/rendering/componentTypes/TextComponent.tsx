import React, { useEffect, useState } from "react";
import { ComponentType } from "../../../../../src/gen/ts/layout_pb.ts";
import handleEvent from "../../events/handleEvent";

export interface ComponentProps {
  type: ComponentType;
  text?: string;
  value?: string | number | boolean;
  placeholder?: string;
  src?: string;
  alt?: string;
  href?: string;
  items?: any[];
  children?: ComponentProps[];
  [key: string]: any;
}

export interface BaseComponentProps {
  component: ComponentProps;
  className?: string;
  style?: React.CSSProperties;
}

const has = (className: string, pattern: string) =>
  new RegExp(`(^|\\s)(?:${pattern})(\\s|$)`).test(className);

// The theme's type scale (theme.html), chosen by the server's size class.
// The uppercase label pattern (text-xs text-gray-500 font-semibold uppercase)
// is the caption. Nothing is promoted to a heading for being short: a size
// class says how big a text is, not its length.
function typeScale(className: string): { scale: string; heading: boolean } {
  if (has(className, "uppercase")) return { scale: "caption", heading: false };
  if (has(className, "text-(?:3xl|4xl|5xl|6xl)")) return { scale: "t-h1", heading: true };
  if (has(className, "text-(?:2xl|xl)")) return { scale: "t-h2", heading: true };
  if (has(className, "text-lg")) return { scale: "t-h3", heading: false };
  if (has(className, "text-base")) return { scale: "t-body", heading: false };
  if (has(className, "text-xs")) return { scale: "t-small", heading: false };
  return { scale: "t-body-2", heading: false };
}

// A colour class (text-gray-400, text-white, text-red-400 ...) is painted by
// index.css; only a text without one gets a colour from here.
const COLOR_CLASS = "text-(?:white|black|transparent|[a-z]+-\\d+(?:/\\d+)?)";

const TextComponent: React.FC<BaseComponentProps> = ({ component, className, style }) => {
  const text = component.text || "";
  const cls = className || "";
  const { scale, heading } = typeScale(cls);
  const strong = heading || has(cls, "font-(?:bold|semibold)");

  let color: string | undefined = style?.color as string | undefined;
  // "own-style": the stylesheet colours it (index.css .hub-*, .about-*).
  if (color === undefined && !has(cls, COLOR_CLASS) && !has(cls, "own-style") && scale !== "caption") {
    color = strong ? "var(--text)" : "var(--text-2)";
  }

  // A text the server marks with data-href is a plain link rather than an
  // event: a page of the site (the privacy page), an email address, or a
  // claim's source. A link to another website opens in a new tab, so the
  // reader keeps their place in the debate.
  const href: string | undefined = ((component as any).attributes || {})["data-href"];
  if (href) {
    const external = /^https?:\/\//i.test(href);
    return (
      <a
        id={component.id}
        href={href}
        {...(external ? { target: "_blank", rel: "noopener noreferrer" } : {})}
        onClick={(e) => e.stopPropagation()}
        className={cls ? `${scale} ${cls}` : scale}
        style={{ ...style, ...(color !== undefined ? { color } : {}) }}
      >
        {text}
      </a>
    );
  }

  // A path on this site to hand to somebody (a match's invite). The server
  // knows only the path; the full address is this page's.
  const copyPath: string | undefined = ((component as any).attributes || {})["data-copy-path"];
  // With data-copy-label, only a button with those words (a profile's
  // "Copy profile link"); the address itself is not shown.
  const copyLabel: string | undefined = ((component as any).attributes || {})["data-copy-label"];
  if (copyPath && copyLabel) return <CopyButton id={component.id} path={copyPath} label={copyLabel} className={cls} />;
  if (copyPath) return <CopyLink id={component.id} path={copyPath} />;

  // The words of a box on the page as they are typed (data-mirror: the
  // box's id), with the server's text while the box is empty. Nothing is
  // sent: the next press carries the box as always.
  const mirror: string | undefined = ((component as any).attributes || {})["data-mirror"];
  if (mirror) {
    return (
      <Mirror id={component.id} of={mirror} empty={text}
        className={cls ? `${scale} ${cls}` : scale}
        style={{ ...style, ...(color !== undefined ? { color } : {}) }} />
    );
  }

  const Tag = heading ? "h2" : "p";
  return (
    <Tag
      id={component.id}
      className={cls ? `${scale} ${cls}` : scale}
      style={{ ...style, ...(color !== undefined ? { color } : {}) }}
    >
      {withClaimLinks(text, ((component as any).attributes || {})["data-claim-links"])}
    </Tag>
  );
};

const Mirror: React.FC<{ id?: string; of: string; empty: string; className: string; style: React.CSSProperties }> =
  ({ id, of, empty, className, style }) => {
  const read = () => {
    const box = document.getElementById(of) as HTMLInputElement | HTMLTextAreaElement | null;
    return box ? box.value.trim() : "";
  };
  const [value, setValue] = useState("");
  useEffect(() => {
    setValue(read());
    const on = (e: Event) => {
      if ((e.target as HTMLElement | null)?.id === of) setValue(read());
    };
    document.addEventListener("input", on);
    return () => document.removeEventListener("input", on);
  });
  return (
    <p id={id} className={value ? className : `${className} is-empty`} style={style}>
      {value || empty}
    </p>
  );
};

const CopyButton: React.FC<{ id?: string; path: string; label: string; className: string }> = ({ id, path, label, className }) => {
  const [copied, setCopied] = useState(false);
  const copy = async () => {
    try {
      await navigator.clipboard.writeText(window.location.origin + path);
      setCopied(true);
      window.setTimeout(() => setCopied(false), 2000);
    } catch {
      // No clipboard here: the address bar has the same link.
    }
  };
  return (
    <button id={id} type="button" className={`btn ${className}`} onClick={copy}>{copied ? "Copied" : label}</button>
  );
};

const CopyLink: React.FC<{ id?: string; path: string }> = ({ id, path }) => {
  const [copied, setCopied] = useState(false);
  const url = window.location.origin + path;
  const copy = async () => {
    try {
      await navigator.clipboard.writeText(url);
      setCopied(true);
      window.setTimeout(() => setCopied(false), 2000);
    } catch {
      // No clipboard here: the address is on the page to select by hand.
    }
  };
  return (
    <div style={{ display: "flex", flexWrap: "wrap", gap: "8px", alignItems: "center" }}>
      <code id={id} style={{ flex: "1 1 14rem", minWidth: 0, overflowWrap: "anywhere", userSelect: "all",
        fontSize: "13px", color: "var(--text)", background: "var(--panel-2)", border: "1px solid var(--line)",
        borderRadius: "var(--radius-sm)", padding: "8px 10px" }}>{url}</code>
      <button type="button" className="btn" onClick={copy}>{copied ? "Copied" : "Copy link"}</button>
    </div>
  );
};

// The AI chat cites claims as [#12]. The server lists, in data-claim-links,
// the numbers that are claims of this debate; each of those becomes a link
// that opens the claim in the debate view. Any other bracket stays text.
function withClaimLinks(text: string, links: string | undefined): React.ReactNode {
  if (!links) return text;
  const known = new Set(links.split(","));
  const parts: React.ReactNode[] = [];
  let last = 0;
  for (const match of text.matchAll(/\[#(\d+)\]/g)) {
    const claimId = match[1];
    if (!known.has(claimId)) continue;
    const at = match.index ?? 0;
    if (at > last) parts.push(text.slice(last, at));
    parts.push(
      <button
        key={`${claimId}-${at}`}
        type="button"
        className="claim-ref"
        title="Open this claim in the debate"
        onClick={(e) => {
          e.stopPropagation();
          handleEvent(e as any, { id: `chatClaimLink_${claimId}` }, "onClick", `chatClaimLink_${claimId}`);
        }}
      >
        #{claimId}
      </button>
    );
    last = at + match[0].length;
  }
  if (last < text.length) parts.push(text.slice(last));
  return parts;
}

export default TextComponent;
