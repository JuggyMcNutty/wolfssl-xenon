/* Checks TLS on the Xbox 360 through xsdk (docs/README-xsdk.md): it shakes hands with public hosts
 * over xsdk's sockets, checking each certificate against cacert.pem beside the title and its name
 * against the host's, and logs PASS or FAIL for each check, then "checks: <n> passed, <m> failed".
 * example.com is TLS 1.3; badssl.com is TLS 1.2 only, so the client negotiates down to it. */

#include <wolfssl/ssl.h>

#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define CA_BUNDLE "cacert.pem"
#define VERSION_SIZE 16
#define ATTEMPTS 3

struct outcome {
	int error;                  /* wolfSSL's error for the handshake, 0 when it was made */
	long verify;                /* the certificate's verification, an X509_V_ERR, 0 when good */
	char version[VERSION_SIZE]; /* the protocol agreed on, when the handshake was made */
};

static int passed;
static int failed;

static void check(const char *name, int ok)
{
	printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
	if (ok)
		passed++;
	else
		failed++;
}

/* Connects to host on port 443. Returns the socket, or -1. */
static int connect_host(const char *host)
{
	struct addrinfo hints;
	struct addrinfo *result;
	struct addrinfo *p;
	int fd = -1;

	memset(&hints, 0, sizeof hints);
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	if (getaddrinfo(host, "443", &hints, &result) != 0)
		return -1;
	for (p = result; p; p = p->ai_next) {
		fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
		if (fd >= 0 && connect(fd, p->ai_addr, p->ai_addrlen) == 0)
			break;
		if (fd >= 0)
			close(fd);
		fd = -1;
	}
	freeaddrinfo(result);
	return fd;
}

/* Shakes hands with host once, the SNI set to host and the certificate's name checked against it. */
static void shake(WOLFSSL_CTX *ctx, const char *host, struct outcome *out)
{
	int fd;
	WOLFSSL *ssl;

	fd = connect_host(host);
	if (fd < 0) {
		printf("tls: %s: cannot connect: %s\n", host, strerror(errno));
		out->error = SOCKET_ERROR_E;
		return;
	}
	ssl = wolfSSL_new(ctx);
	if (!ssl || wolfSSL_set_fd(ssl, fd) != WOLFSSL_SUCCESS ||
	    wolfSSL_UseSNI(ssl, WOLFSSL_SNI_HOST_NAME, host, (word16)strlen(host)) != WOLFSSL_SUCCESS ||
	    wolfSSL_check_domain_name(ssl, host) != WOLFSSL_SUCCESS) {
		printf("tls: %s: cannot set up the connection\n", host);
		out->error = WOLFSSL_FATAL_ERROR;
	}
	else if (wolfSSL_connect(ssl) == WOLFSSL_SUCCESS) {
		snprintf(out->version, sizeof out->version, "%s", wolfSSL_get_version(ssl));
		out->verify = wolfSSL_get_verify_result(ssl);
		wolfSSL_shutdown(ssl);
	}
	else {
		out->error = wolfSSL_get_error(ssl, WOLFSSL_FATAL_ERROR);
		out->verify = wolfSSL_get_verify_result(ssl);
	}
	wolfSSL_free(ssl);
	close(fd);
}

/* Shakes hands with host and logs how it went. badssl.com's front end resets some connections
 * after the ClientHello, so a handshake that fails on the socket is tried again, ATTEMPTS in all. */
static void visit(WOLFSSL_CTX *ctx, const char *host, struct outcome *out)
{
	char error[WOLFSSL_MAX_ERROR_SZ];
	char verify[WOLFSSL_MAX_ERROR_SZ];
	int i;

	for (i = 0; i < ATTEMPTS; i++) {
		memset(out, 0, sizeof *out);
		if (i > 0) {
			printf("tls: %s: the connection failed, trying again\n", host);
			sleep(1);
		}
		shake(ctx, host, out);
		if (out->error != SOCKET_ERROR_E)
			break;
	}
	if (out->error == 0)
		printf("tls: %s: %s\n", host, out->version);
	else
		printf("tls: %s: the handshake failed: %s; the certificate: %s\n", host,
		       wolfSSL_ERR_error_string((unsigned long)out->error, error),
		       out->verify == WOLFSSL_X509_V_OK ? "its chain verifies" :
		       wolfSSL_ERR_error_string((unsigned long)out->verify, verify));
}

int main(void)
{
	WOLFSSL_CTX *ctx;
	struct outcome out;

	printf("wolfSSL tls check\n");
	if (wolfSSL_Init() != WOLFSSL_SUCCESS) {
		check("tls: wolfSSL initializes", 0);
		return 1;
	}
	ctx = wolfSSL_CTX_new(wolfSSLv23_client_method());
	if (!ctx) {
		check("tls: a client context", 0);
		wolfSSL_Cleanup();
		return 1;
	}
	wolfSSL_CTX_set_verify(ctx, WOLFSSL_VERIFY_PEER, NULL);
	check("tls: " CA_BUNDLE " beside the title loads",
	      wolfSSL_CTX_load_verify_locations(ctx, CA_BUNDLE, NULL) == WOLFSSL_SUCCESS);

	visit(ctx, "example.com", &out);
	check("tls: example.com over TLS 1.3, its certificate checked and its name right",
	      out.error == 0 && out.verify == WOLFSSL_X509_V_OK && strcmp(out.version, "TLSv1.3") == 0);

	/* badssl.com serves each kind of bad certificate, and a good one. */
	visit(ctx, "badssl.com", &out);
	check("tls: badssl.com's own certificate is accepted",
	      out.error == 0 && out.verify == WOLFSSL_X509_V_OK);
	visit(ctx, "wrong.host.badssl.com", &out);
	check("tls: a certificate for another name is refused", out.error == DOMAIN_NAME_MISMATCH);
	visit(ctx, "expired.badssl.com", &out);
	check("tls: an expired certificate is refused",
	      out.error != 0 && out.verify == WOLFSSL_X509_V_ERR_CERT_HAS_EXPIRED);
	visit(ctx, "self-signed.badssl.com", &out);
	check("tls: a self-signed certificate is refused",
	      out.error != 0 && out.verify != WOLFSSL_X509_V_OK);

	printf("checks: %d passed, %d failed\n", passed, failed);
	wolfSSL_CTX_free(ctx);
	wolfSSL_Cleanup();
	return failed == 0 ? 0 : 1;
}
