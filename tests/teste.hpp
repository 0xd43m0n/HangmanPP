// Mini framework de testes (sem dependencias externas)
#pragma once
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

struct CasoDeTeste {
    std::string nome;
    std::function<void()> corpo;
};
inline std::vector<CasoDeTeste>& casos() {
    static std::vector<CasoDeTeste> v;
    return v;
}
inline int& falhasDoCaso() {
    static int n = 0;
    return n;
}
struct Registra {
    Registra(const char* nome, std::function<void()> f) { casos().push_back({nome, f}); }
};

#define TESTE(nome)                                  \
    static void nome();                              \
    static Registra registra_##nome(#nome, nome);    \
    static void nome()

#define VERIFICA(cond)                                                                   \
    do {                                                                                 \
        if (!(cond)) {                                                                   \
            std::printf("    FALHOU %s:%d: %s\n", __FILE__, __LINE__, #cond);            \
            falhasDoCaso()++;                                                            \
        }                                                                                \
    } while (0)

#define VERIFICA_IGUAL(a, b)                                                             \
    do {                                                                                 \
        auto va_ = (a);                                                                  \
        auto vb_ = (b);                                                                  \
        if (!(va_ == vb_)) {                                                             \
            std::printf("    FALHOU %s:%d: %s == %s\n", __FILE__, __LINE__, #a, #b);     \
            falhasDoCaso()++;                                                            \
        }                                                                                \
    } while (0)

inline int rodaTodos() {
    int aprovados = 0, reprovados = 0;
    for (auto& c : casos()) {
        falhasDoCaso() = 0;
        c.corpo();
        if (falhasDoCaso() == 0) {
            std::printf("  ok   %s\n", c.nome.c_str());
            aprovados++;
        } else {
            std::printf("  FAIL %s\n", c.nome.c_str());
            reprovados++;
        }
    }
    std::printf("\n%d aprovados, %d reprovados\n", aprovados, reprovados);
    return reprovados == 0 ? 0 : 1;
}
