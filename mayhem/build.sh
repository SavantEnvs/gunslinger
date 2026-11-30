#!/usr/bin/env bash
#
# mayhem/build.sh — build this repo's fuzz harness(es). EDIT per repo.
#
# Runs inside the commit image (mayhem/Dockerfile) as `mayhem` in /mayhem. The base image
# (ghcr.io/savantenvs/base) already exports the build contract — use these, don't redefine:
#   CC, CXX             stock clang / clang++
#   LIB_FUZZING_ENGINE  -fsanitize=fuzzer   (link into each harness that has a LLVMFuzzer entry)
#   SANITIZER_FLAGS     -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
#                       (ASan + UBSan, both set to HALT — so Mayhem catches memory AND UB defects)
#   DEBUG_FLAGS         -g -gdwarf-3   (DWARF debug info — always on for fuzz/standalone builds,
#                       independent of the sanitizer off-switch; DWARF version must be < 4)
#   RUST_DEBUG_FLAGS    -C debuginfo=2 -C force-frame-pointers=yes -C llvm-args=-gdwarf-3
#                       (thread through RUSTFLAGS on every cargo-fuzz build)
#   GO_DEBUG_FLAGS      -gcflags=all=-N -l
#                       (thread through go build / go-fuzz-build so the linked ELF keeps symbols)
#   SRC                 /mayhem (the repo source)
#
# Contract: build EVERYTHING here — one runnable binary per fuzz harness, AND the project's test
# suite (so mayhem/test.sh only has to RUN it, never compile). Keep it ADDITIVE (build upstream as
# upstream documents; don't edit upstream files). IMPORTANT: build the PROJECT ITSELF with
# $SANITIZER_FLAGS and $DEBUG_FLAGS (not just the harness) so the fuzzed code is instrumented
# AND carries DWARF < 4 symbols — otherwise ASan/UBSan only see the harness, not the library
# you're trying to find bugs in, and backtraces won't resolve project source lines. Build the TEST
# suite with the project's NORMAL flags (a clean, independent build) so test.sh stays an honest
# functional oracle and won't false-fail on benign UB. Leave the test binary/runner where test.sh
# expects it.
set -euo pipefail

# clang rejects SOURCE_DATE_EPOCH='' (empty) — it must be unset or a valid integer.
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

# Build knobs come from the ENVIRONMENT (overridable), with sane defaults — no if-statements,
# just parameter-expansion fallbacks. Default sanitizers are the base's ASan+UBSan (halting); override
# per build via the Dockerfile's `--build-arg SANITIZER_FLAGS="..."`.
# NB: SANITIZER_FLAGS uses `=` (no colon) on purpose — `=` only fills when the var is UNSET, so an
# explicit EMPTY value (`--build-arg SANITIZER_FLAGS=`) is honored and builds with NO sanitizers
# (useful when you want the program's natural crash / full backtrace, not an ASan report). The other
# knobs use `:=` (default on empty too). MAYHEM_JOBS sets build parallelism (falls back to nproc).
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
# DEBUG_FLAGS carries DWARF debug info INDEPENDENTLY of the sanitizer off-switch (so an empty
# SANITIZER_FLAGS still yields DWARF symbols). DWARF MUST be < 4 (Mayhem triage can't read >=4); clang-19's
# plain `-g` emits DWARF-5, so `-gdwarf-3` is explicit. Apply $DEBUG_FLAGS to the fuzz/harness/standalone
# builds (NOT the test/oracle build). Rust/Go carry the same intent via their language flags below.
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${RUST_DEBUG_FLAGS:=-C debuginfo=2 -C force-frame-pointers=yes -C llvm-args=-gdwarf-3}"
: "${GO_DEBUG_FLAGS:=-gcflags=all=-N -l}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
# COVERAGE_FLAGS: empty by default → no effect on the normal oracle build. Set it via the Dockerfile's
# `--build-arg COVERAGE_FLAGS="-fprofile-instr-generate -fcoverage-mapping"` to instrument the TEST
# build for source-coverage measurement (how much of the project the test suite actually exercises —
# a quality signal for the oracle; complements the anti-reward-hack sabotage check). APPEND it to the
# test build's compile+link flags in step 3 (NOT the fuzz build); after `test.sh` runs, merge with
# `llvm-profdata` and report with `llvm-cov`. Empty value is honored (`=`, not `:=`).
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS RUST_DEBUG_FLAGS GO_DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# gunslinger is header-only (gs.h + util/*.h, bundled externals). The "project build" is one
# implementation TU (mayhem/harnesses/gs_impl.c: GS_IMPL + the util *_IMPL defines + no-op custom
# platform/graphics/audio backends, so no GL/X11/audio device is needed), compiled once with the
# sanitizers and linked into every harness.
#
# UBSan relaxation (recorded in the PR), on the gunslinger + harness compiles only:
#  - shift-base: gs.h's siphash (gs_hash_siphash_bytes, inlined into every gs_hash_table op and used by
#    the style-sheet/pipeline parsers) does `d[3] << 24` on a promoted uint8_t, which UBSan flags for
#    any byte >= 0x80, aborting nearly every input of every target before the parser runs.
#  - nonnull-attribute: gs_gfxt_pipeline_create does memcpy(dst, NULL, 0) for every pipeline without
#    a vertex layout (gs_gfxt.h, layout.attrs copy), which would end every .sf input that lacks one.
# ASan and the rest of UBSan stay on and halting. An explicit empty SANITIZER_FLAGS drops these too.
UBSAN_RELAX=""
case "$SANITIZER_FLAGS" in *undefined*) UBSAN_RELAX="-fno-sanitize=shift-base,nonnull-attribute" ;; esac
B="$SRC/mayhem/build"
mkdir -p "$B"
INC=(-I"$SRC" -I"$SRC/mayhem/harnesses")
CSTD=(-std=gnu99 -w)
H="$SRC/mayhem/harnesses"

# 1) sanitized implementation object + LSan-off hook
$CC "${CSTD[@]}" $SANITIZER_FLAGS $UBSAN_RELAX $DEBUG_FLAGS -fsanitize=fuzzer-no-link -O1 "${INC[@]}" \
    -c "$H/gs_impl.c" -o "$B/gs_impl.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.c" -o "$B/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/standalone_main.o"

# 2) each harness twice: libFuzzer binary + standalone reproducer
build_target() { # <binary name> <harness source> [extra cflags...]
  local name="$1" src="$2"; shift 2
  $CC "${CSTD[@]}" $SANITIZER_FLAGS $UBSAN_RELAX $DEBUG_FLAGS -O1 "${INC[@]}" "$@" -fsanitize=fuzzer-no-link -c "$src" -o "$B/$name.o"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$B/$name.o" "$B/gs_impl.o" "$B/lsan_off.o" \
      -lm -lpthread -ldl -o "$SRC/$name"
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS "$B/standalone_main.o" "$B/$name.o" "$B/gs_impl.o" "$B/lsan_off.o" \
      -lm -lpthread -ldl -o "$SRC/$name-standalone"
}
build_target fuzz_style_sheet "$H/fuzz_style_sheet.c"
build_target fuzz_pipeline    "$H/fuzz_pipeline.c"
build_target fuzz_lexer       "$H/fuzz_lexer.c"
build_target fuzz_label_tag   "$H/fuzz_label_tag.c"
build_target fuzz_gltf        "$H/fuzz_gltf.c"
build_target fuzz_gfxt_gltf   "$H/fuzz_gltf.c" -DGS_FUZZ_GFXT
build_target fuzz_containers  "$H/fuzz_containers.c"

# 3) functional self-test (normal flags, no sanitizers) - mayhem/test.sh runs it
$CC "${CSTD[@]}" -O1 $COVERAGE_FLAGS "${INC[@]}" "$H/selftest.c" "$H/gs_impl.c" -lm -lpthread -ldl -o "$B/gs_selftest"
echo "build.sh: done"
