#!/usr/bin/env bash
# Testes de ponta a ponta da interface grafica (./forca).
# Sobe um X virtual (Xvfb), simula teclado/mouse (xdotool) e confere pixels (ImageMagick).
# Uso: tests/test_gui.sh [caminho-do-binario]
# Requer: xvfb, xdotool, imagemagick.
BIN=$(realpath "${1:-./forca}")
RAIZ=$(pwd)
TMP=$(mktemp -d)
D=:97
export DISPLAY=$D
ok=0; fail=0
APP=""

for ferramenta in Xvfb xdotool convert import; do
    command -v $ferramenta >/dev/null || { echo "faltou instalar: $ferramenta"; exit 2; }
done

Xvfb $D -screen 0 800x680x24 -nolisten tcp >/dev/null 2>&1 &
XVFB=$!
cleanup() { [[ -n "$APP" ]] && kill $APP 2>/dev/null; kill $XVFB 2>/dev/null; rm -rf "$TMP"; }
trap cleanup EXIT
for i in $(seq 1 50); do [[ -S /tmp/.X11-unix/X97 ]] && break; sleep 0.1; done

# cores do jogo (iguais as de ForcaGUI.cpp)
BOTAO="46,54,72"; HOVER="66,78,104"; ACERTO_TECLA="40,96,62"; ERRO_TECLA="104,44,44"
DOURADO="70,60,30"; VERDE="88,196,120"; VERMELHO="232,93,93"; AMARELO="255,196,61"

# --- helpers
inicia()  { (cd "${2:-$RAIZ}" && FORCA_SEED=${1:-48} "$BIN" >/dev/null 2>&1 &) ; sleep 0.9
            APP=$(pgrep -n -f "$BIN"); xdotool mousemove 5 670; sleep 0.2; }
para()    { [[ -n "$APP" ]] && { disown $APP 2>/dev/null; kill $APP 2>/dev/null; }; APP=""; sleep 0.3; }
vivo()    { kill -0 $APP 2>/dev/null; }
tecla()   { xdotool key --delay 60 "$@"; sleep 0.25; }
digita()  { xdotool type --delay 90 "$1"; sleep 0.3; }
clica()   { xdotool mousemove $1 $2; sleep 0.15; xdotool click 1; sleep 0.35; }
foto()    { import -window root "$TMP/$1.png"; }
# pixel <foto> x y  ->  "r,g,b"
pixel()   { convert "$TMP/$1.png" -format '%[fx:int(255*p{'$2','$3'}.r+0.5)],%[fx:int(255*p{'$2','$3'}.g+0.5)],%[fx:int(255*p{'$2','$3'}.b+0.5)]' info:; }
# tem_cor <foto> x y w h r,g,b -> sucesso se a cor existe na regiao
tem_cor() { convert "$TMP/$1.png" -crop $4x$5+$2+$3 +repage -format %c histogram:info:- | grep -q "srgb(${6})"; }
# posicao da tecla de letra (canto, longe do texto)
tx() { local i=$(( $(printf '%d' "'$1") - 97 )); echo $(( 152 + (i % 9) * 56 + 4 )); }
ty() { local i=$(( $(printf '%d' "'$1") - 97 )); echo $(( 505 + (i / 9) * 54 + 4 )); }
cor_tecla() { pixel $1 $(tx $2) $(ty $2); }

marca() { # marca <nome> <ok?>
    if [[ $2 == 0 ]]; then ok=$((ok+1)); echo "  ok   $1"
    else fail=$((fail+1)); echo "  FAIL $1   (fotos em $TMP)"; trap - EXIT; kill $APP $XVFB 2>/dev/null; cp -r "$TMP" "/tmp/forca_gui_falha_$$" 2>/dev/null; echo "       fotos copiadas para /tmp/forca_gui_falha_$$"; trap cleanup EXIT; fi
}
igual()  { [[ "$2" == "$3" ]]; marca "$1  [$2 == $3]" $?; }
casa()   { [[ "$2" =~ $3 ]]; marca "$1  [$2]" $?; }
verdade() { local nome=$1; shift; "$@"; marca "$nome" $?; }

entra_no_jogo() { tecla 1; clica 560 226; }   # 1 = sozinho, depois categoria Frutas (seed 48 -> laranja)

# ======================================================== menu
inicia; foto menu
igual "menu: botao Jogar sozinho desenhado" "$(pixel menu 250 240)" "$BOTAO"
igual "menu: botao Sair desenhado" "$(pixel menu 250 390)" "$BOTAO"
verdade "menu: titulo amarelo" tem_cor menu 150 90 500 70 "$AMARELO"
xdotool mousemove 400 258; sleep 0.3; foto hover
igual "menu: botao muda de cor com o mouse em cima" "$(pixel hover 250 240)" "$HOVER"
xdotool mousemove 5 670; sleep 0.2

# ======================================================== categorias
tecla 1; foto cat
igual "categorias: botao 'Todas' em destaque" "$(pixel cat 100 210)" "$DOURADO"
igual "categorias: botao de categoria desenhado" "$(pixel cat 420 210)" "$BOTAO"
tecla Escape; foto volta
igual "categorias: Esc volta ao menu" "$(pixel volta 250 240)" "$BOTAO"
tecla 1; clica 700 20; foto volta2
igual "categorias: botao Menu volta ao menu" "$(pixel volta2 250 240)" "$BOTAO"

# ======================================================== partida (palavra: laranja)
entra_no_jogo; foto jogo
igual "jogo: teclado virtual comeca limpo (A)" "$(cor_tecla jogo a)" "$BOTAO"
igual "jogo: teclado virtual comeca limpo (Z)" "$(cor_tecla jogo z)" "$BOTAO"
tecla a; tecla z; foto p1
igual "jogo: letra certa fica verde" "$(cor_tecla p1 a)" "$ACERTO_TECLA"
igual "jogo: letra errada fica vermelha" "$(cor_tecla p1 z)" "$ERRO_TECLA"
tecla a; tecla z; foto p2
igual "jogo: repetir letra nao muda nada (certa)" "$(cor_tecla p2 a)" "$ACERTO_TECLA"
igual "jogo: repetir letra nao muda nada (errada)" "$(cor_tecla p2 z)" "$ERRO_TECLA"
tecla 5; tecla space; tecla minus; foto p3
verdade "jogo: simbolos e numeros nao quebram nem marcam teclas" vivo
igual "jogo: tecla nao tocada continua limpa" "$(cor_tecla p3 b)" "$BOTAO"

# clique do mouse no teclado virtual
clica $(( $(tx r) + 20 )) $(( $(ty r) + 15 )); foto clique
igual "mouse: clicar numa tecla certa (R)" "$(cor_tecla clique r)" "$ACERTO_TECLA"
clica $(( $(tx k) + 20 )) $(( $(ty k) + 15 )); foto clique2
igual "mouse: clicar numa tecla errada (K)" "$(cor_tecla clique2 k)" "$ERRO_TECLA"
clica $(( $(tx r) + 20 )) $(( $(ty r) + 15 )); foto clique3
igual "mouse: clicar de novo na mesma tecla nao faz nada" "$(cor_tecla clique3 r)" "$ACERTO_TECLA"

# vitoria: laranja = l a r a n j a
tecla l; tecla n; foto quase
igual "jogo: sem tela de fim com a palavra incompleta (fundo normal)" "$(pixel quase 790 670)" "24,28,38"
tecla j; foto vitoria
verdade "vitoria: mensagem verde" tem_cor vitoria 100 150 600 70 "$VERDE"
casa "vitoria: tela escurece (veu escuro sobre o fundo)" "$(pixel vitoria 790 670)" '^1[0-4],1[0-4],(1[7-9]|2[0-3])$'
tecla z; foto depois
verdade "vitoria: teclas nao funcionam depois do fim" vivo

# jogar de novo (Enter) e derrota
tecla Return; foto novo
igual "fim: Enter comeca nova partida (teclado limpo)" "$(cor_tecla novo a)" "$BOTAO"
digita "qwxyzk"; foto derrota
verdade "derrota: mensagem vermelha" tem_cor derrota 100 150 600 70 "$VERMELHO"
# botao "Jogar de novo" por clique
clica 300 425; foto novo2
igual "fim: botao 'Jogar de novo' reinicia" "$(cor_tecla novo2 a)" "$BOTAO"

# Esc e botao Menu durante a partida
tecla Escape; foto menu2
igual "jogo: Esc volta ao menu" "$(pixel menu2 250 240)" "$BOTAO"
entra_no_jogo; clica 700 20; foto menu3
igual "jogo: botao Menu volta ao menu" "$(pixel menu3 250 240)" "$BOTAO"

# placar: apos vitoria + derrota, voltar ao menu mostra o placar em amarelo
foto placar
verdade "menu: placar em destaque depois de jogar" tem_cor placar 150 460 500 40 "$AMARELO"

# ======================================================== modo dupla
tecla 2; foto dupla
igual "dupla: tela de palavra secreta (caixa)" "$(pixel dupla 150 265)" "$BOTAO"
tecla a; tecla Return; foto dupla2
igual "dupla: Enter com 1 letra nao avanca" "$(pixel dupla2 150 265)" "$BOTAO"
tecla BackSpace; tecla BackSpace; tecla BackSpace
digita "MANGA"; digita "1 9-"; foto dupla3
verdade "dupla: digitar nao quebra" vivo
tecla Return; foto dupla4
igual "dupla: Enter com palavra valida inicia a partida" "$(cor_tecla dupla4 a)" "$BOTAO"
digita "manga"; foto dupla5
verdade "dupla: vitoria com a palavra digitada em maiuscula" tem_cor dupla5 100 150 600 70 "$VERDE"
tecla Escape; sleep 0.2

# palavra secreta muito longa e backspace
tecla 2; digita "abcdefghijklmnopqrstuvwxyz"; tecla Return; foto longa
verdade "dupla: palavra gigante e truncada sem travar" vivo
tecla Escape

# ======================================================== sair
tecla Escape; sleep 0.8
if vivo; then marca "sair: Esc no menu fecha o programa" 1; else marca "sair: Esc no menu fecha o programa" 0; fi
APP=""

# ======================================================== botao Sair por clique
inicia; clica 400 408; sleep 0.6
if vivo; then marca "sair: botao Sair fecha o programa" 1; else marca "sair: botao Sair fecha o programa" 0; fi
APP=""

# ======================================================== sem palavras.txt (usa lista embutida)
mkdir "$TMP/vazia"
inicia 1 "$TMP/vazia"; tecla 1; foto semarq
igual "sem palavras.txt: ainda abre a escolha de categorias" "$(pixel semarq 100 210)" "$DOURADO"
clica 420 226; foto semarq2
verdade "sem palavras.txt: consegue jogar" vivo
igual "sem palavras.txt: teclado limpo" "$(cor_tecla semarq2 a)" "$BOTAO"
para

# palavras.txt so com lixo
mkdir "$TMP/lixo"; printf 'lixo\n;;;\nA;b\n' > "$TMP/lixo/palavras.txt"
inicia 1 "$TMP/lixo"; tecla 1; clica 420 226; foto lixo
verdade "palavras.txt invalido: cai na lista embutida e joga" vivo
igual "palavras.txt invalido: partida comeca" "$(cor_tecla lixo a)" "$BOTAO"
para

# ======================================================== estresse: teclas e cliques aleatorios
inicia 7
RANDOM=42
for i in $(seq 1 400); do
    case $((RANDOM % 6)) in
        0) xdotool mousemove $((RANDOM % 800)) $((RANDOM % 680)) click 1 ;;
        1) xdotool key $(printf "\\$(printf '%03o' $((97 + RANDOM % 26)))") ;;
        2) xdotool key Return ;;
        3) xdotool key BackSpace ;;
        4) xdotool key $((1 + RANDOM % 9)) ;;
        5) xdotool mousemove $((RANDOM % 800)) $((RANDOM % 680)) ;;
    esac
done
sleep 0.5
verdade "estresse: 400 acoes aleatorias sem crash" vivo
para

echo; echo "$ok aprovados, $fail reprovados"
[[ $fail -eq 0 ]]
