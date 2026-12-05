/* wolfSSL's settings for the Xbox 360 through xsdk (docs/README-xsdk.md), under xsdk's __XSDK__:
 * CMake's default build (TLS 1.3 and 1.2, ECC, RSA, AES-GCM, ChaCha20-Poly1305, SHA-2 and SHA-3, ML-KEM
 * hybrids), with the console's platform in place of the host's. */
#ifndef USER_SETTINGS_H
#define USER_SETTINGS_H

#ifdef __XSDK__
	/* WOLFSSL_USER_SETTINGS replaces the build's options, so CMake's defaults are here: what its
	 * default build defines, less the host's platform options. Without SHA-384 and SHA-512, for one,
	 * today's certificate chains don't verify. */
	#define WOLFSSL_TLS13
	#define HAVE_TLS_EXTENSIONS
	#define HAVE_SUPPORTED_CURVES
	#define HAVE_EXTENDED_MASTER
	#define HAVE_ENCRYPT_THEN_MAC
	#define HAVE_SNI
	#define HAVE_FFDHE_2048
	#define HAVE_DH_DEFAULT_PARAMS
	#define HAVE_HKDF
	#define HAVE_HASHDRBG
	#define HAVE_ECC
	#define ECC_SHAMIR
	#define TFM_ECC256
	#define ECC_MIN_KEY_SZ 224
	#define HAVE_AESGCM
	#define GCM_TABLE_4BIT
	#define HAVE_CHACHA
	#define HAVE_POLY1305
	#define HAVE_ONE_TIME_AUTH
	/* Numbers to 4096 bits, as CMake's build has them: ISRG Root X1, which Let's Encrypt's chains end
	 * at, is a 4096-bit RSA key, and the default for these settings would stop at 3072. */
	#define WOLFSSL_SP_MATH_ALL
	#define SP_INT_BITS 4096
	#define WOLFSSL_SHA224
	#define WOLFSSL_SHA384
	#define WOLFSSL_SHA512
	#define WOLFSSL_SHA3
	#define WOLFSSL_SHAKE128
	#define WOLFSSL_SHAKE256
	#define WOLFSSL_HAVE_MLKEM
	#define WOLFSSL_PQC_HYBRIDS
	#define WOLFSSL_TLS_NO_MLKEM_STANDALONE
	#define WOLFSSL_BASE64_ENCODE
	#define WOLFSSL_ASN_PRINT
	#define WC_NO_ASYNC_THREADING
	#define NO_DES3
	#define NO_DES3_TLS_SUITES
	#define NO_DSA
	#define NO_MD4
	#define NO_MD5
	#define NO_OLD_TLS
	#define NO_PSK
	#define NO_RC4
	/* Public roots are cross-signed now (example.com's chain, as of 2026-12), and verification of them
	 * needs the alternate-chain mode. */
	#define WOLFSSL_ALT_CERT_CHAINS
	#define WC_RSA_PSS
	#define WOLFSSL_PSS_LONG_SALT
	/* wolfSSL_get_peer_certificate keeps the peer's certificate, and the small X.509 compatibility layer
	 * gives wolfSSL_get_verify_result and wolfSSL_X509_free, which the check title uses. */
	#define KEEP_PEER_CERT
	#define OPENSSL_EXTRA_X509_SMALL
	/* Xenon: 32-bit ABI, big-endian, newlib, xsdk's POSIX sockets and pthreads. */
	#define BIG_ENDIAN_ORDER
	#define SIZEOF_LONG 4
	#define SIZEOF_LONG_LONG 8
	#define WOLFSSL_NO_ASM
	/* Cell is a 64-bit CPU on a 32-bit ABI: xsdk's GCC defines __ppc64__ and _ARCH_PPC64, and wolfSSL's
	 * platform detection would count that as a 64-bit target. */
	#define WC_32BIT_CPU
	#define NO_WRITEV
	#define WOLFSSL_NO_IPV6
	#define WOLFSSL_PTHREADS
	#define HAVE_PTHREAD
	/* tls13.c calls gettimeofday but only includes <sys/time.h> on a few OSes. */
	#include <sys/time.h>
	/* Timing-attack resistance; the default configuration's #warning demands it under -Werror. */
	#define TFM_TIMING_RESISTANT
	#define ECC_TIMING_RESISTANT
	#define WC_RSA_BLINDING
#endif

#endif
