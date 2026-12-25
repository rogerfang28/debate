import React from "react";
import { ComponentType } from "../../../../src/gen/ts/layout_pb.ts";
import buildClassName, { ComponentStyle } from "./buildClassName.ts";

import TextComponent from "./componentTypes/TextComponent.tsx";
import ButtonComponent from "./componentTypes/ButtonComponent.tsx";
import ImageComponent from "./componentTypes/ImageComponent.tsx";
import ListComponent from "./componentTypes/ListComponent.tsx";
import ContainerComponent from "./componentTypes/ContainerComponent.tsx";
import DockedPanelComponent from "./componentTypes/DockedPanelComponent.tsx";
import CardComponent from "./componentTypes/CardComponent.tsx";
import InputComponent from "./componentTypes/InputComponent.tsx";
import DropdownComponent from "./componentTypes/DropdownComponent.tsx";
import MultiInputComponent from "./componentTypes/MultiInputComponent.tsx";
import GraphComponent from "./componentTypes/GraphComponent.tsx";
import FormComponent from "./componentTypes/FormComponent.tsx";
import TableComponent from "./componentTypes/TableComponent.tsx";
import ModalComponent from "./componentTypes/ModalComponent.tsx";
import ChatComponent from "./componentTypes/ChatComponent.tsx";
import TextareaComponent from "./componentTypes/TextareaComponent.tsx";
import IconComponent from "./componentTypes/IconComponent.tsx";
import NodeGraphComponent from "./componentTypes/NodeGraphComponent.tsx";
import TreeComponent from "./componentTypes/TreeComponent.tsx";
import TreeRootComponent from "./componentTypes/TreeRootComponent.tsx";
import ClaimParserComponent from "./componentTypes/ClaimParserComponent.tsx";
import GoogleLoginComponent from "./componentTypes/GoogleLoginComponent.tsx";

interface ComponentProps {
  id?: string;
  type: ComponentType;
  style?: ComponentStyle;
  css?: React.CSSProperties;
  [key: string]: any;
}

interface ComponentRendererProps {
  component: ComponentProps;
}

const componentMap: Partial<Record<ComponentType, React.ComponentType<any>>> = {
  [ComponentType.TEXT]: TextComponent,
  [ComponentType.BUTTON]: ButtonComponent,
  [ComponentType.IMAGE]: ImageComponent,
  [ComponentType.LIST]: ListComponent,
  [ComponentType.CONTAINER]: ContainerComponent,
  [ComponentType.CARD]: CardComponent,
  [ComponentType.INPUT]: InputComponent,
  [ComponentType.DROPDOWN]: DropdownComponent,
  [ComponentType.MULTI_INPUT]: MultiInputComponent,
  [ComponentType.GRAPH]: GraphComponent,
  [ComponentType.FORM]: FormComponent,
  [ComponentType.TABLE]: TableComponent,
  [ComponentType.MODAL]: ModalComponent,
  [ComponentType.CHAT]: ChatComponent,
  [ComponentType.TEXTAREA]: TextareaComponent,
  [ComponentType.ICON]: IconComponent,
  [ComponentType.CLAIM_PARSER]: ClaimParserComponent,
};

const GoogleLoginButtonId = "googleLoginButton";

function camelizeStyle(css: Record<string, string> | undefined): React.CSSProperties {
  if (!css) return {};
  const out: Record<string, string> = {};
  for (const key of Object.keys(css)) {
    const camel = key.startsWith("--") ? key : key.replace(/-([a-z])/g, (_, c: string) => c.toUpperCase());
    out[camel] = css[key];
  }
  return out as React.CSSProperties;
}

const ComponentRenderer: React.FC<ComponentRendererProps> = ({ component }) => {
  if (!component) return null;

  const className = buildClassName(component.style);
  // The server writes CSS keys the way CSS spells them (flex-direction,
  // max-height); React wants them camelCased (flexDirection, maxHeight) and
  // silently drops the rest with a console warning. Every hyphenated rule
  // the backend ever set was being ignored -- so the keys are converted here,
  // once, for every component.
  const inlineStyle: React.CSSProperties = camelizeStyle(component.css);

  // Check if this is a tree node (CONTAINER with data-tree-node attribute)
  const attributes = component.attributes || {};
  if (component.type === ComponentType.CONTAINER && attributes["data-tree-root"] === "true") {
    return (
      <TreeRootComponent
        component={component}
        className={className}
        style={inlineStyle}
      />
    );
  }
  // A container with a fold-away header: pinned to the corner of the screen
  // ("true") or standing as a column of the page ("side").
  if (component.type === ComponentType.CONTAINER &&
      (attributes["data-docked"] === "true" || attributes["data-docked"] === "side")) {
    return (
      <DockedPanelComponent
        component={component}
        className={className}
        style={inlineStyle}
      />
    );
  }
  if (component.type === ComponentType.CONTAINER && attributes["data-tree-node"] === "true") {
    return (
      <TreeComponent
        component={component}
        className={className}
        style={inlineStyle}
      />
    );
  }

  // Special case: Google login button — rendered by dedicated component
  // (and Settings' Connect Google, the same button sending to another place)
  if (component.id === GoogleLoginButtonId || component.id === "googleConnectButton") {
    return (
      <GoogleLoginComponent
        component={component}
        className={className}
        style={inlineStyle}
      />
    );
  }

  const Component = componentMap[component.type];

  if (!Component) {
    // Fallback: render as container with raw text
    return (
      <div id={component.id} className={className} style={inlineStyle}>
        {component.text || ''}
      </div>
    );
  }

  return (
    <Component
      component={component}
      className={className}
      style={inlineStyle}
    />
  );
};

export default ComponentRenderer;
