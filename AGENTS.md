# CoreComponents — Agent Instructions

This repository is built with its own build system, `ccbuild` (out-of-source,
never build inside the source tree).

**Before building anything, read `skills/ccbuild-build/SKILL.md` in this
repository.** It contains the complete, authoritative procedure:

- locating or bootstrapping `ccbuild`
- setting up debug and release build directories
- building the whole tree or a single library/tool
- building only selected targets (flags must match the build directory setup)
- naming rules for build directories (must be unique, `CoreComponents`-prefixed)

Key rules that always apply:

- Run `ccbuild` and `make` from a dedicated build directory, never from the
  source tree.
- Never pass `-jN` to `make` — `ccbuild` parallelizes to all cores itself.
- Without `-test`, tests are not built; when calling `ccbuild` directly,
  repeat the flags used for the build directory's `-setup`.
- `./ccbuild -test-report` needs the **source directory** as an argument, and
  its exit status is the number of failed tests. Run it from the build
  directory as `./ccbuild -test-report -debug -test "$SRC"`; without the path
  it looks for a `Recipe` in the build directory and dies.

For debugging and verification technique, see
`skills/debugging-verification/SKILL.md`.