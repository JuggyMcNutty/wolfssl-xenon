# Checks wolfSSL on the Xbox 360 through xsdk (docs/README-xsdk.md). Build xsdk first, then:
#   cmake -S programs/xsdk -B build-xsdk-check -GNinja -DCMAKE_TOOLCHAIN_FILE=<xsdk>/cmake/xsdk.cmake \
#       -DCMAKE_BUILD_TYPE=Release
#   cmake --build build-xsdk-check
cmake_minimum_required(VERSION 3.16)
project(wolfssl_xsdk_checks C)

add_subdirectory(../.. wolfssl)

# TLS 1.3 to public hosts, with cacert.pem beside the title.
add_executable(tls_check tls_check.c)
target_link_libraries(tls_check PRIVATE wolfssl)
if(XSDK)
    # The library's configuration is user_settings.h, kept private to the library target.
    target_compile_definitions(tls_check PRIVATE WOLFSSL_USER_SETTINGS)
endif()
xsdk_add_xex(tls_check)
