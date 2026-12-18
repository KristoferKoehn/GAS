# GAS Language Reference

This document describes the `.gas` language accepted by the GAS extension.

## Source and statements

- Source is a sequence of statements separated by **newlines** or **semicolons** (`;`).
- Empty statements and repeated semicolons are ignored (`;$x = 1;;`).
- A newline terminates a statement at the top level. It does **not** terminate a statement:
  - inside `(...)`, `[...]`, or function-call argument lists;
  - immediately after a binary operator;
  - immediately after the assignment operator (`=`) or a prefix unary operator.
- Two statements cannot appear on the same line without a separator. `$x = 1 2` is a syntax error.
- Comments start with `#` or `//` and run to the end of the line. Block comments are not supported.
- Variable names and function names are ASCII identifiers: `[A-Za-z_][A-Za-z0-9_]*`.

```gas
# A comment
$x = 10
$y = 2; $z = $x + $y  // another comment
$w = (
    $x
    + $y
)
```

## Values

| Type | Examples | Notes |
|---|---|---|
| Number | `14`, `2.5`, `.5`, `1.` | Literals are doubles. Callables and user variables may also produce ints; every numeric operation works across both and produces a double. |
| String | `"hello"` | Double quoted. Supports `\n`, `\r`, `\t`, `\\`, and `\"`. Cannot span lines. |
| Boolean | `true`, `false` | |
| Array | `[1, 2, 3]`, `[]` | Trailing commas are allowed. |
| Null | (no literal) | Produced by APIs and callables; an omitted value. |

Function calls may return any Godot `Variant` (for example, a dictionary or object). GAS-level operators only understand the types listed above unless stated otherwise.

## Variables

- `$name` reads a variable.
- A bare identifier not followed by `(` is also a variable name: `strength` and `$strength` name the same variable.
- Assignment targets may be written either way: `$x = 1` or `x = 1`.
- Assignments are expressions and return the assigned value. Assignment is right-associative.
- Undefined variables resolve to `GASInterpreterConfig.default_missing_symbol` (default `0`), or produce an `EVALUATION` error when `missing_symbol_is_error` is `true`.

## Operators and precedence

From lowest to highest precedence:

| Level | Operators | Associativity | Notes |
|---|---|---|---|
| 1 | `=` | Right | Target must be a variable. |
| 2 | `or`, `\|\|` | Left | Short-circuiting; returns boolean. |
| 3 | `and`, `&&` | Left | Short-circuiting; returns boolean. |
| 4 | `not`, `!` | Prefix | Operand precedence includes equality/comparison. |
| 5 | `==`, `!=` | Left | Any value types; see Equality. |
| 6 | `<`, `<=`, `>`, `>=` | Left | Both numbers or both strings. |
| 7 | `+`, `-` | Left | `+` also concatenates two strings or two arrays. |
| 8 | `*`, `/`, `%` | Left | Numbers only. `/` is always floating-point. `%` is floating remainder. |
| 9 | unary `+`, `-` | Prefix | Numbers only. |
| 10 | `^` | Right | Exponentiation; binds tighter than unary minus. |

Consequences:

- `-2 ^ 2` is `-(2 ^ 2)` = `-4`.
- `2 ^ 3 ^ 2` is `2 ^ (3 ^ 2)` = `512`.
- `1 or 0 and 0` is `1 or (0 and 0)` = `true`.
- `not 1 == 2` is `not (1 == 2)` = `true`.
- `$zero != 0 and 1 / $zero > 0` does not divide by zero when `$zero == 0`; the right side is not evaluated.

### Arithmetic

- `+ - * / % ^` require numeric operands except `+`, which can also concatenate two strings or two arrays.
- `/`, `%`: a zero divisor produces `DIVISION_BY_ZERO`.
- If an arithmetic result is not finite (NaN or infinity), evaluation fails with `EVALUATION`.
- Comparisons produce numbers represented as doubles. Integer-returning callables participate normally; `floor(5.5) / floor(2.5)` is `2.5`.

### Truthiness

`and`, `or`, and `not`/`!` use these rules:

| Value | Truthy? |
|---|---|
| `null` | No |
| `false` | No |
| `true` | Yes |
| Number | No when zero, including `0.0` |
| String | No when empty |
| Array / Dictionary | No when empty |
| Object / Callable | Yes |

### Equality

- Numbers compare numerically across int and float (`1 == 1.0` is `true`).
- Different types are unequal (`true == 1` is `false`, `"1" == 1` is `false`).
- Strings and booleans compare by value.
- Arrays and dictionaries compare deeply.
- Objects and callables compare by identity.

Ordering comparisons require both operands to be numbers or both to be strings. Other combinations produce an `EVALUATION` error.

## Function calls

```gas
$total = sum([1, 2, 3])
$hurt = clamp($hp - $damage, 0, $max_hp)
```

- A call is written `name(arg1, arg2, ...)`. Trailing commas are accepted.
- Arguments are evaluated left to right.
- Calls are resolved in the configured `function_mode`: explicit registrations and/or loaded libraries.
- An unresolved name can use the external fallback handler when enabled.
- Unknown functions produce `FUNCTION_NOT_FOUND`.
- When Godot exposes method metadata for a callable, argument count and obvious type mismatches are checked before invocation and reported as `INVALID_ARGUMENT`. The metadata is cached when the function is registered/loaded, so this check does not rescan method lists on every call. Callables without metadata (for example some lambdas or bound callables) are the caller's responsibility.
- Functions live outside GAS; there are no user-defined GAS functions.

## Arrays

- Array literals: `[1, 2, 3]`, `[]`.
- Arrays can contain any values.
- `+` concatenates two arrays into a new array.
- Built-in array operations are supplied by libraries (the bundled library provides `sum`, `average`, `count`).
- Indexing and iteration syntax are not part of GAS.

## Dice

- Dice syntax is `<count>d<sides>`, for example `2d6`, `1d20`, `d6()` via a library function.
- Count and sides are unsigned integers. Sides must be greater than zero; otherwise evaluation fails with `EVALUATION`.
- A dice expression yields a number and draws from the interpreter's `RandomNumberGenerator`.
- Seed `config.rng.seed` before creating the interpreter for reproducible rolls. Libraries that expose an `rng` property share the same generator.
- `GASInterpreterConfig.max_dice_count` limits the total number of dice rolled by one evaluation (default 1000). Exceeding it produces an `EVALUATION` error.

## Comments and separators in practice

```gas
[10]
$damage = $strength + 2d6  # line comment
$damage = max(0, $damage)   // C-style line comment

[20] $damage = $damage * 0.5
```

## Errors and evaluation rules

- Lexical and syntax errors fail the whole enqueue operation. No partial AST is queued.
- Evaluation fails at the first failing statement of a queued expression. Earlier statements in that expression may already have changed variables; the failed statement itself does not assign.
- Remaining queued expressions are still evaluated so multiple diagnostics can be collected, but `GASResult.value` is `null` whenever the result is not `ok`.
- Error fields:
  - `code`: `LEXICAL`, `PARSE`, `EVALUATION`, `IO`, `FUNCTION_NOT_FOUND`, `DIVISION_BY_ZERO`, or `INVALID_ARGUMENT`.
  - `message`: human-readable description.
  - `line` / `column`: 1-based location within the enqueued source or block.
  - `source`: the exact source text (or block text) that failed.
  - `file`: the originating file path for file-loaded blocks; empty for direct enqueue.
- Parse diagnostics may include more than one error. Runtime evaluation reports one error per failed queued expression.

## Limits

- `GASInterpreterConfig.max_expression_depth` (default 256, range 1-4096) limits both recursive parsing depth and the depth of the AST. Long flat expressions that build a deep AST are rejected as well as deeply nested parentheses.
- `GASInterpreterConfig.max_dice_count` (default 1000) limits total dice rolled by one evaluation.

## Priority blocks

`.gas` files support ordered blocks. A block marker is recognized only when it is the first non-space/tab content on a line:

```gas
[10]
$damage = $strength + 2d6

[20] $damage = max(0, $damage - $resistance)
```

- `[N]` contains one or more digits. No sign or interior whitespace is accepted.
- Everything after the marker on the same line belongs to that block.
- Markers inside comments or string literals are not markers:
  - `# [20]` is a comment.
  - `$label = "[20]"` is a string literal.
- Text before the first marker is a **priority-0 prelude block**, not discarded.
- A file with no markers is one priority-0 block.
- Empty and comment-only blocks are ignored.
- Lower priority numbers execute first. Entries with equal priority execute in the order they were enqueued.
- `enqueue_blocks(source, base_priority)` and `enqueue_file(path, base_priority)` add `base_priority` to each block's priority. Base priorities may be negative, which is the only way to obtain a negative effective priority.
- If any block fails to parse, the entire `enqueue_blocks`/`enqueue_file` call enqueues nothing (atomic behavior).

## Example

```gas
# Attacker formula block
[10]
$physical = $strength + 2d6
$fire = $wisdom * 2

# Defender block
[20]
$physical = $physical * 0.85
$fire = $fire * (1 - $fire_resistance)

# Calculator
[30]
$total = max(0, $physical - $resistance) + $fire
```
