import React, { useEffect, useRef } from "react";
import { BaseComponentProps } from "./TextComponent";

// eslint-disable-next-line @typescript-eslint/no-explicit-any
declare global {
  interface Window {
    google?: any;
  }
}

// GSI is initialized once per page load. The button is rendered again each
// time this component mounts -- the sign-in modal mounts it every time it
// opens -- but calling initialize() again makes GSI complain.
let gsiInitialized = false;

const GoogleLoginComponent: React.FC<BaseComponentProps> = ({ component }) => {
  const containerRef = useRef<HTMLDivElement>(null);
  const initializedRef = useRef(false);

  // Which button Google's answer is for: the sign-in modal's, or Settings'
  // Connect Google. Only one of them is ever on screen.
  useEffect(() => {
    (window as any).googleCredentialTarget = component.id;
  }, [component.id]);

  useEffect(() => {
    if (initializedRef.current) return;

    const clientId = import.meta.env.VITE_GOOGLE_CLIENT_ID || "";
    if (!clientId) {
      console.warn("[GoogleAuth] No Google Client ID configured (VITE_GOOGLE_CLIENT_ID not set).");
      return;
    }

    initializedRef.current = true;

    // Initialize GSI and render the button. Safe to call once window.google
    // is available — whether the script was just loaded or already present
    // from an earlier mount.
    const renderGoogleButton = () => {
      if (!containerRef.current || !window.google) return;
      if (!gsiInitialized) {
        gsiInitialized = true;
        window.google.accounts.id.initialize({
          client_id: clientId,
          callback: (response: { credential: string }) => {
            window.googleLoginCallback?.(response.credential);
          },
          error_callback: () => {
            console.error("[GoogleAuth] Google sign-in error");
          },
        });
      }

      window.google.accounts.id.renderButton(containerRef.current, {
        theme: "filled_blue",
        size: "large",
        shape: "rounded_rect",
        text: "continue_with",
        width: "250",
      });
    };

    if (window.google) {
      // Script already loaded (e.g. component remounted) — render immediately.
      renderGoogleButton();
    } else {
      // Reuse an in-flight script tag if one exists, otherwise inject it.
      const existing = document.getElementById("google-gsi-script") as HTMLScriptElement | null;
      if (existing) {
        existing.addEventListener("load", renderGoogleButton);
      } else {
        const script = document.createElement("script");
        script.id = "google-gsi-script";
        script.src = "https://accounts.google.com/gsi/client";
        script.async = true;
        script.defer = true;
        script.onload = renderGoogleButton;
        document.head.appendChild(script);
      }
    }
  }, []);

  return (
    <div
      ref={containerRef}
      id={component.id}
      className="google-login-container"
      style={{ display: "flex", justifyContent: "center", padding: "8px 0" }}
    />
  );
};

export default GoogleLoginComponent;
