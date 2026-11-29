// Logica do Jogo da Forca, sem nenhuma dependencia grafica.
// Usada pela interface SFML (ForcaGUI.cpp) e pelos testes (tests/).
#pragma once

#include <cctype>
#include <fstream>
#include <string>
#include <vector>

constexpr int MAXIMO_DE_ERROS = 6;
constexpr size_t TAMANHO_MINIMO_PALAVRA = 2;
constexpr size_t TAMANHO_MAXIMO_PALAVRA = 16;

struct Palavra {
    std::string categoria;
    std::string texto;
};

// Lista de emergencia, usada se palavras.txt nao for encontrado
inline const std::vector<Palavra>& palavrasPadrao() {
    static const std::vector<Palavra> lista = {
        {"Frutas", "abacaxi"},   {"Frutas", "manga"},      {"Frutas", "morango"},
        {"Animais", "elefante"}, {"Animais", "girafa"},    {"Animais", "pinguim"},
        {"Objetos", "teclado"},  {"Objetos", "bicicleta"}, {"Lugares", "montanha"},
    };
    return lista;
}

// Palavra valida: so letras minusculas de a a z, de 2 a 16 letras
inline bool palavraValida(const std::string& p) {
    if (p.size() < TAMANHO_MINIMO_PALAVRA || p.size() > TAMANHO_MAXIMO_PALAVRA) return false;
    for (char c : p)
        if (c < 'a' || c > 'z') return false;
    return true;
}

// Remove espacos, tabs e quebras de linha das pontas
inline std::string aparar(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

inline std::string minusculas(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

inline std::string maiusculas(std::string s) {
    for (char& c : s) c = (char)std::toupper((unsigned char)c);
    return s;
}

// Le um arquivo "Categoria;palavra" (uma por linha). Ignora linhas vazias,
// comentarios (#), linhas sem ';' e palavras invalidas. Vazio se nao existir.
inline std::vector<Palavra> carregaPalavrasDe(const std::string& caminho) {
    std::vector<Palavra> lista;
    std::ifstream arq(caminho);
    if (!arq) return lista;
    std::string linha;
    while (std::getline(arq, linha)) {
        linha = aparar(linha);
        if (linha.empty() || linha[0] == '#') continue;
        size_t pv = linha.find(';');
        if (pv == std::string::npos) continue;
        std::string cat = aparar(linha.substr(0, pv));
        std::string pal = minusculas(aparar(linha.substr(pv + 1)));
        if (!cat.empty() && palavraValida(pal)) lista.push_back({cat, pal});
    }
    return lista;
}

// palavras.txt (na pasta atual ou na pasta acima); senao, a lista embutida
inline std::vector<Palavra> carregaPalavras() {
    for (const char* caminho : {"palavras.txt", "../palavras.txt"}) {
        std::vector<Palavra> lista = carregaPalavrasDe(caminho);
        if (!lista.empty()) return lista;
    }
    return palavrasPadrao();
}

enum class Resultado { Ignorado, Repetida, Acerto, Erro };

struct Jogo {
    std::string palavra;
    std::string arriscadas;  // letras ja tentadas (maiusculas)
    int erros = 0;
    bool doisJogadores = false;
    std::string mensagem;
    std::string dica;  // categoria da palavra

    void novo(const std::string& p, const std::string& d) {
        palavra = minusculas(p);
        dica = d;
        arriscadas.clear();
        erros = 0;
        mensagem = "Digite uma letra!";
    }

    bool jaArriscou(char l) const { return arriscadas.find((char)std::toupper((unsigned char)l)) != std::string::npos; }

    bool acertou() const {
        if (palavra.empty()) return false;
        for (char c : palavra)
            if (!jaArriscou(c)) return false;
        return true;
    }
    bool perdeu() const { return erros >= MAXIMO_DE_ERROS; }
    bool terminou() const { return acertou() || perdeu(); }

    Resultado arrisca(char l) {
        if (!std::isalpha((unsigned char)l) || terminou()) return Resultado::Ignorado;
        l = (char)std::toupper((unsigned char)l);
        if (jaArriscou(l)) {
            mensagem = std::string("A letra ") + l + " ja foi tentada!";
            return Resultado::Repetida;
        }
        arriscadas += l;
        if (palavra.find((char)std::tolower((unsigned char)l)) != std::string::npos) {
            mensagem = "Boa! Voce acertou uma letra.";
            return Resultado::Acerto;
        }
        erros++;
        mensagem = "Que pena, essa letra nao existe.";
        return Resultado::Erro;
    }

    // "M A _ _ A"; ao perder, mostra a palavra inteira
    std::string mascara() const {
        std::string s;
        for (char c : palavra) {
            if (!s.empty()) s += ' ';
            if (jaArriscou(c) || perdeu()) s += (char)std::toupper((unsigned char)c);
            else s += '_';
        }
        return s;
    }
};
