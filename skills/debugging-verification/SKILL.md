---
name: debugging-verification
description: How to diagnose failures and verify fixes in this repository. Use when a test fails, a tool crashes, a build or link fails, or when you are tempted to add debug output, use gdb/valgrind, or declare something fixed.
---

# Debugging and verification guidelines

## Read the failure before reaching for a tool

The cheapest experiment is usually a short run that captures the output:

```sh
cd "$BUILD"
timeout 15 ./testFoo > /tmp/out.txt 2> /tmp/err.txt; echo "exit=$?"
tail -20 /tmp/out.txt /tmp/err.txt
```

Prefer this over `gdb`, ad-hoc probes, or speculative source reading. Most
failures are identifiable from the last lines of output plus the exit status.

**Never pick a large timeout to "be safe".** A long timeout hides the signal.
Use 10-25s; if it times out, the timeout *is* the finding (the program hung),
and the last printed line says where.

## A test that only passes after you kill it is not passing

If a test completes only when you interrupt it (SIGTERM triggers a shutdown
path, or the harness tears down), the program was **blocked**, not working.
Find out where it blocks — the last output line usually names it. Do not
report such a run as a pass.

Likewise, do not assume where a hang is: test the hypothesis. Commenting out
one line and re-running is a legitimate, fast experiment.

## Decoding error codes: trust the source, not the string

This codebase links mbed TLS, whose PSA status codes collide with the legacy
mbed TLS error space. `mbedtls_strerror()` decodes them through the *legacy*
space and prints nonsense, e.g.

- `-135` renders as `UNKNOWN ERROR CODE (0080) : HMAC_DRBG - Read/write error
  in file` but is really `PSA_ERROR_INVALID_ARGUMENT`.
- `-97` renders as `UNKNOWN ERROR CODE (0061)`; the `(0061)` is just
  `|ret| & 0xFF80`, **not** the code.

Decode PSA codes from `psa/crypto_values.h`, and legacy codes from
`mbedtls/ssl.h` / `mbedtls/x509.h`. A mis-decoded code will send you down a
completely wrong trail (an "entropy problem" that was actually a missing
`mbedtls_ssl_setup()` call).

## Prefer in-code diagnostics over gdb here

- The system `libmbedtls` is **stripped**, so backtraces through it are
  useless.
- The test harness catches exceptions and redirects output per test case, so
  `CAUGHT EXCEPTION` lines can appear out of order relative to your debug
  prints.

The reliable technique is a temporary diagnostic written to a file, placed
in the real code path:

```cpp
{ FILE *f = fopen("/tmp/diag.log", "a");
  if (f) { fprintf(f, "here: ret=%d\n", ret); fclose(f); } }
```

Use `fopen` to a file rather than `fprintf(stderr, ...)` — stderr buffering
and harness redirection both lose output. Remove every diagnostic before
committing and verify with:

```sh
grep -rn "diag\|fopen\|fprintf" <the files you touched>
```

## Ad-hoc `gcc` probes are not a reliable reference

A probe compiled by hand may select a different `mbedtls_config.h` than the
ccbuild build does, producing different behaviour and different error codes
for the same call. If you must probe, build it **through ccbuild** with
`depends: mbedtls` so the include path and flags match the real build.

## Linking against mbed TLS

A target that uses mbed TLS symbols from the X.509 or PSA crypto libraries
must name the whole group in its `Recipe`:

```
depends: [ mbedtls >= 4.1, mbedcrypto, mbedx509 ]
```

mbedtls's `.pc` file only lists `-lmbedtls` and puts `mbedx509` /
`mbedcrypto` (`libtfpsacrypto`) in `Requires.private`, which ccbuild does not
follow. Which failure you get depends on which symbols the target touches:

- only `libmbedtls` symbols (e.g. `mbedtls_ssl_init`) — a bare
  `depends: mbedtls` links fine;
- a `libmbedx509` symbol (e.g. `mbedtls_x509_crt_free`) — a bare
  `depends: mbedtls` fails with
  `undefined reference to 'mbedtls_x509_crt_free' … DSO missing from command
  line`.

Because the second case is easy to hit by accident, name the group
unconditionally, as `HTTP/src/Recipe` does. Note that a probe using only
`mbedtls_ssl_init` will *not* reproduce the failure — that is a false
negative, not evidence that the group is unnecessary.

Library internals do **not** require relinking consumers: `libFoo.so` is
linked by soname, so rebuilding the library is enough for already-built tools
to pick up the change.

## Checking for memory errors

Run **plain** `valgrind ./testFoo` first. Default memcheck reports memory
errors only, and a clean run prints
`ERROR SUMMARY: 0 errors from 0 contexts`.

`--leak-check=full` and `--error-exitcode=N` change what counts as an
"error": they make every leak-summary line count, which produces a confusing
wall of findings in code that memcheck itself considers clean. Report the
default result first; only escalate to leak checking deliberately, and then
say explicitly that you enabled leak checking.

In this repository, "definitely lost" blocks in the static-initialization /
meta-protocol singleton machinery (`MetaProtocol::me()`, `MetaPrototype`
registry entries) are pre-existing and intentional — those singletons live
for the life of the process. Do not attribute them to your change.

## When something "worked before", find out when it broke

Do not assume a crash is a long-standing latent bug, and do not assume your
change caused it. Bisect the history:

```sh
git log -S "the exact call that crashes" --oneline -- path/to/file.cc
git show <commit> -- path/to/file.cc
```

This is often faster than reasoning about the code, and it tells you which
commit to cite in the fix.

## Verify, then clean up

- After a fix, run the whole gate, not just the test you were looking at:
  `make` (expect zero warnings) and
  `./ccbuild -test-report -debug -test "$SRC"` (expect exit status 0).
- Verify the *behaviour* the change was meant to produce, not merely that the
  error changed. A different error code is not progress.
- Check `git diff` before committing: no diagnostics, no scratch files, no
  probe sources left behind.
- When editing a large existing document, confirm afterwards that its length
  is plausible (`wc -l`). An edit that was meant to touch one section can
  replace the whole file; `git diff --stat` showing hundreds of deletions in
  a file you only meant to extend is the tell.
