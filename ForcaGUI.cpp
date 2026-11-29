// Jogo da Forca com interface grafica (SFML 2.x)
//
// Compilar:  make gui     (ou)  g++ -std=c++17 ForcaGUI.cpp -o forca -lsfml-graphics -lsfml-window -lsfml-system
// Jogar:     ./forca

#include <SFML/Graphics.hpp>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// ---------------------------------------------------------------- constantes
const int LARGURA = 800;
const int ALTURA = 680;
const int MAXIMO_DE_ERROS = 6;
const size_t TAMANHO_MAXIMO_PALAVRA = 16;

const sf::Color COR_FUNDO(24, 28, 38);
const sf::Color COR_TEXTO(235, 238, 245);
const sf::Color COR_DESTAQUE(255, 196, 61);
const sf::Color COR_ACERTO(88, 196, 120);
const sf::Color COR_ERRO(232, 93, 93);
const sf::Color COR_BOTAO(46, 54, 72);
const sf::Color COR_BOTAO_HOVER(66, 78, 104);
const sf::Color COR_BOTAO_OFF(34, 39, 52);

enum class Estado { Menu, Categoria, EscolhePalavra, Jogando, Fim };

struct Palavra {
    string categoria;
    string texto;
};

// Lista de emergencia, usada se palavras.txt nao for encontrado
const vector<Palavra> PALAVRAS_PADRAO = {
    {"Frutas", "abacaxi"},   {"Frutas", "manga"},      {"Frutas", "morango"},
    {"Animais", "elefante"}, {"Animais", "girafa"},    {"Animais", "pinguim"},
    {"Objetos", "teclado"},  {"Objetos", "bicicleta"}, {"Lugares", "montanha"},
};

bool palavraValida(const string& p) {
    if (p.size() < 2 || p.size() > TAMANHO_MAXIMO_PALAVRA) return false;
    for (char c : p)
        if (c < 'a' || c > 'z') return false;
    return true;
}

string aparar(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Le "Categoria;palavra" por linha. Ignora linhas vazias, comentarios (#) e palavras invalidas.
vector<Palavra> carregaPalavras() {
    vector<Palavra> lista;
    const char* caminhos[] = {"palavras.txt", "../palavras.txt"};
    for (const char* caminho : caminhos) {
        ifstream arq(caminho);
        if (!arq) continue;
        string linha;
        while (getline(arq, linha)) {
            linha = aparar(linha);
            if (linha.empty() || linha[0] == '#') continue;
            size_t pv = linha.find(';');
            if (pv == string::npos) continue;
            string cat = aparar(linha.substr(0, pv));
            string pal = aparar(linha.substr(pv + 1));
            for (char& c : pal) c = (char)tolower((unsigned char)c);
            if (!cat.empty() && palavraValida(pal)) lista.push_back({cat, pal});
        }
        if (!lista.empty()) return lista;
    }
    return PALAVRAS_PADRAO;
}

// ------------------------------------------------------------------ helpers
sf::Font fonte;

bool carregaFonte() {
    const char* caminhos[] = {
        "fonts/font.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/noto/NotoSans-Bold.ttf",
        "/Library/Fonts/Arial.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
    };
    for (const char* c : caminhos)
        if (fonte.loadFromFile(c)) return true;
    return false;
}

// Desenha um texto; centralizado em x se centro == true.
void texto(sf::RenderTarget& alvo, const string& s, float x, float y, unsigned tamanho,
           sf::Color cor, bool centro = false) {
    sf::Text t(sf::String::fromUtf8(s.begin(), s.end()), fonte, tamanho);
    t.setFillColor(cor);
    if (centro) {
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width / 2.f, 0.f);
    }
    t.setPosition(x, y);
    alvo.draw(t);
}

// Linha com espessura entre dois pontos.
void linha(sf::RenderTarget& alvo, sf::Vector2f a, sf::Vector2f b, float espessura, sf::Color cor) {
    float dx = b.x - a.x, dy = b.y - a.y;
    float comprimento = sqrt(dx * dx + dy * dy);
    sf::RectangleShape r(sf::Vector2f(comprimento, espessura));
    r.setOrigin(0.f, espessura / 2.f);
    r.setPosition(a);
    r.setRotation(atan2(dy, dx) * 180.f / 3.14159265f);
    r.setFillColor(cor);
    alvo.draw(r);
}

struct Botao {
    sf::FloatRect area;
    string rotulo;
    bool ativo = true;

    bool contem(sf::Vector2f p) const { return ativo && area.contains(p); }

    void desenha(sf::RenderTarget& alvo, sf::Vector2f mouse, unsigned tamanho = 24,
                 sf::Color corTexto = COR_TEXTO, sf::Color corFundo = COR_BOTAO) const {
        sf::RectangleShape r(sf::Vector2f(area.width, area.height));
        r.setPosition(area.left, area.top);
        if (!ativo) r.setFillColor(COR_BOTAO_OFF);
        else r.setFillColor(contem(mouse) ? COR_BOTAO_HOVER : corFundo);
        r.setOutlineThickness(2.f);
        r.setOutlineColor(ativo ? sf::Color(90, 102, 130) : sf::Color(50, 56, 72));
        alvo.draw(r);
        texto(alvo, rotulo, area.left + area.width / 2.f, area.top + (area.height - tamanho * 1.4f) / 2.f,
              tamanho, ativo ? corTexto : sf::Color(90, 96, 110), true);
    }
};

// ------------------------------------------------------------------- jogo
struct Jogo {
    string palavra;
    string arriscadas;  // letras ja tentadas (maiusculas)
    int erros = 0;
    bool doisJogadores = false;
    string mensagem;
    string dica;  // categoria da palavra

    void novo(const string& p, const string& d) {
        palavra = p;
        dica = d;
        arriscadas.clear();
        erros = 0;
        mensagem = "Digite uma letra!";
    }

    bool jaArriscou(char l) const { return arriscadas.find(l) != string::npos; }

    bool acertou() const {
        for (char c : palavra)
            if (!jaArriscou((char)toupper(c))) return false;
        return true;
    }
    bool perdeu() const { return erros >= MAXIMO_DE_ERROS; }
    bool terminou() const { return acertou() || perdeu(); }

    void arrisca(char l) {
        l = (char)toupper(l);
        if (terminou()) return;
        if (jaArriscou(l)) {
            mensagem = string("A letra ") + l + " ja foi tentada!";
            return;
        }
        arriscadas += l;
        if (palavra.find((char)tolower(l)) != string::npos) {
            mensagem = "Boa! Voce acertou uma letra.";
        } else {
            erros++;
            mensagem = "Que pena, essa letra nao existe.";
        }
    }

    string mascara() const {
        string s;
        for (char c : palavra) {
            if (!s.empty()) s += ' ';
            if (jaArriscou((char)toupper(c)) || perdeu()) s += (char)toupper(c);
            else s += '_';
        }
        return s;
    }
};

void desenhaForca(sf::RenderTarget& alvo, int erros) {
    const sf::Color madeira(176, 124, 74);
    const sf::Color corpo(235, 238, 245);

    // chao
    linha(alvo, {40, 470}, {300, 470}, 10, madeira);
    // poste, viga e suporte
    linha(alvo, {110, 470}, {110, 110}, 10, madeira);
    linha(alvo, {105, 110}, {240, 110}, 10, madeira);
    linha(alvo, {110, 170}, {170, 110}, 6, madeira);
    // corda
    linha(alvo, {240, 110}, {240, 160}, 4, sf::Color(200, 180, 140));

    if (erros >= 1) {  // cabeca
        sf::CircleShape c(28.f);
        c.setOrigin(28.f, 28.f);
        c.setPosition(240, 188);
        c.setFillColor(sf::Color::Transparent);
        c.setOutlineThickness(5.f);
        c.setOutlineColor(corpo);
        alvo.draw(c);
        if (erros >= MAXIMO_DE_ERROS) {  // olhos X quando perde
            for (float s : {-1.f, 1.f}) {
                linha(alvo, {240 + s * 14 - 5, 181}, {240 + s * 14 + 5, 191}, 3, COR_ERRO);
                linha(alvo, {240 + s * 14 + 5, 181}, {240 + s * 14 - 5, 191}, 3, COR_ERRO);
            }
        }
    }
    if (erros >= 2) linha(alvo, {240, 216}, {240, 340}, 5, corpo);  // tronco
    if (erros >= 3) linha(alvo, {240, 240}, {200, 300}, 5, corpo);  // braco esq
    if (erros >= 4) linha(alvo, {240, 240}, {280, 300}, 5, corpo);  // braco dir
    if (erros >= 5) linha(alvo, {240, 340}, {205, 415}, 5, corpo);  // perna esq
    if (erros >= 6) linha(alvo, {240, 340}, {275, 415}, 5, corpo);  // perna dir
}

// Teclado virtual A-Z
vector<Botao> criaTeclado() {
    vector<Botao> teclas;
    const int colunas = 9;
    const float tam = 48.f, espaco = 8.f;
    const float larguraTotal = colunas * tam + (colunas - 1) * espaco;
    const float x0 = (LARGURA - larguraTotal) / 2.f;
    const float y0 = 505.f;
    for (int i = 0; i < 26; i++) {
        Botao b;
        b.area = sf::FloatRect(x0 + (i % colunas) * (tam + espaco), y0 + (i / colunas) * (tam + espaco - 2), tam, tam - 6);
        b.rotulo = string(1, (char)('A' + i));
        teclas.push_back(b);
    }
    return teclas;
}

// -------------------------------------------------------------------- main
int main() {
    // FORCA_SEED=<n> fixa o sorteio (util para testes e gravacoes)
    const char* semente = getenv("FORCA_SEED");
    srand(semente ? (unsigned)atoi(semente) : (unsigned)time(nullptr));

    if (!carregaFonte()) {
        cerr << "Nao encontrei nenhuma fonte. Coloque um arquivo .ttf em fonts/font.ttf\n";
        return 1;
    }

    sf::RenderWindow janela(sf::VideoMode(LARGURA, ALTURA), "Jogo da Forca", sf::Style::Titlebar | sf::Style::Close);
    janela.setFramerateLimit(60);

    Estado estado = Estado::Menu;
    Jogo jogo;
    string digitando;  // palavra do jogador 1 no modo dupla
    vector<Botao> teclado = criaTeclado();
    sf::Clock relogio;

    // palavras e categorias
    vector<Palavra> palavras = carregaPalavras();
    vector<string> categorias;
    for (const Palavra& p : palavras)
        if (find(categorias.begin(), categorias.end(), p.categoria) == categorias.end()) categorias.push_back(p.categoria);
    string categoriaEscolhida;  // vazio = todas

    // botoes de categoria: "Todas" + uma por categoria (2 colunas)
    vector<Botao> botoesCategoria;
    {
        const float larg = 300.f, alt = 52.f, esp = 16.f;
        for (size_t i = 0; i <= categorias.size(); i++) {
            Botao b;
            float x = LARGURA / 2.f - larg - esp / 2.f + (float)(i % 2) * (larg + esp);
            float y = 200.f + (float)(i / 2) * (alt + esp);
            b.area = sf::FloatRect(x, y, larg, alt);
            b.rotulo = i == 0 ? "Todas as categorias" : categorias[i - 1];
            botoesCategoria.push_back(b);
        }
    }

    // placar da sessao
    int vitorias = 0, derrotas = 0;

    Botao bSozinho{{LARGURA / 2.f - 160, 230, 320, 56}, "Jogar sozinho"};
    Botao bDupla{{LARGURA / 2.f - 160, 305, 320, 56}, "Jogar em dupla"};
    Botao bSair{{LARGURA / 2.f - 160, 380, 320, 56}, "Sair"};
    Botao bMenu{{LARGURA - 130, 14, 116, 36}, "Menu"};
    Botao bOutra{{LARGURA / 2.f - 215, 400, 210, 50}, "Jogar de novo"};
    Botao bVoltar{{LARGURA / 2.f + 5, 400, 210, 50}, "Menu"};

    auto iniciaPartida = [&]() {
        if (jogo.doisJogadores) {
            digitando.clear();
            estado = Estado::EscolhePalavra;
        } else {
            vector<const Palavra*> candidatas;
            for (const Palavra& p : palavras)
                if (categoriaEscolhida.empty() || p.categoria == categoriaEscolhida) candidatas.push_back(&p);
            const Palavra& sorteada = *candidatas[rand() % candidatas.size()];
            jogo.novo(sorteada.texto, sorteada.categoria);
            estado = Estado::Jogando;
        }
    };

    // Escolha do modo no menu: sozinho passa pela escolha de categoria
    auto escolheModo = [&](bool dupla) {
        jogo.doisJogadores = dupla;
        if (dupla) iniciaPartida();
        else estado = Estado::Categoria;
    };

    // Chamado depois de cada palpite: registra o placar quando a partida acaba
    auto verificaFim = [&]() {
        if (!jogo.terminou()) return;
        if (jogo.acertou()) vitorias++;
        else derrotas++;
        estado = Estado::Fim;
    };

    while (janela.isOpen()) {
        sf::Vector2f mouse = janela.mapPixelToCoords(sf::Mouse::getPosition(janela));

        sf::Event e;
        while (janela.pollEvent(e)) {
            if (e.type == sf::Event::Closed) janela.close();

            // ---- teclado: escape volta ao menu
            if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) {
                if (estado == Estado::Menu) janela.close();
                else estado = Estado::Menu;
            }

            // ---- texto digitado
            if (e.type == sf::Event::TextEntered && e.text.unicode < 128) {
                char c = (char)e.text.unicode;
                if (estado == Estado::Jogando && isalpha((unsigned char)c)) {
                    jogo.arrisca(c);
                    verificaFim();
                } else if (estado == Estado::EscolhePalavra) {
                    if (isalpha((unsigned char)c) && digitando.size() < TAMANHO_MAXIMO_PALAVRA) {
                        digitando += (char)tolower((unsigned char)c);
                    } else if (c == 8 && !digitando.empty()) {  // backspace
                        digitando.pop_back();
                    } else if ((c == '\r' || c == '\n') && digitando.size() >= 2) {
                        jogo.novo(digitando, "");
                        estado = Estado::Jogando;
                    }
                } else if (estado == Estado::Fim && (c == '\r' || c == '\n')) {
                    iniciaPartida();
                } else if (estado == Estado::Menu) {
                    if (c == '1') escolheModo(false);
                    else if (c == '2') escolheModo(true);
                }
            }

            // ---- mouse
            if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f p((float)e.mouseButton.x, (float)e.mouseButton.y);
                switch (estado) {
                    case Estado::Menu:
                        if (bSozinho.contem(p)) escolheModo(false);
                        else if (bDupla.contem(p)) escolheModo(true);
                        else if (bSair.contem(p)) janela.close();
                        break;
                    case Estado::Categoria:
                        if (bMenu.contem(p)) { estado = Estado::Menu; break; }
                        for (size_t i = 0; i < botoesCategoria.size(); i++) {
                            if (botoesCategoria[i].contem(p)) {
                                categoriaEscolhida = i == 0 ? "" : categorias[i - 1];
                                iniciaPartida();
                                break;
                            }
                        }
                        break;
                    case Estado::EscolhePalavra:
                        if (bMenu.contem(p)) estado = Estado::Menu;
                        break;
                    case Estado::Jogando:
                        if (bMenu.contem(p)) { estado = Estado::Menu; break; }
                        for (size_t i = 0; i < teclado.size(); i++) {
                            if (teclado[i].contem(p) && !jogo.jaArriscou(teclado[i].rotulo[0])) {
                                jogo.arrisca(teclado[i].rotulo[0]);
                                verificaFim();
                            }
                        }
                        break;
                    case Estado::Fim:
                        if (bOutra.contem(p)) iniciaPartida();
                        else if (bVoltar.contem(p)) estado = Estado::Menu;
                        break;
                }
            }
        }

        // ------------------------------------------------------- desenho
        janela.clear(COR_FUNDO);

        if (estado == Estado::Menu) {
            texto(janela, "JOGO DA FORCA", LARGURA / 2.f, 90, 54, COR_DESTAQUE, true);
            texto(janela, "Adivinhe a palavra antes de completar o boneco", LARGURA / 2.f, 160, 18,
                  sf::Color(160, 168, 184), true);
            bSozinho.desenha(janela, mouse);
            bDupla.desenha(janela, mouse);
            bSair.desenha(janela, mouse);
            texto(janela, "Placar:  " + to_string(vitorias) + (vitorias == 1 ? " vitoria" : " vitorias") + "   x   " +
                              to_string(derrotas) + (derrotas == 1 ? " derrota" : " derrotas"),
                  LARGURA / 2.f, 470, 22, vitorias + derrotas ? COR_DESTAQUE : sf::Color(120, 128, 146), true);
            texto(janela, "Atalhos: 1 = sozinho   2 = dupla   Esc = sair", LARGURA / 2.f, 520, 16,
                  sf::Color(120, 128, 146), true);
        }

        else if (estado == Estado::Categoria) {
            bMenu.desenha(janela, mouse, 18);
            texto(janela, "Escolha uma categoria", LARGURA / 2.f, 110, 40, COR_DESTAQUE, true);
            texto(janela, "A palavra sorteada vai ser dessa categoria", LARGURA / 2.f, 160, 18,
                  sf::Color(160, 168, 184), true);
            for (size_t i = 0; i < botoesCategoria.size(); i++)
                botoesCategoria[i].desenha(janela, mouse, 22, COR_TEXTO, i == 0 ? sf::Color(70, 60, 30) : COR_BOTAO);
        }

        else if (estado == Estado::EscolhePalavra) {
            bMenu.desenha(janela, mouse, 18);
            texto(janela, "Jogador 1: digite a palavra secreta", LARGURA / 2.f, 150, 30, COR_DESTAQUE, true);
            texto(janela, "(o Jogador 2 nao pode olhar!)", LARGURA / 2.f, 195, 18, sf::Color(160, 168, 184), true);

            string escondida;  // so asteriscos
            for (size_t i = 0; i < digitando.size(); i++) escondida += i ? " *" : "*";
            sf::RectangleShape caixa(sf::Vector2f(520, 70));
            caixa.setPosition(LARGURA / 2.f - 260, 260);
            caixa.setFillColor(COR_BOTAO);
            caixa.setOutlineThickness(2.f);
            caixa.setOutlineColor(COR_DESTAQUE);
            janela.draw(caixa);
            bool cursor = ((int)(relogio.getElapsedTime().asSeconds() * 2)) % 2 == 0;
            texto(janela, escondida + (cursor ? "|" : ""), LARGURA / 2.f, 275, 36, COR_TEXTO, true);

            texto(janela, "Letras de A a Z, de 2 a 16 letras, sem acentos", LARGURA / 2.f, 360, 16,
                  sf::Color(120, 128, 146), true);
            texto(janela, digitando.size() >= 2 ? "Pressione ENTER para comecar" : "Digite pelo menos 2 letras",
                  LARGURA / 2.f, 400, 22, digitando.size() >= 2 ? COR_ACERTO : sf::Color(120, 128, 146), true);
        }

        else {  // Jogando ou Fim
            bMenu.desenha(janela, mouse, 18);
            desenhaForca(janela, jogo.erros);

            texto(janela, "Erros: " + to_string(jogo.erros) + " / " + to_string(MAXIMO_DE_ERROS), 40, 28, 24,
                  jogo.erros >= 4 ? COR_ERRO : COR_TEXTO);

            // palavra
            texto(janela, jogo.mascara(), 540, 150, 44,
                  estado == Estado::Fim ? (jogo.acertou() ? COR_ACERTO : COR_ERRO) : COR_DESTAQUE, true);
            texto(janela, (jogo.dica.empty() ? string("") : "Dica: " + jogo.dica + "   |   ") +
                              to_string(jogo.palavra.size()) + " letras",
                  540, 215, 16, sf::Color(160, 168, 184), true);
            texto(janela, to_string(vitorias) + "V  x  " + to_string(derrotas) + "D", 40, 62, 16,
                  sf::Color(120, 128, 146));

            // letras erradas
            string erradas;
            for (char l : jogo.arriscadas)
                if (jogo.palavra.find((char)tolower(l)) == string::npos) erradas += string(1, l) + "  ";
            texto(janela, "Letras erradas:", 540, 270, 18, sf::Color(160, 168, 184), true);
            texto(janela, erradas.empty() ? "-" : erradas, 540, 300, 28, COR_ERRO, true);

            texto(janela, jogo.mensagem, 540, 365, 18, COR_TEXTO, true);

            // teclado virtual
            for (auto& t : teclado) {
                char l = t.rotulo[0];
                bool usada = jogo.jaArriscou(l);
                bool certa = usada && jogo.palavra.find((char)tolower(l)) != string::npos;
                t.ativo = !usada && estado == Estado::Jogando;
                sf::Color fundo = usada ? (certa ? sf::Color(40, 96, 62) : sf::Color(104, 44, 44)) : COR_BOTAO;
                if (usada) {
                    // desenha botao "usado" com cor propria
                    sf::RectangleShape r(sf::Vector2f(t.area.width, t.area.height));
                    r.setPosition(t.area.left, t.area.top);
                    r.setFillColor(fundo);
                    janela.draw(r);
                    texto(janela, t.rotulo, t.area.left + t.area.width / 2.f, t.area.top + 6, 24,
                          sf::Color(200, 205, 215), true);
                } else {
                    t.desenha(janela, mouse);
                }
            }

            if (estado == Estado::Fim) {
                sf::RectangleShape veu(sf::Vector2f(LARGURA, ALTURA));
                veu.setFillColor(sf::Color(10, 12, 18, 215));
                janela.draw(veu);
                bool venceu = jogo.acertou();
                texto(janela, venceu ? "VOCE VENCEU!" : "VOCE PERDEU!", LARGURA / 2.f, 150, 56,
                      venceu ? COR_ACERTO : COR_ERRO, true);
                texto(janela, "A palavra era:", LARGURA / 2.f, 245, 20, sf::Color(160, 168, 184), true);
                string maiuscula = jogo.palavra;
                for (char& c : maiuscula) c = (char)toupper(c);
                texto(janela, maiuscula, LARGURA / 2.f, 275, 46, COR_DESTAQUE, true);
                bOutra.desenha(janela, mouse);
                bVoltar.desenha(janela, mouse);
                texto(janela, "ENTER = jogar de novo   Esc = menu", LARGURA / 2.f, 480, 16,
                      sf::Color(120, 128, 146), true);
            }
        }

        janela.display();
    }
    return 0;
}
