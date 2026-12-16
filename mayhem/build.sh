#!/usr/bin/env bash
#
# mayhem/build.sh — build PORKCHOP's fuzz harnesses and its native unit tests.
#
# PORKCHOP is ESP32-S3 Arduino firmware; nothing in src/ links on Linux as a whole. Each harness
# compiles the REAL parser translation units from src/ (sanitized, DWARF 3) against host stand-ins
# for the Arduino/ESP-IDF/M5 headers in mayhem/stubs/, and drives them through the device's own
# entry points (the promiscuous RX callback, the UART read loops). Libraries upstream pulls from
# the PlatformIO registry are baked into the image under /opt/toolchains/deps (mayhem/Dockerfile):
# ArduinoJson (header-only), TinyGPSPlus (compiled here with the fuzz flags: it is the NMEA parser
# the GPS target fuzzes) and Unity (upstream's unit-test framework, for the test build).
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:?STANDALONE_FUZZ_MAIN must point at the run-once driver (set by the base image)}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

: "${PORKCHOP_DEPS:=/opt/toolchains/deps}"
ARDUINOJSON="$PORKCHOP_DEPS/arduinojson-7.4.2/src"
TINYGPS="$PORKCHOP_DEPS/tinygpsplus-1.0.3/src"
UNITY="$PORKCHOP_DEPS/unity-2.6.0/src"

cd "$SRC"
B="$SRC/mayhem/build"      # objects (gitignored by mayhem/.gitignore)
OUT="$SRC/mayhem/out"      # fuzzers, standalone reproducers, test runners (gitignored)
mkdir -p "$B/fuzz" "$B/test" "$OUT"

CXXSTD="-std=c++17"
INC=(-I"$SRC/mayhem/stubs" -I"$ARDUINOJSON/src" -I"$TINYGPS/src" -I"$SRC/src" -I"$SRC/src/core")
FUZZ_FLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS -O1"

# 1) Sanitized objects: the upstream TUs under test, the host stand-ins, TinyGPSPlus, lsan_off.
obj() {  # obj <source> [extra flags...] -> prints the object path; compiles it (fuzz flags + coverage)
  local src="$1" o; shift
  o="$B/fuzz/$(echo "${src#"$SRC"/}" | tr '/' '_').o"
  # shellcheck disable=SC2086
  $CXX $CXXSTD $FUZZ_FLAGS -fsanitize=fuzzer-no-link "$@" "${INC[@]}" -c "$src" -o "$o"
  echo "$o"
}
declare -A O
for s in src/modes/oink.cpp src/modes/pigsync_mode.cpp src/core/network_recon.cpp src/core/janus_hog.cpp src/core/heap_gates.cpp \
         src/core/sd_layout.cpp src/gps/gps.cpp src/core/config.cpp \
         src/modes/do_no_ham.cpp src/modes/spectrum.cpp src/core/oui.cpp src/web/xfer_server.cpp \
         src/web/wigle.cpp src/web/wpasec.cpp src/core/tls.cpp mayhem/stubs/net_env.cpp mayhem/fuzz_wigle.cpp mayhem/fuzz_wpasec.cpp \
         mayhem/stubs/stub_runtime.cpp mayhem/stubs/porkchop_env.cpp mayhem/stubs/config_env.cpp \
         mayhem/stubs/xfer_env.cpp mayhem/fuzz_do_no_ham.cpp mayhem/fuzz_spectrum.cpp mayhem/fuzz_xfer_server.cpp \
         mayhem/lsan_off.cc mayhem/fuzz_config.cpp \
         mayhem/fuzz_network_recon.cpp mayhem/fuzz_janus_hog.cpp mayhem/fuzz_gps_nmea.cpp \
         mayhem/fuzz_oink.cpp mayhem/fuzz_pigsync.cpp mayhem/fuzz_boar_bros.cpp; do
  O[$s]=$(obj "$SRC/$s")
done
# TinyGPSPlus is the NMEA parser the GPS/C5 targets drive. Its TinyGPSPlus::parseDecimal() does
# `100 * atol(term)` in int32 and overflows on any long numeric field, within seconds of fuzzing,
# which would stop every GPS input at the library. Only that UBSan check is relaxed, on this one
# third-party TU; ASan and the rest of UBSan stay on and halting.
O[tinygps]=$(obj "$TINYGPS/src/TinyGPS++.cpp" -fno-sanitize=signed-integer-overflow)
ENV_OBJS="${O[mayhem/stubs/stub_runtime.cpp]} ${O[mayhem/stubs/porkchop_env.cpp]} ${O[mayhem/lsan_off.cc]}"

# Standalone driver as C (so its LLVMFuzzerTestOneInput reference keeps C linkage).
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/fuzz/standalone_main.o"

# 2) Link each harness twice: libFuzzer binary + run-once standalone reproducer.
link() {  # link <name> <objects...>
  local name="$1"; shift
  # shellcheck disable=SC2086
  $CXX $FUZZ_FLAGS $LIB_FUZZING_ENGINE "$@" $ENV_OBJS -o "$OUT/$name"
  # shellcheck disable=SC2086
  $CXX $FUZZ_FLAGS "$B/fuzz/standalone_main.o" "$@" $ENV_OBJS -o "$OUT/$name-standalone"
}
# Config storage: default settings (config_env), except for the config-loader target itself.
CFG="${O[mayhem/stubs/config_env.cpp]}"
link fuzz_config "${O[mayhem/fuzz_config.cpp]}" "${O[src/core/config.cpp]}" "${O[src/core/sd_layout.cpp]}"
link fuzz_network_recon "${O[mayhem/fuzz_network_recon.cpp]}" "${O[src/core/network_recon.cpp]}" "$CFG"
link fuzz_gps_nmea "${O[mayhem/fuzz_gps_nmea.cpp]}" "${O[src/gps/gps.cpp]}" "${O[tinygps]}" "$CFG"
link fuzz_janus_hog "${O[mayhem/fuzz_janus_hog.cpp]}" "${O[src/core/janus_hog.cpp]}" \
  "${O[src/core/network_recon.cpp]}" "${O[src/core/heap_gates.cpp]}" "${O[src/core/sd_layout.cpp]}" \
  "${O[src/gps/gps.cpp]}" "${O[tinygps]}" "$CFG"
link fuzz_pigsync "${O[mayhem/fuzz_pigsync.cpp]}" "${O[src/modes/pigsync_mode.cpp]}" "${O[src/modes/oink.cpp]}" \
  "${O[src/core/network_recon.cpp]}" "${O[src/core/janus_hog.cpp]}" "${O[src/core/heap_gates.cpp]}" \
  "${O[src/core/sd_layout.cpp]}" "${O[src/gps/gps.cpp]}" "${O[tinygps]}" "$CFG"
link fuzz_boar_bros "${O[mayhem/fuzz_boar_bros.cpp]}" "${O[src/modes/oink.cpp]}" \
  "${O[src/core/network_recon.cpp]}" "${O[src/core/janus_hog.cpp]}" "${O[src/core/heap_gates.cpp]}" \
  "${O[src/core/sd_layout.cpp]}" "${O[src/gps/gps.cpp]}" "${O[tinygps]}" "$CFG"
link fuzz_oink "${O[mayhem/fuzz_oink.cpp]}" "${O[src/modes/oink.cpp]}" "${O[src/core/network_recon.cpp]}" \
  "${O[src/core/janus_hog.cpp]}" "${O[src/core/heap_gates.cpp]}" "${O[src/core/sd_layout.cpp]}" \
  "${O[src/gps/gps.cpp]}" "${O[tinygps]}" "$CFG"
# Two more 802.11 parsers with their own IE/RSN/EAPOL walks (passive DNH mode, spectrum view).
link fuzz_do_no_ham "${O[mayhem/fuzz_do_no_ham.cpp]}" "${O[src/modes/do_no_ham.cpp]}" "${O[src/core/network_recon.cpp]}" \
  "${O[src/core/janus_hog.cpp]}" "${O[src/core/heap_gates.cpp]}" "${O[src/core/sd_layout.cpp]}" \
  "${O[src/gps/gps.cpp]}" "${O[tinygps]}" "$CFG"
link fuzz_spectrum "${O[mayhem/fuzz_spectrum.cpp]}" "${O[src/modes/spectrum.cpp]}" "${O[src/modes/oink.cpp]}" \
  "${O[src/core/oui.cpp]}" "${O[src/core/network_recon.cpp]}" "${O[src/core/janus_hog.cpp]}" \
  "${O[src/core/heap_gates.cpp]}" "${O[src/core/sd_layout.cpp]}" "${O[src/gps/gps.cpp]}" "${O[tinygps]}" "$CFG"
# The on-device HTTP file server (XFER), with the real config.cpp behind /api/creds.
link fuzz_xfer_server "${O[mayhem/fuzz_xfer_server.cpp]}" "${O[src/web/xfer_server.cpp]}" "${O[src/core/config.cpp]}" \
  "${O[src/core/sd_layout.cpp]}" "${O[src/core/heap_gates.cpp]}" "${O[mayhem/stubs/xfer_env.cpp]}"
# HTTPS reply parsing of the WiGLE / WPA-SEC clients (setInsecure(): the network path controls the bytes).
link fuzz_wigle "${O[mayhem/fuzz_wigle.cpp]}" "${O[src/web/wigle.cpp]}" "${O[src/core/tls.cpp]}" \
  "${O[src/core/heap_gates.cpp]}" "${O[src/core/sd_layout.cpp]}" "${O[src/core/network_recon.cpp]}" \
  "${O[mayhem/stubs/net_env.cpp]}" "$CFG"
link fuzz_wpasec "${O[mayhem/fuzz_wpasec.cpp]}" "${O[src/web/wpasec.cpp]}" "${O[src/core/tls.cpp]}" \
  "${O[src/core/heap_gates.cpp]}" "${O[src/core/sd_layout.cpp]}" "${O[src/core/network_recon.cpp]}" \
  "${O[mayhem/stubs/net_env.cpp]}" "$CFG"

# 3) Upstream's native unit tests (test/test_*/, PlatformIO `env:native`: Unity, -std=c++17,
#    UNITY_INCLUDE_DOUBLE/FLOAT), with normal flags. One runner per suite, as `pio test` builds.
TFLAGS="-O1 $COVERAGE_FLAGS -DUNITY_INCLUDE_DOUBLE -DUNITY_INCLUDE_FLOAT"
# shellcheck disable=SC2086
$CC $TFLAGS -I"$UNITY/src" -c "$UNITY/src/unity.c" -o "$B/test/unity.o"
for d in test/test_*/; do
  t=$(basename "$d")
  # shellcheck disable=SC2086
  $CXX $CXXSTD $TFLAGS -I"$UNITY/src" -I"$SRC/test" "$d"*.cpp "$B/test/unity.o" -lm -o "$OUT/$t"
done

echo "built: $(ls "$OUT" | tr '\n' ' ')"
