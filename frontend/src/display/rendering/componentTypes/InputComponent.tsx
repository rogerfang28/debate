import React from "react";
import { BaseComponentProps } from "./TextComponent";
import { layoutClasses } from "../buildClassName";
import handleEvent from "../../events/handleEvent";

interface InputAttributes {
  type?: string;
  [key: string]: any;
}

interface InputComponentProps extends BaseComponentProps {
  component: BaseComponentProps['component'] & {
    name?: string;
    attributes?: InputAttributes;
  };
}

const InputComponent: React.FC<InputComponentProps> = ({ component, className, style }) => {
  const handleKeyDown = (e: React.KeyboardEvent<HTMLInputElement>) => {
    if (e.key === 'Enter') {
      console.log(`⏎ Input "${component.id}" submitted with value:`, e.currentTarget.value);
      handleEvent(
        e as any,
        component,
        'onSubmit',
        component.id || 'unknown-input'
      );
    }
  };

  const inputType = component.attributes?.type || "text";

  if (inputType === 'checkbox' || inputType === 'radio') {
    return (
      <label className="flex items-center gap-2 cursor-pointer" style={{ fontSize: '0.875rem' }}>
        <input
          id={component.id}
          type={inputType}
          name={component.name}
          defaultChecked={component.value as boolean || false}
          className={layoutClasses(className)}
          style={style}
          {...component.attributes}
        />
        <span style={{ color: 'var(--text-secondary)' }}>{component.text}</span>
      </label>
    );
  }

  return (
    <div className="flex flex-col gap-1">
      {component.text && inputType !== 'hidden' && (
        <label
          htmlFor={component.id}
          className="field-label"
        >
          {component.text}
        </label>
      )}
      <input
        // A new value from the server (a search cleared, a field reset)
        // replaces what is in the box; the same value leaves typing alone.
        // (The server sends it as the defaultValue attribute, spread below.)
        key={(component.attributes || {})["defaultValue"] || (component.value as string) || (component.attributes || {})["data-value"] || ""}
        id={component.id}
        type={inputType}
        name={component.name}
        defaultValue={(component.value as string) || (component.attributes || {})["data-value"] || ""}
        placeholder={component.placeholder || ""}
        className={layoutClasses(className)}
        style={style}
        onKeyDown={handleKeyDown}
        autoComplete="off"
        {...component.attributes}
      />
    </div>
  );
};

export default InputComponent;
