# The marea-cc and marea-bc command-line tools

Not a compiler stage: `marea-cc` and `marea-bc` drive the seven stage libraries end to end from a
command line. Neither one owns compiler logic of its own, they only call the public API of `lex`,
`parse`, `sema`, `ir`, and then `cgen` (`marea-cc`) or `bytecode` and `vm` (`marea-bc`), in order. This page
lists their real CLI surface; it is not a stage doc, so it has no Contract/Use/Gaps pattern.

Both tools are built by `MAREA_OPTION_TARGET_CC` / `MAREA_OPTION_TARGET_BC` (ON by default, each
depending on its own backend stage's own option: `cgen`, and `vm`), and are what `cmake/settings/
ConfigureMareaFunctions.cmake`'s `marea_add_library`/`marea_add_executable` locate through
`FindExecutable(NAME marea-cc ...)` / `marea-bc`.

## marea-cc

```
marea-cc <input.marea> -o <output> [options]
```

Lexes, parses, checks, lowers and runs cgen on `<input.marea>`, then, unless `--emit c`, invokes a
system C compiler as a subprocess to produce an object file or a linked executable.

| Flag | Meaning |
|---|---|
| `-o <output>` | Output path. Required. |
| `--emit c\|object\|executable` | What to write (default: `executable`). |
| `--cc <path>` | C compiler to invoke. Default: detect `clang` then `gcc` on `PATH`. |
| `--cflags <flags>` | Extra flags appended to the compiler invocation. |
| `--libraries <name,...>` | Enabled shipped libraries (`MAREA_LibraryMask`). Default: every one. See "Shipped libraries" below. |
| `--settings <NAME=value>` | A build setting (`MAREA_SemaSetting`); repeatable. |
| `--include <dir>` | An import search directory; repeatable, at most 64. See "Import directories" below. |
| `--target-architecture`, `--target-os`, `--target-compiler`, `--target-endianness`, `--target-pointer-width`, `--target-feature` | Override one field of the target description. Default: the host marea-cc itself runs on. See "Target description" below. `--target-feature` is repeatable, at most 64. |
| `--list-settings` | Lists every `--settings` pair given on this command line, then exits. See the caveat below. |
| `--help`, `--version` | Usage and version text. |

For `--emit executable`, since cgen never writes a C `main`, one is appended to the generated text before linking.
When the unit has the entry point (`function main()` with no parameter, see
[marea-sema.md](../sema/marea-sema.md), "Entry point"), the C `main` calls it and exits with its result, or with 0
when it returns nothing. After a trap it prints `error: trap <n>` (the code of `marea_rt_trap`) to stderr and exits 1.
A unit with no `main` is a library and gets a `main` that returns 0, so the executable still links. `--emit c` and
`--emit object` write no C `main`.
The link step also adds `-lm` when linking to an executable, since a function that uses `**` or `%`
on a float calls `pow`/`fmod`.

A failure of the C compiler subprocess (non-zero exit) is reported as a plain error line to stderr,
with the compiler's own stderr forwarded, never as a `MAREA_Diagnostic` - the C compiler is outside
every stage's diagnostic model.

## marea-bc

```
marea-bc <mode> [options]
```

| Mode | Meaning |
|---|---|
| `compile <input.marea> -o <output.mbc>` | Lex, parse, check, lower and `MAREA_BytecodeGenerate`, then `MAREA_BytecodeSerialize` to `<output.mbc>`. |
| `assemble <input.mbca> -o <output.mbc>` | `MAREA_BytecodeAssemble` a text module, then serialize it. |
| `disassemble <input.mbc> -o <output.mbca>` | Deserialize a binary module, then `MAREA_BytecodeDisassemble` to text. |
| `dump-tokens <input.marea>` | Lexes and prints one line per token (index, kind, line:column, text) to stdout. |
| `dump-ast <input.marea>` | Lexes and parses, then prints `MAREA_AstDump`'s own text form to stdout. |
| `dump-ir <input.marea>` | Lexes, parses, checks and lowers, then prints `MAREA_IrModuleDump`'s own text form to stdout. |
| `run <input.marea>` | Compiles in memory, runs the entry point `main` in the vm with the shipped libraries registered, and exits with its result. See "Running a program" below. |

The options are the same `--libraries`, `--settings`, `--include`, `--target-*`, `--list-settings`,
`--help` and `--version` flags `marea-cc` takes, with the same meaning. `dump-ir` gives the
`--settings` pairs to sema, as `compile` does, so a `build_value!` reads them in both modes, as in `run`.

### Running a program

`marea-bc run` needs the entry point `function main()` (see [marea-sema.md](../sema/marea-sema.md), "Entry
point"). It exits with the result of `main`, or with 0 when `main` returns nothing; as for any process, the system
keeps the low 8 bits on POSIX. A trap prints `error: trap <n>` (the `MAREA_BytecodeTrapCode`) to stderr and exits
1. A file with no `main` is a library: `run` prints `error: '<path>' has no function 'main' to run` and exits 1.
Only the unit of the input file is compiled; an `import` is checked but not linked, so a call of a function of an
imported namespace stops the build (5031 in `marea-bc`, 7003 in `marea-cc`).

## Shipped libraries

Before sema, both tools register every shipped library whose bit is on in the `--libraries` mask:
`marea.array`, `marea.vector`, `marea.tuple`, `c.memory`, `c.threads`, `c.character`, `c.string`,
`marea.memory`, `marea.tasks` and `marea.math` (the last one only when the build has `marea::math`, `MAREA_OPTION_TARGET_MATH`).
The default mask has every one on. `--libraries` takes only the names of
`MAREA_KNOWN_LIBRARIES` (`marea.array`, `marea.vector`, `marea.tuple`, `c.memory`, `c.threads`,
`marea.memory`, `marea.math`), so `marea.tasks`, `c.character` and `c.string` are on only with the
default mask. The same registry goes to sema, and to cgen (`marea-cc`) or
bytecode (`marea-bc`).

The tools also set the require resolver of sema (see "Two resolvers" in
[marea-sema.md](../sema/marea-sema.md)). A `require` of an enabled library, or of a path below it, is
external, so `require marea.array;` and `marea.array.Array<sinteger32, 4>` check with no diagnostic.
A `require` of a library that the mask turns off, or of a library that a host registers (`demo.*`),
is `UNRESOLVED_REQUIRE` (3079). An `import` still asks only the files of the project.

A library whose dependency is off in the mask cannot register: `--libraries marea.memory` without
`c.memory` stops with `error: cannot register the library 'marea.memory' ...`.

`marea.math` declares its types (`Vector3Float32`, ...) in the Marea source file that the language ships
(`lib/source/marea/math.marea`). The tools do not read that file yet, so `require marea.math;` checks,
but a use of one of its types stops in the ir stage (4006).

## Import directories

An `import a.b` looks for the file `a/b.marea` in the directory of the input file first, then in each
`--include` directory, in order. The directory of the input file is the text before its last `/`, or
`.` when the path has no `/`. Sema also requires the namespace of a file to match its path, so run
the tools from the root of the project and give the input path relative to it.

For example, `sub/main.marea` (namespace `sub.main`) that imports `sub.lib` (the file
`sub/lib.marea`) is not found with no option: the tool looks for `sub/sub/lib.marea`. Give the root of
the project as an include directory:

```
marea-bc dump-ir sub/main.marea --include .
```

A file that is found but has a lex or parse error is still found: its own diagnostics print, not an
unresolved import.

## Target description

With no `--target-*` flag, the target is the host that the tool was compiled for, with its features:
`sse2` or `neon` when the compiler of the tool has it. A `--target-feature` list replaces the detected
features. With no `--target-feature`, the detected features stay, unless `--target-architecture`
names another architecture, which drops them.

`--target-pointer-width` takes decimal digits only, from 1 to the largest `uinteger32`. Any other
text stops with `error: malformed --target-pointer-width '<text>' (expected a positive number)`.

## The --list-settings caveat

The plan (`DECISIONS.md` row 52) calls for "list settings"/"list libraries" to list every
`build_value!` call of the compiled unit, with its name, type and default. The typed-AST accessor
API does not yet expose reading a `build_value!` call site back out of a checked unit, so both tools
give the close, honest approximation this apply's own text allows: `--list-settings` lists every
`--settings NAME=value` pair actually given on the command line, not every `build_value!` call the
unit makes. Closing that gap needs a typed-AST accessor this apply does not add.

## Exit codes

Both tools exit `0` on success, except `marea-bc run`, which exits with the result of `main`. Any failure - a missing or malformed argument, a diagnostic of a
driven stage, a failing C compiler subprocess (`marea-cc` only) - exits `1`, with the explanation on
stderr. Some of the messages:

| Message | Cause |
|---|---|
| `error: unexpected argument '<text>'` | An unknown flag (an argument that starts with `-`), or a second input path. Neither tool takes an unknown flag as the input path. |
| `error: too many --include entries (at most 64)` | More than 64 `--include` flags; the same for `--target-feature`. |
| `error: out of memory` | `marea-cc` could not build the command of the C compiler. |
| `error: cannot start the C compiler` | `marea-cc` could not start the shell that runs the C compiler. |
| `error: the C compiler failed (exit <n>)` | The C compiler ran and exited with `<n>`. |
