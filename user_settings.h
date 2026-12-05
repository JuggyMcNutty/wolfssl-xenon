/* wolfSSL's settings for the Xbox 360 through xsdk (docs/README-xsdk.md). Under xsdk's __XSDK__,
 * everything else is wolfSSL's default: TLS 1.3 and 1.2, ECC, AES-GCM, ChaCha20-Poly1305. */
#ifndef USER_SETTINGS_H
#define USER_SETTINGS_H

#ifdef __XSDK__
	/* TLS 1.3, ECC, AES-GCM and ChaCha20: WOLFSSL_USER_SETTINGS replaces the build's options, which is
	 * where CMake and configure enable them by default. */
	#define WOLFSSL_TLS13
	#define HAVE_ECC
	#define HAVE_AESGCM
	#define HAVE_CHACHA
	#define HAVE_POLY1305
	#define HAVE_TLS_EXTENSIONS
	#define HAVE_SUPPORTED_CURVES
	#define HAVE_FFDHE_2048
	#define HAVE_HKDF
	/* Public roots are cross-signed now (example.com's chain, as of 2026-12), and verification of them
	 * needs the alternate-chain mode. */
	#define WOLFSSL_ALT_CERT_CHAINS
	#define WC_RSA_PSS
	#define WOLFSSL_PSS_LONG_SALT
	#define HAVE_AEAD
	#define HAVE_SNI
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
	/* Timing-attacking resistance; the default configuration's #warning demands it under -Werror. */
	#define TFM_TIMING_RESISTANT
	#define ECC_TIMING_RESISTANT
	#define WC_RSA_BLINDING
#endif

#endif
