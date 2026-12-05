/* Checks TLS on the Xbox 360 through xsdk (docs/README-xsdk.md): it shakes hands with public hosts
 * over xsdk's sockets, checking each certificate against cacert.pem beside the title, and logs PASS
 * or FAIL for each check, then "checks: <n> passed, <m> failed". example.com is TLS 1.3; badssl.com
 * is TLS 1.2 only, so the client negotiates down to it. */

#include <wolfssl/ssl.h>

#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define CA_BUNDLE "cacert.pem"
#define VERSION_SIZE 16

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

/* Shakes hands with host, the SNI set to host, and reports the handshake, the certificate's
 * verification and its name. badssl.com's front end resets some connections, so a handshake that
 * dies on the socket is retried a couple of times. */
static void visit(WOLFSSL_CTX *ctx, const char *host, int *handshake, int *verify, int *name,
                  char version[VERSION_SIZE])
{
	int fd;
	WOLFSSL *ssl;
	WOLFSSL_X509 *cert;
	int ret;
	int err;
	int i;
	char buffer[WOLFSSL_MAX_ERROR_SZ];
	const int attempts = 3;

	*handshake = 0;
	*verify = -1;
	*name = -1;
	ssl = NULL;
	for (i = 0; i < attempts; i++) {
		if (i > 0)
			sleep(1);
		fd = connect_host(host);
		if (fd < 0) {
			if (i + 1 < attempts)
				continue;
			printf("tls: %s: cannot connect: %s\n", host, strerror(errno));
			return;
		}
		ssl = wolfSSL_new(ctx);
		if (!ssl || wolfSSL_set_fd(ssl, fd) != WOLFSSL_SUCCESS ||
		    wolfSSL_UseSNI(ssl, WOLFSSL_SNI_HOST_NAME, host, (word16)strlen(host)) != WOLFSSL_SUCCESS) {
			printf("tls: %s: cannot set up the connection\n", host);
			wolfSSL_free(ssl);
			close(fd);
			return;
		}
		ret = wolfSSL_connect(ssl);
		*verify = (int)wolfSSL_get_verify_result(ssl);
		err = wolfSSL_get_error(ssl, ret);
		if (ret == WOLFSSL_SUCCESS || err != SOCKET_ERROR_E)
			break;
		printf("tls: %s: the connection was reset, trying again\n", host);
		wolfSSL_shutdown(ssl);
		wolfSSL_free(ssl);
		close(fd);
		ssl = NULL;
	}
	if (!ssl) {
		printf("tls: %s: the handshake failed: %s\n", host,
		       wolfSSL_ERR_error_string((unsigned long)SOCKET_ERROR_E, buffer));
		return;
	}
	if (ret != WOLFSSL_SUCCESS) {
		printf("tls: %s: the handshake failed: %s, the certificate: %s\n", host,
		       wolfSSL_ERR_error_string((unsigned long)err, buffer),
		       wolfSSL_ERR_error_string((unsigned long)*verify, buffer));
	}
	else {
		*handshake = 1;
		snprintf(version, VERSION_SIZE, "%s", wolfSSL_get_version(ssl));
		printf("tls: %s: %s\n", host, version);
		cert = wolfSSL_get_peer_certificate(ssl);
		if (cert) {
			*name = wolfSSL_X509_check_host(cert, host, 0, 0, NULL);
			wolfSSL_X509_free(cert);
		}
	}
	wolfSSL_shutdown(ssl);
	wolfSSL_free(ssl);
	close(fd);
}

int main(void)
{
	WOLFSSL_METHOD *method;
	WOLFSSL_CTX *ctx;
	int handshake;
	int verify;
	int name;
	char version[VERSION_SIZE] = "";

	printf("wolfSSL tls check\n");
	method = wolfSSLv23_client_method();
	ctx = wolfSSL_CTX_new(method);
	if (!ctx) {
		check("tls: the client method", 0);
		return 1;
	}
	wolfSSL_CTX_set_verify(ctx, WOLFSSL_VERIFY_PEER, NULL);
	check("tls: " CA_BUNDLE " beside the title loads",
	      wolfSSL_CTX_load_verify_locations(ctx, CA_BUNDLE, NULL) == WOLFSSL_SUCCESS);

	visit(ctx, "example.com", &handshake, &verify, &name, version);
	check("tls: example.com over TLS 1.3, its certificate checked and its name right",
	      handshake && verify == 0 && name == 1 && strcmp(version, "TLSv1.3") == 0);

	/* badssl.com serves each kind of bad certificate, and a good one. */
	visit(ctx, "badssl.com", &handshake, &verify, &name, version);
	check("tls: badssl.com's own certificate is accepted", handshake && verify == 0 && name == 1);
	visit(ctx, "wrong.host.badssl.com", &handshake, &verify, &name, version);
	check("tls: a certificate for another name is refused", handshake && verify == 0 && name == 0);
	visit(ctx, "expired.badssl.com", &handshake, &verify, &name, version);
	check("tls: an expired certificate is refused", !handshake && verify != 0);
	visit(ctx, "self-signed.badssl.com", &handshake, &verify, &name, version);
	check("tls: a self-signed certificate is refused", !handshake && verify != 0);

	printf("checks: %d passed, %d failed\n", passed, failed);
	wolfSSL_CTX_free(ctx);
	return failed == 0 ? 0 : 1;
}
