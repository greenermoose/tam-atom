#!/bin/sh
# tam-atom's promise: a program built on it needs only the C library
# (libc and libm) at run time. libtam and tam-atom link statically.
# make sanitize's binaries also need the sanitizer runtimes; those are
# allowed, nothing else is.
#
#   tests/deps.sh BINARY
set -u
bin=$1
if ! command -v readelf >/dev/null 2>&1; then
	echo "deps: skipped (no readelf)"
	exit 0
fi
needed=$(readelf -d "$bin" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | sort | tr '\n' ' ')
extra=$(printf '%s\n' $needed | grep -v -E '^(libc\.so(\.[0-9]+)?|libm\.so\.[0-9]+|ld-linux.*|ld-musl.*|libasan\.so\.[0-9]+|libubsan\.so\.[0-9]+)$' || true)
if [ -n "$extra" ]; then
	echo "deps: FAILED: $bin needs $needed"
	exit 1
fi
echo "deps: $(basename "$bin") needs only: $needed: ok"
