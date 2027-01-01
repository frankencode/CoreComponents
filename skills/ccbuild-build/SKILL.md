---
name: ccbuild-build
description: Build CoreComponents (or a program against it) with the ccbuild build system. Use when you need to bootstrap ccbuild, create debug or release build directories, build single libraries or tools, build all libraries, build tests, or edit sources and rebuild.
---

# Building CoreComponents with ccbuild

ccbuild is CoreComponents' own build system. It always works
**out-of-source**: you run it from a dedicated build directory that is
separate from the source tree.

## Resolving paths

Let `SRC` be the CoreComponents source root — the currently open directory
in the editor/agent. Do **not** hard-code `~/src/CoreComponents`; it may be
anywhere, e.g. `~/src/CoreComponents` or `~/work/source/CoreComponents`.
Detect it from the workspace/working directory:

```sh
SRC="$(pwd)"                       # or the known open folder path
```

Let `BUILD_BASE` be the parent directory that will hold all build
directories (default: `~/build`). Build directories are subdirectories
named `CoreComponents<Component>_<variant>`, where `<Component>` is the
component's library name, or is empty for the whole tree.

**Important: build directory names must be unique across the whole build
tree.** Do not name a single-component build directory after the source
subdirectory alone (e.g. `Core_debug`) — that collides with same-named
directories from other projects. Prefix with `CoreComponents` (e.g.
`CoreComponentsCore_debug`, `CoreComponentsHTTP_release`) or use the full
target name.

## 1. Locate the build system

```sh
which ccbuild
```

If this prints a path, an existing ccbuild (or CoreComponents build) is
available and you can skip to section 3 or 4. If it fails, bootstrap ccbuild
as described in section 2.

## 2. Bootstrap ccbuild (only if not present)

Bootstrap into a build directory dedicated to this agent/bootstrapping task:

```sh
mkdir -p "$BUILD_BASE/CoreComponents_bootstrap_by_agent"
cd "$BUILD_BASE/CoreComponents_bootstrap_by_agent"
"$SRC"/bootstrap
```

This produces a working `ccbuild` executable in the build directory.
Check its help screen:

```sh
"$BUILD_BASE/CoreComponents_bootstrap_by_agent/ccbuild" -h
```

Notes:
- The `bootstrap` script must be run from a directory **without** a `Recipe`
  file (it refuses to run inside the source tree).
- The `_bootstrap_by_agent` suffix keeps agent-bootstrapped builds separate
  from regular builds.

## 3. Debug build (for development and testing)

```sh
mkdir -p "$BUILD_BASE/CoreComponents_debug"
cd "$BUILD_BASE/CoreComponents_debug"
"$BUILD_BASE/CoreComponents_bootstrap_by_agent/ccbuild" \
    -setup -debug -test -insight "$SRC"
```

Then (re)build everything:

```sh
cd "$BUILD_BASE/CoreComponents_debug"
make
```

**Important: do NOT pass `-jN` to make.** ccbuild already spreads the build
across all CPU cores automatically; parallel make invocations only cause
races and noise.

Options used above:
- `-debug`       compile in debug information
- `-test`        also build all tests
- `-insight`     generate `compile_commands.json` for clang-based code
                 insight (editors like clangd, QtCreator, kate, VS Code)

After this setup you can freely write your own tests, edit the library
sources under `$SRC`, and rebuild with `make` in the build directory.

## 4. Release / optimized build

Do the same, but use the `_release` suffix and omit `-insight`:

```sh
mkdir -p "$BUILD_BASE/CoreComponents_release"
cd "$BUILD_BASE/CoreComponents_release"
"$BUILD_BASE/CoreComponents_bootstrap_by_agent/ccbuild" \
    -setup -release -test "$SRC"
make
```

Rationale:
- `-release` defines `NDEBUG` (no debug information).
- Omitting `-insight` avoids overwriting the existing
  `compile_commands.json` files with needless expensive compile options.

## 5. Building only some targets

To build only a subset of targets, call ccbuild directly and pass it the
source subdirectory of that target — e.g. only the `Core` library, or only
one test program:

```sh
cd "$BUILD_BASE/CoreComponents_debug"
"$BUILD_BASE/CoreComponents_bootstrap_by_agent/ccbuild" \
    -debug -test "$SRC/Core"          # rebuild just Core, including its tests
```

**Important: when calling ccbuild directly, pass the same build flags you
used for `-setup` of that build directory** (e.g. `-debug -test`). Without
`-test`, building of tests is skipped; without `-debug`, debug information
is omitted. Flags must match the build directory's configuration, otherwise
you get inconsistent builds.

## 6. Building a single library or tool

You can set up a build directory for just one component by pointing
`ccbuild -setup` at that component's source subdirectory instead of the
whole tree. E.g. for the `Core` library:

```sh
mkdir -p "$BUILD_BASE/CoreComponentsCore_debug"
cd "$BUILD_BASE/CoreComponentsCore_debug"
"$BUILD_BASE/CoreComponents_bootstrap_by_agent/ccbuild" \
    -setup -debug -test -insight "$SRC/Core"
make
```

The same works for any sub-library or tool directory (e.g. `$SRC/HTTP` →
`CoreComponentsHTTP_debug`, `$SRC/tools/aes` →
`CoreComponentsAes_debug`) and for single programs in their own source
directory:

```sh
mkdir -p ~/build/myapp && cd ~/build/myapp
"$BUILD_BASE/CoreComponents_debug/ccbuild" "$HOME/work/source/myapp"
```

This is much faster than building the whole tree when you only work on one
component. Always give single-component build directories a unique
`CoreComponents`-prefixed name (see the naming warning above) so they never
collide with whole-tree builds or builds from other projects.

## 7. Useful variations

- Run all tests: `ccbuild -test-run` (exits at first failure) or
  `ccbuild -test-report` (exit status = number of failed tests).
- Preview what would happen without compiling: add `-simulate`.
- Verbose output: add `-verbose`.
- Force a complete rebuild of every translation unit: add `-blindfold`
  ("do not see any existing files").
- See all options: `ccbuild -h`.

**Do not conclude "no warnings" from an incremental build.** Plain `make`
(and a plain `ccbuild` invocation) recompiles only what changed, so a run
that prints nothing has merely recompiled little or nothing. To prove a tree
compiles cleanly, force the full rebuild:

```sh
cd "$BUILD_BASE/CoreComponents_debug"
ccbuild -debug -test -blindfold "$SRC"
```

Note that `-blindfold` verifies compilation only; it does not run tests. Run
`-test-report` separately afterwards.

## Rules of thumb for agents

1. Always run ccbuild/make from the **build directory**, never from the
   source tree.
2. Derive the source root from the currently open/working directory; never
   assume a fixed path like `~/src/CoreComponents`.
3. One build directory per build variant (bootstrap, debug, release) and per
   build scope (whole tree vs. single component); never mix them.
4. Name build directories uniquely with a `CoreComponents` prefix
   (e.g. `CoreComponentsCore_debug`); never reuse a bare component name.
5. When calling ccbuild directly (without `-setup`), pass the same flags
   as used for that build directory's setup (e.g. `-debug -test`);
   without `-test`, tests are not built.
6. Never pass `-jN` to make — ccbuild parallelizes internally.
7. Rebuilding after editing sources is simply `make` again in the same build
   directory; no re-setup is required.
8. When working on a single library or tool, prefer a single-component
   setup (section 6) over the whole tree for faster iteration.
9. Never claim a build is warning-free or error-free based on an incremental
   run — force a full rebuild with `-blindfold` first (section 7).
10. Do not build in or modify a build directory that is not yours. Create a
    dedicated one (e.g. `CoreComponentsAgent_debug`); rewriting another
    build directory's `.setup/build` script breaks its owner's setup.