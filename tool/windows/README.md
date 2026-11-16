# Windows: libwebrtc pin and key-logging scan (CRODU fork)

The Windows (and Linux) plugin downloads a prebuilt `libwebrtc` at configure
time (`third_party/libwebrtc_version.ini`, `third_party/CMakeLists.txt`).

## Pin

`binary_version` is `libwebrtc.m150.7871.07`. The Windows archives are pinned
by SHA-256 (`sha256_win_x64`, `sha256_win_arm64`): configure fails when the
downloaded archive, or one left in `third_party/downloads/` by an earlier
version, has another hash, and when the key for the architecture is missing.

When bumping `binary_version`, recompute both (never copy a hash from a web
page, hash the archive you downloaded):

    curl -fLO https://github.com/webrtc-sdk/libwebrtc/releases/download/<tag>/libwebrtc-win-x64-release.zip
    sha256sum libwebrtc-win-x64-release.zip

## Scan: no key material in the log strings

`libwebrtc.m150.7871.03` and `.04` log the secret, salt and derived key of
every `setRawKey` (LS_INFO, `frame_crypto_transformer.cc`); `.05` and later do
not. `scan_libwebrtc_dll.py` checks the DLL bytes (it does not run it) and
works on any OS. After a Windows build, in the application's CI:

    python3 -I tool/windows/scan_libwebrtc_dll.py build/windows/x64/runner/Release/libwebrtc.dll

Exit 0 = no leaking format strings and the markers of the fixed code are
present; exit 1 fails the build. Negative control (an old DLL must be flagged):

    python3 -I tool/windows/scan_libwebrtc_dll.py --expect-key-logging <libwebrtc.m150.7871.03 DLL>

The scan covers the library only; it does not prove that nothing else writes
the key. It is tied to the m150 format strings: after a bump to another WebRTC
milestone, run it on the new DLL by hand first.
