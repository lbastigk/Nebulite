# Nebulite Glossary

All definitions used within the Nebulite framework. While this includes definitions of some classes, 
it's not intended as a full overview of all of them. 
Rather, it reflects commonly used names within its documentation and shall be used to further streamline its wording.

-----------------

[A](#a) | 
[B](#b) |
[C](#c) |
[D](#d) |
[E](#e) |
[F](#f) |
[G](#g) |
[H](#h) |
[I](#i) |
[J](#j) |
[K](#k) |
[L](#l) |
[M](#m) |
[N](#n) |
[O](#o) |
[P](#p) |
[Q](#q) |
[R](#r) |
[S](#s) |
[T](#t) |
[U](#u) |
[V](#v) |
[W](#w) |
[X](#x) |
[Y](#y) |
[Z](#z)

-----------------
## A

-----------------
## B

-----------------
## C

-----------------
### Context Forwarding
Dispatching a [Functioncall](#functioncall) through another [Domain](#domain)'s [FuncTree](#functree) while preserving the original
[Context and ContextScope](#context--contextscope). This allows a domain to use commands provided elsewhere without
changing which domains and data scopes the command receives.

- `forward other <functioncall>` dispatches through the current `other` domain.
- `forward global <functioncall>` dispatches through the current `global` domain.

For example, a [RenderObject](#renderobject) can use `forward global rmlui debug element inspect ...` to reach
the RmlUi inspection command while remaining `self`. Inspection then uses the RenderObject's
document ownership and writes its result into the RenderObject's data scope.

See also: [Context / ContextScope](#context--contextscope), [Context Reparsing](#context-reparsing),
[Domain](#domain), [FuncTree](#functree)

-----------------
### Context Reparsing
Dispatching a [Functioncall](#functioncall) through another [Domain](#domain)'s [FuncTree](#functree) with a newly constructed
[Context and ContextScope](#context--contextscope) whose references are rearranged:

- `reparse other <functioncall>` swaps `self` and `other` in both Context and ContextScope,
  retaining `global`, and dispatches through the original `other` domain.
- `reparse global <functioncall>` replaces all three domain references and data scopes with
  their original `global` counterparts, and dispatches through the global domain.

Unlike [Context Forwarding](#context-forwarding), this changes who the command operates as. Neither operation copies
the underlying domains or their data, and reparsing does not rewrite the caller's context.

See also: [Context / ContextScope](#context--contextscope), [Context Forwarding](#context-forwarding),
[Domain](#domain), [FuncTree](#functree)

-----------------
### Context / ContextScope
In Nebulite, any interaction is performed in a specific context. This context is twofold:
- Context - the [domains](#domain) of the interaction
- ContextScope - the [JSON](#json) document scopes of the interaction

The following context members are supported:
- self - domain broadcasting the logic
- other - domain listening
- global - domain acting as a global storage and coordinator for the engine

Furthermore, access to read-only documents is supported inside expressions.
Examples for access in [Expressions](#expression):
- `{self:posX}` would access the posX variable of the context self
- `{other:posX}` would access the posX variable of the context other
- `{global:time.dt}` would access the dt variable of the time object in the global context
- `{./link/to/file.json:key}` would access a read-only document

However, context may be combined during variable access:
- `{local:}` combines self and other
- `{full:}` combines self, other and global

where the name of the context member is the key prefix.

See also: [Expression](#expression), [Domain](#domain), [GlobalSpace](#globalspace)

-----------------
## D

-----------------
### Document
A [JSON](#json) document.

See also: [JSON](#json)

-----------------
### Domain
A specialized class that is the basis for all interactions in the Nebulite framework.
Each domain is defined by a [JSON](#json) document and a set of functions and variables acting on this document/the class itself.
Domains are used for all interactions in the engine, such as rendering, texture management, environment control etc.
The following domains are currently supported:
- Environment
- [GlobalSpace](#globalspace)
- Renderer
- [RenderObject](#renderobject)
- [Texture](#texture)

Any domain may have multiple [DomainModules](#domainmodule) attached to it, providing additional functionality,
such as time management inside the GlobalSpace domain, debugging tools or texture modifications.
All domains support string parsing through `parseStr` from other domains and supported classes.

See also: [DomainModule](#domainmodule), [FuncTree](#functree), [GlobalSpace](#globalspace), [JsonScope](#jsonscope)

-----------------
### Domain-Inheritance

[Domains](#domain) may inherit functions from each other, allowing for shared data, functionality and properties.

-----------------
### Domain-Serialization-Piping

A feature that allows for [Functioncalls](#functioncall) to be piped into a [domain](#domain) directly after deserialization.
Unlike [JSON-Transformations](#transformation), the calls are for domain functions and not for JSON-Transformation-functions.
Other than that, the syntax is the same.

Example: `spawn Planets/sun.jsonc|set posX 500|set posY 100` would serialize the file `Planets/sun.jsonc` into a [RenderObject](#renderobject), 
then execute the Functioncalls `set posX 500` and `set posY 100` on it.

See also: [FuncTree](#functree), [JSON](#json), [Transformation](#transformation)

-----------------
### DomainModule
Special class that contains a list of functions and variables as well as an update-routine that are bound 
to a specific [Domain](#domain). DomainModules have a restricted access to the Domain's internal [JSON](#json) document, 
allowing for safe and modular functionality extensions.
DomainModules allow for easy separation of functionality. 
Example: one class for audio, another for inputs etc. 

See also: [Domain](#domain), [FuncTree](#functree), [JSON](#json), [JsonScope](#jsonscope)

-----------------
## E

-----------------
### Evaluation-delay
Allows for [expression](#expression) evaluation to be delayed by a set number of evaluation steps.
Example:
```
set workspace.arr[0] 1
set workspace.arr[1] 2
set workspace.arr[2] 3
eval nop {global:workspace|setFromResult arraySize {arr|length|toInt}|print}
eval nop {global:workspace|setFromResult arraySize {1!arr|length|toInt}|print}
exit
```
The first eval fails, because the expression evaluation tries to evaluate `{arr|length|toInt}`
before the `setFromResult` function is executed, leading to the setFromResult function to get the arguments:
`arraySize` and `null` instead of `arraySize` and `{arr|length|toInt}`.

See also: [Expression](#expression), [FuncTree](#functree), [Transformation](#transformation)

-----------------
### Expression
Inside the Nebulite Framework, an expression is any string that 
Nebulite::Interaction::Logic::Expression can compile. This includes any mix of:
- Text
- Variable: `{self:var}`
- Expression: `$(1+1)`

Expressions may include variables. Certain conditions must be met for an expression to compile. 
See the documentation of the Expression class for more information. 

Examples:
- `$(1+1)` would evaluate to `2`
- `My name is {self:name}` would evaluate to `My name is John` if `{self:name}` = `John`
- `I have {self:inventory|length} items` would evaluate to `I have 5 items` if `{self:inventory}` is an array of length 5.

See also: [Context](#context--contextscope), [LinkedNumericValue](#linkednumericvalue), [Multiresolve](#multiresolve)

-----------------
## F

-----------------
### Functioncall
Execution of a bound function with its arguments through [FuncTree](#functree) string parsing.

See also: [FuncTree](#functree)

-----------------
### FuncTree
Central function parsing logic. Allows for Functions of signature 

`returnValue foo(std::span<std::string_view const> const& args, additionalArgs...)` 

to be bound to a keyword and executed with this keyword and its arguments. 

Example: `funcTree.parse("<from> myFunction arg1 arg2")`. Where `<from>` is argv[0]; 
useful for parsing where the [Functioncall](#functioncall) came from so we can create error messages like: 
`"Error on execution from" + argv[0] + "..."`. 

This allows for executable logic such as `set-fps 60`, `set posX 100` or `spawn Planets/sun.jsonc|set posX 500|set posY 100`

-----------------
## G

-----------------
### GlobalSpace
Nebulite [Domain](#domain). The core engine controller class that serves as the central coordination point 
for all engine operations. Singleton access granted via `Global::instance()`.
Includes modules for:
- Time management
- Settings reading and writing
- Testing utilities
- Debugging tools
- Input mapping

-----------------
## H

-----------------
## I

-----------------
### Invoke
Central object manipulation class using [Ruleset](#ruleset) objects for global interactions between [Domains](#domain).
On valid broadcast, listen and logical condition, the Ruleset is executed. 

See also: [Ruleset](#ruleset)

-----------------
## J

-----------------
### JSON
A custom wrapper around rapidjson for faster variable access. 
Used for arbitrary variable storing and retrieval in Nebulite [Domains](#domain).
Allows users to get a stable pointer to a numeric value (type double) for even faster access and modification.

-----------------
### JsonScope
Part of a [JSON](#json) document. Any data access is performed with a key prefix.
It serves as a scoped view over an existing JSON document, used for modular data management.
If a [scoped key](#scopedkey) is used on a JsonScope without a matching prefix, the program exits with an error.
This is not an issue for user-defined inputs, as they are always prefixed with the scope they are used in.
But it is a safety measure for hardcoded keys to enforce encapsulation of [DomainModules](#domainmodule) 
and prevent accidental access to the wrong variables.

See also: [DomainModule](#domainmodule), [JSON](#json), [ScopedKey](#scopedkey)

-----------------
## K

-----------------
## L

-----------------
### LinkedNumericValue
Wrapper class providing consistent access to double values from arbitrary JSON documents.
The value is copied and stored internally, allowing for a stable pointer access even if the JSON document changes.
This is used in the [Expression](#expression) system to register variables for tinyexpr.

See also: [Expression](#expression), [JSON](#json)

-----------------
## M

-----------------
### Multiresolve
An [expression](#expression) feature that allows nested variable access: 
`{global:mirror.id{self:id}.posX}` would evaluate to `{global:mirror.id1.posX}` first, 
if `{self:id}` = `1`. Then, `{global:mirror.id1.posX}` is evaluated. 
Evaluation may be delayed with the [Evaluation-delay](#evaluation-delay) feature.

See also: [Evaluation-delay](#evaluation-delay), [Context](#context--contextscope), [Expression](#expression)

-----------------
## N

-----------------
### nebs
Nebulite Script. A custom script file format for executing [FuncTree](#functree) commands.
All attached functions from [DomainModules](#domainmodule) and inherited [Domains](#domain) may be used. 
Either through a TaskFile or a [Ruleset](#ruleset).

If a TaskFile is called from command line arguments or the Console, it is executed within the [GlobalSpace](#globalspace) domain.

See also: [DomainModule](#domainmodule), [FuncTree](#functree), [Invoke](#invoke), [Ruleset](#ruleset)

-----------------
## O

-----------------
## P

-----------------
## Q

-----------------
## R

-----------------
### RenderObject
Nebulite [Domain](#domain). Represents a renderable entity in the Nebulite engine. 
Stores all properties in an internal JSON document, supports dynamic property access, 
manages SDL rendering (sprites/text) and handles [ruleset](#ruleset)-dispatching through a [DomainModule](#domainmodule).
Core building block for visual game objects. 

See also: [Domain](#domain), [JSON](#json), [Invoke](#invoke)

-----------------
### Ruleset
A function or [JSON](#json)-File describing interactions for a given [Context](#context--contextscope).
JSON based rulesets contain assignments and function calls to be executed on valid broadcast/listen conditions.
Static rulesets are hardcoded C++ functions for performance-critical logic.

See also: [Context](#context--contextscope), [Invoke](#invoke), [RenderObject](#renderobject)

-----------------
## S

-----------------
### SegmentedStringView
A non-owning token range supporting string operations without first recombining its contents.
An unfiltered view includes every token. `getNamedArgument` returns another SegmentedStringView
containing values from all matching `--name` groups; omitting the name selects leading anonymous
values and values following bare `--`. Exclude the [FuncTree](#functree) command token first.

Indexing, slicing, copying, comparisons and character iteration operate on the selected tokens.
Slicing preserves the selection. Selected values have no remaining name markers, so selecting
anonymous values again preserves them and a further named lookup is empty.
`size()` is constant-time for raw views and traverses filtered views.
`recombine()` joins values with spaces into an owning string without restoring quotes;
`single()` returns a value only when exactly one token is present.
Source token storage and strings must outlive the view and its iterators.

-----------------
### ScopedKey
A key with an attached scope. If any [JsonScope](#jsonscope) attempts to access a variable with a ScopedKey,
it is first checked whether the scope matches the required scope. If not, the access fails and the program exits.

See also: [JsonScope](#jsonscope)

-----------------
## T

-----------------
### Texture
Nebulite [Domain](#domain). Wrapper Domain for an SDL-Texture. 

See also: [Domain](#domain)

-----------------
### Transformation
During [JSON](#json) variable access, Transformations may be applied to the retrieved value.
Transformations are supported for any JSON variable access.
Example: `{self:var|add 5}` would retrieve `{self:var}` and apply the add transformation to it before returning the value.

See also: [Evaluation-delay](#evaluation-delay), [JSON](#json), [Multiresolve](#multiresolve)

-----------------
## U

-----------------
## V

-----------------
## W

-----------------
## X

-----------------
## Y

-----------------
## Z

-----------------
## \#