# Nebulite Command Documentation

This documentation is automatically generated.

Generated on: Thu Dec 31 11:57:04 CET 2026

## Table of Contents

- [GlobalSpace Commands](#globalspace-commands)
- [RenderObject Commands](#renderobject-commands)
- [JSON Transformations](#json-transformations)
- [Expression Functions](#expression-functions)

## GlobalSpace Commands

These commands are available in the global Nebulite namespace.

Help for GlobalSpace

Available Functions

| Function | Description |
|----------|-------------|
| `add-clock` | Adds a clock with specified interval (ms) to the global clock system |
| `always` | Attach a command to the always-taskqueue that is executed on each tick. |
| `always-clear` | Clears the entire always-taskqueue. |
| `assert` | Asserts a condition and throws a custom error if false. |
| `assign` | Assign a key to a value in the JSON document (self) or the global context (global) |
| `beep` | Make a beep noise. |
| `cam` | Renderer Camera Functions |
| `capture` | Stores all capture output from a command into a given variable |
| `cat` | Opens a provided file and prints its content to the console. |
| `clear` | Clears the console screen. |
| `console` | Console commands and settings. |
| `copy` | Copy data from one key to another. |
| `crash` | Crashes the program, useful for checking if the testing suite can catch crashes. |
| `debug` | DomainModule for special debugging capabilities within the GlobalSpace. |
| `draft` | Functions to manipulate and spawn RenderObjects in draft state |
| `dump-view` | Dump the current view of the renderer to the console, as JSON. |
| `echo` | Echoes all arguments as string to the standard output. |
| `ensure-array` | Ensure that a key is an array, converting a value to an array if necessary. |
| `env` | Environment management functions |
| `error` | Echoes all arguments as string to the standard error. |
| `error-log` | Activates or deactivates error logging to a file. |
| `eval` | Evaluates an expression string and executes it. |
| `exit` | Exits the entire program. |
| `expression-help` | Lists all available expression functions with their descriptions. |
| `feature-test` | Functions for testing features in the GlobalSpace |
| `fetch-container` | Fetches and returns information about the container, including object count per tile. |
| `fetch-id` | Fetches the unique ID of the domain and stores it in the context scope for later use. |
| `fetch-name` | Fetches the name of the domain and stores it in the context scope for later use. |
| `for` | Executes a for-loop with a function call. |
| `for-progress` | Executes a for-loop with a function call, while providing a progress bar |
| `forward` | Commands for forwarding function calls to other contexts (other or global). |
| `grid` | Toggle grid overlay on or off. |
| `help` | Show available commands and their descriptions |
| `if` | Executes a block of code if a condition is true. |
| `imgui-view` | Creates an ImGui view of the domain. |
| `imguidb` | Dear ImGui debugging utilities. |
| `input-mapping` | Functions for mapping inputs to actions within the GlobalSpace. |
| `input-wait` | Waits for user input before continuing. |
| `json` | Functions to manipulate JSON data via read-only JSON documents |
| `keyDelete` | Delete a key from the JSON document. |
| `log` | Functions for logging various states and documents to files. |
| `ls` | Lists the contents of a provided directory. |
| `move` | Move data from one key to another. |
| `must-throw` | Throws a runtime error with the provided message. |
| `nop` | No operation. Does nothing. |
| `play-sound` | Play a sound from a file. |
| `pop-back` | Pop a value from the back of an array. |
| `pop-front` | Pop a value from the front of an array. |
| `print` | Prints the JSON document to the console for debugging purposes. |
| `print-id` | Prints the unique ID of the domain to the console for debugging purposes. |
| `push-back` | Push a value to the back of an array. |
| `push-front` | Push a value to the front of an array. |
| `query` | Functions to manipulate JSON data via SQL query results |
| `reparse` | Commands for forwarding function calls to other contexts (other or global) while switching context. |
| `rmlui` | Functions for managing RmlUI elements. |
| `rng` | Random number generation functions. |
| `ruleset` | Functions for managing rulesets. |
| `selected-object` | Functions to select and interact with a selected RenderObject |
| `set` | Set a key to a string value in the JSON document. |
| `set-fps` | Set FPS of renderer. |
| `set-res` | Set resolution of renderer. |
| `settings` | Functions for managing global settings. |
| `show-fps` | Show FPS of renderer. |
| `snapshot` | Create a snapshot of the current renderer state. |
| `spawn` | Spawn a RenderObject from a json/jsonc file. |
| `standard-file` | Functions for generating standard files for common resources. |
| `task` | Loads tasks from a file into the taskQueue, but does not execute them immediately. |
| `task-exec` | Same as 'task', but with instant execution. |
| `throw` | Throws a runtime error with the provided message. |
| `tile-info` | Toggle tile info storage in scope on or off. |
| `time` | Commands for time management |
| `view` | Toggle view setting to full, low or lowest |
| `wait` | Sets the waitCounter to the given value to halt all script tasks for a given amount of frames. |
| `warn` | Sends a warning to the capture. |

Available Variables

| Variable | Description |
|----------|-------------|
| `--headless` | Set headless mode (no renderer) |
| `--recover` | Enable recoverable error mode |

#### `add-clock`

```
Adds a clock with specified interval (ms) to the global clock system

Usage: add-clock <interval>

Example:
add-clock 100
```

#### `always`

```
Attach a command to the always-taskqueue that is executed on each tick.

Usage: always <command>

Example:
always echo This command runs every frame!
This will output "This command runs every frame!" on every frame.
```

#### `always-clear`

```
Clears the entire always-taskqueue.

Usage: always-clear

Example:
always-clear
This will remove all commands from the always-taskqueue.
```

#### `assert`

```
Asserts a condition and throws a custom error if false.

Usage: assert <condition>

It is recommended to wrap the condition in quotes to prevent parsing issues.

Example:
assert '$(eq(1+1,2))'    // No error
assert '$(eq(1+1,3))'    // Critical Error: A custom assertion failed.
Assertion failed: $(eq(1+1,3)) is not true.
```

#### `assign`

```
Assign a key to a value in the JSON document (self) or the global context (global)

Usage: assign <context>.<key> <assignment-operator> <expression>

Example: 'assign global:rngCurrentValuesCopy = {global:random}Supports complex types like arrays or objects.
The assignment has full access to the entire global scope here, so be cautious when using this function to overwrite global values.
Use json set instead, if you only wish to modify values in the context self with no special operators.
```

#### `beep`

```
Make a beep noise.
If no waveform type is specified, defaults to sine.
Multiple waveform types can be specified at once, in which case they will be played in the order they were specified.
Unknown waveform types will be ignored, but will print an error message.

Usage: beep [sine/square/triangle]
```

#### `cam`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `move` | Move camera by a given delta. |
| `set` | Set camera to concrete position. |

##### `cam move`

```
Move camera by a given delta.

Usage: cam move <dx> <dy>

<dx> : Delta x to move camera by
<dy> : Delta y to move camera by
```

##### `cam set`

```
Set camera to concrete position.

Usage: cam set <x> <y> [c]

<x> : X position to set camera to
<y> : Y position to set camera to
[c] : Optional. If provided, sets the camera's center to the given position.
```

#### `capture`

```
Stores all capture output from a command into a given variable
Usage: capture <variable> <command...>

Any output is not printed to the console, but instead stored in the given variable.
Note that any warnings or errors will no longer be printed to the console, but instead stored in the variable as well!
```

#### `cat`

```
Opens a provided file and prints its content to the console.
Usage: cat <filePath>

- <filePath>: The path to the file to be read and printed.
```

#### `clear`

```
Clears the console screen.
Usage: clear

Note: This function attempts to clear the console screen using system-specific commands.
      It may not work in all environments or IDEs.
```

#### `console`

Available Functions

| Function | Description |
|----------|-------------|
| `close` | Closes the console |
| `help` | Show available commands and their descriptions |
| `open` | Opens the console |

##### `console close`

```
Closes the console

Usage: console close
```

##### `console open`

```
Opens the console
Pauses the application by sending a skip update signal to the renderer

Usage: console open
```

#### `copy`

```
Copy data from one key to another.

Usage: copy <source_key> <destination_key>
```

#### `crash`

```
Crashes the program, useful for checking if the testing suite can catch crashes.
Usage: crash [<type>]

- <type>: Optional. The type of crash to induce. Options are:
    - segfault   : Causes a segmentation fault (default)
    - abort      : Calls std::abort()
    - terminate  : Calls std::terminate()
    - throw      : Throws an uncaught exception
```

#### `debug`

Available Functions

| Function | Description |
|----------|-------------|
| `categoryLevel1` | Test category for debugging purposes. |
| `collision-detect` | Utilities for testing collision detection functionalities. |
| `help` | Show available commands and their descriptions |

##### `debug categoryLevel1`

Available Functions

| Function | Description |
|----------|-------------|
| `categoryLevel2` | Nested test category for debugging purposes. |
| `help` | Show available commands and their descriptions |

###### `debug categoryLevel1 categoryLevel2`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |

##### `debug collision-detect`

Available Functions

| Function | Description |
|----------|-------------|
| `category` | Tests collision detection of category names |
| `function` | Tests collision detection of function names |
| `help` | Show available commands and their descriptions |
| `variable` | Tests collision detection of variable names |

###### `debug collision-detect category`

```
Tests collision detection of category names

Tries to bind a category name to globalspace that is already registered, expecting a collision error.

Usage: debug collision-detect category [fail/succeed]

Defaults to fail
```

###### `debug collision-detect function`

```
Tests collision detection of function names

Tries to bind a function name to globalspace that is already registered, expecting a collision error.

Usage: debug collision-detect function [fail/succeed]

Defaults to fail
```

###### `debug collision-detect variable`

```
Tests collision detection of variable names

Tries to bind a variable name to globalspace that is already registered, expecting a collision error.

Usage: debug collision-detect variable [fail/succeed]

Defaults to fail
```

#### `dump-view`

```
Dump the current view of the renderer to the console, as JSON.
The dump is not synchronous with the call, but is executed after the next render pass.

Usage: dump-view
```

#### `echo`

```
Echoes all arguments as string to the standard output.

Usage: echo <string>

This command concatenates all arguments with a whitespace and outputs them to the standard output (cout).
Example:
./bin/Nebulite echo Hello World!
Outputs:
Hello World!
```

#### `ensure-array`

```
Ensure that a key is an array, converting a value to an array if necessary.

Usage: ensure-array <key>
```

#### `env`

Available Functions

| Function | Description |
|----------|-------------|
| `deload` | Deload entire environment, leaving an empty renderer. |
| `help` | Show available commands and their descriptions |
| `load` | Load an environment/level from a json/jsonc file. |

##### `env deload`

```
Deload entire environment, leaving an empty renderer.

Usage: env deload
```

##### `env load`

```
Load an environment/level from a json/jsonc file.

Usage: env load <path/to/file.jsonc>

If no argument is provided, an empty environment is loaded.
```

#### `error`

```
Echoes all arguments as string to the standard error.
Usage: error <string...>

- <string...>: One or more strings to echo to the standard error.
```

#### `error-log`

```
Activates or deactivates error logging to a file.
Usage: error-log <on/off>

- on:  Activates error logging to 'error.log' in the working directory.
- off: Deactivates error logging, reverting to standard error output.
Note: Ensure you have write permissions in the working directory when activating error logging.
```

#### `eval`

```
Evaluates an expression string and executes it.
Every argument after eval is concatenated with a whitespace to form the expression to be evaluated and then reparsed.

Usage: eval <expression>

Examples:

eval echo $(1+1)
outputs: 2.000000
First, eval evaluates every argument, then concatenates them with a whitespace,
and finally executes the resulting string as a command.
The string 'echo $(1+1)' is evaluated to "echo 2.000000", which is then executed.

eval spawn ./Resources/RenderObjects/{global:ToSpawn}.json
This evaluates to 'spawn ./Resources/RenderObjects/NAME.json',
where NAME is the current value of the global variable ToSpawn
```

#### `exit`

```
Exits the entire program.

Usage: exit

Closes the program
Any queued tasks will be discarded.
```

#### `expression-help`

```
Lists all available expression functions with their descriptions.
Usage: expression-help

Note: This function provides a comprehensive list of all functions that can be used within expressions, along with their usage and descriptions.
```

#### `feature-test`

Available Functions

| Function | Description |
|----------|-------------|
| `benchmark` | Feature-test benchmarks. |
| `general` | General feature-test functions. |
| `help` | Show available commands and their descriptions |
| `json` | Functions for testing JSON and scoped keys. |
| `rmlui` | Functions for testing RmlUi. |
| `segmented-string-view` | Functions for testing segmented string view functionality. |

##### `feature-test benchmark`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `large-fft` | Tests the FFT implementation with a large dataset. |
| `segmented-string-view` | Tests benchmark for segmented string-view, using compare and contains methods. |

###### `feature-test benchmark large-fft`

```
Tests the FFT implementation with a large dataset.
Usage: feature-test benchmark large-fft <size>
```

###### `feature-test benchmark segmented-string-view`

```
Tests benchmark for segmented string-view, using compare and contains methods.
Prints the amount of milliseconds the test took.
Usage: feature-test benchmark segmented-string-view <size>
```

##### `feature-test general`

Available Functions

| Function | Description |
|----------|-------------|
| `context-evaluation` | Tests evaluation of self and other global variable access in one expression |
| `expression-nested-errors` | Tests nested numeric expression error propagation. |
| `functree` | Builds a funcTree with extra arguments and tests it |
| `help` | Show available commands and their descriptions |
| `string-transformation-arguments` | Tests string transformations with explicitly empty argument segments. |

###### `feature-test general context-evaluation`

```
Tests evaluation of self and other global variable access in one expression
Usage: feature-test general context-evaluation
```

###### `feature-test general expression-nested-errors`

```
Tests nested numeric expression error propagation.
Usage: feature-test general expression-nested-errors
```

###### `feature-test general functree`

```
Builds a funcTree with extra arguments and tests it
Usage: feature-test general functree
```

###### `feature-test general string-transformation-arguments`

```
Tests string transformations with explicitly empty argument segments.
Usage: feature-test general string-transformation-arguments
```

##### `feature-test json`

Available Functions

| Function | Description |
|----------|-------------|
| `find-parent-key` | Finds the parent key of a given key using the Json::findParentKey method. |
| `help` | Show available commands and their descriptions |
| `json-struct-array` | Tests mapped struct array insertion and cache synchronization. |
| `key-combination` | Tests key-combinations for the ScopedKey class. |
| `string-conversion` | Tests JSON string ownership and embedded NUL preservation. |

###### `feature-test json find-parent-key`

```
Finds the parent key of a given key using the Json::findParentKey method.
Usage: feature-test json find-parent-key <key>
Using no argument will treated as an empty key.
```

###### `feature-test json json-struct-array`

```
Tests mapped struct array insertion and cache synchronization.
Usage: feature-test json json-struct-array
```

###### `feature-test json key-combination`

```
Tests key-combinations for the ScopedKey class.
Usage: feature-test json key-combination <key1> <key2>
Using <empty> as argument will treated as an empty key.
```

###### `feature-test json string-conversion`

```
Tests JSON string ownership and embedded NUL preservation.
Usage: feature-test json string-conversion
```

##### `feature-test rmlui`

Available Functions

| Function | Description |
|----------|-------------|
| `context-cleanup` | Tests RmlUi context fallback when a domain is removed. |
| `help` | Show available commands and their descriptions |

###### `feature-test rmlui context-cleanup`

```
Tests RmlUi context fallback when a domain is removed.
Usage: feature-test rmlui context-cleanup
```

##### `feature-test segmented-string-view`

Available Functions

| Function | Description |
|----------|-------------|
| `compare` | Segmented string view comparison tests. |
| `contains` | Tests the contains method of the SegmentedStringView class. |
| `help` | Show available commands and their descriptions |
| `named-arguments` | Tests the named argument retrieval of the SegmentedStringView class. |

###### `feature-test segmented-string-view compare`

```
Segmented string view comparison tests.
Prints the message 'SegmentedStringView test passed.' or 'SegmentedStringView test failed: <reason>'Usage: feature-test segmented-string-view compare
```

###### `feature-test segmented-string-view contains`

```
Tests the contains method of the SegmentedStringView class.
Prints the message 'SegmentedStringView test passed.' or 'SegmentedStringView test failed: <reason>'Usage: feature-test segmented-string-view contains
```

###### `feature-test segmented-string-view named-arguments`

```
Tests the named argument retrieval of the SegmentedStringView class.
Prints the message 'SegmentedStringView test passed.' or 'SegmentedStringView test failed: <reason>'
Usage: feature-test segmented-string-view named-arguments
```

#### `fetch-container`

```
Fetches and returns information about the container, including object count per tile.
```

#### `fetch-id`

```
Fetches the unique ID of the domain and stores it in the context scope for later use.
Usage: fetch-id <key>
```

#### `fetch-name`

```
Fetches the name of the domain and stores it in the context scope for later use.
Usage: fetch-name <key>
```

#### `for`

```
Executes a for-loop with a function call.

Usage: for <var> <start> <end> <functioncall>

Example:
for i 1 5 echo Iteration {i}
This will output:
    Iteration 1
    Iteration 2
    Iteration 3
    Iteration 4
    Iteration 5

This is useful for:
- Repeating actions a specific number of times.
- Iterating over a range of values.
- Creating complex control flows in scripts.
```

#### `for-progress`

```
Executes a for-loop with a function call, while providing a progress bar

Usage: for-progress <var> <start> <end> <functioncall>
```

#### `forward`

Available Functions

| Function | Description |
|----------|-------------|
| `global` | Forwards the arguments to the global context without modifying context. |
| `help` | Show available commands and their descriptions |
| `other` | Forwards the arguments to the other context without modifying context. |

##### `forward global`

```
Forwards the arguments to the global context without modifying context.
Same as a json ruleset functioncall in the global context.
Usage: forward global <functioncall>

This command takes the arguments after 'forward global' and executes them as a command in the global context.
This is useful for executing commands that are only available in the global context or for modifying global variables.
```

##### `forward other`

```
Forwards the arguments to the other context without modifying context.
Same as a json ruleset functioncall in the other context.
Usage: forward other <functioncall>

This command takes the arguments after 'forward other' and executes them as a command in the other context.
This is useful for executing commands that are only available in the other context.
```

#### `grid`

```
Toggle grid overlay on or off.
Usage: grid [on/off]
Toggles state if no argument is provided.
```

#### `if`

```
Executes a block of code if a condition is true.

Usage: if <condition> <functioncall>

It is recommended to use the if-then syntax to avoid whitespace issues:

Usage: if <condition> then <functioncall>

Example:
if $({global:settings.someFile|strCompare equals ./Resources/myFile.txt}) then echo Condition is true!
```

#### `imgui-view`

```
Creates an ImGui view of the domain.

Usage: imgui-view <on/off>
```

#### `imguidb`

Available Functions

| Function | Description |
|----------|-------------|
| `framebuffer-scale` | Overrides Dear ImGui's framebuffer scale for the current frame. |
| `help` | Show available commands and their descriptions |
| `mouse-scale` | Scales mouse coordinates forwarded to Dear ImGui. |
| `render-scale` | Scales Dear ImGui vertices during its SDL render pass. |
| `scale` | Scales all Dear ImGui style sizes. |

##### `imguidb framebuffer-scale`

```
Overrides Dear ImGui's framebuffer scale for the current frame.

Usage: imguidb framebuffer-scale <scale>
```

##### `imguidb mouse-scale`

```
Scales mouse coordinates forwarded to Dear ImGui.

Usage: imguidb mouse-scale <scale>
```

##### `imguidb render-scale`

```
Scales Dear ImGui vertices during its SDL render pass.

Usage: imguidb render-scale <scale>
```

##### `imguidb scale`

```
Scales all Dear ImGui style sizes.

Usage: imguidb scale <scale>
```

#### `input-mapping`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `lock` | Functions for locking and unlocking input actions. |

##### `input-mapping lock`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `off` | Unlocks an action, allowing it to be triggered by its associated keys again. |
| `on` | Locks an action until it is unlocked, preventing it from being triggered by any of its associated keys. |
| `once` | Locks an action for the current frame, preventing it from being triggered by any of its associated keys. |

###### `input-mapping lock off`

```
Unlocks an action, allowing it to be triggered by its associated keys again.
Allows locking of entire categories of actions by using a structured action name, e.g. 'movement::up' or 'combat::primaryAttack' can be locked with 'movement' or 'combat'.
Usage: input-mapping unlock <actionName>
```

###### `input-mapping lock on`

```
Locks an action until it is unlocked, preventing it from being triggered by any of its associated keys.
Allows locking of entire categories of actions by using a structured action name, e.g. 'movement::up' or 'combat::primaryAttack' can be locked with 'movement' or 'combat'.
Usage: input-mapping lock on <actionName>
```

###### `input-mapping lock once`

```
Locks an action for the current frame, preventing it from being triggered by any of its associated keys.
Allows locking of entire categories of actions by using a structured action name, e.g. 'movement::up' or 'combat::primaryAttack' can be locked with 'movement' or 'combat'.
Usage: input-mapping lock once <actionName>
```

#### `input-wait`

```
Waits for user input before continuing.
Usage: input-wait [prompt]

Note: This function pauses execution until the user presses Enter
```

#### `json`

Available Functions

| Function | Description |
|----------|-------------|
| `evaluate` | Functions to evaluate and set JSON data as expressions |
| `help` | Show available commands and their descriptions |
| `set` | Sets a key from a given expression evaluated as JSON, allowing for complex objects to be set. |

##### `json evaluate`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `member` | If the member is a string or number, treats it as an expression and evaluates it as JSON, setting the member to the result. |
| `recursive` | Recursively evaluates all string members in the JSON object as expressions, allowing for complex nested structures to be evaluated and set in one command. |

###### `json evaluate member`

```
If the member is a string or number, treats it as an expression and evaluates it as JSON, setting the member to the result.
If the member is an array or object, it will do nothing.
Usage: json evaluate member <key>

Examples:
evaluate member myExpression
If the member myExpression is a string, for example "{global:names|filterGlob F*}", myExpression will be set to an array of names starting with F from the global scope.
```

###### `json evaluate recursive`

```
Recursively evaluates all string members in the JSON object as expressions, allowing for complex nested structures to be evaluated and set in one command.
Usage: json evaluate recursive <key>

Examples:
evaluate recursive myObject
MyObject could be an array of expressions, that are all evaluated and replaced with their results,
or an object with nested objects and arrays containing expressions, all of which are evaluated and replaced with their results.
```

##### `json set`

```
Sets a key from a given expression evaluated as JSON, allowing for complex objects to be set.
Usage: json set <key> <expression>

Examples:
json set namesStartingWithF {global:names|filterGlob F*}
json set userInfo {global:users|filterRegex {!^user[0-9]+$}}
json set readOnlyDoc {./Resources/sample.json:key1.key2}
json set sizeCopy {self:size}
Same as the function 'assign', but does not allow assigning values in the Global context, and is only for set ('=') operations.
```

#### `keyDelete`

```
Delete a key from the JSON document.

Usage: keyDelete <key>
```

#### `log`

Available Functions

| Function | Description |
|----------|-------------|
| `global` | Logs the global document to a file. |
| `help` | Show available commands and their descriptions |
| `state` | Logs the current state of the renderer to a file. |

##### `log global`

```
Logs the global document to a file.
Usage: log global [<filenames>...]

- <filenames>: Optional. One or more filenames to log the global document to.
               If no filenames are provided, defaults to 'global.log.jsonc'.
```

##### `log state`

```
Logs the current state of the renderer to a file.
Usage: log state [<filenames>...]

- <filenames>: Optional. One or more filenames to log the renderer state to.
               If no filenames are provided, defaults to 'state.log.jsonc'.
```

#### `ls`

```
Lists the contents of a provided directory.
Usage: ls [directoryPath]

- [directoryPath]: The path to the directory to list. If not provided, lists the current directory.
```

#### `move`

```
Move data from one key to another.

Usage: move <source_key> <destination_key>
```

#### `must-throw`

```
Throws a runtime error with the provided message.
Usage: throw <string>

- <string>: The error message for the thrown exception.
```

#### `nop`

```
No operation. Does nothing.

Usage: nop <blind arguments>

Useful for testing or as a placeholder in scripts where no action is required,
but a command is syntactically necessary.
```

#### `play-sound`

```
Play a sound from a file.
Usage: play-sound <file-path>
```

#### `pop-back`

```
Pop a value from the back of an array.

Usage: pop-back <key>
```

#### `pop-front`

```
Pop a value from the front of an array.

Usage: pop-front <key>
```

#### `print`

```
Prints the JSON document to the console for debugging purposes.
If key is empty, prints the entire document.

Usage: print [key]
```

#### `print-id`

```
Prints the unique ID of the domain to the console for debugging purposes.
Usage: print-id
```

#### `push-back`

```
Push a value to the back of an array.

Usage: push-back <key> <value>
```

#### `push-front`

```
Push a value to the front of an array.

Usage: push-front <key> <value>
```

#### `query`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `set` | Sets a key from a SQL query result. |

##### `query set`

```
Sets a key from a SQL query result.
Not implemented yet.
```

#### `reparse`

Available Functions

| Function | Description |
|----------|-------------|
| `global` | Forwards the arguments to the global context, replacing all context with global. |
| `help` | Show available commands and their descriptions |
| `other` | Forwards the arguments to the other context, switching the contexts self and other. |

##### `reparse global`

```
Forwards the arguments to the global context, replacing all context with global.
Usage: forward global <functioncall>

This command takes the arguments after 'forward global' and executes them as a command in the global context.
This is useful for modifying global variables.
```

##### `reparse other`

```
Forwards the arguments to the other context, switching the contexts self and other.
Usage: forward other <functioncall>

This command takes the arguments after 'forward other' and executes them as a command in the other context.
This is useful for modifying variables in the other context.
```

#### `rmlui`

Available Functions

| Function | Description |
|----------|-------------|
| `debug` | Functions for debugging RmlUI. |
| `document` | Functions for managing RmlUI documents. |
| `help` | Show available commands and their descriptions |

##### `rmlui debug`

Available Functions

| Function | Description |
|----------|-------------|
| `element` | Functions for debugging RmlUI elements. |
| `help` | Show available commands and their descriptions |

###### `rmlui debug element`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `inspect` | Writes a snapshot of an element in an owned document to a key in self. |

###### `rmlui debug element inspect`

```
Writes a snapshot of an element in an owned document to a key in self.
Fields: exists, tagName, innerRml, visible, selfVisible, display, inlineDisplay (only if set).
With --attribute: attributeExists, attributeValue (only if present, as a string).
Missing elements only write exists: false. Previous result fields are cleared.
Inspection does not update RmlUi. Wait a frame after changing state.
Usage: rmlui debug element inspect --document <name> --id <element-id> --result <key> [--attribute <name>]
```

##### `rmlui document`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `list` | Lists all currently loaded RmlUI documents in the renderer's context. |
| `load` | Loads an RmlUI document from a specified file path and adds it to the renderer's context. |
| `remove` | Removes a loaded RmlUI document from the renderer's context by its name. |

###### `rmlui document list`

```
Lists all currently loaded RmlUI documents in the renderer's context.
Usage: rmlui document list
```

###### `rmlui document load`

```
Loads an RmlUI document from a specified file path and adds it to the renderer's context.
Usage: rmlui document load <name> <file_path>
```

###### `rmlui document remove`

```
Removes a loaded RmlUI document from the renderer's context by its name.
Usage: rmlui document remove <name>
```

#### `rng`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `off` | Disables RNG updates. Useful for TAS scripts to avoid RNG state changes, or benchmarking to avoid RNG state changes. |
| `on` | Re-enables RNG updates. |

##### `rng off`

```
Disables RNG updates. Useful for TAS scripts to avoid RNG state changes, or benchmarking to avoid RNG state changes.
```

##### `rng on`

```
Re-enables RNG updates.
```

#### `ruleset`

Available Functions

| Function | Description |
|----------|-------------|
| `broadcast` | Broadcasts a ruleset to its specified topic. |
| `help` | Show available commands and their descriptions |
| `invoke` | Applies the given ruleset on the next update |
| `listen` | Listens for rulesets on a specified topic. |
| `reload` | Reloads all rulesets for this domain on the next update. |

##### `ruleset broadcast`

```
Broadcasts a ruleset to its specified topic.
Usage: broadcast <ruleset>

- ruleset: The ruleset content to be broadcasted.
```

##### `ruleset invoke`

```
Applies the given ruleset on the next update

Usage: invoke <ruleset>

Use invoke ::help to list all available static rulesets.
```

##### `ruleset listen`

```
Listens for rulesets on a specified topic.
Usage: listen <topic>

- topic: The topic to listen for incoming rulesets.
```

##### `ruleset reload`

```
Reloads all rulesets for this domain on the next update.

Usage: ruleset reload

All rulesets are re-evaluated and reloaded on the next update cycle.
```

#### `selected-object`

Available Functions

| Function | Description |
|----------|-------------|
| `get` | Get a renderobject by its index in the Renderer. |
| `help` | Show available commands and their descriptions |
| `parse` | Parse a command on the selected RenderObject. |
| `update` | Updates the currently selected object. |

##### `selected-object get`

```
Get a renderobject by its index in the Renderer.
The index is converted to its corresponding Domain ID and selected as the current RenderObject to interact with for other selected-object commands.

Usage: selected-object get <idx>
```

##### `selected-object parse`

```
Parse a command on the selected RenderObject.

Usage: selected-object parse <command>

Use 'selected-object get <id>' to select a RenderObject first.
Use 'selected-object parse help' to see available commands for the selected object.
```

##### `selected-object update`

```
Updates the currently selected object.
```

#### `set`

```
Set a key to a string value in the JSON document.

Usage: set <key> [value]
If no value is provided, the value will be set to an empty string.
```

#### `set-fps`

```
Set FPS of renderer.

Usage: set-fps [fps]

Defaults to 60 fps if no argument is provided
```

#### `set-res`

```
Set resolution of renderer.

Usage: set-res [Width] [Height] [Scale]

Defaults to 1000  for width if argument count < 1
Defaults to 1000  for height if argument count < 2
Defaults to 1     for scale if argument count < 3
```

#### `settings`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `save` | Saves the current global settings to the default filename. |
| `save-standards` | Overwrites the settings file with default settings. |
| `set-integer` | Sets a global setting to a specified integer value. |
| `set-string` | Sets a global setting to a specified value. |

##### `settings save`

```
Saves the current global settings to the default filename.

Usage: settings save
```

##### `settings save-standards`

```
Overwrites the settings file with default settings.

Usage: settings save-standards
```

##### `settings set-integer`

```
Sets a global setting to a specified integer value.

Usage: settings set-integer <key> <value>
```

##### `settings set-string`

```
Sets a global setting to a specified value.

Usage: settings set-string <key> <value>
```

#### `show-fps`

```
Show FPS of renderer.

Usage: show-fps [on|off]

Defaults to on if no argument is provided
```

#### `snapshot`

```
Create a snapshot of the current renderer state.

Usage: snapshot [filename]

Defaults to "./Resources/Snapshots/snapshot.png" if no argument is provided.
Snapshots are create asynchronously; a snapshot callback function is added to the renderer that is called after the next render pass.
```

#### `spawn`

```
Spawn a RenderObject from a json/jsonc file.

Usage: spawn <path/to/file.jsonc>

Supports lookups in standard resource directories:
- ./Resources/RenderObjects/
- ./Resources/Renderobjects/

Example: 'spawn Planets/sun.jsonc|set text.str This is a sun'
Looks for object 'sun.jsonc' in the standard directories
- './Planets/sun.jsonc'
- './Resources/RenderObjects/Planets/sun.jsonc'
- './Resources/Renderobjects/Planets/sun.jsonc'
and spawns the first found object.
```

#### `standard-file`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `render-object` | Logs a standard render object to a file: ./Resources/Renderobjects/standard.jsonc. |

##### `standard-file render-object`

```
Logs a standard render object to a file: ./Resources/Renderobjects/standard.jsonc.
Usage: standard-file render-object

Note: This function creates or overwrites the file 'standard.jsonc' in the './Resources/Renderobjects/' directory.
```

#### `task`

```
Loads tasks from a file into the taskQueue, but does not execute them immediately.

Usage: task <filename>

This command loads a list of tasks from the specified file into the task queue.
Each line in the file is treated as a separate task.

Task files are not appended at the end, but right after the current task.
This ensures that tasks can be loaded within task files themselves and being executed immediately.

This example shows how tasks are loaded and executed:

Main task:
    mainCommand1
    mainCommand2
    task subTaskFile.txt:
        subCommand1
        subCommand2
    mainCommand4
```

#### `task-exec`

```
Same as 'task', but with instant execution.
```

#### `throw`

```
Throws a runtime error with the provided message.
Usage: throw <string>

- <string>: The error message for the thrown exception.
```

#### `tile-info`

```
Toggle tile info storage in scope on or off.
Usage: tile-info [on/off]
Toggles state if no argument is provided.
```

#### `time`

Available Functions

| Function | Description |
|----------|-------------|
| `halt-once` | Halts time for one frame |
| `help` | Show available commands and their descriptions |
| `lock` | Locks time with lock provided, |
| `master-unlock` | Removes all time locks. |
| `set-fixed-dt` | Sets a fixed delta time in milliseconds for the simulation time. |
| `unlock` | Removes a time lock. |

##### `time halt-once`

```
Halts time for one frame
Meaning you can halt time by continuously calling this function.

Usage: time halt-once
```

##### `time lock`

```
Locks time with lock provided,
Time can only progress if no locks are present.

Usage: time lock <lockName>

<lockName> : Name of the lock to add. Any string without whitespace is valid.
```

##### `time master-unlock`

```
Removes all time locks.
Time can only progress if no locks are present.

Usage: time master-unlock
```

##### `time set-fixed-dt`

```
Sets a fixed delta time in milliseconds for the simulation time.

Usage: time set-fixed-dt <dt_ms>

<dt_ms> : Fixed delta time in milliseconds. Use 0 to reset to real delta time.
```

##### `time unlock`

```
Removes a time lock.
Time can only progress if no locks are present.

Usage: time unlock <lockName>

<lockName> : Name of the lock to remove. Must match an existing lock.
```

#### `view`

```
Toggle view setting to full, low or lowest
Usage: view <high/low/lowest>
```

#### `wait`

```
Sets the waitCounter to the given value to halt all script tasks for a given amount of frames.

Usage: wait <frames>

This command pauses the execution of all script tasks for the specified number of frames.
This does not halt any tasks coming from objects within the environment and cannot be used by them.

This is useful for:
- Creating pauses in scripts to wait for certain conditions to be met.
- Timing events in a sequence.
- Tool assisted speedruns (TAS)
```

#### `warn`

```
Sends a warning to the capture.
Usage: warn <string>

- <string>: The warning message.
```

## RenderObject Commands

These commands are available in the RenderObject domain (accessed via `draft parse`).

Help for RenderObject

Available Functions

| Function | Description |
|----------|-------------|
| `always` | Attach a command to the always-taskqueue that is executed on each tick. |
| `always-clear` | Clears the entire always-taskqueue. |
| `assert` | Asserts a condition and throws a custom error if false. |
| `assign` | Assign a key to a value in the JSON document (self) or the global context (global) |
| `capture` | Stores all capture output from a command into a given variable |
| `cat` | Opens a provided file and prints its content to the console. |
| `copy` | Copy data from one key to another. |
| `delete` | Marks object for deletion |
| `drawcall` | Drawcall utilities |
| `echo` | Echoes all arguments as string to the standard output. |
| `ensure-array` | Ensure that a key is an array, converting a value to an array if necessary. |
| `error` | Echoes all arguments as string to the standard error. |
| `eval` | Evaluates an expression string and executes it. |
| `fetch-id` | Fetches the unique ID of the domain and stores it in the context scope for later use. |
| `fetch-name` | Fetches the name of the domain and stores it in the context scope for later use. |
| `for` | Executes a for-loop with a function call. |
| `for-progress` | Executes a for-loop with a function call, while providing a progress bar |
| `forward` | Commands for forwarding function calls to other contexts (other or global). |
| `help` | Show available commands and their descriptions |
| `if` | Executes a block of code if a condition is true. |
| `imgui-view` | Creates an ImGui view of the domain. |
| `json` | Functions to manipulate JSON data via read-only JSON documents |
| `keyDelete` | Delete a key from the JSON document. |
| `log` | Logging utilities |
| `ls` | Lists the contents of a provided directory. |
| `mirror` | Mirror utilities for RenderObject to GlobalSpace synchronization |
| `move` | Move data from one key to another. |
| `must-throw` | Throws a runtime error with the provided message. |
| `nop` | No operation. Does nothing. |
| `pop-back` | Pop a value from the back of an array. |
| `pop-front` | Pop a value from the front of an array. |
| `print` | Prints the JSON document to the console for debugging purposes. |
| `print-id` | Prints the unique ID of the domain to the console for debugging purposes. |
| `push-back` | Push a value to the back of an array. |
| `push-front` | Push a value to the front of an array. |
| `query` | Functions to manipulate JSON data via SQL query results |
| `reparse` | Commands for forwarding function calls to other contexts (other or global) while switching context. |
| `ruleset` | Functions for managing rulesets. |
| `set` | Set a key to a string value in the JSON document. |
| `task` | Loads tasks from a file into the taskQueue, but does not execute them immediately. |
| `task-exec` | Same as 'task', but with instant execution. |
| `throw` | Throws a runtime error with the provided message. |
| `wait` | Sets the waitCounter to the given value to halt all script tasks for a given amount of frames. |
| `warn` | Sends a warning to the capture. |

#### `always`

```
Attach a command to the always-taskqueue that is executed on each tick.

Usage: always <command>

Example:
always echo This command runs every frame!
This will output "This command runs every frame!" on every frame.
```

#### `always-clear`

```
Clears the entire always-taskqueue.

Usage: always-clear

Example:
always-clear
This will remove all commands from the always-taskqueue.
```

#### `assert`

```
Asserts a condition and throws a custom error if false.

Usage: assert <condition>

It is recommended to wrap the condition in quotes to prevent parsing issues.

Example:
assert '$(eq(1+1,2))'    // No error
assert '$(eq(1+1,3))'    // Critical Error: A custom assertion failed.
Assertion failed: $(eq(1+1,3)) is not true.
```

#### `assign`

```
Assign a key to a value in the JSON document (self) or the global context (global)

Usage: assign <context>.<key> <assignment-operator> <expression>

Example: 'assign global:rngCurrentValuesCopy = {global:random}Supports complex types like arrays or objects.
The assignment has full access to the entire global scope here, so be cautious when using this function to overwrite global values.
Use json set instead, if you only wish to modify values in the context self with no special operators.
```

#### `capture`

```
Stores all capture output from a command into a given variable
Usage: capture <variable> <command...>

Any output is not printed to the console, but instead stored in the given variable.
Note that any warnings or errors will no longer be printed to the console, but instead stored in the variable as well!
```

#### `cat`

```
Opens a provided file and prints its content to the console.
Usage: cat <filePath>

- <filePath>: The path to the file to be read and printed.
```

#### `copy`

```
Copy data from one key to another.

Usage: copy <source_key> <destination_key>
```

#### `delete`

```
Marks object for deletion

Usage: delete

Marks the object for deletion on the next update cycle.
```

#### `drawcall`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `list` | Lists all drawcall objects |
| `parse` | Parses a string command into a given drawcall name |

##### `drawcall list`

```
Lists all drawcall objects
```

##### `drawcall parse`

```
Parses a string command into a given drawcall name

Usage: drawcall parse <name> <args...>
```

#### `echo`

```
Echoes all arguments as string to the standard output.

Usage: echo <string>

This command concatenates all arguments with a whitespace and outputs them to the standard output (cout).
Example:
./bin/Nebulite echo Hello World!
Outputs:
Hello World!
```

#### `ensure-array`

```
Ensure that a key is an array, converting a value to an array if necessary.

Usage: ensure-array <key>
```

#### `error`

```
Echoes all arguments as string to the standard error.
Usage: error <string...>

- <string...>: One or more strings to echo to the standard error.
```

#### `eval`

```
Evaluates an expression string and executes it.
Every argument after eval is concatenated with a whitespace to form the expression to be evaluated and then reparsed.

Usage: eval <expression>

Examples:

eval echo $(1+1)
outputs: 2.000000
First, eval evaluates every argument, then concatenates them with a whitespace,
and finally executes the resulting string as a command.
The string 'echo $(1+1)' is evaluated to "echo 2.000000", which is then executed.

eval spawn ./Resources/RenderObjects/{global:ToSpawn}.json
This evaluates to 'spawn ./Resources/RenderObjects/NAME.json',
where NAME is the current value of the global variable ToSpawn
```

#### `fetch-id`

```
Fetches the unique ID of the domain and stores it in the context scope for later use.
Usage: fetch-id <key>
```

#### `fetch-name`

```
Fetches the name of the domain and stores it in the context scope for later use.
Usage: fetch-name <key>
```

#### `for`

```
Executes a for-loop with a function call.

Usage: for <var> <start> <end> <functioncall>

Example:
for i 1 5 echo Iteration {i}
This will output:
    Iteration 1
    Iteration 2
    Iteration 3
    Iteration 4
    Iteration 5

This is useful for:
- Repeating actions a specific number of times.
- Iterating over a range of values.
- Creating complex control flows in scripts.
```

#### `for-progress`

```
Executes a for-loop with a function call, while providing a progress bar

Usage: for-progress <var> <start> <end> <functioncall>
```

#### `forward`

Available Functions

| Function | Description |
|----------|-------------|
| `global` | Forwards the arguments to the global context without modifying context. |
| `help` | Show available commands and their descriptions |
| `other` | Forwards the arguments to the other context without modifying context. |

##### `forward global`

```
Forwards the arguments to the global context without modifying context.
Same as a json ruleset functioncall in the global context.
Usage: forward global <functioncall>

This command takes the arguments after 'forward global' and executes them as a command in the global context.
This is useful for executing commands that are only available in the global context or for modifying global variables.
```

##### `forward other`

```
Forwards the arguments to the other context without modifying context.
Same as a json ruleset functioncall in the other context.
Usage: forward other <functioncall>

This command takes the arguments after 'forward other' and executes them as a command in the other context.
This is useful for executing commands that are only available in the other context.
```

#### `if`

```
Executes a block of code if a condition is true.

Usage: if <condition> <functioncall>

It is recommended to use the if-then syntax to avoid whitespace issues:

Usage: if <condition> then <functioncall>

Example:
if $({global:settings.someFile|strCompare equals ./Resources/myFile.txt}) then echo Condition is true!
```

#### `imgui-view`

```
Creates an ImGui view of the domain.

Usage: imgui-view <on/off>
```

#### `json`

Available Functions

| Function | Description |
|----------|-------------|
| `evaluate` | Functions to evaluate and set JSON data as expressions |
| `help` | Show available commands and their descriptions |
| `set` | Sets a key from a given expression evaluated as JSON, allowing for complex objects to be set. |

##### `json evaluate`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `member` | If the member is a string or number, treats it as an expression and evaluates it as JSON, setting the member to the result. |
| `recursive` | Recursively evaluates all string members in the JSON object as expressions, allowing for complex nested structures to be evaluated and set in one command. |

###### `json evaluate member`

```
If the member is a string or number, treats it as an expression and evaluates it as JSON, setting the member to the result.
If the member is an array or object, it will do nothing.
Usage: json evaluate member <key>

Examples:
evaluate member myExpression
If the member myExpression is a string, for example "{global:names|filterGlob F*}", myExpression will be set to an array of names starting with F from the global scope.
```

###### `json evaluate recursive`

```
Recursively evaluates all string members in the JSON object as expressions, allowing for complex nested structures to be evaluated and set in one command.
Usage: json evaluate recursive <key>

Examples:
evaluate recursive myObject
MyObject could be an array of expressions, that are all evaluated and replaced with their results,
or an object with nested objects and arrays containing expressions, all of which are evaluated and replaced with their results.
```

##### `json set`

```
Sets a key from a given expression evaluated as JSON, allowing for complex objects to be set.
Usage: json set <key> <expression>

Examples:
json set namesStartingWithF {global:names|filterGlob F*}
json set userInfo {global:users|filterRegex {!^user[0-9]+$}}
json set readOnlyDoc {./Resources/sample.json:key1.key2}
json set sizeCopy {self:size}
Same as the function 'assign', but does not allow assigning values in the Global context, and is only for set ('=') operations.
```

#### `keyDelete`

```
Delete a key from the JSON document.

Usage: keyDelete <key>
```

#### `log`

Available Functions

| Function | Description |
|----------|-------------|
| `all` | Logs the entire RenderObject to a file. |
| `help` | Show available commands and their descriptions |
| `key` | Logs a specific key's value to a file. |

##### `log all`

```
Logs the entire RenderObject to a file.

Usage: log [filename]

Logs to `RenderObject_id<id>.log.jsonc` if no filename is provided.
```

##### `log key`

```
Logs a specific key's value to a file.

Usage: log key <key> [filename]

Logs to `RenderObject_id<id>.log.jsonc` if no filename is provided.
```

#### `ls`

```
Lists the contents of a provided directory.
Usage: ls [directoryPath]

- [directoryPath]: The path to the directory to list. If not provided, lists the current directory.
```

#### `mirror`

Available Functions

| Function | Description |
|----------|-------------|
| `delete` | Deletes the GlobalSpace document entry for this RenderObject |
| `fetch` | Deserializes the RenderObject from the GlobalSpace document entry |
| `help` | Show available commands and their descriptions |
| `off` | Disables mirroring to the GlobalSpace document |
| `on` | Enables mirroring to the GlobalSpace document |
| `once` | Mirrors the object to the GlobalSpace document once on next update |

##### `mirror delete`

```
Deletes the GlobalSpace document entry for this RenderObject

Usage: mirror delete

Mirrors are removed from the GlobalSpace document under key "mirror.renderObject.id<id>"
```

##### `mirror fetch`

```
Deserializes the RenderObject from the GlobalSpace document entry

Usage: mirror fetch

Mirrors are fetched from the GlobalSpace document under key "mirror.renderObject.id<id>"
```

##### `mirror off`

```
Disables mirroring to the GlobalSpace document

Usage: mirror off

Constant mirroring is inactive until turned on again with 'mirror on'

Mirrors are stored in the GlobalSpace document under key "mirror.renderObject.id<id>"
```

##### `mirror on`

```
Enables mirroring to the GlobalSpace document

Usage: mirror on

Constant mirroring is active until turned off with 'mirror off'

Mirrors are stored in the GlobalSpace document under key "mirror.renderObject.id<id>"
```

##### `mirror once`

```
Mirrors the object to the GlobalSpace document once on next update

Usage: mirror once

Mirroring is only done for one frame.
Mirrors are stored in the GlobalSpace document under key "mirror.renderObject.id<id>"
```

#### `move`

```
Move data from one key to another.

Usage: move <source_key> <destination_key>
```

#### `must-throw`

```
Throws a runtime error with the provided message.
Usage: throw <string>

- <string>: The error message for the thrown exception.
```

#### `nop`

```
No operation. Does nothing.

Usage: nop <blind arguments>

Useful for testing or as a placeholder in scripts where no action is required,
but a command is syntactically necessary.
```

#### `pop-back`

```
Pop a value from the back of an array.

Usage: pop-back <key>
```

#### `pop-front`

```
Pop a value from the front of an array.

Usage: pop-front <key>
```

#### `print`

```
Prints the JSON document to the console for debugging purposes.
If key is empty, prints the entire document.

Usage: print [key]
```

#### `print-id`

```
Prints the unique ID of the domain to the console for debugging purposes.
Usage: print-id
```

#### `push-back`

```
Push a value to the back of an array.

Usage: push-back <key> <value>
```

#### `push-front`

```
Push a value to the front of an array.

Usage: push-front <key> <value>
```

#### `query`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `set` | Sets a key from a SQL query result. |

##### `query set`

```
Sets a key from a SQL query result.
Not implemented yet.
```

#### `reparse`

Available Functions

| Function | Description |
|----------|-------------|
| `global` | Forwards the arguments to the global context, replacing all context with global. |
| `help` | Show available commands and their descriptions |
| `other` | Forwards the arguments to the other context, switching the contexts self and other. |

##### `reparse global`

```
Forwards the arguments to the global context, replacing all context with global.
Usage: forward global <functioncall>

This command takes the arguments after 'forward global' and executes them as a command in the global context.
This is useful for modifying global variables.
```

##### `reparse other`

```
Forwards the arguments to the other context, switching the contexts self and other.
Usage: forward other <functioncall>

This command takes the arguments after 'forward other' and executes them as a command in the other context.
This is useful for modifying variables in the other context.
```

#### `ruleset`

Available Functions

| Function | Description |
|----------|-------------|
| `broadcast` | Broadcasts a ruleset to its specified topic. |
| `help` | Show available commands and their descriptions |
| `invoke` | Applies the given ruleset on the next update |
| `listen` | Listens for rulesets on a specified topic. |
| `reload` | Reloads all rulesets for this domain on the next update. |

##### `ruleset broadcast`

```
Broadcasts a ruleset to its specified topic.
Usage: broadcast <ruleset>

- ruleset: The ruleset content to be broadcasted.
```

##### `ruleset invoke`

```
Applies the given ruleset on the next update

Usage: invoke <ruleset>

Use invoke ::help to list all available static rulesets.
```

##### `ruleset listen`

```
Listens for rulesets on a specified topic.
Usage: listen <topic>

- topic: The topic to listen for incoming rulesets.
```

##### `ruleset reload`

```
Reloads all rulesets for this domain on the next update.

Usage: ruleset reload

All rulesets are re-evaluated and reloaded on the next update cycle.
```

#### `set`

```
Set a key to a string value in the JSON document.

Usage: set <key> [value]
If no value is provided, the value will be set to an empty string.
```

#### `task`

```
Loads tasks from a file into the taskQueue, but does not execute them immediately.

Usage: task <filename>

This command loads a list of tasks from the specified file into the task queue.
Each line in the file is treated as a separate task.

Task files are not appended at the end, but right after the current task.
This ensures that tasks can be loaded within task files themselves and being executed immediately.

This example shows how tasks are loaded and executed:

Main task:
    mainCommand1
    mainCommand2
    task subTaskFile.txt:
        subCommand1
        subCommand2
    mainCommand4
```

#### `task-exec`

```
Same as 'task', but with instant execution.
```

#### `throw`

```
Throws a runtime error with the provided message.
Usage: throw <string>

- <string>: The error message for the thrown exception.
```

#### `wait`

```
Sets the waitCounter to the given value to halt all script tasks for a given amount of frames.

Usage: wait <frames>

This command pauses the execution of all script tasks for the specified number of frames.
This does not halt any tasks coming from objects within the environment and cannot be used by them.

This is useful for:
- Creating pauses in scripts to wait for certain conditions to be met.
- Timing events in a sequence.
- Tool assisted speedruns (TAS)
```

#### `warn`

```
Sends a warning to the capture.
Usage: warn <string>

- <string>: The warning message.
```

## JSON Transformations

These commands are available during JSON value retrieval with the transformation operator '|'.
Example: `{global:var|length}`

Help for JSON rvalue transformation FuncTree

Available Functions

| Function | Description |
|----------|-------------|
| `abs` | Calculates the absolute value of the current JSON value. |
| `add` | Adds a numeric value to the current JSON value. |
| `and` | Logical and operation on the current JSON array values. |
| `applyTfDomainF` | Applies a frequency-domain transfer function to the current JSON array, whose elements are converted to double. |
| `assert` | Assertion transformations that validate JSON values and throw exceptions on failure. |
| `assign` | Assigns a value based on the result of an expression. |
| `at` | Gets the element at the specified index from the array in the current JSON value. |
| `average` | Calculates the mean of the elements of the array in the current JSON value. |
| `batch` | Batches the array in the current JSON value into subarrays of the specified size. |
| `batchPadded` | Batches the array in the current JSON value into subarrays of the specified size, padding the last batch with empty objects if necessary. |
| `bind` | Binds the elements of an array to the provided keys. |
| `booleanToSigned` | Converts the root boolean value to 1 (true) or -1 (false). |
| `bundle` | Gathers all members from the provided keys into an array. |
| `capitalize` | Capitalizes the current JSON string. |
| `ceiling` | Rounds the current JSON numeric value up to the nearest integer. |
| `complexAbs` | Converts the current JSON value to double and calculates its absolute value. |
| `complexArg` | Converts the current JSON value to double, treats it as a real complex number, and calculates its phase angle in radians. |
| `complexToString` | Formats the contained complex number object to a string. |
| `copyMember` | Copies a JSON value from the source key to the destination key. |
| `dedupe` | Removes duplicate elements from the array in the current JSON value. |
| `default` | Replaces a null or missing value with the given string. |
| `deserialize` | Deserializes the current JSON string value stored in root. |
| `div` | Divides the current JSON value by a numeric value. |
| `echo` | Echoes the provided arguments to the console, with newline. |
| `ensureArray` | Ensures the current JSON value is an array. |
| `enumerate` | Enumerates the array in the current JSON value. |
| `enumerateInline` | Enumerates the array in the current JSON value using a provided key. |
| `eq` | Converts the current JSON value and one argument to double, then checks whether they are equal. |
| `error` | Echoes the provided arguments to the console as an error message, with newline. |
| `exists` | Checks whether the current value or a specified key is non-null. |
| `fft` | Replaces the current JSON array with its FFT as an array of complex values. |
| `filterCustom` | Filters values in the current JSON array based on a custom filter expression |
| `filterGlob` | Filters members of the current JSON array/object by glob pattern against member names. |
| `filterGlobValue` | Filters the current JSON array by glob pattern against each element converted to string. |
| `filterNulls` | Recursively removes null members and nested objects or arrays that become empty. |
| `filterRegex` | Filters members of the current JSON array/object by full-string regular-expression match against member names. |
| `filterRegexValue` | Filters the current JSON array by full-string regular-expression match against each element converted to string. |
| `first` | Gets the first element of the array in the current JSON value. |
| `flatten` | Recursively flattens nested arrays into one array. |
| `flattenTree` | Flattens the current JSON tree into parent-first, depth-first rows. |
| `floor` | Rounds the current JSON numeric value down to the nearest integer. |
| `formatComplexNumberString` | If the current value is a simple value convertible to string, formats it when it has complex-number string form. |
| `formatNumber` | Formats the current simple value when it converts to numeric text. |
| `geq` | Converts the current JSON value and one argument to double, then checks whether the current value is greater than or equal. |
| `get` | Gets the value at the specified key from the current JSON object. |
| `gt` | Converts the current JSON value and one argument to double, then checks whether the current value is greater. |
| `head` | Gets the first elements of the array in the current JSON value. |
| `help` | Show available commands and their descriptions |
| `ifft` | Replaces the current JSON array with its inverse FFT. |
| `injectScript` | Injects a nebulite script to modify the json doc. |
| `iota` | Generates a sequence of integer values. |
| `iotaMod` | Generates a sequence of modulo integer values. |
| `iotaStep` | Generates a sequence of integer values with a custom step. |
| `lPad` | Pads the current JSON string value on the left with a specified character until it reaches a specified total length. |
| `lPadNonNumeric` | Pads the current JSON non-numeric string value on the left with a specified character until it reaches a specified total length. |
| `lPadNumeric` | Pads the current JSON numeric string value on the left with a specified character until it reaches a specified total length. |
| `lStrip` | Strips whitespace from the left end of the current JSON string value. |
| `last` | Gets the last element of the array in the current JSON value. |
| `length` | Gets the length of the array in the current JSON value. |
| `leq` | Converts the current JSON value and one argument to double, then checks whether the current value is less than or equal. |
| `listMembers` | Lists all members of the current JSON object as an array. |
| `listMembersAndValues` | Lists all members of the current JSON object as an array of {key, value} objects. |
| `lt` | Converts the current JSON value and one argument to double, then checks whether the current value is less. |
| `map` | Applies a mapping function to each element in the array of the current JSON value. |
| `max` | Finds the maximum value among the elements of the array in the current JSON value. |
| `mean` | Calculates the mean of the elements of the array in the current JSON value. |
| `median` | Calculates the median of the elements of the array in the current JSON value. |
| `medianLower` | Finds the lower median of the elements of the array in the current JSON value. |
| `medianUpper` | Finds the upper median of the elements of the array in the current JSON value. |
| `min` | Finds the minimum value among the elements of the array in the current JSON value. |
| `mod` | Calculates the modulo of the current JSON value by a numeric value. |
| `mode` | Finds the most frequent value in the array in the current JSON value. |
| `moveMember` | Moves a JSON value from the source key to the destination key. |
| `mul` | Multiplies the current JSON value by a numeric value. |
| `nand` | Logical nand operation on the current JSON array values. |
| `neq` | Converts the current JSON value and one argument to double, then checks whether they are not equal. |
| `nop` | Does nothing and leaves the current JSON value unchanged. |
| `nor` | Logical nor operation on the current JSON array values. |
| `not` | Logical NOT operation on the current JSON value. |
| `numberToComplex` | Converts the current JSON value to double and stores it as a complex object with zero imaginary part. |
| `or` | Logical or operation on the current JSON array values. |
| `pad` | Pads the array in the current JSON value to the specified length with empty objects. |
| `pow` | Raises the current JSON value to the power of a numeric value. |
| `print` | Prints the current JSON value to the console. |
| `product` | Multiplies the elements of the array in the current JSON value. |
| `push` | Pushes a string value to the end of the array in the current JSON value. |
| `pushNumber` | Pushes a numeric value to the end of the array in the current JSON value. |
| `rPad` | Pads the current JSON string value on the right with a specified character until it reaches a specified total length. |
| `rPadNonNumeric` | Pads the current JSON non-numeric string value on the right with a specified character until it reaches a specified total length. |
| `rPadNumeric` | Pads the current JSON numeric string value on the right with a specified character until it reaches a specified total length. |
| `rStrip` | Strips whitespace from the right end of the current JSON string value. |
| `range` | Calculates the range of the elements of the array in the current JSON value. |
| `recombine` | Recombines the string elements of the array in the current JSON value. |
| `recombineLines` | Recombines the string elements of the array in the current JSON value with newlines. |
| `removeMember` | Removes the member at the specified key from the JSON document. |
| `repeat` | Repeats a sequence of elements. |
| `replace` | Replaces all occurrences of a target substring with a replacement substring in the current JSON string value. |
| `require` | Requirement transformations validate JSON values. If a requirement is not met, the transformation fails. |
| `reverse` | Reverses the array in the current JSON value. |
| `rml` | Transformations for inspecting and serializing RML without loading documents. |
| `root` | Calculates the n-th root of the current JSON value. |
| `round` | Rounds the current JSON numeric value to the nearest integer. |
| `roundDown` | Rounds the current JSON numeric value down to the nearest integer. |
| `roundUp` | Rounds the current JSON numeric value up to the nearest integer. |
| `serialize` | Serializes the current JSON value to a string. |
| `setBool` | Sets a boolean value at the specified key in the JSON document. |
| `setDouble` | Sets a double value at the specified key in the JSON document. |
| `setInt` | Sets an integer value at the specified key in the JSON document. |
| `setString` | Sets a string value at the specified key in the JSON document. |
| `slide` | Slides the array in the current JSON value by the specified size, generating overlapping windows. |
| `sort` | Sorting transformation functions |
| `split` | Splits the current JSON string value into an array of substrings based on a specified character delimiter. |
| `splitNewlines` | Splits the current JSON string value into an array of substrings at newline characters. |
| `sqrt` | Calculates the square root of the current JSON value. |
| `stddev` | Calculates the standard deviation of the elements of the array in the current JSON value. |
| `store` | Stores the current JSON value as a file with the given name. |
| `strCompare` | Functions for comparing string values. |
| `strCountAppearance` | Counts the number of occurrences of a specified substring in the current JSON string value. |
| `strLen` | Calculates the length of the current JSON string value. |
| `stride` | Strides the array in the current JSON value by the specified size. |
| `strip` | Strips whitespace from both ends of the current JSON string value. |
| `sub` | Subtracts a numeric value from the current JSON value. |
| `subspan` | Gets a subarray from the array in the current JSON value. |
| `substring` | Extracts a substring from the current JSON string value. |
| `sum` | Sums the elements of the array in the current JSON value. |
| `tail` | Gets the last elements of the array in the current JSON value. |
| `toBool` | Converts the current JSON value to a boolean. |
| `toBoolString` | Converts the current JSON value to a boolean string. |
| `toDouble` | Converts the current JSON value to a double. |
| `toInt` | Casts the current JSON value to an integer. |
| `toLower` | Converts the current JSON string value to lowercase. |
| `toString` | Converts the current JSON value to a string representation. |
| `toUpper` | Converts the current JSON string value to uppercase. |
| `typeAsNumber` | Converts the current JSON type value to a number. |
| `typeAsSimpleString` | Converts the current JSON type value to a string. |
| `typeAsString` | Converts the current JSON type value to a string with metadata. |
| `unreachable` | Indicates that the current code path should be unreachable. |
| `warn` | Echoes the provided arguments to the console as a warning message, with newline. |
| `xnor` | Logical xnor operation on the current JSON array values. |
| `xor` | Logical xor operation on the current JSON array values. |

#### `abs`

```
Calculates the absolute value of the current JSON value.
No arguments are allowed, as it's an operator with a single operand (the current JSON value).
An unconvertible current value produces NaN.
Usage: |abs -> {number}
```

#### `add`

```
Adds a numeric value to the current JSON value.
Each argument is applied independently to the original value; multiple arguments produce an array.
Arguments must be finite numbers.
An unconvertible current value produces NaN.
Usage: |add <number1> <number2> ... -> {number/array}
```

#### `and`

```
Logical and operation on the current JSON array values.
Input must be an array.
Elements that cannot convert to bool are treated as false. An empty array yields true.
Usage: |and -> {value:bool}
```

#### `applyTfDomainF`

```
Applies a frequency-domain transfer function to the current JSON array, whose elements are converted to double.
Usage: |applyTfDomainF --num <numerator-coefficients...> --den <denominator-coefficients...> -> {array}
Numerator and denominator coefficients are supplied as named arguments, from highest to lowest order.
Example coefficients: 4 -1 0 1 -> 4z^-3 - z^-2 + 1
```

#### `assert`

Available Functions

| Function | Description |
|----------|-------------|
| `empty` | Asserts that the current JSON value is null or missing. |
| `equals` | Assertion transformations that validate JSON value equality and throw exceptions on failure. |
| `false` | Asserts that the current JSON value is false. |
| `help` | Show available commands and their descriptions |
| `match` | Assertion transformations that validate JSON string values with patterns and throw exceptions on failure. |
| `nonEmpty` | Asserts that the current JSON value is not null or missing. |
| `true` | Asserts that the current JSON value is true. |
| `type` | Assertion transformations that validate JSON value types and throw exceptions on failure. |

##### `assert empty`

```
Asserts that the current JSON value is null or missing.
Empty strings, arrays, and objects do not satisfy this assertion.
Other values throw an exception.
Accepts an optional user-defined error message as additional arguments.
Usage: |assert empty -> {value,<Exception thrown if not null or missing>}
```

##### `assert equals`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `int` | Asserts that the current JSON value converts to the specified integer. |
| `string` | Converts the current basic JSON value to a string and compares it with the expected string. |

###### `assert equals int`

```
Asserts that the current JSON value converts to the specified integer.
One expected integer is required; leading whitespace and a leading plus or minus are accepted, but boolean strings are not.
Invalid, partially parsed, or out-of-range arguments and failed value conversions throw an exception.
Usage: |assert equals int <expected> -> {value,<Exception thrown if not equal>}
```

###### `assert equals string`

```
Converts the current basic JSON value to a string and compares it with the expected string.
If omitted, the expected string is empty. A mismatch or non-basic value throws an exception.
Usage: |assert equals string [expected] -> {value,<Exception thrown if not equal>}
```

##### `assert false`

```
Asserts that the current JSON value is false.
If the value is not false, the transformation throws an exception.
Accepts an optional user-defined error message as additional arguments.
Usage: |assert false -> {value,<Exception thrown if not false>}
```

##### `assert match`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `regex` | Converts the current basic JSON value to a string and checks it against a regular expression using a full-string match. |

###### `assert match regex`

```
Converts the current basic JSON value to a string and checks it against a regular expression using a full-string match.
The pattern is optional.
Omitting it uses an empty pattern.
Invalid patterns and mismatches throw an exception.
Usage: |assert match regex [regex] -> {value,<Exception thrown if no match>}
```

##### `assert nonEmpty`

```
Asserts that the current JSON value is not null or missing.
Empty strings, arrays, and objects satisfy this assertion.
Null or missing values throw an exception.
Accepts an optional user-defined error message as additional arguments.
Usage: |assert nonEmpty -> {value,<Exception thrown if null or missing>}
```

##### `assert true`

```
Asserts that the current JSON value is true.
If the value is not true, the transformation throws an exception.
Accepts an optional user-defined error message as additional arguments.
Usage: |assert true -> {value,<Exception thrown if not true>}
```

##### `assert type`

Available Functions

| Function | Description |
|----------|-------------|
| `array` | Asserts that the current JSON value is of type array. |
| `basicValue` | Asserts that the current JSON value is a basic value (not object or array or null). |
| `help` | Show available commands and their descriptions |
| `numeric` | Asserts that the current JSON value is a number, excluding booleans. |
| `numericOrNumericString` | Asserts that the current JSON value is a number or numeric string, excluding booleans and boolean strings. |
| `object` | Asserts that the current JSON value is of type object. |

###### `assert type array`

```
Asserts that the current JSON value is of type array.
If the value is not an array, the transformation throws an exception.
Accepts an optional user-defined error message as additional arguments.
Usage: |assert type array -> {value,<Exception thrown if not array>}
```

###### `assert type basicValue`

```
Asserts that the current JSON value is a basic value (not object or array or null).
If the value is not a basic value, the transformation throws an exception.
Accepts an optional user-defined error message as additional arguments.
Usage: |assert type basicValue -> {value,<Exception thrown if not basicValue>}
```

###### `assert type numeric`

```
Asserts that the current JSON value is a number, excluding booleans.
Accepts an optional user-defined error message as additional arguments.
Usage: |assert type numeric -> {value,<Exception thrown if not numeric>}
```

###### `assert type numericOrNumericString`

```
Asserts that the current JSON value is a number or numeric string, excluding booleans and boolean strings.
Accepts an optional user-defined error message as additional arguments.
Usage: |assert type numericOrNumericString -> {value,<Exception thrown if not numeric or numeric string>}
```

###### `assert type object`

```
Asserts that the current JSON value is of type object.
If the value is not an object, the transformation throws an exception.
Accepts an optional user-defined error message as additional arguments.
Usage: |assert type object -> {value,<Exception thrown if not object>}
```

#### `assign`

```
Assigns a value based on the result of an expression.
Usage: |assign <context>:<key> <assign-operator> <expression> -> {json}
The expression is evaluated in the current scope, and the result is assigned to the given key.
The entire context is local, meaning self, other, global are all the same and refer to the current scope.
Missing assignment operators and resource targets fail; modifications are not rolled back on failure.
```

#### `at`

```
Gets the element at the specified index from the array in the current JSON value.
If the current value is not an array or the index is out of bounds, the transformation fails.
Usage: |at <index> -> {value}
```

#### `average`

```
Calculates the mean of the elements of the array in the current JSON value.
Input must be a non-empty array. Elements are converted to double.
Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.
Usage: |mean -> {number} (alias: |average)
```

#### `batch`

```
Batches the array in the current JSON value into subarrays of the specified size.
Usage: |batch <size> -> {array}
```

#### `batchPadded`

```
Batches the array in the current JSON value into subarrays of the specified size, padding the last batch with empty objects if necessary.
Usage: |batchPadded <size> -> {array}
```

#### `bind`

```
Binds the elements of an array to the provided keys.
think of C++ structured bindings: auto [key1, key2, key3] = arr;
Fails if the given scope is not an array or if no keys are provided.
Inserts empty objects for missing values in the array.
Usage: |bind <key1> <key2> ... -> {object}
```

#### `booleanToSigned`

```
Converts the root boolean value to 1 (true) or -1 (false).
Values that cannot convert to bool are treated as false.
Usage: |booleanToSigned -> {value:int}
```

#### `bundle`

```
Gathers all members from the provided keys into an array.
Inserts empty objects for missing values in the object.
Usage: |bundle <key1> <key2> ... -> {array}
```

#### `capitalize`

```
Capitalizes the current JSON string.
Usage: |capitalize -> {string}
Uppercases the first byte and lowercases the rest; this is not Unicode-aware. Failed string conversions use an empty string.
```

#### `ceiling`

```
Rounds the current JSON numeric value up to the nearest integer.
Usage: |roundUp/ceiling -> {value:int}
Uses the JSON double conversion.
An unconvertible non-null value defaults to 0. Null or missing values fail.
```

#### `complexAbs`

```
Converts the current JSON value to double and calculates its absolute value.
Complex objects are not accepted.
The transformation fails if the value cannot be converted to double.
Usage: |complexAbs -> {absolute-value}
```

#### `complexArg`

```
Converts the current JSON value to double, treats it as a real complex number, and calculates its phase angle in radians.
Complex objects are not accepted.
The transformation fails if the value cannot be converted to double.
Usage: |complexArg -> {argument}
```

#### `complexToString`

```
Formats the contained complex number object to a string.
If the stored value is not a complex number, the value is not modified.
An optional format specifier can be provided to control the formatting of the real and imaginary parts.
An invalid formatter fails the transformation.
Precision is supported only for floating-point formatters.
Example formatters: 04.2f, 5i, 06i, .2e, .2E
Usage: |complexToString [formatter] -> {string}
```

#### `copyMember`

```
Copies a JSON value from the source key to the destination key.
An existing destination is replaced; the source is preserved. Identical keys leave the value unchanged.
Overlapping paths follow JSON document copy behavior. A missing source removes the destination.
Usage: |copyMember <source> <destination> -> {json}
```

#### `dedupe`

```
Removes duplicate elements from the array in the current JSON value.
Usage: |dedupe -> {array}
```

#### `default`

```
Replaces a null or missing value with the given string.
Non-null values are unchanged. Omitting the string defaults to an empty string.
Usage: |default [string] -> {currentValue/string}
```

#### `deserialize`

```
Deserializes the current JSON string value stored in root.
Accepts JSON and JSONC, including scalar values. Invalid or empty input fails.
Usage: |deserialize -> {value}
```

#### `div`

```
Divides the current JSON value by a numeric value.
Each argument is applied independently to the original value; multiple arguments produce an array.
Arguments must be finite numbers.
An unconvertible current value produces NaN.
Divisors with magnitude below double epsilon are rejected.
Usage: |div <number1> <number2> ... -> {number/array}
```

#### `echo`

```
Echoes the provided arguments to the console, with newline.
Usage: |echo <arg1> <arg2> -> {unchanged-json}
```

#### `ensureArray`

```
Ensures the current JSON value is an array.
If the current value is not an array, it is wrapped into a single-element array.
Usage: |ensureArray -> {array}
```

#### `enumerate`

```
Enumerates the array in the current JSON value.
Creates another array for each element, where [0] is the index and [1] is the value.
Recommended over enumerateInline if the values stored are not objects.
Usage: |enumerate -> {array}
Where indexKey is the key of each array element to populate with the index of the element in the array.
```

#### `enumerateInline`

```
Enumerates the array in the current JSON value using a provided key.
Recommended over enumerate if the values stored are objects.
Usage: |enumerateInline <indexKey> -> {array}
Where indexKey is the key of each array element to populate with the index of the element in the array.
```

#### `eq`

```
Converts the current JSON value and one argument to double, then checks whether they are equal.
Numeric strings and boolean current values are converted.
An unconvertible operand or incorrect argument count fails.
Usage: |eq <number> -> {bool}
```

#### `error`

```
Echoes the provided arguments to the console as an error message, with newline.
Usage: |error <arg1> <arg2> -> {unchanged-json}
```

#### `exists`

```
Checks whether the current value or a specified key is non-null.
Missing and null values do not exist; empty strings, arrays, and objects do.
Usage: |exists [key] -> {bool}
```

#### `fft`

```
Replaces the current JSON array with its FFT as an array of complex values.
Each element is converted to double.
Numeric strings and booleans are convertible. An empty array remains empty.
Usage: |fft -> {complex-array}
```

#### `filterCustom`

```
Filters values in the current JSON array based on a custom filter expression
Evaluates the expression for each element with self, other, and global referring to that element.
False results are removed.
Provide a filter expression without the evaluation key '$'.
For example: ( gt({self:|length}, 3) )
Usage: |filterCustom <expression> -> {filtered array}
```

#### `filterGlob`

```
Filters members of the current JSON array/object by glob pattern against member names.
For arrays, the member names are the indices as strings: [0], [1], [2], ...
Matched values and the input collection type are preserved.
Usage: |filterGlob <pattern> -> {filtered JSON}
```

#### `filterGlobValue`

```
Filters the current JSON array by glob pattern against each element converted to string.
Non-convertible elements are omitted.
Retained elements are stored as strings.
Usage: |filterGlobValue <pattern> -> {filtered string array}
```

#### `filterNulls`

```
Recursively removes null members and nested objects or arrays that become empty.
Usage: |filterNulls -> {filtered json}
```

#### `filterRegex`

```
Filters members of the current JSON array/object by full-string regular-expression match against member names.
For arrays, the member names are the indices as strings: [0], [1], [2], ...
Matched values and the input collection type are preserved. Wrap the pattern in {!...} to avoid conflicts with the pipe character.
Usage: |filterRegex {!<pattern>} -> {filtered JSON}
       |filterRegex <pattern>    -> {filtered JSON}
```

#### `filterRegexValue`

```
Filters the current JSON array by full-string regular-expression match against each element converted to string.
Non-convertible elements are omitted.
Retained elements are stored as strings. Invalid patterns fail.
Usage: |filterRegexValue {!<pattern>} -> {filtered string array}
       |filterRegexValue <pattern>    -> {filtered string array}
```

#### `first`

```
Gets the first element of the array in the current JSON value.
If the current value is not an array or is empty, the transformation fails.
Usage: |first -> {value}
```

#### `flatten`

```
Recursively flattens nested arrays into one array.
Objects and scalar values are kept as elements.
If a null value is encountered, the transformation fails and replaces the current value with an empty array.
Usage: |flatten -> {array}
```

#### `flattenTree`

```
Flattens the current JSON tree into parent-first, depth-first rows.
Each row contains path, key, depth, type, value, and childCount.
Paths are relative JSON Pointers; the root has an empty path and depth 0.
Object keys are sorted; arrays retain index order.
Types are strings: null, value, array, or object.
Null and container rows have a null value.
Usage: |flattenTree -> {array of node metadata}
```

#### `floor`

```
Rounds the current JSON numeric value down to the nearest integer.
Usage: |roundDown/floor -> {value:int}
Uses the JSON double conversion.
An unconvertible non-null value defaults to 0. Null or missing values fail.
```

#### `formatComplexNumberString`

```
If the current value is a simple value convertible to string, formats it when it has complex-number string form.
Otherwise it is unchanged.
A formatter is required. Values that are not simple or cannot convert to string fail the transformation.
Valid forms include 1+1i and 1e-20-500i.
Malformed numeric components may throw an exception.
Precision is supported only for floating-point formatters.
Example formatters: 04.2f, 5i, 06i, .2e, .2E
Usage: |formatComplexNumberString <formatter> -> {string}
```

#### `formatNumber`

```
Formats the current simple value when it converts to numeric text.
A non-numeric simple value is unchanged.
Usage: |formatNumber <format> -> {string}
If the stored value is not a simple value, the transformation fails.
Precision is supported only for floating-point formatters.
Example formatters: 04.2f, 5i, 06i, .2e, .2E
```

#### `geq`

```
Converts the current JSON value and one argument to double, then checks whether the current value is greater than or equal.
Numeric strings and boolean current values are converted.
An unconvertible operand or incorrect argument count fails.
Usage: |geq <number> -> {bool}
```

#### `get`

```
Gets the value at the specified key from the current JSON object.
Usage: |get <key> -> {value}
```

#### `gt`

```
Converts the current JSON value and one argument to double, then checks whether the current value is greater.
Numeric strings and boolean current values are converted.
An unconvertible operand or incorrect argument count fails.
Usage: |gt <number> -> {bool}
```

#### `head`

```
Gets the first elements of the array in the current JSON value.
A non-null, non-array value is wrapped in a single-element array.
Null becomes an empty array.
The count must be a non-negative integer.
Usage: |head <number> -> {array}
```

#### `ifft`

```
Replaces the current JSON array with its inverse FFT.
Array elements may be real values or complex objects with real and imaginary components, in any mix.
Usage: |ifft -> {array}
```

#### `injectScript`

```
Injects a nebulite script to modify the json doc.
Usage: |injectScript <path/to/script.nebs> -> {modified-json}
```

#### `iota`

```
Generates a sequence of integer values.
Usage: |iota <start> <end> -> {array}
Generates an array containing the values from start (inclusive) to end (exclusive).
If end is not greater than start, the result is an empty array.
```

#### `iotaMod`

```
Generates a sequence of modulo integer values.
Usage: |iotaMod <mod> <start> <end> -> {array}
Generates an array containing the values from start (inclusive) to end (exclusive), modulo the specified value.
If end is not greater than start, the result is an empty array.
```

#### `iotaStep`

```
Generates a sequence of integer values with a custom step.
Usage: |iotaStep <start> <step> <end> -> {array}
Generates an array containing the values from start (inclusive) to end (exclusive), advancing by step.
A negative step generates a descending sequence. A step of 0 fails.
If end cannot be reached in the direction of step, the result is an empty array.
```

#### `lPad`

```
Pads the current JSON string value on the left with a specified character until it reaches a specified total length.
Usage: |lPad {totalLength} [padChar] -> {string}
{totalLength}: Desired total length of the resulting string (including original string and padding)
{padChar}: One byte; defaults to space if omitted. Empty or multi-byte arguments fail.
Length is measured in bytes. Values are converted to strings; failed conversions use an empty string.
```

#### `lPadNonNumeric`

```
Pads the current JSON non-numeric string value on the left with a specified character until it reaches a specified total length.
If the value is numeric, it is not modified.
Usage: |lPadNonNumeric {totalLength} [padChar] -> {string}
{totalLength}: Desired total length of the resulting string (including original string and padding)
[padChar]: One byte; defaults to space if omitted. Empty or multi-byte arguments fail.
Arguments are validated even when no padding is applied. Length is in bytes; failed string conversions use an empty string.
```

#### `lPadNumeric`

```
Pads the current JSON numeric string value on the left with a specified character until it reaches a specified total length.
If the value is not numeric, it is not modified.
Usage: |lPadNumeric {totalLength} [padChar] -> {string}
{totalLength}: Desired total length of the resulting string (including original string and padding)
[padChar]: One byte; defaults to space if omitted. Empty or multi-byte arguments fail.
Arguments are validated even when no padding is applied. Length is in bytes; failed string conversions use an empty string.
```

#### `lStrip`

```
Strips whitespace from the left end of the current JSON string value.
Values are converted to strings; failed conversions use an empty string.
Usage: |lStrip -> {string}
```

#### `last`

```
Gets the last element of the array in the current JSON value.
If the current value is not an array or is empty, the transformation fails.
Usage: |last -> {value}
```

#### `length`

```
Gets the length of the array in the current JSON value.
A non-null, non-array value is wrapped in a single-element array.
Null becomes an empty array.
Usage: |length -> {number}
```

#### `leq`

```
Converts the current JSON value and one argument to double, then checks whether the current value is less than or equal.
Numeric strings and boolean current values are converted.
An unconvertible operand or incorrect argument count fails.
Usage: |leq <number> -> {bool}
```

#### `listMembers`

```
Lists all members of the current JSON object as an array.
If the current value is an array, it lists the indices as strings.
Usage: |listKeys -> {array of keys}
```

#### `listMembersAndValues`

```
Lists all members of the current JSON object as an array of {key, value} objects.
If the current value is an array, it lists the indices as strings.
Usage: |listMembersAndValues -> {array of {key, value} objects}
```

#### `lt`

```
Converts the current JSON value and one argument to double, then checks whether the current value is less.
Numeric strings and boolean current values are converted.
An unconvertible operand or incorrect argument count fails.
Usage: |lt <number> -> {bool}
```

#### `map`

```
Applies a mapping function to each element in the array of the current JSON value.
If the current value is not an array, it is first wrapped into a single-element array.
Usage: |map <function> -> {array}
```

#### `max`

```
Finds the maximum value among the elements of the array in the current JSON value.
Input must be a non-empty array. Elements are converted to double.
Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.
Usage: |max -> {number}
```

#### `mean`

```
Calculates the mean of the elements of the array in the current JSON value.
Input must be a non-empty array. Elements are converted to double.
Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.
Usage: |mean -> {number} (alias: |average)
```

#### `median`

```
Calculates the median of the elements of the array in the current JSON value.
For an even-sized array, the median is the average of the two middle values.
Input must be a non-empty array. Elements are converted to double.
Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.
Usage: |median -> {number}
```

#### `medianLower`

```
Finds the lower median of the elements of the array in the current JSON value.
For an even-sized array, this is the lower of the two middle values; otherwise it is the middle value.
Input must be a non-empty array whose elements convert to double.
Numeric strings and booleans are accepted.
Usage: |medianLower -> {number}
```

#### `medianUpper`

```
Finds the upper median of the elements of the array in the current JSON value.
For an even-sized array, this is the upper of the two middle values; otherwise it is the middle value.
Input must be a non-empty array whose elements convert to double.
Numeric strings and booleans are accepted.
Usage: |medianUpper -> {number}
```

#### `min`

```
Finds the minimum value among the elements of the array in the current JSON value.
Input must be a non-empty array. Elements are converted to double.
Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.
Usage: |min -> {number}
```

#### `mod`

```
Calculates the modulo of the current JSON value by a numeric value.
Each argument is applied independently to the original value; multiple arguments produce an array.
Arguments must be finite numbers.
An unconvertible current value produces NaN.
Moduli with magnitude below double epsilon are rejected.
Usage: |mod <number1> <number2> ... -> {number/array}
```

#### `mode`

```
Finds the most frequent value in the array in the current JSON value.
If multiple values are tied, the first value in the array is returned.
Input must be a non-empty array whose elements convert to double.
Numeric strings and booleans are accepted.
Usage: |mode -> {number}
```

#### `moveMember`

```
Moves a JSON value from the source key to the destination key.
An existing destination is replaced. Identical keys leave the value unchanged.
Overlapping paths follow JSON document move behavior. A missing source removes the destination.
Usage: |moveMember <source> <destination> -> {json}
```

#### `mul`

```
Multiplies the current JSON value by a numeric value.
Each argument is applied independently to the original value; multiple arguments produce an array.
Arguments must be finite numbers.
An unconvertible current value produces NaN.
Usage: |mul <number1> <number2> ... -> {number/array}
```

#### `nand`

```
Logical nand operation on the current JSON array values.
Input must be an array.
Elements that cannot convert to bool are treated as false. An empty array yields false.
Usage: |nand -> {value:bool}
```

#### `neq`

```
Converts the current JSON value and one argument to double, then checks whether they are not equal.
Numeric strings and boolean current values are converted.
An unconvertible operand or incorrect argument count fails.
Usage: |neq <number> -> {bool}
```

#### `nop`

```
Does nothing and leaves the current JSON value unchanged.
Usage: |nop -> {unchanged-json}
```

#### `nor`

```
Logical nor operation on the current JSON array values.
Input must be an array.
Elements that cannot convert to bool are treated as false. An empty array yields true.
Usage: |nor -> {value:bool}
```

#### `not`

```
Logical NOT operation on the current JSON value.
Usage: |not -> {value:bool}
If the given value is not convertible to bool, the value is assumed to be false and is set to true
```

#### `numberToComplex`

```
Converts the current JSON value to double and stores it as a complex object with zero imaginary part.
Numeric strings and booleans are convertible.
Complex literals such as 1+2i are not parsed.
The transformation fails if the current value cannot be converted to double.
Usage: |numberToComplex -> {complex-object}
```

#### `or`

```
Logical or operation on the current JSON array values.
Input must be an array.
Elements that cannot convert to bool are treated as false. An empty array yields false.
Usage: |or -> {value:bool}
```

#### `pad`

```
Pads the array in the current JSON value to the specified length with empty objects.
A non-null, non-array value is wrapped into a single-element array.
Null becomes an empty array.
If the current value is larger than the specified length, it is not modified.
Usage: |pad <length> -> {array}
```

#### `pow`

```
Raises the current JSON value to the power of a numeric value.
Each argument is applied independently to the original value; multiple arguments produce an array.
Arguments must be finite numbers.
An unconvertible current value produces NaN.
Usage: |pow <exponent1> <exponent2> ... -> {number/array}
```

#### `print`

```
Prints the current JSON value to the console.
Usage: |print -> {unchanged-json}
```

#### `product`

```
Multiplies the elements of the array in the current JSON value.
Input must be a non-empty array. Elements are converted to double.
Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.
Usage: |product -> {number}
```

#### `push`

```
Pushes a string value to the end of the array in the current JSON value.
Additional argument segments are recombined into the pushed string.
A non-null, non-array value is wrapped.
Null becomes an empty array.
Usage: |push <value> -> {array}
```

#### `pushNumber`

```
Pushes a numeric value to the end of the array in the current JSON value.
A non-null, non-array value is wrapped into a single-element array.
Null becomes an empty array.
Usage: |pushNumber <value> -> {array}
```

#### `rPad`

```
Pads the current JSON string value on the right with a specified character until it reaches a specified total length.
Usage: |rPad {totalLength} [padChar] -> {string}
{totalLength}: Desired total length of the resulting string (including original string and padding)
{padChar}: One byte; defaults to space if omitted. Empty or multi-byte arguments fail.
Length is measured in bytes. Values are converted to strings; failed conversions use an empty string.
```

#### `rPadNonNumeric`

```
Pads the current JSON non-numeric string value on the right with a specified character until it reaches a specified total length.
If the value is numeric, it is not modified.
Usage: |rPadNonNumeric {totalLength} [padChar] -> {string}
{totalLength}: Desired total length of the resulting string (including original string and padding)
[padChar]: One byte; defaults to space if omitted. Empty or multi-byte arguments fail.
Arguments are validated even when no padding is applied. Length is in bytes; failed string conversions use an empty string.
```

#### `rPadNumeric`

```
Pads the current JSON numeric string value on the right with a specified character until it reaches a specified total length.
If the value is not numeric, it is not modified.
Usage: |rPadNumeric {totalLength} [padChar] -> {string}
{totalLength}: Desired total length of the resulting string (including original string and padding)
[padChar]: One byte; defaults to space if omitted. Empty or multi-byte arguments fail.
Arguments are validated even when no padding is applied. Length is in bytes; failed string conversions use an empty string.
```

#### `rStrip`

```
Strips whitespace from the right end of the current JSON string value.
Values are converted to strings; failed conversions use an empty string.
Usage: |rStrip -> {string}
```

#### `range`

```
Calculates the range of the elements of the array in the current JSON value.
The range is the maximum value minus the minimum value.
Input must be a non-empty array whose elements convert to double.
Numeric strings and booleans are accepted.
Usage: |range -> {number}
```

#### `recombine`

```
Recombines the string elements of the array in the current JSON value.
Values must be convertible to strings. The optional delimiter must be one byte and defaults to one space.
Usage: |recombine [delimiter] -> {string}
```

#### `recombineLines`

```
Recombines the string elements of the array in the current JSON value with newlines.
Usage: |recombineLines -> {string}
```

#### `removeMember`

```
Removes the member at the specified key from the JSON document.
Supports multiple keys.
Usage: |removeMember <key1> <key2> ... -> {json}
```

#### `repeat`

```
Repeats a sequence of elements.
Usage: |repeat <count> <element1> [<element2> ...] -> {array}
Generates an array containing the given elements, repeated count times.
Each supplied element is stored as a string, including numeric-looking values.
A count of 0 results in an empty array.
```

#### `replace`

```
Replaces all occurrences of a target substring with a replacement substring in the current JSON string value.
Usage: |replace {target} {replacement} -> {string}
{target}: Substring to be replaced
{replacement}: Substring to replace with
If only {target} is provided, it will be replaced with an empty string.
The target must not be empty. Matches are non-overlapping and replaced from left to right.
Values are converted to strings; failed conversions use an empty string.
If the target or replacement strings contain spaces, use an arrow '->' to separate them:|replace {target} -> {replacement}
```

#### `require`

Available Functions

| Function | Description |
|----------|-------------|
| `empty` | Requires that the current JSON value is null or missing. |
| `equals` | Requirement transformations that validate JSON value equality. |
| `false` | Requires that the current JSON value is false. |
| `help` | Show available commands and their descriptions |
| `match` | Requirement transformations that validate JSON string values with patterns. |
| `nonEmpty` | Requires that the current JSON value is not null or missing. |
| `true` | Requires that the current JSON value is true. |
| `type` | Requirement transformations that validate JSON value types |

##### `require empty`

```
Requires that the current JSON value is null or missing.
Empty strings, arrays, and objects do not satisfy this requirement.
Accepts an optional user-defined error message as additional arguments.
Usage: |require empty -> {value,<Returns false if not null or missing>}
```

##### `require equals`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `int` | Requires that the current JSON value equals the specified integer. |
| `string` | Converts the current basic JSON value to a string and compares it with the expected string. |

###### `require equals int`

```
Requires that the current JSON value equals the specified integer.
One expected integer is required; leading whitespace and a leading plus or minus are accepted, but boolean strings are not.
Invalid, partially parsed, or out-of-range arguments and failed value conversions cause the transformation to fail.
Usage: |require equals int <expected> -> {value,<Returns false if not equal>}
```

###### `require equals string`

```
Converts the current basic JSON value to a string and compares it with the expected string.
A mismatch or non-basic value fails. An omitted expected string is empty.
Usage: |require equals string [expected] -> {value,<Returns false if not equal>}
```

##### `require false`

```
Requires that the current JSON value is false.
If the value is not false, the transformation fails.
Accepts an optional user-defined error message as additional arguments.
Usage: |require false -> {value,<Returns false if not false>}
```

##### `require match`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `regex` | Converts the current basic JSON value to a string and requires a full-string match with the provided regular expression. |

###### `require match regex`

```
Converts the current basic JSON value to a string and requires a full-string match with the provided regular expression.
A pattern is required.
An invalid pattern or mismatch fails the transformation.
Usage: |require match regex <regex> -> {value,<Returns false if no match>}
```

##### `require nonEmpty`

```
Requires that the current JSON value is not null or missing.
Empty strings, arrays, and objects satisfy this requirement.
Null or missing values fail it.
Accepts an optional user-defined error message as additional arguments.
Usage: |require nonEmpty -> {value,<Returns false if null or missing>}
```

##### `require true`

```
Requires that the current JSON value is true.
If the value is not true, the transformation fails.
Accepts an optional user-defined error message as additional arguments.
Usage: |require true -> {value,<Returns false if not true>}
```

##### `require type`

Available Functions

| Function | Description |
|----------|-------------|
| `array` | Requires that the current JSON value is of type array. |
| `basicValue` | Requires that the current JSON value is a basic value (not object or array or null). |
| `help` | Show available commands and their descriptions |
| `numeric` | Requires a JSON number (not a boolean or string). |
| `numericOrNumericString` | Requires a JSON number or a numeric string; booleans and boolean strings are rejected. |
| `object` | Requires that the current JSON value is of type object. |

###### `require type array`

```
Requires that the current JSON value is of type array.
If the value is not an array, the transformation fails.
Accepts an optional user-defined error message as additional arguments.
Usage: |require type array -> {value,<Returns false if not array>}
```

###### `require type basicValue`

```
Requires that the current JSON value is a basic value (not object or array or null).
If the value is not a basic value, the transformation fails.
Accepts an optional user-defined error message as additional arguments.
Usage: |require type basicValue -> {value,<Returns false if not basicValue>}
```

###### `require type numeric`

```
Requires a JSON number (not a boolean or string).
If the value is not numeric, the transformation fails.
Accepts an optional user-defined error message as additional arguments.
Usage: |require type numeric -> {value,<Returns false if not numeric>}
```

###### `require type numericOrNumericString`

```
Requires a JSON number or a numeric string; booleans and boolean strings are rejected.
If the value is not numeric or a string of a numeric, the transformation fails.
Accepts an optional user-defined error message as additional arguments.
Usage: |require type numericOrNumericString -> {value,<Returns false if not numeric or numeric string>}
```

###### `require type object`

```
Requires that the current JSON value is of type object.
If the value is not an object, the transformation fails.
Accepts an optional user-defined error message as additional arguments.
Usage: |require type object -> {value,<Returns false if not object>}
```

#### `reverse`

```
Reverses the array in the current JSON value.
A non-null, non-array value is first wrapped into a single-element array.
Null becomes an empty array.
Usage: |reverse -> {array}
```

#### `rml`

Available Functions

| Function | Description |
|----------|-------------|
| `help` | Show available commands and their descriptions |
| `toJson` | Parses an RML string into an array of owning JSON nodes. |
| `toRml` | Serializes a JSON node or node array into an RML string. |

##### `rml toJson`

```
Parses an RML string into an array of owning JSON nodes.
Elements contain type, tagName, attributes, and children; text nodes contain type and text.
Does not load documents or evaluate directives. Comments and XML declarations are omitted.
Usage: |rml toJson -> {array of nodes}
```

##### `rml toRml`

```
Serializes a JSON node or node array into an RML string.
Escapes text and attributes, preserves node order, and sorts attribute names.
Returns markup without writing a file.
Usage: |rml toRml -> {RML string}
```

#### `root`

```
Calculates the n-th root of the current JSON value.
Each argument is applied independently to the original value; multiple arguments produce an array.
Orders must be finite, with magnitude at least double epsilon.
An unconvertible current value produces NaN.
For negative inputs, only odd integer orders are supported (including negative orders).
Usage: |root <number1> <number2> ... -> {number/array}
```

#### `round`

```
Rounds the current JSON numeric value to the nearest integer.
Usage: |round -> {value:int}
Uses the JSON double conversion.
An unconvertible non-null value defaults to 0. Null or missing values fail.
```

#### `roundDown`

```
Rounds the current JSON numeric value down to the nearest integer.
Usage: |roundDown/floor -> {value:int}
Uses the JSON double conversion.
An unconvertible non-null value defaults to 0. Null or missing values fail.
```

#### `roundUp`

```
Rounds the current JSON numeric value up to the nearest integer.
Usage: |roundUp/ceiling -> {value:int}
Uses the JSON double conversion.
An unconvertible non-null value defaults to 0. Null or missing values fail.
```

#### `serialize`

```
Serializes the current JSON value to a string.
Object keys are sorted recursively and array order is preserved; the output is not canonical JSON.
Usage: |serialize -> {string}
```

#### `setBool`

```
Sets a boolean value at the specified key in the JSON document.
Expects two arguments: <key> and <value> (true/false).
Only true and false are accepted; other values fail the transformation.
Missing intermediate objects and arrays are created; incompatible parents are replaced.
Usage: |setBool <key> <value> -> {json}
```

#### `setDouble`

```
Sets a double value at the specified key in the JSON document.
Expects two arguments: <key> and <value>.
The value must convert to a double; true and false convert to 1 and 0.
Missing intermediate objects and arrays are created; incompatible parents are replaced.
Usage: |setDouble <key> <value> -> {json}
```

#### `setInt`

```
Sets an integer value at the specified key in the JSON document.
Expects two arguments: <key> and <value>.
The value must convert to an integer; true and false convert to 1 and 0.
Missing intermediate objects and arrays are created; incompatible parents are replaced.
Usage: |setInt <key> <value> -> {json}
```

#### `setString`

```
Sets a string value at the specified key in the JSON document.
Expects two arguments: <key> and <value>.
Missing intermediate objects and arrays are created; incompatible parents are replaced.
Usage: |setString <key> <value> -> {json}
```

#### `slide`

```
Slides the array in the current JSON value by the specified size, generating overlapping windows.
Usage: |slide <size> -> {array}
```

#### `sort`

Available Functions

| Function | Description |
|----------|-------------|
| `case-insensitive` | Sorts the array in the current JSON value case-insensitive. |
| `case-sensitive` | Sorts the array in the current JSON value case-sensitive. |
| `custom` | Sorts the array in the current JSON value using a custom comparator expression. |
| `help` | Show available commands and their descriptions |
| `numerically` | Sorts the array in the current JSON value numerically. |

##### `sort case-insensitive`

```
Sorts the array in the current JSON value case-insensitive.
Sorting is stable; values that cannot be converted to strings are placed last in their original order.
If the current value is not an array, the transformation fails.
Usage: |sort case-insensitive -> {sorted array}
```

##### `sort case-sensitive`

```
Sorts the array in the current JSON value case-sensitive.
Upper case letters first.
Sorting is stable; values that cannot be converted to strings are placed last in their original order.
If the current value is not an array, the transformation fails.
Usage: |sort case-sensitive -> {sorted array}
```

##### `sort custom`

```
Sorts the array in the current JSON value using a custom comparator expression.
The comparator function uses the context self for the first element and other for the second element.
The comparator must define a strict weak ordering; sorting is stable.
Invalid expressions, failed numeric retrievals and final NaN results cause the transformation to fail.
Intermediate NaN values may be masked by functions such as lt(0/0, 1) and are not detected.
If the current value is not an array, the transformation fails.
Provide a sort expression without the evaluation key '$'!
For example: ( gt({self:|length},{other:|length}) )
Usage: |sort custom <expression> -> {sorted array}
```

##### `sort numerically`

```
Sorts the array in the current JSON value numerically.
Numeric strings and booleans are converted for comparison (true = 1, false = 0).
NaN and unconvertible values are placed last in their original order.
Sorting is stable and preserves the original values and types.
If the current value is not an array, the transformation fails.
Usage: |sort numerically -> {sorted array}
```

#### `split`

```
Splits the current JSON string value into an array of substrings based on a specified character delimiter.
Usage: |split {delimiter} -> {array}
{delimiter}: One-byte delimiter; defaults to a space if omitted. Empty or multi-byte arguments fail.
Keeps empty tokens between or after delimiters; empty input yields an empty array.
Values are converted to strings; failed conversions use an empty string.
```

#### `splitNewlines`

```
Splits the current JSON string value into an array of substrings at newline characters.
Treats CRLF as one newline; preserves empty tokens and standalone CR. Empty input yields an empty array.
Values are converted to strings; failed conversions use an empty string.
Usage: |splitNewlines -> {array}
```

#### `sqrt`

```
Calculates the square root of the current JSON value.
No arguments are allowed, as it's an operator with a single operand (the current JSON value).
Negative or unconvertible current values produce NaN.
Usage: |sqrt -> {number}
```

#### `stddev`

```
Calculates the standard deviation of the elements of the array in the current JSON value.
Input must be a non-empty array. Elements are converted to double.
Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.
Calculates the population standard deviation (divides by the number of elements).
Usage: |stddev -> {number}
```

#### `store`

```
Stores the current JSON value as a file with the given name.
Usage: |store <filename> -> {unchanged-json}
```

#### `strCompare`

Available Functions

| Function | Description |
|----------|-------------|
| `contains` | Checks if the current JSON string value contains a specified substring. |
| `endsWith` | Checks if the current JSON string value ends with a specified substring. |
| `equals` | Compares the current JSON string value with a specified string for equality. |
| `help` | Show available commands and their descriptions |
| `members` | Compare multiple member string values. |
| `startsWith` | Checks if the current JSON string value starts with a specified substring. |

##### `strCompare contains`

```
Checks if the current JSON string value contains a specified substring.
Values are converted to strings; failed conversions use an empty string.
Usage: |strCompare contains {string} -> {bool}
If omitted, the substring defaults to one literal space. An explicitly empty substring matches every string.
{string}: Substring to check for
```

##### `strCompare endsWith`

```
Checks if the current JSON string value ends with a specified substring.
Values are converted to strings; failed conversions use an empty string.
Usage: |strCompare endsWith {string} -> {bool}
{string}: Substring to check for. If omitted, one literal space is used.
An explicitly empty substring matches every string.
```

##### `strCompare equals`

```
Compares the current JSON string value with a specified string for equality.
Values are converted to strings; failed conversions use an empty string.
Usage: |strCompare equals {string} -> {bool}
Checks if the string is empty if no argument is given
{string}: String to compare with
```

##### `strCompare members`

```
Compare multiple member string values.
Usage: |strCompareMembers {key1} {key2} ... {keyN} -> {bool}
Checks if all specified member keys have the same string value; failed conversions make the comparison false.
```

##### `strCompare startsWith`

```
Checks if the current JSON string value starts with a specified substring.
Values are converted to strings; failed conversions use an empty string.
Usage: |strCompare startsWith {string} -> {bool}
{string}: Substring to check for. If omitted, one literal space is used.
An explicitly empty substring matches every string.
```

#### `strCountAppearance`

```
Counts the number of occurrences of a specified substring in the current JSON string value.
Values are converted to strings; failed conversions use an empty string.
Usage: |strCountAppearance {substring} -> {number}
If omitted, the substring defaults to one literal space character. Occurrences are counted without overlap.
{substring}: Substring to count
```

#### `strLen`

```
Calculates the length of the current JSON string value.
Length is measured in bytes, not UTF-8 characters. Values are converted to strings; failed conversions use an empty string.
Usage: |strLen -> {int}
```

#### `stride`

```
Strides the array in the current JSON value by the specified size.
Usage: |stride <size> -> {array}
```

#### `strip`

```
Strips whitespace from both ends of the current JSON string value.
Values are converted to strings; failed conversions use an empty string.
Usage: |strip -> {string}
```

#### `sub`

```
Subtracts a numeric value from the current JSON value.
Each argument is applied independently to the original value; multiple arguments produce an array.
Arguments must be finite numbers.
An unconvertible current value produces NaN.
Usage: |sub <number1> <number2> ... -> {number/array}
```

#### `subspan`

```
Gets a subarray from the array in the current JSON value.
Usage: |subspan <start> [<length>] -> {array}
```

#### `substring`

```
Extracts a substring from the current JSON string value.
Usage: |substring {start} [length] -> {string}
{start}: Non-negative byte index (0-based); out-of-range starts yield an empty string.
[length]: Non-negative byte count; omitted means to the end and oversized counts are clamped.
All arguments are validated before slicing. UTF-8 characters may be split; failed string conversions use an empty string.
```

#### `sum`

```
Sums the elements of the array in the current JSON value.
Input must be a non-empty array. Elements are converted to double.
Numeric strings and booleans are accepted (true = 1, false = 0), while unconvertible values fail.
Usage: |sum -> {number}
```

#### `tail`

```
Gets the last elements of the array in the current JSON value.
A non-null, non-array value is wrapped in a single-element array.
Null becomes an empty array.
The count must be a non-negative integer.
Usage: |tail <number> -> {array}
```

#### `toBool`

```
Converts the current JSON value to a boolean.
Usage: |toBool -> {value:bool}
'true' values: true, 1, '1', 'true', 'yes', 'on' (case-insensitive)
'false' values: false, 0, '0', 'false', 'no', 'off' (case-insensitive)
Any other value defaults to false, but fails if the value is null.
```

#### `toBoolString`

```
Converts the current JSON value to a boolean string.
Usage: |toBoolString -> {value:string}
Either 'true' or 'false'. Fails if the current value is null.
```

#### `toDouble`

```
Converts the current JSON value to a double.
Usage: |toDouble -> {value:double}
Non-numeric values default to 0.0, but fails if the value is null.
```

#### `toInt`

```
Casts the current JSON value to an integer.
Usage: |toInt -> {value:int}
Non-numeric values default to 0, but fails if the value is null.
```

#### `toLower`

```
Converts the current JSON string value to lowercase.
Operates on bytes, not Unicode characters. Failed string conversions use an empty string.
Usage: |toLower -> {string}
```

#### `toString`

```
Converts the current JSON value to a string representation.
Usage: |toString -> {string}
Either the value as string, or '[array]' or '{object}' or 'null'
```

#### `toUpper`

```
Converts the current JSON string value to uppercase.
Operates on bytes, not Unicode characters. Failed string conversions use an empty string.
Usage: |toUpper -> {string}
```

#### `typeAsNumber`

```
Converts the current JSON type value to a number.
Usage: |typeAsNumber -> {number}
where the number reflects the enum value JsonMetadata::KeyType.
```

#### `typeAsSimpleString`

```
Converts the current JSON type value to a string.
Usage: |typeAsSimpleString -> {null,value,array,object}
```

#### `typeAsString`

```
Converts the current JSON type value to a string with metadata.
Usage: |typeAsString -> {value:metadata,array:metadata,object:metadata}
```

#### `unreachable`

```
Indicates that the current code path should be unreachable.
If this transformation is executed, it indicates a bug in the program, and an std::logic_error is thrown.
Usage: |unreachable
```

#### `warn`

```
Echoes the provided arguments to the console as a warning message, with newline.
Usage: |warn <arg1> <arg2> -> {unchanged-json}
```

#### `xnor`

```
Logical xnor operation on the current JSON array values.
Input must be an array.
Elements that cannot convert to bool are treated as false. An empty array yields true.
Usage: |xnor -> {value:bool}
```

#### `xor`

```
Logical xor operation on the current JSON array values.
Input must be an array.
Elements that cannot convert to bool are treated as false. An empty array yields false.
Usage: |xor -> {value:bool}
```

## Expression Functions

These functions are available in expressions (e.g. in `eval` or `if` conditions).

Help for Nebulite Expressions

Available Functions

| Function | Description |
|----------|-------------|
| `and` | Returns 1 if both a and b are logically true, otherwise returns 0. |
| `constrain` | Constrains a value to lie between a minimum and maximum value. |
| `eq` | Returns 1 if a is equal to b. |
| `geq` | Returns 1 if a is greater than or equal to b. |
| `gt` | Returns 1 if a is greater than b. |
| `help` | Show available commands and their descriptions |
| `leq` | Returns 1 if a is less than or equal to b. |
| `lt` | Returns 1 if a is less than b. |
| `map` | Linearly maps a value from one range to another. |
| `max` | Returns the greater of a and b. |
| `min` | Returns the lesser of a and b. |
| `nand` | Returns 1 if at least one of a or b is logically false (i.e. not both true), otherwise returns 0. |
| `neq` | Returns 1 if a is not equal to b. |
| `nor` | Returns 1 if both a and b are logically false, otherwise returns 0. |
| `not` | Returns 1 if a is logically false (close to zero), otherwise returns 0. |
| `or` | Returns 1 if either a or b is logically true, otherwise returns 0. |
| `rng2Arg` | Returns a pseudo-random number between 0 and 1, deterministically seeded from the input values a and b. |
| `rng2ArgInt16` | Returns a pseudo-random integer between 0 and 32767, deterministically seeded from the input values a and b. |
| `rng3Arg` | Returns a pseudo-random number between 0 and 1, deterministically seeded from the input values a, b, and c. |
| `rng3ArgInt16` | Returns a pseudo-random integer between 0 and 32767, deterministically seeded from the input values a, b, and c. |
| `round` | Rounds the first argument to the amount of decimal places specified by the second argument. |
| `roundDown` | Rounds the first argument down to the amount of decimal places specified by the second argument. |
| `roundUp` | Rounds the first argument up to the amount of decimal places specified by the second argument. |
| `sgn` | Returns the sign of a. |
| `square` | Square wave function, oscillating between -1 and 1. |
| `toBipolar` | Converts a numeric value to bipolar form. |
| `triangle` | Triangular wave function, oscillating between -1 and 1. |
| `xnor` | Returns 1 if a and b are both logically true or both logically false, otherwise returns 0. |
| `xor` | Returns 1 if exactly one of a or b is logically true, otherwise returns 0. |

#### `and`

```
Returns 1 if both a and b are logically true, otherwise returns 0.
A value is considered true when its absolute value is greater than epsilon.
Usage: and(a, b)
```

#### `constrain`

```
Constrains a value to lie between a minimum and maximum value.
Usage: constrain(value, min, max)
```

#### `eq`

```
Returns 1 if a is equal to b.
Equality is tested within a small epsilon to handle floating point imprecision.
Usage: eq(a, b)
```

#### `geq`

```
Returns 1 if a is greater than or equal to b.
Otherwise returns 0.
Usage: geq(a, b)
```

#### `gt`

```
Returns 1 if a is greater than b.
Otherwise returns 0.
Usage: gt(a, b)
```

#### `leq`

```
Returns 1 if a is less than or equal to b.
Otherwise returns 0.
Usage: leq(a, b)
```

#### `lt`

```
Returns 1 if a is less than b.
Otherwise returns 0.
Usage: lt(a, b)
```

#### `map`

```
Linearly maps a value from one range to another.
Usage: map(value, inMin, inMax, outMin, outMax)
```

#### `max`

```
Returns the greater of a and b.
Usage: max(a, b)
```

#### `min`

```
Returns the lesser of a and b.
Usage: min(a, b)
```

#### `nand`

```
Returns 1 if at least one of a or b is logically false (i.e. not both true), otherwise returns 0.
Uses epsilon to determine logical truthiness.
Usage: nand(a, b)
```

#### `neq`

```
Returns 1 if a is not equal to b.
Inequality is determined beyond a small epsilon.
Usage: neq(a, b)
```

#### `nor`

```
Returns 1 if both a and b are logically false, otherwise returns 0.
Values with absolute value <= epsilon are treated as false.
Usage: nor(a, b)
```

#### `not`

```
Returns 1 if a is logically false (close to zero), otherwise returns 0.
Values with absolute value <= epsilon are treated as false.
Usage: not(a)
```

#### `or`

```
Returns 1 if either a or b is logically true, otherwise returns 0.
A value is considered true when its absolute value is greater than epsilon.
Usage: or(a, b)
```

#### `rng2Arg`

```
Returns a pseudo-random number between 0 and 1, deterministically seeded from the input values a and b.
The same input values will always produce the same output, making it suitable for deterministic procedural generation.
Usage: rng2Arg(a, b)
```

#### `rng2ArgInt16`

```
Returns a pseudo-random integer between 0 and 32767, deterministically seeded from the input values a and b.
The same input values will always produce the same output, making it suitable for deterministic procedural generation.
Usage: rng2ArgInt16(a, b)
```

#### `rng3Arg`

```
Returns a pseudo-random number between 0 and 1, deterministically seeded from the input values a, b, and c.
The same input values will always produce the same output, making it suitable for deterministic procedural generation.
Usage: rng3Arg(a, b, c)
```

#### `rng3ArgInt16`

```
Returns a pseudo-random integer between 0 and 32767, deterministically seeded from the input values a, b, and c.
The same input values will always produce the same output, making it suitable for deterministic procedural generation.
Usage: rng3ArgInt16(a, b, c)
```

#### `round`

```
Rounds the first argument to the amount of decimal places specified by the second argument.
Usage: round(a, b)
```

#### `roundDown`

```
Rounds the first argument down to the amount of decimal places specified by the second argument.
Usage: roundDown(a, b)
```

#### `roundUp`

```
Rounds the first argument up to the amount of decimal places specified by the second argument.
Usage: roundUp(a, b)
```

#### `sgn`

```
Returns the sign of a.
Returns 1 if a is positive, -1 if a is negative, and 0 if a is zero.
Usage: sgn(a)
```

#### `square`

```
Square wave function, oscillating between -1 and 1.
1 at 0 degrees, -1 at 180 degrees.
Usage: square(x)
```

#### `toBipolar`

```
Converts a numeric value to bipolar form.
output is 1 or -1
Returns 1 if a is logically true (absolute value > epsilon), otherwise returns -1.
Usage: toBipolar(a)
```

#### `triangle`

```
Triangular wave function, oscillating between -1 and 1.
Starting at 0, rising.
Usage: triangle(x)
```

#### `xnor`

```
Returns 1 if a and b are both logically true or both logically false, otherwise returns 0.
Uses epsilon threshold to determine logical equality.
Usage: xnor(a, b)
```

#### `xor`

```
Returns 1 if exactly one of a or b is logically true, otherwise returns 0.
Uses epsilon threshold to determine logical truthiness.
Usage: xor(a, b)
```

