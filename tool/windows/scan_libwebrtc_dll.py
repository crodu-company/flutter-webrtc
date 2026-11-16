#!/usr/bin/env python3
"""Scan libwebrtc.dll for the log strings that print frame-encryption key
material.

WebRTC m150 up to libwebrtc.m150.7871.04 logs (LS_INFO, in
api/crypto/frame_crypto_transformer.cc, DeriveHkdfSha256FromSecret and
DerivePBKDF2KeyFromRawKey) the secret, the salt and the derived key of every
setRawKey. From libwebrtc.m150.7871.05 the log lines carry lengths only. The
scan does not run the DLL; it looks for the format strings in its bytes.

  scan_libwebrtc_dll.py <path-to-libwebrtc.dll>
      exit 0: none of the leaking strings, all the markers of the fixed code
      exit 1: a leaking string is present, or a marker is missing
  scan_libwebrtc_dll.py --expect-key-logging <path-to-old-libwebrtc.dll>
      negative control: exit 0 only if the leaking strings ARE present
      (proves the scan can see them, e.g. on libwebrtc.m150.7871.03)
  exit 2: usage error or unreadable file

Standard library only. Run with `python3 -I` (or `py -3 -I` on Windows).
"""
import sys

# Format strings of the key-logging lines, as they appear in .03 / .04.
LEAKING = [b"slat << ", b"raw_key ", b"derived_key "]
# Markers that must be present in a DLL with the fixed code: the source file
# of the module (the right DLL was scanned) and the two length-only lines.
REQUIRED = [
    b"frame_crypto_transformer.cc",
    b"Derived HKDF-SHA256 key",
    b"Derived PBKDF2 key",
]


def main(argv):
    args = argv[1:]
    expect_leak = False
    if args and args[0] == "--expect-key-logging":
        expect_leak = True
        args = args[1:]
    if len(args) != 1:
        sys.stderr.write(__doc__)
        return 2
    try:
        with open(args[0], "rb") as f:
            data = f.read()
    except OSError as e:
        sys.stderr.write("cannot read %s: %s\n" % (args[0], e))
        return 2

    leaking = {s: data.count(s) for s in LEAKING}
    required = {s: data.count(s) for s in REQUIRED}
    for s, n in leaking.items():
        print("leaking  %-28r %d" % (s.decode(), n))
    for s, n in required.items():
        print("required %-28r %d" % (s.decode(), n))

    leaks = any(n > 0 for n in leaking.values())
    if expect_leak:
        ok = all(n > 0 for n in leaking.values())
        print("OK: key-logging strings present (negative control)" if ok
              else "FAIL: negative control did not find the key-logging strings")
        return 0 if ok else 1
    missing = [s.decode() for s, n in required.items() if n == 0]
    if leaks or missing:
        print("FAIL: leaking strings present: %s; markers missing: %s"
              % (leaks, missing or "none"))
        return 1
    print("OK: no key-logging strings, fixed-code markers present")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
