# ForcaCpp

Jogo da Forca em C++ com duas versões:

| Versão | Arquivo | Como rodar |
|---|---|---|
| Gráfica (SFML) | `ForcaGUI.cpp` | `make forca && ./forca` |
| Terminal | `JogodaForca.cpp` | `make jogo && ./jogo` |

![Menu](docs/menu.png)
![Jogo](docs/jogo.png)

## Versão gráfica

- Modo sozinho (palavra sorteada) ou em dupla (um jogador digita a palavra secreta, escondida por `*`)
- Jogue com o teclado ou clicando no teclado virtual
- Boneco da forca desenhado a cada erro (6 erros e você perde)
- Atalhos: `1` sozinho, `2` dupla, `Enter` jogar de novo, `Esc` voltar ao menu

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
