# make            versão do PC (para conferir as telas)
# make ALVO=arm   versão do console (SDL2 estática; ver docs/COMPILAR.md)
ALVO ?= pc
ifeq ($(ALVO),arm)
  CXX = arm-linux-gnueabihf-g++
  ARQ = -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard
  SDL ?= sdl/arm
  STRIP = arm-linux-gnueabihf-strip
else
  CXX = g++
  SDL ?= sdl/pc
  STRIP = strip
endif
B = build/$(ALVO)
OPC = -std=c++17 -O3 -ffast-math -Wall -Wno-unused-function $(ARQ) -I$(SDL)/include/SDL2 -D_REENTRANT
DADOS = $(filter-out %.txt,$(wildcard dados/fontes/* dados/sistemas/*))
OBJ = $(patsubst src/%.cpp,$B/%.o,$(wildcard src/*.cpp)) $B/embutidos.o

$B/m27-launcher: $(OBJ) $(SDL)/lib/libSDL2.a
	$(CXX) $(ARQ) -o $@ $(OBJ) $(SDL)/lib/libSDL2.a -static-libstdc++ -static-libgcc -lpthread -ldl -lm
	$(STRIP) $@
$B/%.o: src/%.cpp $(wildcard src/*.h src/*.inc) | $B
	$(CXX) $(OPC) -c $< -o $@
$B/embutidos.o: $(DADOS) ferramentas/embutir.py | $B
	python3 ferramentas/embutir.py $B/embutidos.S $(DADOS)
	$(CXX) $(ARQ) -c $B/embutidos.S -o $@
$B:
	mkdir -p $@
clean:
	rm -rf build
