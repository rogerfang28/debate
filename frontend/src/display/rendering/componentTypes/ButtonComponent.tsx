import React, { useEffect, useState } from "react";
import { createPortal } from "react-dom";
import { applyTheme, currentTheme, LABEL, nextTheme } from "../../theme";
import { BaseComponentProps } from "./TextComponent";
import handleEvent from "../../events/handleEvent";
import { layoutClasses } from "../buildClassName";

// The theme's button (theme.html .btn), picked from the server's class hints.
// The server says "bg-blue-600 text-sm"; the theme says what that looks like:
//   bg-blue / bg-indigo        -> primary, the one filled button on a screen
//   bg-red                     -> danger (red words, no fill)
//   bg-gray-800 / transparent  -> quiet (no border)
//   no colour at all           -> quiet (its inline css usually paints it)
//   anything else              -> outlined
//   rounded-full               -> a pill
//   text-xs / text-sm          -> small
// The paint classes are dropped; layout classes (w-full, self-start) stay.
export function buttonClassName(className?: string): string {
  const c = className || "";
  const small = /(^|\s)text-(xs|sm)(\s|$)/.test(c);
  let look: string;
  if (/(^|\s)rounded-full(\s|$)/.test(c)) {
    look = "pill";
  } else if (/(^|\s)bg-(blue|indigo)-/.test(c)) {
    look = "btn primary";
  } else if (/(^|\s)bg-red-/.test(c)) {
    look = "btn danger";
  } else if (/(^|\s)bg-(gray-800|transparent)(\s|$)/.test(c) || !/(^|\s)bg-/.test(c)) {
    look = "btn quiet";
  } else {
    look = "btn";
  }
  if (small && look !== "pill") look += " sm";
  const layout = layoutClasses(c);
  return layout ? `${look} ${layout}` : look;
}

// The header's theme switch: says which theme it switches to, switches at
// once, then tells the server so the account keeps it.
const ThemeToggle: React.FC<BaseComponentProps> = ({ component, className, style }) => {
  const [, redraw] = useState(0);
  useEffect(() => {
    const on = () => redraw((n) => n + 1);
    window.addEventListener("debate-theme", on);
    return () => window.removeEventListener("debate-theme", on);
  }, []);
  const next = nextTheme();
  return (
    <button
      id={component.id}
      className={buttonClassName(className)}
      style={style}
      title={`Switch to the ${LABEL[next].toLowerCase()} theme (now ${LABEL[currentTheme()].toLowerCase()})`}
      aria-label={`Switch to the ${LABEL[next].toLowerCase()} theme`}
      onClick={(e) => {
        applyTheme(next);
        handleEvent(e as any, { ...component, id: `setTheme_${next}` }, "onClick", `setTheme_${next}`);
      }}
    >
      {/* The word hides on a phone (index.css), leaving the icon. */}
      <span aria-hidden="true">{next === "light" ? "\u2600" : "\u263E"}</span>
      <span className="theme-word">{next === "light" ? " Light" : " Dark"}</span>
    </button>
  );
};

const ButtonComponent: React.FC<BaseComponentProps> = (props) =>
  props.component.id === "themeToggle" ? <ThemeToggle {...props} /> : <PlainButton {...props} />;

const PlainButton: React.FC<BaseComponentProps> = ({ component, className, style }) => {
  const [showConcedeConfirm, setShowConcedeConfirm] = useState(false);
  const attributes: Record<string, string> = (component as any).attributes || {};
  // A press the server asks to confirm first, in its own words (1v1 matches:
  // "Concede debate"). Cancel is the default.
  const confirmTitle = attributes["data-confirm-title"];
  // A press that would be refused, with why (1v1 matches: End turn).
  const disabledReason = attributes["data-disabled"];
  // The server-worded confirm sits in the page's top layer, above
  // whatever fixed panel the button is in; the ordinary one stays in place.
  const portal = (node: React.ReactNode) => (confirmTitle ? createPortal(node, document.body) : node);

  const fireClick = (e: React.MouseEvent | null) => {
    console.log(`Button "${component.id}" clicked`);
    handleEvent(
      e as any,
      component,
      'onClick',
      component.id || 'unknown-button'
    );
  };

  const handleClick = (e: React.MouseEvent) => {
     // Google login button — handled by Google JS SDK callback instead
     if (component.id === "googleLoginButton") {
       // The Google SDK injects its own button inside this container
       // Do not trigger normal click handling
       return;
     }
     // Conceding is irreversible (marks the claim false and cannot be undone),
     // so confirm before sending the event.
     if (component.id?.startsWith("concedeChallengeButton_") || confirmTitle) {
       setShowConcedeConfirm(true);
       return;
     }
     // Deleting a debate cannot be undone either, and on the home shelf its
     // control sits on a card that is itself a press.
     if (component.id?.startsWith("deleteDebateButton_") &&
         !window.confirm("Delete this debate? This cannot be undone.")) {
       return;
     }
     fireClick(e);
  };

  return (
    <>
      <button
        id={component.id}
        className={buttonClassName(className)}
        style={{
          maxWidth: '100%',
          overflow: 'hidden',
          textOverflow: 'ellipsis',
          ...style,
        }}
        onClick={handleClick}
        disabled={disabledReason ? true : undefined}
        title={disabledReason || undefined}
      >
        {component.text}
      </button>
      {showConcedeConfirm && portal(
        <div
          className="modal-overlay"
          style={{ zIndex: 1000 }}
          onClick={() => setShowConcedeConfirm(false)}
        >
          <div
            className="modal-content"
            style={{ maxWidth: "24rem", width: "90%" }}
            onClick={(e) => e.stopPropagation()}
          >
            <div className="t-h3" style={{ marginBottom: "0.5rem" }}>
              {confirmTitle || "Concede this challenge?"}
            </div>
            <div className="t-body-2" style={{ color: "var(--text-2)", marginBottom: "1.25rem" }}>
              {/* A 1v1 match says what its concession does instead (data-confirm-text). */}
              {attributes["data-confirm-text"] ||
                "This will mark your claim as false and cannot be undone."}
            </div>
            <div style={{ display: "flex", justifyContent: "flex-end", gap: "0.5rem" }}>
              <button className="btn quiet" autoFocus onClick={() => setShowConcedeConfirm(false)}>
                Cancel
              </button>
              <button
                className="btn danger"
                onClick={(e) => {
                  setShowConcedeConfirm(false);
                  fireClick(e);
                }}
              >
                {attributes["data-confirm-yes"] || "Concede"}
              </button>
            </div>
          </div>
        </div>
      )}
    </>
  );
};

export default ButtonComponent;
