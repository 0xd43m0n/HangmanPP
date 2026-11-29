# ForcaCpp

Jogo da Forca em C++ com duas versões:

| Versão | Arquivo | Como rodar |
|---|---|---|
| Gráfica (SFML) | `ForcaGUI.cpp` | `make forca && ./forca` |
| Terminal | `JogodaForca.cpp` | `make jogo && ./jogo` |

![Partida](docs/partida.gif)

| Menu | Categorias | Jogo |
|---|---|---|
| ![Menu](docs/menu.png) | ![Categorias](docs/categorias.png) | ![Jogo](docs/jogo.png) |

## Versão gráfica

- Modo sozinho (palavra sorteada de uma categoria à sua escolha, com dica na tela) ou em dupla (um jogador digita a palavra secreta, escondida por `*`)
- Jogue com o teclado ou clicando no teclado virtual
- Boneco da forca desenhado a cada erro (6 erros e você perde)
- Placar de vitórias e derrotas da sessão no menu
- Atalhos: `1` sozinho, `2` dupla, `Enter` jogar de novo, `Esc` voltar ao menu

### Adicionando palavras

As palavras ficam em `palavras.txt`, uma por linha no formato `Categoria;palavra`:

```
Frutas;abacaxi
Animais;elefante
```

Só letras de a a z (sem acento e sem espaço), de 2 a 16 letras. Categorias novas aparecem sozinhas na tela de escolha. Se o arquivo não for encontrado, o jogo usa uma lista pequena embutida.

### Dependências

```bash
# Debian/Ubuntu
sudo apt install g++ make libsfml-dev
# Fedora
sudo dnf install gcc-c++ make SFML-devel
# macOS
brew install sfml
```

A fonte é procurada nos diretórios do sistema (DejaVu, Liberation, Arial...). Se nenhuma for encontrada, coloque um `.ttf` em `fonts/font.ttf`.
