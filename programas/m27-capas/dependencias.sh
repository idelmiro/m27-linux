#!/bin/bash
# dependencias.sh PASTA ARM.CMAKE: baixa e compila mbedTLS e curl estáticos em PASTA/pc e PASTA/arm
set -eu; D=$1; ARM=$2; M=3.6.8; C=8.24.0; mkdir -p "$D"; cd "$D"
curl -fsL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-$M/mbedtls-$M.tar.bz2 | tar xj
curl -fsL https://github.com/curl/curl/releases/download/curl-${C//./_}/curl-$C.tar.xz | tar xJ
python3 mbedtls-$M/scripts/config.py -f mbedtls-$M/include/mbedtls/mbedtls_config.h set MBEDTLS_PLATFORM_TIME_ALT
um() { a=$1; T=; [ $a = arm ] && T=-DCMAKE_TOOLCHAIN_FILE=$ARM
cmake -S mbedtls-$M -B b-$a $T -DCMAKE_BUILD_TYPE=Release -DENABLE_PROGRAMS=OFF -DENABLE_TESTING=OFF -DCMAKE_INSTALL_PREFIX="$D/$a"; cmake --build b-$a -j4 --target install
cmake -S curl-$C -B c-$a $T -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DBUILD_STATIC_LIBS=ON -DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF -DHTTP_ONLY=ON -DCURL_USE_MBEDTLS=ON -DCURL_USE_LIBPSL=OFF -DCURL_USE_LIBSSH2=OFF -DUSE_LIBIDN2=OFF -DUSE_NGHTTP2=OFF -DCURL_ZLIB=OFF -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DBUILD_LIBCURL_DOCS=OFF -DBUILD_MISC_DOCS=OFF -DENABLE_CURL_MANUAL=OFF -DCURL_CA_BUNDLE=none -DCURL_CA_PATH=none -DMBEDTLS_INCLUDE_DIR="$D/$a/include" -DMBEDTLS_LIBRARY="$D/$a/lib/libmbedtls.a" -DMBEDX509_LIBRARY="$D/$a/lib/libmbedx509.a" -DMBEDCRYPTO_LIBRARY="$D/$a/lib/libmbedcrypto.a" -DCMAKE_INSTALL_PREFIX="$D/$a"; cmake --build c-$a -j4 --target install; }
um pc >pc.log 2>&1 & p=$!; um arm >arm.log 2>&1; wait $p; ls pc/lib arm/lib
