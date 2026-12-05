# wolfSSL for the Xbox 360

**TLS 1.3 for Xbox 360 homebrew.** This is [wolfSSL](https://github.com/wolfSSL/wolfssl) v5.9.4-stable, ported to
build for RGH/JTAG consoles with [xsdk](https://github.com/xenosworks/xsdk), an open-source homebrew SDK that targets
the retail kernel. Titles link it as a static library and get TLS 1.3 and 1.2 over xsdk's sockets.

> **Unofficial.** This port is not affiliated with or endorsed by wolfSSL Inc. It is not affiliated with or endorsed
> by Microsoft either. Xbox and Xbox 360 are trademarks of Microsoft.

## Status

**Working.** Everything below was verified on a real JTAG Xbox 360 (Jasper) running the titles under xbdm.

| Area | State |
|---|---|
| Library, built through upstream's CMake | done; no warnings under `-Wall -Wextra -Werror` |
| wolfCrypt test suite (`wolfcrypttest.xex`) | every test passes on the console |
| TLS 1.3 with certificate and name checks (`tls_check.xex`) | 6 of 6 checks pass on the console |
| TLS 1.2 fallback | done; verified against badssl.com |
| Benchmark (`benchmark`) | builds; not run on the console yet |

## How it works

The port changes as little of upstream as it can. Everything is on the `xenon` branch. The branch's first commit is
the v5.9.4-stable tree as released (upstream commit `30b462553c`), and each later commit is one step of the port.

- **`user_settings.h`** at the root is the configuration. Under xsdk the build takes it instead of its own options
  (`WOLFSSL_USER_SETTINGS`), so it carries what CMake's default build turns on: TLS 1.3 and 1.2, ECC, RSA, AES-GCM,
  ChaCha20-Poly1305, SHA-2 and SHA-3, and ML-KEM hybrids. It adds the console's platform and the X.509 functions
  the check title uses.
- **`wolfcrypt/src/random.c`** seeds the random generator from xsdk's `getentropy`, which reads the kernel's
  `XeCryptRandom`.
- **`CMakeLists.txt`** turns on user settings when it sees xsdk's toolchain, leaves out the examples, and builds the
  wolfCrypt test suite as a title (`.xex`).
- **`programs/xsdk/`** builds `tls_check`, a title that checks TLS against public hosts and logs `PASS` or `FAIL` for
  each check.

## Console limitations

- **IPv4 only.** xsdk's sockets have no IPv6.
- **Bring your own roots.** The console has no certificate store. A title ships its own bundle, as `tls_check` does
  with `cacert.pem`.
- **Set the clock.** Certificates are checked against the console's clock, so it has to be right.
- **Xenia isn't secure.** Xenia's `XeCryptRandom` fills the buffer with a fixed byte, so keys made there are for
  testing only.

## Building

Build xsdk first (`make` in its checkout builds `libxsdk.a`). This port is tested against xsdk `9e6de98`. Then, on
Linux:

```sh
cmake -S . -B build-xsdk -G Ninja -DCMAKE_TOOLCHAIN_FILE=<xsdk>/cmake/xsdk.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-xsdk      # libwolfssl.a, wolfcrypt/test/wolfcrypttest.xex, wolfcrypt/benchmark/benchmark

cmake -S programs/xsdk -B build-xsdk-check -G Ninja -DCMAKE_TOOLCHAIN_FILE=<xsdk>/cmake/xsdk.cmake \
    -DCMAKE_BUILD_TYPE=Release
cmake --build build-xsdk-check    # tls_check.xex
```

## Running on the console

Copy a title to the console, for example over FTP to `hdd:\Apps\wolfssl\`, and launch it from the dashboard. Put
`programs/xsdk/cacert.pem` beside `tls_check.xex`. Each title writes its log beside it, as `wolfcrypttest.log` or
`tls_check.log`. `tls_check` ends with:

```
checks: 6 passed, 0 failed
```

It shakes hands with example.com over TLS 1.3 and expects that to pass. Then it tries badssl.com, which is TLS 1.2
only. badssl.com's own certificate must be accepted, and its wrong-name, expired and self-signed certificates must be
refused. badssl.com resets some connections, so each host gets up to three tries.

## Using it in a title

Link the `wolfssl` target and define `WOLFSSL_USER_SETTINGS` for your own sources, as `programs/xsdk/CMakeLists.txt`
does. A title with its own settings puts its own `user_settings.h` on the include path, and its own seed function
(`CUSTOM_RAND_GENERATE_SEED`) takes the place of `getentropy`.
[xsyncthing](https://github.com/JuggyMcNutty/xsyncthing) does both, in `third_party/wolfssl-config`.

## Notes

- **The settings.** Without `user_settings.h`'s defaults, SHA-384, SHA-512 and numbers over 3072 bits would be left
  out, and current certificate chains need all three. ISRG Root X1, the root Let's Encrypt chains end at, is a
  4096-bit RSA key, hence `SP_INT_BITS 4096`. `WOLFSSL_ALT_CERT_CHAINS` handles cross-signed roots.
- **A 64-bit CPU on a 32-bit ABI.** xsdk's GCC defines `_ARCH_PPC64`, which wolfSSL would take as a 64-bit target, so
  `user_settings.h` sets `WC_32BIT_CPU`.
- **Timing resistance.** wolfSSL's `#warning` asking for it is fatal under `-Werror`, so `user_settings.h` sets
  `TFM_TIMING_RESISTANT`, `ECC_TIMING_RESISTANT` and `WC_RSA_BLINDING`.
- **The test title** is built without `__unix__`, which xsdk's GCC defines. Otherwise the RNG lock tests would need
  `pipe()`, which the console lacks. Its keys and certificates are built in rather than read from `./certs`.

## Layout

```
user_settings.h        the configuration under xsdk
wolfcrypt/src/random.c seeding from getentropy
CMakeLists.txt         xsdk defaults and the test title
programs/xsdk/         tls_check and its CA bundle
docs/README-xsdk.md    this file
```

## Licence

GPL-3.0, as upstream wolfSSL (see [COPYING](../COPYING) and [LICENSING](../LICENSING)). `programs/xsdk/cacert.pem`
is Mozilla's CA bundle as curl publishes it (https://curl.se/docs/caextract.html), MPL-2.0, data as of 2026-09-25.
