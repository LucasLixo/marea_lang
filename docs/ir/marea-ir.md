# Marea ir stage

## Contract

The `ir` stage lowers the typed tree of the `sema` stage into one IR tree. It reads a
`MAREA_SemaTypedNode` tree (from `MAREA_SemaBuildTypedAst`) and writes a tree of `MAREA_IrNode`
rooted at `MAREA_IR_KIND_MODULE`, plus diagnostics for the constructs it cannot lower yet. It has no
global state, never prints and never reads the disk: the caller gives it an arena (which owns the
whole tree) and a diagnostic sink. It is a pure lowering pass: one call per compilation unit, no
linking between modules. The stage links only `marea::sema` (and through it the earlier stages).
The CMake target is `Marea-Ir` (alias `marea::ir`), built when `MAREA_OPTION_TARGET_IR` is on. The
option is on by default and depends on `MAREA_OPTION_TARGET_SEMA`.

## Use

```c
MAREA_IrContext *ir;
const MAREA_IrNode *module;
const MAREA_SemaTypedNode *typed;

MAREA_SemaCheckCompilationUnit(sema, unit);               /* must report zero errors first */
MAREA_SemaBuildTypedAst(sema, unit, &typed);
MAREA_IrContextCreate(arena, sink, &ir);
MAREA_IrLowerCompilationUnit(ir, typed, &module);
```

The module also carries the layout table of its structures and enums (see Layout table):

```c
const MAREA_IrLayout *layout;
MAREA_Uinteger64 size;

MAREA_IrModuleFindLayout(module, "Point", 5, &layout);
MAREA_IrLayoutGetSize(layout, &size);                      /* ERROR_UNDECIDED when sema did not measure it */
```

`MAREA_IrLowerCompilationUnit` returns `MAREA_IR_EXCEPT_ERROR_NULL_POINTER` for a null argument,
`MAREA_IR_EXCEPT_ERROR_BAD_ROOT` for a typed root whose AST node is not a `COMPILATION_UNIT`, and
`MAREA_IR_EXCEPT_ERROR_OUT_OF_MEMORY` when the arena cannot grow. A construct that cannot be lowered is not an error code: it is a
diagnostic in the sink, and the call still returns `MAREA_IR_EXCEPT_SUCCESS`. Every ir diagnostic is
an error, and only three codes exist, 4004, 4005 and 4006 (4001 to 4003 are retired, see Diagnostics). The tree stays
valid for the lifetime of the arena.

## Node model

There is one opaque type, `MAREA_IrNode`, for every kind. A node holds a kind, a source position,
an optional text, an optional operator (`MAREA_TokenKind`), a flags word, an optional type name, an optional
resolved type and an ordered list of children. The accessors mirror `MAREAAst.h`:

| Accessor | Result |
|---|---|
| `MAREA_IrNodeGetKind` | The kind. Null returns `MAREA_IR_KIND_COUNT`. |
| `MAREA_IrNodeGetPosition` | The position, by value. Null returns a zeroed position. |
| `MAREA_IrNodeGetText`, `MAREA_IrNodeGetTextLength` | The text, not NUL terminated. Null or none gives null and 0. |
| `MAREA_IrNodeGetOperator` | The operator, or `MAREA_TOKEN_KIND_ERROR` when none. |
| `MAREA_IrNodeGetFlags` | The flags word. Null returns 0. |
| `MAREA_IrNodeGetChildCount`, `MAREA_IrNodeGetChildAt` | The children. An index out of range returns `MAREA_IR_NODE_EXCEPT_ERROR_OUT_OF_RANGE`. |
| `MAREA_IrNodeGetTypeName`, `MAREA_IrNodeGetTypeNameLength` | The type name, not NUL terminated. Null or none gives null and 0. |
| `MAREA_IrNodeGetResolvedType`, `MAREA_IrNodeGetResolvedTypeLength` | The full resolved type, not NUL terminated. Null or none gives null and 0. |
| `MAREA_IrNodeIsExternalCall` | True for a `CALL_EXPRESSION` of a name that the host or a library registered. Null returns false. |

`MAREA_IrKindGetName` returns the stable upper-case kind name, or `UNKNOWN` for a value out of range.

**External calls.** A `CALL_EXPRESSION` keeps the answer of `MAREA_SemaTypedNodeIsExternalCall` (see the sema doc,
"External calls"): its callee names a member of a namespace that a resolver answers `EXTERNAL`, so the host or a
library registered the name. The IR has no import or require node, so a backend cannot tell such a call from a call
into another unit, through `Self` or through a local type alias in any other way. The other calls (a built-in or a
static call on a written type, see Type operands) are never external.

The type name is the head of the written type and stays as it was: `array` for `array<sinteger32,4>`. The resolved
type is the full canonical text that `MAREA_SemaTypedNodeGetResolvedType` gives (see the sema doc, "Resolved type"),
with its type arguments (`array<sinteger32,4>`), so a later stage never has to guess a width or a kind. It is a copy in
the arena of the ir context, made at node creation. Two groups of node carry it: every expression node that comes
from the source (`IDENTIFIER`, the five literals, `BINARY_EXPRESSION`, `UNARY_EXPRESSION`, `MEMBER_ACCESS`,
`INDEX_ACCESS`, `CALL_EXPRESSION` or the `CONSTRUCT_CALL` it became, `LITERAL_VALUE`) and every `PARAMETER`,
`LOCAL_DECLARATION`, `FIELD_DECLARATION`, `VARIANT_FIELD`, `CONSTANT_DECLARATION` and `FUNCTION_DECLARATION` with a
written type. A name that only qualifies a member (`Planet` in `Planet.Earth`) has none and is not a gap. The nodes
that the ir invents carry one too: the hidden locals
`$lastN` (the type of the last bound), `$switchN` (the type of the scrutinee) and `$returnN` (the type of the returned
value) have the type they hold, and every `IDENTIFIER` that reads one shares it; the loop variable of a for-range loop
has the type sema gave its name (else the type of the first value), and the step literal `1` its type; a
`FOR_EACH_STATEMENT` has the type sema gave its value name, and its key the type sema gave it (see For-each
lowering); the tests the desugaring builds (`<=`, `==` and `or`) are `boolean`. The `ASSIGNMENT` of the step and every `DESTROY_CALL` stay
untyped: they are statements, not values.

Some expressions stay untyped on purpose, because sema leaves them untyped (the closed list in the sema doc, "Gaps").
They stay in the tree with no resolved type and raise nothing: an `IDENTIFIER` (a loop name, a function or built-in
name), the callee of a call, a `CALL_EXPRESSION` whose callee has no type (a call of an `EXTERNAL` function with no
signature), an operation with an untyped operand, and a `spawn` of a call typed `void`. Any other expression that has
no type raises 4006 (see Diagnostics).

A node never owns its text or type name: both point into the source buffer of the lexer, so that
buffer must outlive the tree. The one exception is the name of an `implementation` member, which is
joined as `Type.name` and copied into the arena.

Flags reuse the AST flag bits. `MAREA_AST_FLAG_MUTABLE` is kept on a `PARAMETER`, on a `PARTITION_STATEMENT`,
on a `FOR_EACH_STATEMENT` and on the hidden loop variable of a for-range loop. A
node made by the named-node path (declarations, fields, parameters, locals) drops every flag but `MUTABLE`.
A `PARAMETER` no longer carries `MUTABLE` on its own raw AST node (the retired `mutable`/`reference`
parameter keywords used to set it there); it is set on the `PARAMETER` IR node instead from the
ownership mode sema already computed for it (`MAREA_SemaTypedNodeGetOwnershipMode`), which is
`MUTABLE_BORROW` exactly when the parameter's effective `semantics` attribute is
`reference_mutable` written on the parameter; a parameter with no attribute is a read-only borrow and leaves the flag clear. The other modes
(`VALUE`, `BORROW`) both leave the flag clear, so the ir does not tell a by-value parameter from a read-only borrow:
a backend reads that from the type, and there is no other flag for it (see Gaps).

The type name is the head name of the written type, with no type arguments (`array<sinteger32>` gives
`array`; a dotted name is kept whole). A `FUNCTION_TYPE` gives none. It is set on: `CONSTANT_DECLARATION`,
`FIELD_DECLARATION`, `VARIANT_FIELD`, `PARAMETER`, `LOCAL_DECLARATION` and `FUNCTION_DECLARATION`
(its return type), read from the AST type child; on a struct `LITERAL_VALUE`, from its type child;
and on a non-generic `CALL_EXPRESSION`, from the type name the typed tree carries for the call result,
when it has one. A `CALL_EXPRESSION` of a built-in or of a static call on a written type (see Type operands)
follows the same rule, and a `TYPE_NAME` or a `BUILTIN_NAME` has no type name: it holds its name as text.
The loop variable and `$lastN` of a for-range loop, a `FOR_EACH_STATEMENT` (its value) and the key of a for-each loop
have no written type, so their type name is the head of their resolved type, the text before the first type
argument (see For-range desugaring and For-each lowering); a function type has none. The other hidden locals
(`$switchN`, `$returnN`) keep no type name.
The head name is all the type name keeps, by design. The type arguments and a function type are not lost on a
declaration: the same node carries the full type as its resolved type (`array<sinteger32,4>`,
`function(sinteger32):sinteger32`), read from sema, and the text dump prints it as `resolved=` next to `type=`. A
function type, written or reached by an alias, has a resolved type and no type name. A declaration that has a type
name always has a resolved type that starts with it, and every parameter, local, field, variant field and constant has one (a test checks
all 23 examples); where sema gives no type, the ir leaves the node with none and never guesses one. A function with
no result type has neither.
An `ENUM_DECLARATION` also carries a type name, its tag type: the written tag when the source wrote one
(`enum Name : uinteger8 ... end` gives `uinteger8`), or the literal `sinteger32` when it wrote none, the
default the language spec sets for a tag with no written type.

## Local names

The IR names a local by text and holds no scope table, so no two locals that are in scope together share a name. A
declaration that hides a local of the same name, which sema allows in a nested block, gets the name
`$shadowN_name`: `N` counts the renamed declarations of the function from zero, in source order, and the dollar sign
cannot start a source identifier. This holds for a `LOCAL_DECLARATION`, for the loop variable of a for-range loop,
for the names of a `for each`, `with` or `partition` statement, and for every read of them, also in a `DESTROY_CALL`.
So a destroy or a `move` always names the local it means. A declaration that hides nothing keeps its source name,
also when a sibling block declares the same one.

## Kinds and what is erased

The kind set keeps the name and the child layout of the AST kind it comes from, except `MODULE` (the
root, which holds the namespace of the unit as its text), `UNREACHABLE_STATEMENT`, `TYPE_NAME` and `BUILTIN_NAME`, `BACKEND_ATTRIBUTE`, `MACRO_CALL`, and the name of `PARTITION_STATEMENT`, `WITH_STATEMENT`
and `FOR_EACH_STATEMENT`, which is the text of the node (see Fork-join lowering, For-each lowering and Type
operands). The kinds are: `MODULE`, `CONSTANT_DECLARATION`,
`STRUCTURE_DECLARATION`, `FIELD_DECLARATION`, `ENUM_DECLARATION`, `VARIANT_DECLARATION`,
`VARIANT_FIELD`, `FUNCTION_DECLARATION`, `PARAMETER_LIST`, `PARAMETER`, `BLOCK`, `LOCAL_DECLARATION`,
`ASSIGNMENT`, `EXPRESSION_STATEMENT`, `IF_STATEMENT`, `ELSEIF_CLAUSE`, `ELSE_CLAUSE`,
`WHILE_STATEMENT`, `RETURN_STATEMENT`, `BREAK_STATEMENT`, `CONTINUE_STATEMENT`, `SCOPE_BLOCK`,
`IDENTIFIER`, `INTEGER_LITERAL`, `FLOAT_LITERAL`, `STRING_LITERAL`, `BOOLEAN_LITERAL`,
`BINARY_EXPRESSION`, `UNARY_EXPRESSION`, `MEMBER_ACCESS`, `INDEX_ACCESS`, `CALL_EXPRESSION`,
`ARGUMENT_LIST`, `LITERAL_VALUE`, `FIELD_ENTRY`, `INDEX_ENTRY`, `VALUE_ENTRY`, `QUALIFIED_NAME`,
`UNREACHABLE_STATEMENT`, `FORK_JOIN_BLOCK`, `PARTITION_STATEMENT`, `WITH_STATEMENT`, `FOR_EACH_STATEMENT`,
`TYPE_NAME`, `BUILTIN_NAME`, `CHARACTER_LITERAL` (the text is the literal as written, with its single quotes; a
`STRING_LITERAL` also keeps its double quotes and its escapes as written, and a backend decodes them into the bytes of
the slice, see Layout table),
`CONSTRUCT_CALL` and `DESTROY_CALL` (see Construct and destroy lowering). The kinds from `UNREACHABLE_STATEMENT` on come
after every older kind, so no value of an older kind moved. One value is retired: the one right after `CHARACTER_LITERAL`, which was `ZERO_VALUE`
(see Zero-default creation). It is not an enumerator any more, and no value moved to fill it: `CONSTRUCT_CALL` is
declared as `MAREA_IR_KIND_CHARACTER_LITERAL + 2`, `DESTROY_CALL` follows it, and `MAREA_IR_KIND_COUNT` is unchanged.
`MAREA_IrKindGetName` gives `UNKNOWN` for the retired value, as for a value out of range, so a loop over the values
below `MAREA_IR_KIND_COUNT` meets one value that names no kind.

The module keeps its declarations in source order. The typing is erased before the IR, so these make
no node:

- `namespace`, `import`, file attributes, attributes, type aliases and `contract` declarations. Their aliases are
  lowered into the names that remain (see Aliases).
- Type nodes (`NAMED_TYPE`, `FUNCTION_TYPE`) and `TYPE_ARGUMENTS`. Only the type name above survives, with one
  exception: a type that is the operand of a call keeps its name and its type arguments as a `TYPE_NAME` (see Type
  operands).
- Parenthesized expressions: the inner expression is lowered in place.
- `unsafe` blocks: the plain `BLOCK` inside is lowered.
- Nodes that the parser could not build (`ERROR_NODE`).

Other shapes:

- An `opaque` declaration becomes a `STRUCTURE_DECLARATION` with zero fields.
- An `implementation` makes no node. Its functions and constants become module-level nodes named
  `Type.name` (the type name written after `implementation`), in the module where the block stands.
- A `do ... end` scope stays a `SCOPE_BLOCK` with a `BLOCK` child.
- A `FIELD_ENTRY` of a literal is named after its field and holds the lowered value as its only child.
- `unreachable!()` as a statement becomes `UNREACHABLE_STATEMENT`.
- A constant, variant field or local with an initializer holds the lowered expression as its only child. A
  `CONSTANT_DECLARATION`, a `VARIANT_FIELD` and a `LOCAL_DECLARATION` with no initializer keep the no-child shape.
  Sema rejects a local with no initializer (3065), so the ir sees that shape only from an AST sema refused, and it
  adds no value for it (see Zero-default creation).
- A `PARAMETER` with a default value holds the lowered default as its only child, the same shape a
  constant or a variant field uses for its own initializer. A `PARAMETER` with no default keeps the no-child
  shape: it is a required argument, not a zero (see Zero-default creation).
- A `CALL_EXPRESSION` whose callee is the bare name of a function of the same unit fills every
  parameter the call omitted: the `ARGUMENT_LIST` holds the lowered written arguments first, then, for
  each trailing parameter the call did not supply, the lowered default read fresh from that parameter in
  the callee's own typed parameter list. The default is lowered in the scope of the callee: a name of the caller
  hides nothing in it, and `Self` there finds the implementation of the callee. The lowered default writes that type
  by its name wherever the source wrote `Self` (the receiver of a static call, a construct call, a literal and a
  resolved type), so a caller never holds a `Self`. The `PARAMETER` of the declaration keeps `Self`, as the code of
  its implementation does. The ir materializes every default, so a backend never looks at
  the callee's declaration to find one (see Gaps for what callee shape this does not cover). A parameter
  or a local of the enclosing function that hides the module name (`MAREA_IrFunctionDeclares`, the same
  check an import alias uses) is never matched to the module function, so a call of the local fills
  nothing.
- A call through a member access fills the same way when the function is declared in an `implementation` block of
  the same unit. The ir finds it by the name of the receiver type and the name of the member, with no scope and no
  link to another unit:
  - `Type.name(...)`, where the receiver is a structure or enum name that sema marks as a qualifier
    (`MAREA_SemaTypedNodeIsQualifier`): a static call. Every parameter is a written argument or a default, so
    `Vector2.make(1.0)` fills the defaults after the first parameter. `Vector2.scale(v)`, which writes `self`
    itself, fills the ones after `self`.
  - `value.name(...)`, where the resolved type of the receiver (`MAREA_SemaTypedNodeGetResolvedType`) is a plain
    name with no type argument: a method call. The function must have `self` as its first parameter, which the
    receiver supplies, so the written arguments start at the second parameter. A function with no `self` called
    through a value, a callback field of a function type, and a receiver with no resolved type fill nothing.
  - A block `implementation` with generic parameters is never matched, and neither is a receiver type that
    carries type arguments (the ir lowers none of their functions, see Diagnostics 4004).

## Zero-default creation

The language spec's zero-default rule (decided 2026-11-22: no value or field is left unset at creation) covers six
creation paths in all: a literal with an omitted field, a `local` with no initializer, `Type(args)` before
`construct`, `array<T, N>` elements, `owned<T>` storage and a `convert` result that exposes padding. The ir lowers
none of them to a zero node, and it has no such kind. It had one, `ZERO_VALUE`, for the first two. It is removed
(the value it held is retired, see Kinds and what is erased): sema now rejects both paths, so no accepted program
reaches them.

- **A `local` with no initializer** is rejected by sema (`LOCAL_WITHOUT_INITIAL_VALUE`, 3065).
- **A struct literal that omits a field** is rejected by sema (`MISSING_FIELD`, 3077, for `Point{ x = 1 }` and
  `Point{}`, reported at the first missing field). `MAREA_SemaBuildTypedAst`, the only input of the ir, refuses a
  tree with a sema error (`ERROR_NOT_CHECKED`), so the ir never sees such a literal, and a `LITERAL_VALUE` holds
  exactly the `FIELD_ENTRY` items the source wrote. A test checks it.
- The rule stops there. A `PARAMETER` with no default, a `CONSTANT_DECLARATION` (the grammar always requires its
  initializer), a `VARIANT_FIELD` with no written value and a `LOCAL_DECLARATION` with no initializer (sema rejects
  it) all keep their own no-child shape: a missing parameter default is a required argument, and a missing variant
  field default is a required argument of the variant, neither one a zero.
- **The other four paths are a gap**, recorded in Gaps: `Type(args)` before `construct`, `array<T, N>` elements,
  `owned<T>` storage and a `convert` result that exposes padding. They need `cgen` or `vm` to exist first, and a
  backend zero-fills them from the type. `cgen` is expected to emit `= {0}` for a type of constant size, or a
  `memset` otherwise; the `vm` is expected to zero the slot on allocation. A parity test is expected to read the
  zeroed value on both backends and expect 0. None of this exists yet: the ir places no marker for it, and a
  `CONSTRUCT_CALL` or a `LOCAL_DECLARATION` carries the type name and the resolved type a backend sizes the zero
  from.

## Construct and destroy lowering

The language spec makes construction and destruction automatic. The ir makes both explicit, so a backend never
looks for a `construct` or a `destroy` by itself. Two kinds, appended after the retired value that `ZERO_VALUE` held, carry them. A new kind,
not a flag on `CALL_EXPRESSION`, because a flag would print in the dump as a raw bit mask.

- **`CONSTRUCT_CALL`** is `Type(args)` and, when the type has a `construct`, `Type{...}`. Its type name is the written name of the structure or enum that is
  constructed. Its one child is an `ARGUMENT_LIST`: the written arguments first, then the lowered default of each
  trailing parameter the call omitted, read from the parameter list of the type's own `construct` operator, the way
  an ordinary call fills its defaults. A type with no `construct` gets an empty `ARGUMENT_LIST`. The ir finds the
  structure or enum by name among the declarations of the same unit; a `Type(args)` of a type it cannot find there
  stays an ordinary `CALL_EXPRESSION` (see Gaps). The ir does not place a zero fill in front of the call: the
  language spec zeroes the value before `construct` runs, and that stays the backend's job, read from the type name
  (see Zero-default creation). A local or a parameter
  of the enclosing function that hides the type name stops the match, as for an ordinary call. `Point(1)` with
  `construct(x: sinteger32 = 0, y: sinteger32 = 0)` lowers to `(CONSTRUCT_CALL :Point (ARGUMENT_LIST (INTEGER_LITERAL 1)
  (INTEGER_LITERAL 0)))`.

  `Type{...}` sets the fields (named, in order, or none) and then runs `construct` with its defaults. A literal of a
  non-generic structure of the same unit that has a `construct` operator lowers to a `CONSTRUCT_CALL` with two
  children: the `ARGUMENT_LIST` of the defaults of `construct` (no argument is written, so every parameter is
  filled), then the `LITERAL_VALUE` itself, unchanged (sema requires every field to be named), as the initial value the
  backend runs `construct` on once the fields are set. `Point{ x = 1, y = 2 }` with
  `construct(x: sinteger32 = 7, y: sinteger32 = 8)` lowers to `(CONSTRUCT_CALL :Point (ARGUMENT_LIST (INTEGER_LITERAL
  7) (INTEGER_LITERAL 8)) (LITERAL_VALUE :Point (FIELD_ENTRY x (INTEGER_LITERAL 1)) (FIELD_ENTRY y (INTEGER_LITERAL 2))))`.
  A literal of a type with no `construct`, or of a type the unit does not declare, stays a plain `LITERAL_VALUE`. So
  the optional second child is the only difference between the two shapes: `Type(args)` has one child and the
  backend zero-fills; `Type{...}` has two and the fields come from the literal.
- **`DESTROY_CALL`** is the cleanup of one local. Its text is the qualified destroy function (`Box.drop`), and its
  one child is an `IDENTIFIER` that names the local, for a backend to bind as the receiver. The node has no other
  argument and no result, because sema rejects a `destroy` that takes a parameter or returns a value
  (`LIFECYCLE_OPERATOR_BAD_SHAPE`, 3029) and a direct call of `construct` or `destroy`
  (`LIFECYCLE_OPERATOR_CALLED_DIRECTLY`, 3027). The ir does not check either again, so these two kinds are the only
  place where a lifecycle function is called.

A local is destructible when the type name it was declared with is the type of an `implementation` that holds a
function with `#[operator = "destroy"]`. Every `BLOCK` that declares such a local directly (a function body, a
loop body, a branch, an `if`, a `do ... end` scope) gets the destroys of its own locals, and only of its own:

- **Order.** Reverse declaration order: the local declared last is destroyed first. A nested block destroys its own
  locals before the block that holds it does.
- **Fall through.** The destroys are appended at the end of the block, unless the block already ends in a `return`,
  `break` or `continue` (a jump leaves them in front of the jump instead). A loop body therefore destroys its
  locals once per iteration.
- **Early exit.** A `return`, `break` or `continue` that leaves the block is replaced by `BLOCK(destroy..., jump)`.
  Only the locals declared before that statement are destroyed: a jump in front of a local gets no destroy for it. The
  exit gets a fresh `DESTROY_CALL` set (a node is never shared between two places). A `return` leaves every
  enclosing block, so it also leaves the inner blocks of a nested loop; a `break` or `continue` is wrapped only up to
  the nearest `WHILE_STATEMENT` or `FOR_EACH_STATEMENT`, which it targets, so it never destroys a local of a block
  outside its own loop. The inner block wraps first, so the destroys of the inner locals run before those of the
  outer ones. For a for-range `continue` the destroys stand in front of the step.
- **Value of a return.** A `return` with a value is wrapped as `BLOCK(LOCAL_DECLARATION $return (value), destroy...,
  RETURN_STATEMENT(IDENTIFIER $return0))`, so the value is read before any destroy runs and `return b.size;` never
  reads a destroyed `b`. The hidden local is named `$return` and its number in the function (`$return0`, `$return1`, in
  the order the values are hoisted, the count starting again at zero in each function), so two hoisted values never
  share a name. It has no type name and no flag, like `$switchN`, and its resolved type
  is the resolved type of the value it holds. A `return` through two destructible scopes hoists once: the outer wrap
  sees the value `IDENTIFIER $returnN` and does not declare it again, so the outer destroys stand between the inner
  destroys and the `return`. A `return` with no value, a `break` and a `continue` are wrapped as before, with no
  hidden local.
- **Moved-from locals.** A local that `move x` names anywhere in its own block is never destroyed at any exit of that
  block. The check is syntactic: the language has no lifetime analysis, so a move on one branch still skips the
  destroy on every branch (see Gaps).

```
local a: Box = Box(); local b: Box = Box();
(BLOCK (LOCAL_DECLARATION a :Box (CONSTRUCT_CALL :Box (ARGUMENT_LIST)))
       (LOCAL_DECLARATION b :Box (CONSTRUCT_CALL :Box (ARGUMENT_LIST)))
       (DESTROY_CALL Box.drop (IDENTIFIER b)) (DESTROY_CALL Box.drop (IDENTIFIER a)))
```

```
local a: Box = Box(); return a.x;
(BLOCK (LOCAL_DECLARATION a :Box (CONSTRUCT_CALL :Box (ARGUMENT_LIST)))
       (BLOCK (LOCAL_DECLARATION $return0 (MEMBER_ACCESS (IDENTIFIER a) (IDENTIFIER x)))
              (DESTROY_CALL Box.drop (IDENTIFIER a)) (RETURN_STATEMENT (IDENTIFIER $return0))))
```

**Arrays.** A local whose type is an inline run (a type with two arguments whose last one is a literal count) of a type
with a destroy operator is destroyed too: its `DESTROY_CALL` names the operator of the innermost element and the local,
and a backend calls it once for each element. The ir writes no destroy for a vector or for the elements in it: a
backend destroys them, and finds the operator of an element by `MAREA_IrNodeIsDestroyOperator`.

## For-range desugaring

`for name in first .. last do body end` has no IR kind of its own. It lowers to:

```
BLOCK
  LOCAL_DECLARATION "name" (flags MUTABLE)   -- child: first
  LOCAL_DECLARATION "$last0"                 -- child: last
  WHILE_STATEMENT
    BINARY_EXPRESSION op=LESS_EQUAL          -- children: IDENTIFIER name, IDENTIFIER "$last0"
    BLOCK                                    -- the lowered body, then the step
      ...
      IF_STATEMENT                           -- the step, part 1: leave at the last value
        BINARY_EXPRESSION op=EQUAL_EQUAL     -- children: IDENTIFIER name, IDENTIFIER "$last0"
        BLOCK
          BREAK_STATEMENT
      ASSIGNMENT op=PLUS_EQUAL               -- the step, part 2: children IDENTIFIER name, INTEGER_LITERAL "1"
```

The bound is inclusive (`<=`), because the grammar says a range includes both ends. The loop variable and
`$last0` carry a type name and a resolved type, as a local of the source does: `$last0` the type of `last`, the
variable the type sema gave its name (else the type of `first`). The resolved type is read with
`MAREA_SemaTypedNodeGetResolvedType` on child 0 of the typed `FOR_RANGE_STATEMENT` (the counter; the bounds are
children 1 and 2), and the type name is its head, the text before the first type argument, so a bound of type
`uinteger8` gives `type=uinteger8 resolved=uinteger8`. Each read of the two, the step literal `1` and the two tests
are typed too (the reads and the literal have a resolved type only, the tests are `boolean`). When sema gives the
counter no type, the variable takes the type of `first`, and a bound with no type leaves its local with neither,
never a guess. The `last` expression is lowered once, into `$last0`, which is set
before the loop; the loop never evaluates it again. The name `$last0` cannot be a source identifier,
so it never clashes with a user name. The hidden local carries no flag.

The name is `$last` and the number of the loop in its function, counted in source order from zero, the outer loop
before the loops in its body (`$last0`, `$last1`, ...). So two for-range loops of one function never share the
name of their hidden bound, whether one stands in the other or they follow each other, and a backend that keys the
locals of a function by name alone keeps them apart. The count starts again at zero in each function, so a function
lowers the same wherever it stands in the unit. The step of a loop, also the one a `continue` gets, reads the bound of
its own loop. The hidden locals of a `switch` (`$switchN`) and of a hoisted return value (`$returnN`) are numbered the
same way, one counter for each kind in each function, so no two of one function share a name.

The step leaves the loop at the last value before it adds one. So the increment never runs past `last`,
and a loop whose `last` is the maximum of its integer type still ends. A range with `first` greater
than `last` runs zero times, because the condition fails at once.

A `continue` that targets the loop would skip the step at the end of the body. So each such
`continue` becomes `BLOCK(step, CONTINUE_STATEMENT)`, where the step is the same `IF_STATEMENT` and
`ASSIGNMENT` pair. A `continue` inside a nested `while`, `FOR_EACH_STATEMENT` or for-range loop targets that
loop and stays as it is (the nested for-range loop adds its own step and its own `$lastN`).

## Switch desugaring

`switch value case a then A case b, c then B default then C end` has no IR kind of its own. It lowers to:

```
BLOCK
  LOCAL_DECLARATION "$switchN"               -- child: value
  IF_STATEMENT                               -- the first case
    BINARY_EXPRESSION op=EQUAL_EQUAL         -- children: IDENTIFIER "$switchN", the lowered a
    BLOCK                                    -- the lowered A
    ELSEIF_CLAUSE                            -- each case after the first
      BINARY_EXPRESSION op=KEYWORD_OR        -- two values: the two tests joined, grouped to the left
        BINARY_EXPRESSION op=EQUAL_EQUAL     -- IDENTIFIER "$switchN", the lowered b
        BINARY_EXPRESSION op=EQUAL_EQUAL     -- IDENTIFIER "$switchN", the lowered c
      BLOCK                                  -- the lowered B
    ELSE_CLAUSE                              -- the default arm
      BLOCK                                  -- the lowered C
```

The scrutinee is lowered once, into `$switchN`, which is set before the first test; no case evaluates it
again. N is the number of the switch in its function, the outer one first (`$switch0`, then the switch of an arm
`$switch1`), and it starts again at zero in each function. The name cannot be a source identifier, so it never
clashes with a user name, and the
hidden local has no type name and no flag, but its resolved type is that of the scrutinee, shared by every read of
it; each case test is `boolean`. An arm does not fall through, so an if chain is exact. The
tests run in source order and the first one that holds runs its block.

- A `default` arm is the `ELSE_CLAUSE`, wherever it stands among the arms. A `switch` with a `default` and
  no `case` has no test: the lowered `default` block follows the hidden local. A `switch` with no arm keeps
  only the hidden local, so its scrutinee is still evaluated.
- **A `switch` with no `default` (decided).** The missing else is explicit only when the `switch` is proven
  exhaustive, that is, over an enum (a type alias of the enum counts, as sema sees through it). It ends with an
  `ELSE_CLAUSE` that holds a `BLOCK` with one `UNREACHABLE_STATEMENT`, the node that `unreachable!()` lowers to.
  Sema reports `NON_EXHAUSTIVE_SWITCH` for such a `switch` that misses a variant, so a unit that reached the IR
  covers them all, and the IR does not count the variants again. A backend that checks that every path of a
  function with a result type returns reads the chain like any `if`: each arm must end the path, and the
  `UNREACHABLE_STATEMENT` ends the else, as `unreachable!()` ends a path in sema. A `switch` over any other type
  (an integer, a `boolean`, a type of an `EXTERNAL` library that sema does not know) with no `default` has no
  `ELSE_CLAUSE`: it can fall through when no case matches. Sema does not take an integer or `boolean` switch for an
  ending path (it accepts only a `default` or an enum; for a scrutinee of a type it does not know it gives the
  benefit of the doubt, which is no proof). An explicit `UNREACHABLE_STATEMENT` there would turn a legal
  fall-through into a trap, and would let a check of the returns pass where sema's rule fails. The absence of the
  else is the explicit form of that path, and a backend reads it as a path that continues after the `switch`.
- The scrutinee and each case value are lowered like any expression, so a case value that is an enum
  variant stays a `MEMBER_ACCESS`. The synthetic nodes take only a position from the source: the comparison
  is positioned at its case value, the `IF_STATEMENT` or `ELSEIF_CLAUSE` at its arm.
- A `break` or `continue` in an arm targets the enclosing loop, as it does in an `if`. A `continue` that
  targets a for-range loop still gets the step in front of it, also inside an arm. A nested `switch` has its
  own `BLOCK` and its own `$switchN`, so two never mix.
- A gap inside the scrutinee, a case value or an arm drops the declaration whole, as everywhere else.

## For-each lowering

`for each key, value in collection do body end` keeps its shape in the IR, in one kind, `FOR_EACH_STATEMENT`. The
key is optional. It lowers to:

```
FOR_EACH_STATEMENT "value" (flags MUTABLE)   -- the text is the name of the value variable
  IDENTIFIER "key"                           -- only with two names, always the first child
  <collection>                               -- the lowered collection expression
  BLOCK                                      -- the lowered body, always the last child
```

A loop with one name has two children and a loop with two names has three, so a backend reads the body as the
last child, the collection as the one before it and the key as an optional first child. The one name of a loop
with one name is the value. With two names the first is the key and the second is the value.

- The node says that every element of the collection is visited once, in the order the collection defines. How
  a backend walks it, and what the key is (a position for an array or a slice, a key for a table), follows the
  type of the collection, which the backend knows and the IR does not name. So the IR holds no hidden local, no
  hidden call and no step.
- The collection is evaluated once, by the node, before the first pass. It is a borrow in the language, not a
  copy, and so is the value variable.
- The flag `MUTABLE` is kept on the node when the source wrote `mutable`: the body then has write access to
  each element. It is the one flag the node keeps. No local carries it for the loop, so on a
  `LOCAL_DECLARATION` it only marks the hidden loop variable of a for-range loop.
- The names are the text of the node (the value) and the text of the `IDENTIFIER` child (the key), not locals,
  because they declare names and do not read them; the key is a child because a node has one text.
- **Types of the two names.** Sema gives both names a type (`MAREA_SemaTypedNodeGetResolvedType`, see the sema doc,
  "Loop names and collection"): the value is the element type of the collection, and the key, when written, is
  `uinteger64`. The `FOR_EACH_STATEMENT` carries the type of its value, as a resolved type and as a type name, the
  same way a `LOCAL_DECLARATION` carries the type of its name. The key child carries the type of the key the same
  way. The type name is the head of the resolved type, the text before the first type argument (a dotted name is
  kept whole), and the resolved type keeps the type arguments: for `rows: array<array<sinteger32,4>,2>` the value is
  `type=array resolved=array<sinteger32,4>`. A function type as the element type has a resolved type and no type name,
  as a written function type has none. When sema gives a name no type (a collection of a library it does not know,
  such as `list`), the node or the key has neither, never a guess. The collection child is a lowered expression, so it
  has its own resolved type (`array<float32,4>`), and a backend reads the element type from the value instead of
  inferring it from the collection.
- **No hidden locals.** The IR adds no `$each`, `$count` or `$index` local for the walk, and no step: the node is
  the loop, and the types above are what a backend needs to give the value and the key a slot. A desugaring to
  hidden locals would fix one way to walk the collection in the IR, and the way depends on the type of the
  collection (a position for an array, a key for a table), so it stays a decision of the backend (see Gaps).
- A `continue` or `break` in the body targets the `FOR_EACH_STATEMENT`, so it stays as it is. The node is a
  loop, so a `continue` of an enclosing for-range loop still gets its step, and the walk that puts the step
  there stops at a nested `FOR_EACH_STATEMENT`, as it stops at a nested `while`.
- The node takes its position from the `for` statement and the key takes the position of its name.
- A gap in the collection drops the declaration and is reported once, and the body is not lowered after it. A
  gap in the body drops the declaration whole, as everywhere else.

## Fork-join lowering

`fork_join`, `partition`, `with` and `spawn` keep their shape in the IR. Three kinds hold what no existing
kind can say: where the join is, that the parts are disjoint, and where a scoped value closes. The IR has no
thread model, no runtime call and no scheduler. Each node says what must hold, and each backend chooses how.

```
FORK_JOIN_BLOCK                              -- one child: BLOCK
PARTITION_STATEMENT "part" (flags MUTABLE)   -- children: the value, the part count, BLOCK
WITH_STATEMENT "name"                        -- children: the value, BLOCK
UNARY_EXPRESSION op=KEYWORD_SPAWN            -- child: the call; the one form of spawn, no kind of its own
```

- `FORK_JOIN_BLOCK` is the join point. Every worker that a `spawn` starts inside the block ends before the node
  ends. A task kept in a local that the function declared before the block is read only after the node.
- `PARTITION_STATEMENT` cuts the value in disjoint parts, as many as the second child says, and runs the body
  once for each part. The text of the node is the name of the part, which the body reads as an `IDENTIFIER`. The
  flag `MUTABLE` is kept when the source wrote `mutable`: each body then has exclusive write access to its
  part. The count is an expression, lowered like any other, so a constant stays an `IDENTIFIER`. The IR does not
  say how many threads run, or in which order the parts run.
- `WITH_STATEMENT` opens the value before the body and closes it at the end of the body. The text of the node
  is the name that the body reads. The name cannot leave the block, which sema checks.
- `spawn` is a `UNARY_EXPRESSION` with the operator `KEYWORD_SPAWN`, as `copy` and `move` keep their operator.
  It has no kind of its own, because the operator already tells it from every other unary form. It starts one
  worker and gives a `task<T>`, so it may be a statement, the initializer of a local or an argument of a call.
  Sema accepts a spawn only inside a `fork_join`; the IR does not check it again.
- The name is the text of the node, not an `IDENTIFIER` child, because it declares a name and does not read
  one; a `LOCAL_DECLARATION` and a `PARAMETER` work the same way. So a backend never mistakes the binder for the
  value. The part name and the `with` name have no type name, because sema types neither.
- A `continue` or `break` inside the body of a `with` that targets an enclosing loop is lowered as in any other
  block, and a `continue` that targets a for-range loop still gets the step in front of it.
- A gap inside any child drops the declaration whole and is reported once, as everywhere else.

## Do-while lowering

`do body while cond end` has no IR kind of its own, because the IR has only the `while` loop. It lowers to:

```
WHILE_STATEMENT
  BOOLEAN_LITERAL "true"
  BLOCK
    BLOCK                      -- the body, in its own scope
    IF_STATEMENT               -- the test that leaves
      UNARY_EXPRESSION op=KEYWORD_NOT   -- child: the lowered condition
      BLOCK
        BREAK_STATEMENT
```

The body runs first, in its own `BLOCK`, so a name of the body ends before the test and the condition cannot read it. A
local of the body that has a name the condition reads, an outer local or a module-level constant, is renamed (see
Local names), so the copy of the condition that a `continue` puts inside the body reads the same value too. A
`continue` that targets this loop goes to the test, as in C: it becomes `BLOCK(IF_STATEMENT(NOT cond, BREAK), CONTINUE)`.
The walk that finds these `continue` statements stops at a nested `while` or `for each` (and at a nested do-while,
which is a `while` by then), because a `continue` inside it targets that loop. A `break` stays a `break`, and a
`return` stays a `return`. The condition is lowered again from the typed tree at the end of the body and at each
`continue`, so no node is used in two places, and a gap in it is reported once and drops the declaration whole. A
destructible local of the body is destroyed before the test at a `continue`, as at any other exit of its block.

## Backend

A function in a file whose namespace is `marea.math` or below has a backend, resolved by `sema` against the target
description of the caller (see the sema doc, "Backend"): the attribute of the function over the attribute of the file,
a `when` item that holds over a plain item, and `auto` replaced by the best backend the target gives. The IR reads it
from the typed tree (`MAREA_SemaTypedNodeGetBackend`) and keeps it as the last child of the `FUNCTION_DECLARATION`,
after the body: `BACKEND_ATTRIBUTE` with the member as its text (`scalar`, `vector_extension` or `intrinsics`, never
`auto`). The first two children of a function keep their places, and a function with no backend has no such child. The
dump shows it on its own line (`BACKEND_ATTRIBUTE "scalar"`). The IR reads no attribute and no target.

## Macros

Two kinds of macro are kept for a later stage, because their value comes from the build or from the library, which the
IR never reads. `build_value!("NAME", Type, default)` and a macro that a shipped library registers (a call with a
qualified name, `marea.array.include_bytes!("file")`, or through the alias of a require) lower to `MACRO_CALL`: the text
is the name (the alias of a namespace is replaced by the namespace, so the name is the full path), and the one child is
the `ARGUMENT_LIST` of the lowered arguments, in the order written. In a statement the call is the one child of an
`EXPRESSION_STATEMENT`. Sema gives the call no resolved type, so the node has none; the declaration around it carries
the type. Every other built-in macro still raises 4005, and `unreachable!()` as a statement is `UNREACHABLE_STATEMENT`.

A macro that gives the bytes of a file (`include_bytes!`) lowers to `INCLUDED_BYTES` instead when the include resolver
gave them: the text is two lowercase hexadecimal digits for each byte, the one child is a `STRING_LITERAL` with the path
of the file, and the resolved type is the array (`marea.array.Array<uinteger8,12>`).

## Aliases

The IR lowers every alias to the full path it stands for, so a backend sees no alias and no two namespaces share a
lowered name. `MAREA_IrLowerCompilationUnit` builds one alias table from the unit before it lowers a declaration. An
`import` and a `require` have the same shape, and both are read:

- A whole-path alias (`import a.b.c as d;`, `require a.b as d;`) stands for the full path (`a.b.c`), a namespace or one
  symbol. An import or a require with no `as` binds no name, and the source writes the full path, which is kept as
  written.
- A member alias (`import a.b { f as g, Color.red as Crimson };`) stands for the namespace of the import, then the member
  path as written (`a.b.f`, `a.b.Color.red`). A member without `as` is not an alias.
- A local type alias without generic parameters (`type Name = Other;`, `type Name = Other<sinteger32>;`) stands for
  the written head type name; the type arguments are not kept, as on any written type. An alias of a function type
  (`type Callback = function(v: sinteger32): boolean;`) lowers to no type name, as the written function type does.
  A chain of type aliases is followed up to 8 steps; an import alias ends a chain. A generic alias is not in the
  table and keeps raising 4004. A `TYPE_NAME` operand (a built-in or static call argument) named by an alias that
  carries type arguments or names a function type raises 4004, because the lowered name would lose them.

The `MODULE` node carries the full namespace of its unit as its text (`MODULE "a.one"` in the dump), so the name of a
top-level declaration of the unit is that namespace and the name, and a reference of the unit to its own declaration
stays the bare name. A name of another namespace is always written with its full path in the IR, so two modules that
each export `greet` are `a.one.greet` and `b.two.greet`. The text of the module is empty only when the unit has no
namespace declaration.

The rules:

- An `IDENTIFIER` that is read as a value (a call, a constant, a variant, a name in an expression) and is an import
  alias lowers to an `IDENTIFIER` with the full path. The head of a member chain or of a `QUALIFIED_NAME`
  expression is such a name (`lst.push` becomes `collections.list.push`, as a member chain whose head is
  `collections.list`). The name after the dot, a field entry name and a declaration name are never rewritten.
- A written type name is the full path in every place the IR keeps one: the type name of a field, a parameter, a
  local, a constant, a function, a struct literal, a call result, the `TYPE_NAME` operand of a built-in or of a
  static call, and the qualifier of the methods of an `implementation`. The head of a dotted type name that is a
  namespace alias is replaced (`lst.Item` becomes `collections.list.Item`). The resolved type of sema spells an imported
  type with its last segments (`Item`, `structures.Shape`), so the type name of such a declaration ends with the head of
  its resolved type, and is no longer equal to it.
- A parameter or a local of the function that is lowered, with the name of an alias, hides the alias in that
  function, from its own declaration onward: a reference before the declaration still lowers to the full path
  (see Gaps).
- The built-in lookup (`size_of`, `align_of`, `convert`) counts the local names of a member list: an alias or a
  member with the built-in name binds it, the original of an alias does not.
- `import`, `require` and `type` declarations still make no node, so a dump holds no alias text.

## Type operands

Two forms of call have a type as an operand, and the IR cannot erase it: `size_of<T>()` has no other input, and
`array<sinteger32>.filled(8, 0)` names the type whose function it calls. The IR holds the written type, as a name and
a tree of its type arguments, and nothing else. It adds no type system, no check and no runtime call: it does not
look up the type, does not compute a size and does not choose a conversion. Each backend does that.

```
CALL_EXPRESSION                              -- a built-in call: size_of<Light>(), convert<sinteger64>(count)
  BUILTIN_NAME "convert"                     -- the text is the name; the children are the type arguments
    TYPE_NAME "sinteger64"
  ARGUMENT_LIST
    IDENTIFIER "count"

CALL_EXPRESSION                              -- a static call on a written type: array<float32, 16>.filled(0.0)
  MEMBER_ACCESS
    TYPE_NAME "array"                        -- the text is the name; the children are the type arguments
      TYPE_NAME "float32"
      INTEGER_LITERAL "16"
    IDENTIFIER "filled"
  ARGUMENT_LIST
    FLOAT_LITERAL "0.0"
```

- `TYPE_NAME` is a written type. Its text is the name, kept whole when dotted (`collections.array`), as a type
  name is elsewhere. Its children are its type arguments, in the order written. Each is a `TYPE_NAME` or, for a
  value parameter such as the `16` of `array<float32, 16>`, an `INTEGER_LITERAL`. A type with no argument has no
  child. The node has no type name and no flag.
- `BUILTIN_NAME` is the callee of a built-in call. Its text is the name and its children are the type arguments,
  each a `TYPE_NAME` or an `INTEGER_LITERAL`. The IR knows three built-ins: `size_of`, `align_of` and `convert`.
  The IR holds no result type for it: a backend knows the built-in by its name.
- Both forms keep the layout of every call: the callee first, the `ARGUMENT_LIST` last. A backend finds a built-in
  call by a `BUILTIN_NAME` callee, and a static call by a `MEMBER_ACCESS` callee whose first child is a `TYPE_NAME`.
  Two kinds, and not one, because the type argument belongs to the function in the first form and to the type in
  the second, and a backend must not tell them apart by where the node stands.
- A call is a built-in call when its callee is the bare name `size_of`, `align_of` or `convert`, it names type
  arguments, and the unit binds no name of its own with that spelling. A function declared in the unit, an import
  of that last segment, an import alias, or a member of an import list (its alias, or its last segment) with that
  name is a user function, so its call stays a user generic. A call of the same name with no type argument is a
  plain call, as before. A qualified callee (`array.convert<sinteger32>(1)`) is not a built-in.
- A call is a static call on a written type when its callee is a `MEMBER_ACCESS` on a type with type arguments
  (`array<sinteger32>.filled`) and the call itself names no type argument. A type that the unit declares with
  generic parameters, as a structure or a type alias, is a user generic and keeps raising 4004: its declaration
  is left out of the module, so the call would point at nothing. Any other head, a built-in type such as `vector`
  or a type of another namespace such as `array`, lowers. A head with a dot is a type of another namespace.
- A type argument that is a function type is a `TYPE_NAME` with the text `function` (a keyword, so no written type has
  that name). Its first child is always a `PARAMETER_LIST` of the parameter types, each a `TYPE_NAME` (the parameter
  names are not kept), empty for a function with no parameter; its second child is the result type when there is one.
  A function type can hold a function type. `size_of<function(n: sinteger32): boolean>()` lowers to
  `BUILTIN_NAME size_of` with the child `TYPE_NAME function` that holds `PARAMETER_LIST (TYPE_NAME sinteger32)` and
  `TYPE_NAME boolean`.
- A gap in an argument of the call, or in a type argument, drops the declaration whole and is reported once.
- The nodes take their position from what they were written from: the `TYPE_NAME` from the written type, the
  `BUILTIN_NAME` from the callee name.

## Layout table

The module carries a table of the layouts of the structures and enums it names, so that `bytecode` and `cgen` do not
each work them out again. The table is public, serializable data: `MAREAIrLayout.h` reads it through accessors of the
opaque `MAREA_IrNode` of the module and of the opaque `MAREA_IrLayout` entry, and the Text dump writes it as a section
(see Text dump). The `ir` computes no size and no offset. Each entry is a copy of the layout that `sema` records on the
typed `STRUCTURE_DECLARATION` or `ENUM_DECLARATION` node (`MAREA_SemaTypedNodeGetLayout`), so the verdict, the reason,
the numbers and the rules (field order, natural padding, `pack`, `align`, the enum tag and its data as a union) are
those of `sema`.

- **One entry for each lowered declaration.** Every `STRUCTURE_DECLARATION` and `ENUM_DECLARATION` child of the module has
  one entry, in the same order. A declaration that lowering leaves out has none: a generic structure (4004), and an enum
  dropped for a gap in a variant default. The table is built after the declarations are final, so it never names a node
  that is not in the module. `MAREA_IrModuleGetLayoutCount` gives the count, `MAREA_IrModuleGetLayoutAt` the entry by
  index and `MAREA_IrModuleFindLayout` the entry by name. A node that is not a `MODULE` has an empty table.
- **What an entry holds.** The kind (`MAREA_IR_LAYOUT_KIND_STRUCTURE` or `_ENUM`), the name (a pointer into the source),
  the verdict (`MAREA_SEMA_MEASURE_VERDICT_MEASURED` or `_UNDECIDED`), the reason when undecided, and, when measured, the
  size, the alignment and the offset of each member. All offsets count in bytes from the start of the value. For a
  structure a member is a field. For an enum a member is a variant: `MAREA_IrLayoutGetMemberOffset` gives its payload
  offset (the same for every variant, because the data is a union), `MAREA_IrLayoutGetTagSize` gives the tag size (the
  tag is at offset 0), and `MAREA_IrLayoutGetVariantFieldCount` and `MAREA_IrLayoutGetVariantFieldOffset` give the
  fields of a variant, with absolute offsets. The enum size is `RoundUp(payload offset + largest variant, alignment)` and
  the payload offset is `RoundUp(tag size, largest variant alignment)`; the `ir` only reads them.
- **An undecided entry has no number.** It carries the reason and the member count, and `GetSize`, `GetAlignment`,
  `GetTagSize`, `GetMemberOffset` and `GetVariantFieldOffset` return `MAREA_IR_LAYOUT_EXCEPT_ERROR_UNDECIDED` and do not
  write the output. A later change that lets `sema` measure such a type turns the entry into a measured one with no change
  of the format. The reasons are those of `sema`: `library_type`, `generic`, `function_type`, `opaque`,
  `invalid_attribute`, `too_deep` and `unresolved`.
- **A structure that holds a library type is undecided on purpose.** `string`, `pointer`, `slice`, `task`, `owned`, any
  `c.` type and any library type that is no run and no tuple get their layout from the library, not from the language, so `sema` does
  not measure them and the structure or enum that holds one is undecided with the reason `library_type`. A holder of an undecided
  type takes its reason.
- **A string has one fixed layout.** `string` is an immutable slice of static text: the address of the first byte at
  offset 0, then the byte length, an unsigned integer as wide as a pointer, with the alignment of a pointer and no
  padding. It is copied by its bytes and has no destroy; dynamic text is `c.string`. `MAREA_IrGetStringLayout(pointerSize,
  &size, &alignment, &lengthOffset)` gives the numbers for a pointer width (a power of two from 1 to 16): 16, 8 and 8
  for 8-byte pointers. It is not an entry of the table, because `sema` does not measure a string, so a structure that
  holds one stays undecided; a backend reads this function for a string local, parameter, result and literal.
- **A tuple has no entry of its own.** A structure that holds one is measured, and a backend computes the offsets of the
  elements by the layout of C. An index of a tuple stays an `INDEX_ACCESS` with an integer literal, whose resolved type
  is the one of the element.
- **An opaque structure has an entry** (it lowers to a `STRUCTURE_DECLARATION` with no field). `sema` records no layout
  for an `OPAQUE_DECLARATION`, so the entry is undecided with the reason `opaque` and no member: its layout belongs to C.
  This reason is the one choice the `ir` makes; it is not a computed value.
- **Errors.** Every accessor that returns `MAREA_IrLayoutExcept` returns `ERROR_NULL_POINTER` for a null argument,
  `ERROR_UNDECIDED` for an undecided entry (checked before the range), and `ERROR_OUT_OF_RANGE` for an index that is not
  below the count. `MAREA_IrModuleFindLayout` returns `ERROR_NOT_FOUND` for a name no entry has.

## Text dump

`MAREA_IrModuleDump` writes the tree as stable text into the arena, one node per line, in the same
shape as `MAREA_AstDump`. A line is the kind name indented two spaces per depth, then the text in
double quotes when present (for the `MODULE` line, the namespace of the unit), then `type=NAME` when the node has a type name, then `resolved=TEXT` when it has a resolved type (the text has no
space in its canonical spelling, so it needs no quoting), then `op=OPERATOR` when it has an operator, then `flags=NUMBER` when the flags are not zero, then `external` for an external call, then `destroy` for the function of a destroy operator (`MAREA_IrNodeIsDestroyOperator`). In the text, `"` and `\` get a
backslash and a byte below 0x20 or above 0x7E is written as `\xHH`. The result is NUL terminated;
`outLength` does not count the NUL. It returns `ERROR_NULL_POINTER` for a null argument and
`ERROR_OUT_OF_MEMORY` when the arena cannot grow. The walk uses an explicit stack held in the arena, so
call-stack use does not depend on the tree depth; a deep tree costs arena memory only.

```
MODULE "main"
  STRUCTURE_DECLARATION "Point"
    FIELD_DECLARATION "x" type=float64 resolved=float64
  FUNCTION_DECLARATION "f" type=sinteger32 resolved=sinteger32
    PARAMETER_LIST
      PARAMETER "a" type=sinteger32 resolved=sinteger32
    BLOCK
      LOCAL_DECLARATION "b" type=sinteger32 resolved=sinteger32
        BINARY_EXPRESSION resolved=sinteger32 op=PLUS
          IDENTIFIER "a" resolved=sinteger32
          INTEGER_LITERAL "1" resolved=sinteger32
      RETURN_STATEMENT
        IDENTIFIER "b" resolved=sinteger32
```

When the module has at least one structure or enum, the tree is followed by the layout table as a section of its own,
in the declaration order. A module with none has no section. A line has the kind (`STRUCTURE` or `ENUM`), the name in
double quotes, then `verdict=measured`, `size=N`, `alignment=N`, for an enum `tag=N`, `members=N` and, for a structure,
`offsets=A,B,C` (the field offsets). An enum then has one `VARIANT` line for each variant with `payload=N` and
`fields=A,B` (the offsets of its fields, empty for a variant with no data). An undecided entry has
`verdict=undecided reason=NAME members=N` and no number. Every number is a decimal.

```
LAYOUT_TABLE
  STRUCTURE "P" verdict=measured size=8 alignment=4 members=2 offsets=0,4
  ENUM "Shape" verdict=measured size=24 alignment=8 tag=1 members=2
    VARIANT 0 payload=8 fields=8
    VARIANT 1 payload=8 fields=8,16
  STRUCTURE "S" verdict=undecided reason=library_type members=1
```

Lowering the same unit twice gives byte-identical text.

## Constructs the IR cannot lower

Three constructs raise an error diagnostic and make no node: a generic (except the calls of Type operands), a macro
other than a statement `unreachable!()`, `build_value!` and a macro of a library, and an expression that sema gave no type and that is not untyped on purpose
(see Node model). The declaration that holds the gap is left
out of the module whole, never in part: a gap in a function body drops that function, a gap in a
variant default drops the enum, a gap in a constant initializer drops the constant. Lowering then
continues with the next declaration, so the other declarations stay in the module. A gap inside a
declaration is reported once: lowering of that declaration stops at the first one.

## Example sweep

`tests/source/ir/MAREAIrExamples.cpp` lowers all 23 programs under `examples/` through `lex`, `parse`,
`sema` and `ir`. Each one checks with zero errors, lowers to a `MODULE`, dumps as text and raises
exactly the codes in its row. The 20 programs not listed raise none. A second sweep, in `tests/source/ir/MAREAIrLayout.cpp`,
checks that every structure and enum of each lowered module has an entry in the layout table, in order.

| Program | Codes |
|---|---|
| `interop/c_library.marea` | 4005 |
| `macros/builtin.marea` | 4005 |
| `types/generics.marea` | 4004 |

The programs `attributes/layout.marea`, `basics/blocks.marea`, `basics/primitive_types.marea` and
`interop/gpu_handles.marea` raised 4004 for a built-in call or a static call on a written type. They raise none
now (see Type operands).

## Diagnostics

| Code | Name | Example |
|---|---|---|
| 4004 | `UNINSTANTIATED_GENERIC` | a generic function, structure or `implementation`; a call with explicit type arguments that is not a built-in call (`identity<sinteger32>(5)`); a call whose result type is an unbound generic; a `GENERIC_NAME` that is not the receiver of a call, or whose head is a generic type of the unit; a call whose callee is the bare name of a function of the unit that was left out of the module, also when the callee is declared after the caller (the call and its top-level declaration are dropped, and the callers of a dropped function raise in turn). `size_of<T>()`, `align_of<T>()`, `convert<T>(x)` and `array<sinteger32>.filled(8, 0)` raise nothing. |
| 4005 | `UNSUPPORTED_MACRO` | `print!("hi");`, a module-level `static_assert!(true);`, a macro call inside an expression (not `build_value!` and not the macro of a library, which lower to `MACRO_CALL`). `unreachable!();` as a statement is lowered and raises nothing. |
| 4006 | `UNTYPED_EXPRESSION` | an expression for which `MAREA_SemaTypedNodeGetResolvedType` gives no type and that is not untyped on purpose (see Node model): `stdio.value` read as a value (not called) from an `EXTERNAL` namespace. It is raised once, at the position of the expression, and the declaration that holds it is left out whole. A name that only qualifies a member raises nothing. |

The codes 4001, 4002 and 4003 are retired: `fork_join`, `switch` and `for each` are lowered. The numbers have no
name in the public header and are never reused.

The message of 4005 and of 4004 on a declaration names the macro or the declaration in single quotes.
Each diagnostic carries the position of the construct that raised it. The message of 4006 does not name the expression.

## Gaps

- The resolved type is read from sema as it is, so it is as complete as sema makes it. In the 23 examples, 45 expression
  nodes of the lowered trees have no resolved type, all of them untyped on purpose (calls of `EXTERNAL` functions
  and library members with no signature, their callees, and the operations and `spawn` derived from them); the
  sweep test `MAREAIrResolvedType.ExamplesTypeEveryLoweredExpression` lists none other. The `ir` cannot tell a
  name sema left untyped on purpose from one it missed, so an `IDENTIFIER` with no type never raises 4006. The
  nodes that the ir invents are typed, except the step `ASSIGNMENT` and the `DESTROY_CALL`, which are statements.
- The zero-default rule (see Zero-default creation) has no node in the ir: a `LOCAL_DECLARATION` with no written
  initializer is rejected by sema (3065) and a struct literal that omits a field is rejected by sema (3077). Four
  creation paths the language spec names are not lowered yet, because they need a backend to exist first: the zero fill of `Type(args)` before `construct` (the call itself is a `CONSTRUCT_CALL` now),
  `owned<T>` storage and a `convert` result that exposes padding. A `PARAMETER`, a `CONSTANT_DECLARATION`
  and a `VARIANT_FIELD` with no value are outside the rule on purpose (see Zero-default creation), not an
  oversight.
- A `FOR_EACH_STATEMENT` does not say how its collection is walked, or what the key is for it beyond its type. The
  collection has its own resolved type, and the value and the key carry theirs when sema gives one (see For-each
  lowering), but sema types them only for `array`, `vector` and `slice` (also under `c.`). For any other collection
  (`list`, a user type) the value and the key have no type, and a backend must find the type itself, and must
  reject, or handle in its own way, a collection it cannot walk. The IR does not check that a loop with a key walks
  a collection that has one.
- A for-each loop has no hidden locals (`$each`, `$count`, `$index`) and no step: the walk is one node. A backend
  that wants a counted loop builds it from the type of the collection. A desugaring to hidden locals would be a new
  IR form, a decision not taken yet.
- `MAREA_G_LowerSwitch` keeps only the last `default` arm and drops the others with no diagnostic. This
  is defensive code that no accepted program reaches. Sema rejects a second `default` arm, and a repeated `case` value, with
  `DUPLICATE_SWITCH_ARM` (3025, issue #50, PR #51), and `MAREA_SemaBuildTypedAst`, the only input of the IR,
  refuses a tree with a sema error (`ERROR_NOT_CHECKED`). No caller that goes through sema can reach either
  shape (a test checks it). The IR adds no diagnostic for it.
- Only a call whose callee is a bare name is checked against the functions left out of the module. A dropped
  function that is used as a value, not called, or reached through a qualified name, still lowers to a name that
  points at nothing. A parameter or a local with the same name as a dropped function makes a call of it raise
  too, because the IR holds no scope.
- A `TYPE_NAME` is a written name, not a resolved type. The IR does not say whether `Light` in `size_of<Light>()` is
  a structure, a built-in or a generic parameter, and does not check that a built-in gets the number of type
  arguments it needs. A backend must look the name up and reject what it cannot handle.
- The built-ins are a fixed list in the IR: `size_of`, `align_of` and `convert`. A new built-in is a change of the
  IR. The unit is checked for a function or an import with the same name, but not for a parameter or a local, and
  the IR cannot see what another file declares: an imported function that shares a built-in name is taken as the
  built-in when the import does not bind that name.
- A `GENERIC_NAME` that is not the receiver of a call (`array<sinteger32>.LIMIT`) raises 4004.
- A static call on a generic type of another namespace lowers, but a call of a generic function of another
  namespace with explicit type arguments (`other.maximum<sinteger32>(1, 2)`) still raises 4004: only the three
  built-ins have a call form with a type argument on the function.
- `LOCAL_DECLARATION` never carries the `MUTABLE` flag, except the hidden loop variable of a for-range loop: the
  AST has no write-target flag for a local.
- There is no linking between modules: the IR lowers one unit, names the module by its namespace and writes every name of
  another namespace with its full path, but it never reads the other unit. A call through an import has no default
  filled (see below), and the layout of a type of another namespace is not in the table.
- A local hides an import alias from its declaration to the end of the function, also after the end of the nested
  block that holds it, because the check compares source offsets and does not track block scope. Sema does not
  reject such a shadow.
- The tree builder and the lowering of a nested type argument are recursive. A very deep tree needs a large stack;
  no test goes deeper than the example programs. The dump is not part of this gap: it walks an explicit stack.
- A call fills an omitted defaulted argument only when the ir finds the parameter list of its callee in the same
  unit: a bare `IDENTIFIER` naming a `FUNCTION_DECLARATION`, or a member access on a type (static call) or on a
  value of a plain type (method call) whose function is in an `implementation` block of the unit (see Node model).
  A call through an import or a namespace alias (`other.add(1)`, or a member alias) is not filled, even when sema
  accepted the omission: the callee is declared in another unit, the typed tree of this unit does not hold its
  parameter list, and the ir links no module. Nor is a method of a receiver with type
  arguments, or a function reached only through a value of a function type (it has no default). A call of `Self.name(...)`
  and a static call whose receiver is a local type alias (`Alias.make(1)`) are filled, since the IR finds the type of the
  enclosing `implementation` or follows the alias. Filling a call through an import needs sema to carry the parameter
  defaults of an imported function in the typed tree of the caller, which it does not yet. Such a call keeps
  the arguments the source wrote, with no gap and no diagnostic, so it lowers with fewer arguments than the
  callee's parameter list names. Sema checks the argument count only for a bare name of the unit and for a type
  construction, so it does not reject a call through a member access that writes too few arguments for a
  function that has no default; the ir does not check it either.
- The layout table (see Layout table) is as complete as `sema` makes it, and holds only what the unit declares. A
  structure or enum that holds a library type that no descriptor measures (`string`, a type whose descriptor is not an inline
  run, a growable run or a tuple) is undecided with the reason `library_type`, on purpose: the layout of those types belongs to the library, so
  the `ir` gives no number for them and a backend must not guess one. An inline run that a descriptor of the registry
  describes (`marea.array.Array<sinteger32, 4>`) is measured by `sema` from the descriptor, and the table copies the
  numbers (the IR has no descriptor of its own). The same holds for a function-type field, an
  invalid `align`, a chain of structures deeper than `sema` measures, and an enum bound by an import (its types
  belong to another file). The `ir` reads no layout across modules: a structure of another namespace has no entry here.
- `layout = marea` is measured as `layout = c`: `sema` reserves the value for a later reorder of the fields, and the
  table repeats its numbers. A change of that rule in `sema` reaches the table with no change in the `ir`.
- A field typed by an alias of a function type gets the reason `library_type` from `sema`, not `function_type`, because
  `sema` does not look through the alias when it classifies the field. The entry is undecided either way; the `ir` keeps
  the reason as `sema` gives it.
- A file of `marea.math` cannot be typed through the project path yet: a file under the root `marea` is always
  `RESERVED_NAMESPACE_ROOT` for sema, so no program reaches the IR with a backend through `MAREA_SemaBuildTypedAst`. The
  `BACKEND_ATTRIBUTE` is proven by tests that set the stored backend on the typed node of an ordinary file, and the
  resolution is proven by tests that call the internal function of sema. A real run needs a shipped-file entry of sema.
- A `MACRO_CALL` has no resolved type, because sema gives none to a macro call. The type of a `build_value!` call is the
  second argument, and the type of a library macro is the type of the declaration around it. A qualified macro at module
  level cannot reach the IR (sema rejects it), and the code that reads its name there was checked only by reading.
  `print!`, `format!`, `log!`, `assert!` and the other built-in macros are still 4005: they need a runtime that does not
  exist, and `include_bytes!` and `include_text!` with a bare name are the placeholders of sema.
- The built-in lookup of the type operands counts an import or a member list as a binder of its last segment, as before
  the rule that an import binds no name; it only keeps a user call of that name away from the built-in, which is the safe
  side, but it is stale.
- The resolved type of sema spells an imported type with its last segments, while the type name of a declaration is the
  full path now, so the two do not start alike (`type=types.structures.Shape resolved=structures.Shape`). A backend reads
  the resolved type for the type and the type name for the path, and must match them by the end of the name.
- A generic function or structure (B7) is still not instantiated and raises 4004, as decided; a generic call across
  namespaces needs it first.
- A parameter default that calls its own function (`function f(a: sinteger32 = f())`) is not refused by sema, and the
  IR fills it with no end: the lowering overflows the stack and the process stops. The IR has no diagnostic code for
  this case.
