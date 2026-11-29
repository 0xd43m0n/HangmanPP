CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2
SFML = -lsfml-graphics -lsfml-window -lsfml-system
SAN = -std=c++17 -Wall -Wextra -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all

all: jogo forca

# ------------------------------------------------------------ programas
# versao de terminal
jogo: JogodaForca.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

# versao grafica (precisa do SFML: sudo apt install libsfml-dev)
forca gui: ForcaGUI.cpp ForcaLogica.hpp
	$(CXX) $(CXXFLAGS) ForcaGUI.cpp -o forca $(SFML)

# ------------------------------------------------------------ testes
build:
	mkdir -p build

# testes unitarios da logica (rapidos, sem janela)
test-unit: build
	$(CXX) $(CXXFLAGS) tests/test_logica.cpp -o build/test_logica
	./build/test_logica

# testes de ponta a ponta da versao de terminal
test-terminal: jogo
	tests/test_terminal.sh ./jogo

# testes de ponta a ponta da interface grafica (precisa de xvfb, xdotool, imagemagick)
test-gui: forca
	tests/test_gui.sh ./forca

# mesmos testes com AddressSanitizer + UndefinedBehaviorSanitizer
test-asan: build
	$(CXX) $(SAN) tests/test_logica.cpp -o build/test_logica_asan
	./build/test_logica_asan
	$(CXX) $(SAN) JogodaForca.cpp -o build/jogo_asan
	tests/test_terminal.sh ./build/jogo_asan
	$(CXX) $(SAN) ForcaGUI.cpp -o build/forca_asan $(SFML)
	ASAN_OPTIONS=detect_leaks=0 tests/test_gui.sh ./build/forca_asan

# analise estatica + compilacao com avisos tratados como erro
lint: build
	cppcheck --enable=warning,performance,portability --std=c++17 --error-exitcode=1 --inline-suppr --suppress=normalCheckLevelMaxBranches -q \
		ForcaLogica.hpp JogodaForca.cpp ForcaGUI.cpp tests/test_logica.cpp
	$(CXX) -std=c++17 -Wall -Wextra -Werror -fsyntax-only JogodaForca.cpp
	$(CXX) -std=c++17 -Wall -Wextra -Werror -fsyntax-only ForcaGUI.cpp
	$(CXX) -std=c++17 -Wall -Wextra -Werror -fsyntax-only tests/test_logica.cpp

# o que roda sem interface grafica (bom para CI rapido)
test: test-unit test-terminal

# tudo
test-all: lint test-unit test-terminal test-gui test-asan

clean:
	rm -rf jogo forca build

.PHONY: all gui clean build test test-all test-unit test-terminal test-gui test-asan lint
