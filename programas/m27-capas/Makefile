# make DEP=pasta com include/ e lib/ do mbedtls e do curl [ALVO=arm]
ALVO ?= pc
ifeq ($(ALVO),arm)
  CXX = arm-linux-gnueabihf-g++
  ARQ = -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard
  STRIP = arm-linux-gnueabihf-strip
else
  CXX = g++
  STRIP = strip
endif
build/$(ALVO)/m27-capas: main.cpp achar.cpp achar.h
	mkdir -p build/$(ALVO)
	$(CXX) -std=c++17 -O3 -Wall -Wno-unused-function -Wno-psabi $(ARQ) -DCURL_STATICLIB -I$(DEP)/include -o $@ main.cpp achar.cpp $(DEP)/lib/libcurl.a $(DEP)/lib/libmbedtls.a $(DEP)/lib/libmbedx509.a $(DEP)/lib/libmbedcrypto.a -static-libstdc++ -static-libgcc -lpthread -lm
	$(STRIP) $@
