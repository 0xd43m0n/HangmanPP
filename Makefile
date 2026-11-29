CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2

all: jogo forca

# versao de terminal
jogo: JogodaForca.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

# versao grafica (precisa do SFML: sudo apt install libsfml-dev)
forca gui: ForcaGUI.cpp
	$(CXX) $(CXXFLAGS) $< -o forca -lsfml-graphics -lsfml-window -lsfml-system

clean:
	rm -f jogo forca

.PHONY: all gui clean
