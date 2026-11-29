// Testes unitarios da logica do jogo (ForcaLogica.hpp)
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>

#include "../ForcaLogica.hpp"
#include "teste.hpp"

using namespace std;

// escreve um arquivo temporario e devolve o caminho
static string arquivoTemporario(const string& nome, const string& conteudo) {
    string caminho = string("/tmp/forca_teste_") + nome;
    ofstream(caminho, ios::binary) << conteudo;
    return caminho;
}

// ------------------------------------------------------- palavraValida
TESTE(palavraValida_aceita_palavras_normais) {
    VERIFICA(palavraValida("manga"));
    VERIFICA(palavraValida("ab"));  // minimo
    VERIFICA(palavraValida(string(16, 'a')));  // maximo
}

TESTE(palavraValida_rejeita_tamanhos_invalidos) {
    VERIFICA(!palavraValida(""));
    VERIFICA(!palavraValida("a"));
    VERIFICA(!palavraValida(string(17, 'a')));
}

TESTE(palavraValida_rejeita_caracteres_invalidos) {
    VERIFICA(!palavraValida("Manga"));      // maiuscula
    VERIFICA(!palavraValida("ma nga"));     // espaco
    VERIFICA(!palavraValida("guarda-chuva"));
    VERIFICA(!palavraValida("abc123"));
    VERIFICA(!palavraValida("coração"));    // acento (UTF-8)
    VERIFICA(!palavraValida("ma\nga"));
    VERIFICA(!palavraValida(string("ab\0cd", 5)));
}

// ------------------------------------------------------------- strings
TESTE(aparar_remove_espacos_das_pontas) {
    VERIFICA_IGUAL(aparar("  oi  "), string("oi"));
    VERIFICA_IGUAL(aparar("\t oi\r\n"), string("oi"));
    VERIFICA_IGUAL(aparar("a b"), string("a b"));
    VERIFICA_IGUAL(aparar(""), string(""));
    VERIFICA_IGUAL(aparar("   \t\r\n"), string(""));
}

TESTE(maiusculas_e_minusculas) {
    VERIFICA_IGUAL(minusculas("MaNgA"), string("manga"));
    VERIFICA_IGUAL(maiusculas("MaNgA"), string("MANGA"));
    VERIFICA_IGUAL(minusculas(""), string(""));
    // bytes acima de 127 nao podem causar comportamento indefinido
    VERIFICA_IGUAL(minusculas("\xC3\xA7").size(), (size_t)2);
}

// ---------------------------------------------------- carregaPalavrasDe
TESTE(carrega_arquivo_inexistente_devolve_vazio) {
    VERIFICA(carregaPalavrasDe("/tmp/forca_nao_existe_xyz.txt").empty());
}

TESTE(carrega_formato_basico) {
    auto l = carregaPalavrasDe(arquivoTemporario("basico.txt", "Frutas;manga\nAnimais;girafa\n"));
    VERIFICA_IGUAL(l.size(), (size_t)2);
    VERIFICA_IGUAL(l[0].categoria, string("Frutas"));
    VERIFICA_IGUAL(l[0].texto, string("manga"));
    VERIFICA_IGUAL(l[1].categoria, string("Animais"));
    VERIFICA_IGUAL(l[1].texto, string("girafa"));
}

TESTE(carrega_ignora_comentarios_vazias_e_lixo) {
    auto l = carregaPalavrasDe(arquivoTemporario("lixo.txt",
        "# comentario\n\n   \nsem ponto e virgula\n;semcategoria\nFrutas;\nFrutas;a\n"
        "Frutas;com espaco\nFrutas;cora\xC3\xA7\xC3\xA3o\nFrutas;" + string(17, 'a') + "\nFrutas;uva\n"));
    VERIFICA_IGUAL(l.size(), (size_t)1);
    VERIFICA_IGUAL(l[0].texto, string("uva"));
}

TESTE(carrega_normaliza_maiusculas_espacos_e_crlf) {
    auto l = carregaPalavrasDe(arquivoTemporario("crlf.txt", "  Frutas ;  MANGA  \r\nAnimais;Girafa\r\n"));
    VERIFICA_IGUAL(l.size(), (size_t)2);
    VERIFICA_IGUAL(l[0].categoria, string("Frutas"));
    VERIFICA_IGUAL(l[0].texto, string("manga"));
    VERIFICA_IGUAL(l[1].texto, string("girafa"));
}

TESTE(carrega_arquivo_vazio_ou_sem_final_de_linha) {
    VERIFICA(carregaPalavrasDe(arquivoTemporario("vazio.txt", "")).empty());
    auto l = carregaPalavrasDe(arquivoTemporario("semfim.txt", "Frutas;manga"));
    VERIFICA_IGUAL(l.size(), (size_t)1);
}

TESTE(carrega_ponto_e_virgula_extra_invalida_a_palavra) {
    // "Frutas;manga;extra": a palavra seria "manga;extra", que e invalida
    VERIFICA(carregaPalavrasDe(arquivoTemporario("extra.txt", "Frutas;manga;extra\n")).empty());
}

TESTE(carregaPalavras_nunca_devolve_lista_vazia) {
    VERIFICA(!carregaPalavras().empty());
    VERIFICA(!palavrasPadrao().empty());
    for (auto& p : palavrasPadrao()) VERIFICA(palavraValida(p.texto));
}

// ------------------------------------------------ palavras.txt do projeto
TESTE(palavras_txt_do_projeto_esta_consistente) {
    auto l = carregaPalavrasDe("palavras.txt");
    VERIFICA(!l.empty());
    map<string, set<string>> porCategoria;
    for (auto& p : l) {
        VERIFICA(palavraValida(p.texto));
        VERIFICA(porCategoria[p.categoria].insert(p.texto).second);  // sem repetidas na categoria
    }
    VERIFICA(porCategoria.size() >= 2);
    for (auto& kv : porCategoria) VERIFICA(kv.second.size() >= 5);
    // todas as linhas validas do arquivo foram aproveitadas (nenhuma digitada errada)
    ifstream arq("palavras.txt");
    string linha;
    size_t esperadas = 0;
    while (getline(arq, linha)) {
        linha = aparar(linha);
        if (!linha.empty() && linha[0] != '#') esperadas++;
    }
    VERIFICA_IGUAL(l.size(), esperadas);
}

// ---------------------------------------------------------------- Jogo
TESTE(jogo_novo_reinicia_o_estado) {
    Jogo j;
    j.novo("MANGA", "Frutas");
    j.arrisca('z');
    j.novo("Uva", "Frutas");
    VERIFICA_IGUAL(j.palavra, string("uva"));
    VERIFICA_IGUAL(j.erros, 0);
    VERIFICA(j.arriscadas.empty());
    VERIFICA_IGUAL(j.dica, string("Frutas"));
    VERIFICA(!j.terminou());
}

TESTE(jogo_acerto_e_erro) {
    Jogo j;
    j.novo("manga", "");
    VERIFICA(j.arrisca('m') == Resultado::Acerto);
    VERIFICA(j.arrisca('z') == Resultado::Erro);
    VERIFICA_IGUAL(j.erros, 1);
    VERIFICA_IGUAL(j.arriscadas, string("MZ"));
}

TESTE(jogo_ignora_maiuscula_minuscula) {
    Jogo j;
    j.novo("manga", "");
    VERIFICA(j.arrisca('M') == Resultado::Acerto);
    VERIFICA(j.arrisca('m') == Resultado::Repetida);
    VERIFICA(j.jaArriscou('m'));
    VERIFICA(j.jaArriscou('M'));
    VERIFICA_IGUAL(j.arriscadas, string("M"));
}

TESTE(jogo_letra_repetida_nao_gasta_erro) {
    Jogo j;
    j.novo("manga", "");
    j.arrisca('z');
    VERIFICA(j.arrisca('z') == Resultado::Repetida);
    VERIFICA(j.arrisca('Z') == Resultado::Repetida);
    VERIFICA_IGUAL(j.erros, 1);
    VERIFICA_IGUAL(j.arriscadas.size(), (size_t)1);
    j.arrisca('a');
    VERIFICA(j.arrisca('a') == Resultado::Repetida);
    VERIFICA_IGUAL(j.erros, 1);
}

TESTE(jogo_ignora_caracteres_que_nao_sao_letras) {
    Jogo j;
    j.novo("manga", "");
    for (char c : string("1 \n\t-_.!@#") + string(1, '\0') + string(1, (char)200)) {
        VERIFICA(j.arrisca(c) == Resultado::Ignorado);
    }
    VERIFICA_IGUAL(j.erros, 0);
    VERIFICA(j.arriscadas.empty());
}

TESTE(jogo_vence_ao_acertar_todas_as_letras) {
    Jogo j;
    j.novo("banana", "");
    j.arrisca('b');
    j.arrisca('a');
    VERIFICA(!j.acertou());
    j.arrisca('n');
    VERIFICA(j.acertou());
    VERIFICA(j.terminou());
    VERIFICA(!j.perdeu());
    VERIFICA_IGUAL(j.erros, 0);
}

TESTE(jogo_perde_no_sexto_erro) {
    Jogo j;
    j.novo("ab", "");
    string erradas = "zxwyuk";
    for (size_t i = 0; i < erradas.size(); i++) {
        VERIFICA(!j.perdeu());
        j.arrisca(erradas[i]);
    }
    VERIFICA_IGUAL(j.erros, MAXIMO_DE_ERROS);
    VERIFICA(j.perdeu());
    VERIFICA(j.terminou());
    VERIFICA(!j.acertou());
}

TESTE(jogo_nao_aceita_palpites_depois_de_terminar) {
    Jogo j;
    j.novo("ab", "");
    j.arrisca('a');
    j.arrisca('b');
    VERIFICA(j.acertou());
    VERIFICA(j.arrisca('z') == Resultado::Ignorado);
    VERIFICA_IGUAL(j.erros, 0);

    Jogo k;
    k.novo("ab", "");
    for (char c : string("zxwyuk")) k.arrisca(c);
    VERIFICA(k.perdeu());
    VERIFICA(k.arrisca('a') == Resultado::Ignorado);
    VERIFICA_IGUAL(k.erros, MAXIMO_DE_ERROS);
    VERIFICA(!k.acertou());
}

TESTE(jogo_vitoria_na_ultima_chance) {
    Jogo j;
    j.novo("ab", "");
    for (char c : string("zxwyu")) j.arrisca(c);  // 5 erros
    VERIFICA(!j.terminou());
    j.arrisca('a');
    j.arrisca('b');
    VERIFICA(j.acertou());
    VERIFICA(!j.perdeu());
}

TESTE(jogo_mascara) {
    Jogo j;
    j.novo("manga", "");
    VERIFICA_IGUAL(j.mascara(), string("_ _ _ _ _"));
    j.arrisca('a');
    VERIFICA_IGUAL(j.mascara(), string("_ A _ _ A"));
    j.arrisca('M');
    VERIFICA_IGUAL(j.mascara(), string("M A _ _ A"));
    j.arrisca('n');
    j.arrisca('g');
    VERIFICA_IGUAL(j.mascara(), string("M A N G A"));
}

TESTE(jogo_mascara_revela_a_palavra_ao_perder) {
    Jogo j;
    j.novo("manga", "");
    for (char c : string("zxwyuk")) j.arrisca(c);
    VERIFICA_IGUAL(j.mascara(), string("M A N G A"));
}

TESTE(jogo_sem_palavra_nao_vence) {
    Jogo j;
    VERIFICA(!j.acertou());
    VERIFICA(!j.terminou());
    VERIFICA_IGUAL(j.mascara(), string(""));
}

TESTE(jogo_palavra_de_dupla_em_maiuscula_funciona) {
    Jogo j;
    j.novo("MANGA", "");
    for (char c : string("manga")) j.arrisca(c);
    VERIFICA(j.acertou());
}

TESTE(jogo_todas_as_palavras_do_arquivo_sao_venciveis_sem_erro) {
    for (auto& p : carregaPalavrasDe("palavras.txt")) {
        Jogo j;
        j.novo(p.texto, p.categoria);
        for (char c : p.texto) j.arrisca(c);
        VERIFICA(j.acertou());
        VERIFICA_IGUAL(j.erros, 0);
    }
}

TESTE(jogo_todas_as_palavras_podem_ser_perdidas) {
    // chutar o alfabeto de tras pra frente sempre termina a partida
    for (auto& p : carregaPalavrasDe("palavras.txt")) {
        Jogo j;
        j.novo(p.texto, p.categoria);
        for (char c = 'z'; c >= 'a' && !j.terminou(); c--) j.arrisca(c);
        VERIFICA(j.terminou());
    }
}

// Propriedade: para qualquer sequencia aleatoria de palpites, os invariantes valem
TESTE(jogo_invariantes_com_palpites_aleatorios) {
    srand(12345);
    auto palavras = carregaPalavrasDe("palavras.txt");
    for (int partida = 0; partida < 2000; partida++) {
        Jogo j;
        j.novo(palavras[(size_t)rand() % palavras.size()].texto, "");
        for (int passo = 0; passo < 60; passo++) {
            char c = (char)(rand() % 256);
            bool eraTerminado = j.terminou();
            int errosAntes = j.erros;
            Resultado r = j.arrisca(c);

            VERIFICA(j.erros >= 0 && j.erros <= MAXIMO_DE_ERROS);
            VERIFICA(j.arriscadas.size() <= 26);
            set<char> unicas(j.arriscadas.begin(), j.arriscadas.end());
            VERIFICA_IGUAL(unicas.size(), j.arriscadas.size());  // sem repeticao
            VERIFICA(!(j.acertou() && j.perdeu()));
            if (eraTerminado) VERIFICA(r == Resultado::Ignorado);
            if (r == Resultado::Erro) VERIFICA_IGUAL(j.erros, errosAntes + 1);
            if (r != Resultado::Erro) VERIFICA_IGUAL(j.erros, errosAntes);

            // erros == letras arriscadas que nao estao na palavra
            int erradas = 0;
            for (char l : j.arriscadas)
                if (j.palavra.find((char)tolower(l)) == string::npos) erradas++;
            VERIFICA_IGUAL(erradas, j.erros);
            if (::falhasDoCaso() > 0) return;  // evita inundar a saida
        }
    }
}

int main() { return rodaTodos(); }
