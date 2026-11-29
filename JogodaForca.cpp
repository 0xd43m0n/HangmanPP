#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <iostream>
#include <time.h>
#include <limits>
#include <cctype>

using namespace std;

void limpaTela(){
    system("clear");
}

//Se a entrada acabou (EOF / Ctrl+D), encerra o programa em vez de ficar em loop
void encerraSeFimDaEntrada(){
    if(cin.eof()){
        cout << "\nAte mais!\n";
        exit(0);
    }
}

//Le um inteiro de forma segura (retorna -1 se a entrada for invalida)
int leInteiro(){
    int valor;
    if(!(cin >> valor)){
        encerraSeFimDaEntrada();
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return -1;
    }
    return valor;
}

string retornaPalavraAleatoria(){

     //Vetor com palavras disponíveis
    string palavras[3] = {"abacaxi", "manga", "morango"};

    //Indice gerado no intervalo {0,1,2}
    int indiceAleatorio = rand() % 3;

    //Exibe a palavra aleatória
    //cout << palavras[indiceAleatorio];

    return palavras[indiceAleatorio];
}

string retornaPalavraComMascara(int tamanhoDaPalavra){

    int cont = 0;
    string palavraComMascara;

    //Coloca uma máscara
    while(cont < tamanhoDaPalavra){
        palavraComMascara += "_";
        cont++;
    }

    return palavraComMascara;
}

void exibeStatus(const string& palavraComMascara, int tamanhoDaPalavra, int tentativasRestantes, const string& letrasJaArriscadas, const string& mensagem){

    //cout << "A palavra secreta eh: " << palavra << "(Tamanho:" << tamanhoDaPalavra << ")";
    cout << mensagem;
    cout << "\nPalavra:" << palavraComMascara << "(Tamanho:" << tamanhoDaPalavra << ")";
    cout << "\nTentativas Restantes:" << tentativasRestantes;

    //Exibe as letras arriscadas
    cout << "\nLetras arriscadas:";
    for(size_t cont = 0; cont < letrasJaArriscadas.size();cont++){
        cout << letrasJaArriscadas[cont] << ", ";
    }

}

int jogar(int numeroDeJogadores){

    //Palavra a ser adivinhada
    string palavra;

    //Confere o número de jogadores
    if(numeroDeJogadores == 1){

        //Palavra a ser adivinhada
        palavra = retornaPalavraAleatoria();

    }else{

        cout << "\nDigite uma palavra:";
        cin >> palavra;
        encerraSeFimDaEntrada();
        for(size_t i = 0; i < palavra.size(); i++){
            palavra[i] = tolower((unsigned char)palavra[i]);
        }

    }

    //Tamanho da palavra
    int tamanhoDaPalavra = palavra.size();

    //Palavra mascarada
    string palavraComMascara = retornaPalavraComMascara(tamanhoDaPalavra);

    ///Variáveis Gerais
    int tentativas = 0, maximoDeTentativas = 10;            //Número de tentativas e erros
    int cont = 0;                                           //Auxiliar para laços de repetição
    char letra;                                             //Letra arriscada pelo usuário
    int opcao;                                              //Opções finais
    string letrasJaArriscadas;                              //Acumula as tentativas do jogador
    string mensagem = "Bem vindo ao jogo!";                 //Feedback do jogador
    string palavraArriscada;                                //Tentativa de arriscar a palavra completa
    bool jaDigitouLetra = false, acertouLetra = false;      //Auxiliar para saber se a letra já foi digitada


    while(palavra != palavraComMascara && maximoDeTentativas - tentativas > 0){

        limpaTela();

        //Exibe o status atual do jogo
        exibeStatus(palavraComMascara, tamanhoDaPalavra, maximoDeTentativas - tentativas, letrasJaArriscadas,mensagem);

        //Lê um palpite
        cout << "\nDigite uma letra (Ou digite 1 para arriscar a palavra):";
        cin >> letra;
        encerraSeFimDaEntrada();

        //Se digitar 1 deixa o usuário arriscar a palavra inteira
        if(letra == '1'){
            cout << "Digite a palavra:";
            cin >> palavraArriscada;
            encerraSeFimDaEntrada();
            for(size_t i = 0; i < palavraArriscada.size(); i++){
                palavraArriscada[i] = tolower((unsigned char)palavraArriscada[i]);
            }
            if(palavraArriscada == palavra){
                 palavraComMascara = palavraArriscada;
            }else{
                 tentativas = maximoDeTentativas;
            }
            continue;
        }

        letra = tolower((unsigned char)letra);

        //Verifica se a letra já foi arriscada
        if(letrasJaArriscadas.find(letra) != string::npos){
            mensagem = "Essa letra ja foi digitada!";
            jaDigitouLetra = true;
        }

        //Se for uma letra nova
        if(jaDigitouLetra == false){

            //Incrementa as letras já arriscadas
            letrasJaArriscadas += letra;

            //Percorre a palavra real e
            for(cont = 0; cont < tamanhoDaPalavra; cont++){

                //Se a letra existir na palavra escondida
                if(palavra[cont] == letra){

                    //Faço aquela letra aparecer na palavraComMascara
                    palavraComMascara[cont] = palavra[cont];

                    acertouLetra = true;

                }
            }

            if(acertouLetra == false){

                mensagem = "Voce errou uma letra!";

            }else{

                mensagem = "Voce acertou uma letra!";

            }

            //Aumenta uma tentativa realizada
            tentativas++;

        }

        //Reinicia auxiliares
        jaDigitouLetra = false;
        acertouLetra = false;

    }

    if(palavra == palavraComMascara){

        limpaTela();
        cout << "Parabens, você venceu!";
        cout << "\nDeseja reiniciar?";
        cout << "\n1-Sim";
        cout << "\n2-Nao\n";
        opcao = leInteiro();
        return opcao;

    }else{

        limpaTela();
        cout << "Bleh, você perdeu! A palavra era: " << palavra;
        cout << "\nDeseja reiniciar?";
        cout << "\n1-Sim";
        cout << "\n2-Nao\n";
        opcao = leInteiro();
        return opcao;
    }

}

void menuInicial(){

    //Opção escolhida pelo usuário
    int opcao = 0;

    //Mostra o menu até o jogador escolher sair
    while(opcao != 4){
        limpaTela();
        cout << "Bem vindo ao Jogo";
        cout << "\n1 - Jogar Sozinho";
        cout << "\n2 - Jogar em Dupla";
        cout << "\n3 - Sobre";
        cout << "\n4 - Sair";
        cout << "\nEscolha uma opcao e tecle ENTER:";

        //Faz a leitura da opcao
        opcao = leInteiro();

        //Faz algo de acordo com a opcao escolhida
        switch(opcao){
            case 1:
                //Inicia o jogo; se não quiser reiniciar, sai
                if(jogar(1) != 1){
                    opcao = 4;
                }
                break;
            case 2:
                if(jogar(2) != 1){
                    opcao = 4;
                }
                break;
            case 3:
                //Mostra informacoes do Jogo
                limpaTela();
                cout << "Jogo desenvolvido por Joao em 2017";
                cout << "\n1 - Voltar";
                cout << "\n2 - Sair\n";
                if(leInteiro() != 1){
                    opcao = 4;
                }
                break;
            case 4:
                break;
        }
    }

    cout << "Ate mais!\n";

}

int main(){

    //Para gerar números realmente aleatórios
    srand( (unsigned)time(NULL));

    menuInicial();

    return 0;
}
