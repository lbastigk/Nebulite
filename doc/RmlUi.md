# Nebulite RmlUi integration

## RML transformations

`|rml toJson` converts RML to JSON nodes, and `|rml toRml` converts those nodes back to RML.
These transformations do not create UI elements or load documents.

An element node contains a tag name, attributes, and children:

```json
{
    "type": "element",
    "tagName": "span",
    "attributes": { "id": "value", "title": "first" },
    "children": [{ "type": "text", "text": "first" }]
}
```

Text nodes contain `type: "text"` and `text`. Attribute values must be strings.
Node and child order is preserved, and multiple roots are supported.

```nebs
set markup <span id= value title= first>first</span>
assign global:nodes = {global:markup|rml toJson}
eval nop {global:nodes[0].attributes.title|assert equals string first}
set nodes[0].attributes.title second
assign global:updatedRml = {global:nodes|rml toRml}
```

## Nebulite Data/Conditional Attributes

Nebulite offers support for various Rml-Attributes to use the context-provided data in meaningful ways:
please ensure that the body of your document has the `data-model="nebuliteDataSync"` attribute, 
as some of the attributes rely on the data synchronization between Rml and Nebulite to work properly.

- `data-eval`: Evaluates the inner Rml of the element and replaces the content of the element with the result.
The original template is retained per element; later evaluations use that template rather than the rendered content.
Children are replaced only when the evaluated result changes, and evaluated content remains in place after rendering.
Results are still interpreted as RML, including nested tags and attributes; this is not a plain-text binding.
The syntax for the value is: `true/false`
- `data-value`: Provides Rml with a variable from the context to sync. This is required for text inputs.
The syntax for the value is: `context:key`.
- `data-if`: Shows the element when the value is truthy and hides it otherwise.
Its contents remain intact while hidden.
The syntax for the value is: `context:key|optionalTransformations`.
When combining it with `data-value`, put `data-if` on a parent element.
Combining `data-if` and `if` on the same element is unsupported; `data-if` is ignored and an error is logged.
- `if`: A more powerful version of `data-if` that supports Nebulite expressions.
The syntax for the value is any valid Nebulite expression. Note that the result is converted to a boolean.
- `data-reflect`: The inner Rml of the element is repeated for each item in the provided list.
The syntax for the value is any Nebulite expression. But as the expected output is an array, we must use: 
`{context:key|optionalTransformations}`. The braces are required to indicate a variable access.

## Supported Rml attribute commands

Nebulites RmlUi integration allows you to easily create interactive UI elements 
without having to write a lot of code. Attribute-commands are a powerful way to add interactivity to your UI elements.

Each attribute command is split into a trigger and a specialization: `<trigger>.<specialization>`.
The trigger specifies when the command should be executed, and the specialization specifies what should be executed.
The context of the action is determined by the element first, then the document if no element context is available.

### Triggers

- `onClick`: The command will be executed when the element is clicked.
- `onDestroy`: The command will be executed when the element is destroyed. This includes when the document is deleted, or when the element is removed from the document.
- `onEnter`: The command will be executed if the element is in focus and the user presses the enter key.

### Specializations

- `invokeRuleset` Expects a ruleset name or link as a parameter, which will be invoked
- `parse` The given parameter will be parsed into the `self` domain. Supports multiple lines of code, separated by `;`.
See [Commands.md](Commands.md) for supported domain commands.
- `special` Expects a special command as a parameter, which will be executed

### Supported special commands

Supported special commands are:
- `blurElement`: Blurs the currently focused element. Note that this might not be the element that the command is attached to, but the currently focused element in the document.
- `deleteDocument`: Deletes the document of the element

## Inspecting elements

`rmlui debug element inspect --document <name> --id <element-id> --result <key> [--attribute <name>]` writes a snapshot of an element
into `self:<key>`. The document must be owned by the calling domain. The arguments may be given in any order.
Only the listed argument names are accepted, each at most once and with a non-empty value.
`--document`, `--id`, and `--result` are required; `--attribute` is optional.

- `exists`: whether the element was found. The fields below are only written if it was.
- `tagName`: the element's tag name.
- `innerRml`: the serialized inner RML, including child markup; an empty element returns an empty string.
- `visible`: neither the element nor any ancestor has `display: none`.
- `selfVisible`: the element itself does not have `display: none`.
- `display`: the element's `display` value.
- `inlineDisplay`: the `display` override in the element's local style, only if set.
- `attributeExists`: whether the selected attribute exists, only when `--attribute` is supplied.
- `attributeValue`: the selected attribute converted to a string, only when it exists.

An attribute with an empty value has `attributeExists: true` and `attributeValue: ""`.

Previous result fields are cleared before writing the snapshot. A missing element returns only `exists: false`.
Inspection does not modify or update RmlUi. For visibility, only `display` is considered, not `visibility` or clipping.
RmlUi is updated once per rendered frame, so use `wait 1` after changing state before inspecting.
Timer-limited directives may require additional frames.

### Examples

```html
<rml>
    <head>
        <title>Rml attribute commands example</title>
        <link type="text/rcss" href="./Resources/Rcss/core.rcss"/>
        <link type="text/rcss" href="./Resources/Rcss/window.rcss"/>
        <link type="text/rcss" href="./Resources/Rcss/text.rcss"/>
    </head>
    <body data-model="nebuliteDataSync" style="width: 800px; left:0%; width : 250px ; height: 100px">
    <h2>Please enter your name</h2>

    <!-- Set actions to do on destruction -->
    <!-- Any onDestroy is activated when the element is removed from the document -->
    <!-- Or, if the document itself is removed. -->
    <div onDestroy.invokeRuleset="::debug::message"></div>
    <div onDestroy.parse="set nameSet 1 ; assert $(eq({self:nameSet},1))"></div>

    <!-- Text input with onEnter actions -->
    <p>
        <input
                type="text"
                data-value="self:name"
                onEnter.parse="assign self:name = {self:name|capitalize} ; eval echo Hello {self:name}!"
                onEnter.special="deleteDocument"
        />
    </p>
    </body>
</rml>
```