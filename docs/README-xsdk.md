# Xbox 360 (xsdk)

wolfSSL for the Xbox 360 through [xsdk](https://github.com/xenosworks/xsdk), a homebrew SDK that builds titles
for the console's retail kernel. This is wolfSSL v5.9.4-stable (upstream commit 30b462553c); the port's changes
are on the `xenon` branch, after its first commit, which is that release's tree as it was.

## Building

Build xsdk first (`make` in its checkout builds `libxsdk.a`), then:

```bash
cmake -S. -Bbuild-xsdk -GNinja -DCMAKE_TOOLCHAIN_FILE=<xsdk>/cmake/xsdk.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-xsdk
```

The library builds static, as does `wolfcrypt/benchmark/benchmark`. `wolfcrypt/test/wolfcrypttest.xex` is a
title, wolfCrypt's own test suite; `programs/xsdk` builds `tls_check`, a title that checks TLS against public hosts
(TLS 1.3 to example.com; badssl.com's good and bad certificates, over TLS 1.2), with `cacert.pem` beside it:

```bash
cmake -Sprograms/xsdk -Bbuild-xsdk-check -GNinja -DCMAKE_TOOLCHAIN_FILE=<xsdk>/cmake/xsdk.cmake \
    -DCMAKE_BUILD_TYPE=Release
cmake --build build-xsdk-check
```

Build against xsdk 9e6de98.

## Notes

-   TLS 1.3 and 1.2, ECC, AES-GCM, ChaCha20-Poly1305, SHA-2 and SHA-3, ML-KEM hybrids: CMake's defaults,
    which `user_settings.h` carries, as the build takes it instead of its own options
    (`WOLFSSL_USER_SETTINGS`), plus `KEEP_PEER_CERT` and `OPENSSL_EXTRA_X509_SMALL` for the check title's
    certificate checks and `WOLFSSL_ALT_CERT_CHAINS` for cross-signed roots. Left to themselves those settings
    would leave out SHA-384 and SHA-512 and stop numbers at 3072 bits, and today's chains need both: ISRG Root
    X1 is a 4096-bit RSA key, so `user_settings.h` says `SP_INT_BITS 4096`.
-   Certificates are checked against the console's clock, which has to be right.
-   Random numbers come from xsdk's `getentropy`, which takes them from the kernel (`wolfcrypt/src/random.c`).
    In Xenia that source returns the same bytes every time, so keys made there aren't secret.
-   Sockets are xsdk's POSIX sockets, IPv4 only.
-   Cell is a 64-bit CPU on a 32-bit ABI: xsdk's GCC defines `__ppc64__`, which wolfSSL's platform detection
    would count as a 64-bit target, so `user_settings.h` says `WC_32BIT_CPU`.
-   The default configuration's `#warning` about timing-attack resistance is fatal under `-Werror`, so
    `user_settings.h` takes `TFM_TIMING_RESISTANT`, `ECC_TIMING_RESISTANT` and `WC_RSA_BLINDING`.
-   Root certificates are the title's to bring. `programs/xsdk/cacert.pem` is Mozilla's bundle as curl publishes
    it (https://curl.se/docs/caextract.html, MPL 2.0), data as of 2026-09-25.
-   An app with its own settings passes its own `user_settings.h` on the include path; xsyncthing's is the
    example (https://github.com/JuggyMcNutty/xsyncthing, `third_party/wolfssl-config`).
