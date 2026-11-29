#!/usr/bin/env bash
# Testes de ponta a ponta da versao de terminal (./jogo).
# Uso: tests/test_terminal.sh [caminho-do-binario]
BIN=${1:-./jogo}
export TERM=dumb
ok=0; fail=0

# roda <entrada> -> guarda saida em $OUT e codigo de saida em $RC
roda() { OUT=$(printf "$1" | timeout 5 "$BIN" 2>&1); RC=$?; }

# confere <nome> <padrao>   (padrao = texto que deve aparecer na saida)
confere() {
    if [[ "$OUT" == *"$2"* && $RC -eq 0 ]]; then ok=$((ok+1)); echo "  ok   $1"
    else fail=$((fail+1)); echo "  FAIL $1 (rc=$RC, esperava: '$2')"; fi
}
# nao_tem <nome> <padrao>
nao_tem() {
    if [[ "$OUT" != *"$2"* ]]; then ok=$((ok+1)); echo "  ok   $1"
    else fail=$((fail+1)); echo "  FAIL $1 (nao devia conter: '$2')"; fi
}
# termina <nome>  (so confere que saiu normal, sem travar nem crashar)
termina() {
    if [[ $RC -eq 0 ]]; then ok=$((ok+1)); echo "  ok   $1"
    else fail=$((fail+1)); echo "  FAIL $1 (rc=$RC; 124=travou, 134/139=crash)"; fi
}

# --- menu
roda '4\n';                                   confere "menu: sair" "Ate mais!"
roda '3\n1\n4\n';                             confere "menu: sobre e voltar" "Jogo desenvolvido"
roda '3\n2\n';                                confere "menu: sobre e sair" "Ate mais!"
roda 'abc\n4\n';                              confere "menu: texto invalido nao trava" "Ate mais!"
roda '9\n-5\n0\n4\n';                         confere "menu: numeros fora da faixa" "Ate mais!"
roda '99999999999999999999\n4\n';             confere "menu: numero gigante" "Ate mais!"

# --- fim da entrada (EOF) nunca pode travar
roda '';                                      termina "EOF: no menu"
roda '2\nmanga\n';                            termina "EOF: no meio da partida"
roda '2\n';                                   termina "EOF: pedindo a palavra"
roda '2\nmanga\n1\n';                         termina "EOF: pedindo palavra arriscada"
roda '2\nmanga\nm\na\nn\ng\n';                termina "EOF: na tela de fim"

# --- modo dupla: vitoria
roda '2\nmanga\nm\na\nn\ng\n2\n';             confere "dupla: vitoria" "venceu"
roda '2\nManga\nm\na\nn\ng\n2\n';             confere "dupla: palavra com maiuscula" "venceu"
roda '2\nmanga\nM\nA\nN\nG\n2\n';             confere "dupla: letras maiusculas" "venceu"
roda '2\nbanana\nb\na\nn\n2\n';               confere "dupla: letras repetidas na palavra" "venceu"
roda '2\nmanga\n1\nmanga\n2\n';               confere "dupla: arriscar palavra certa" "venceu"
roda '2\nmanga\n1\nMANGA\n2\n';               confere "dupla: arriscar palavra em maiuscula" "venceu"

# --- modo dupla: derrota
roda '2\nmanga\nq\nw\ne\nt\ny\nu\np\ns\nd\nf\n2\n'; confere "dupla: derrota por erros" "perdeu"
roda '2\nmanga\nq\nw\ne\nt\ny\nu\np\ns\nd\nf\n2\n'; confere "dupla: derrota mostra a palavra" "A palavra era: manga"
roda '2\nmanga\n1\nuva\n2\n';                 confere "dupla: arriscar palavra errada" "perdeu"

# --- letra repetida / feedback
roda '2\nmanga\nm\nm\n1\nmanga\n2\n';         confere "repetida: avisa" "Essa letra ja foi digitada"
roda '2\nmanga\nz\nz\n1\nmanga\n2\n';         confere "repetida errada: avisa" "Essa letra ja foi digitada"
roda '2\nmanga\nz\n1\nmanga\n2\n';            confere "erro: avisa" "Voce errou uma letra"
roda '2\nmanga\nm\n1\nmanga\n2\n';            confere "acerto: avisa" "Voce acertou uma letra"
roda '2\nmanga\nz\n1\nmanga\n2\n';            confere "tentativas diminuem" "Tentativas Restantes:9"

# repetir 20x a mesma letra nao pode consumir tentativas
roda '2\nmanga\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\nz\n1\nmanga\n2\n'
confere "repetida: nao gasta tentativas" "venceu"

# a opcao "1" (arriscar) nao pode virar letra arriscada
roda '2\nmanga\nz\n1\nmanga\n2\n';            nao_tem "arriscar: nao registra '1' como letra" "1, "

# --- reiniciar
roda '2\nmanga\nm\na\nn\ng\n1\n4\n';          confere "reiniciar: volta ao menu e sai" "Ate mais!"
roda '2\nmanga\nm\na\nn\ng\n1\n2\nuva\nu\nv\na\n2\n'; confere "reiniciar: joga de novo" "venceu"
roda '2\nmanga\nm\na\nn\ng\nxyz\n4\n';        termina "fim de jogo: opcao invalida nao trava"

# --- modo sozinho (palavra sorteada: abacaxi, manga ou morango)
roda '1\nq\nw\ne\nt\ny\nu\np\ns\nd\nf\n2\n';  confere "sozinho: perde com 10 erros" "perdeu"
roda '1\na\nb\nc\nx\ni\nm\no\nr\nn\ng\n2\n';  termina "sozinho: partida completa termina"
roda '1\nq\nw\ne\nt\ny\nu\np\ns\nd\nf\n2\n';  confere "sozinho: mostra a palavra sorteada" "A palavra era:"

# --- entradas estranhas
roda '2\nmanga\n!\n@\n5\n1\nmanga\n2\n';      termina "simbolos e numeros como palpite"
roda '2\nmanga\nabc\n1\nmanga\n2\n';          termina "varias letras de uma vez"
roda '2\nmanga\n\xc3\xa7\n1\nmanga\n2\n';     termina "letra acentuada (UTF-8)"
roda '2\n\xc3\xa7\xc3\xa3o\nx\n';             termina "palavra secreta com acento"
roda '2\nabcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz\nz\n'; termina "palavra secreta enorme"

# --- fuzz: entradas aleatorias nunca podem travar nem crashar
n=0; ruim=0
for i in $(seq 1 150); do
    head -c 400 /dev/urandom | timeout 5 "$BIN" >/dev/null 2>&1; rc=$?
    n=$((n+1)); if [[ $rc -ne 0 ]]; then ruim=$((ruim+1)); echo "    fuzz binario rc=$rc"; fi
done
if [[ $ruim -eq 0 ]]; then ok=$((ok+1)); echo "  ok   fuzz: $n entradas binarias aleatorias"; else fail=$((fail+1)); echo "  FAIL fuzz binario"; fi

n=0; ruim=0
for i in $(seq 1 150); do
    # entradas "plausiveis": digitos 1-4, letras e quebras de linha
    tr -dc '1-4a-z\n' </dev/urandom | head -c 300 | timeout 5 "$BIN" >/dev/null 2>&1; rc=$?
    n=$((n+1)); if [[ $rc -ne 0 ]]; then ruim=$((ruim+1)); echo "    fuzz texto rc=$rc"; fi
done
if [[ $ruim -eq 0 ]]; then ok=$((ok+1)); echo "  ok   fuzz: $n entradas plausiveis aleatorias"; else fail=$((fail+1)); echo "  FAIL fuzz texto"; fi

echo; echo "$ok aprovados, $fail reprovados"
[[ $fail -eq 0 ]]
