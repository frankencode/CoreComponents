---
name: performance-work
description: Guidelines for performance optimization work. Use when a task involves a suspected performance problem, a proposed micro-optimization, or changes to hot-path or data-structure code.
---

# Performance optimization guidelines

## Measure before changing

- Run the relevant benchmark as-is first and record the numbers.
- Build a pristine baseline from HEAD in a separate build directory so
  old and new can be compared back-to-back on the same machine.
- Run benchmarks several times; treat differences within ~10% as noise.
- If the bottleneck cannot be demonstrated with a profiler or a targeted
  micro-benchmark, the optimization is speculation — measure first.

## Validate the hypothesis

- The proposed cause must explain both the slow case and the fast case.
  If it cannot distinguish them, look elsewhere (allocation patterns,
  node size, pointer-chasing, tree shape).

## Map the blast radius before the first edit

- Grep for every use of the members you plan to change.
- If a "local" change forces API changes or proxy types through more than
  two or three files, the design is objecting — stop and re-evaluate the
  approach instead of pushing through.

## Keep the machinery honest

- Rewriting transfer paths (insert/move/balance) adds cost to every
  operation, even for types that never use the new feature.
- Include control-group benchmarks (unaffected types and sizes) to catch
  accidental regressions in refactored code.
- Watch for extra index traversals, loop bounds re-evaluated against a
  counter the loop body mutates, and temporaries constructed per item on
  hot paths.

## Debug failures directly

- Get the failure location with gdb (`-batch -ex run -ex "bt 10"`).
- Print the specific suspicious values on the relevant frame.
- Form one hypothesis that explains the observed values, make the
  smallest change consistent with it, rebuild, rerun.
- Do not browse source files repeatedly looking for the bug.

## Clean up completely

- After reverting or abandoning an experiment, verify with `git diff`
  that only intended changes remain.
- Rebuild or recreate build directories containing binaries from
  experimental code, and remove temporary baseline trees.
- Never rebuild the build directory that contains the currently used
  `ccbuild` binary — recreating or clobbering it mid-session destroys
  the tool you are building with. Set up a separate build directory for
  experimental code instead.