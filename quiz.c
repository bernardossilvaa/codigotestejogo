#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

// --- DEFINIÇÃO DAS ESTRUTURAS (iguais) ---

typedef struct {
    char* texto;
} Alternativa;

typedef struct {
    char* enunciado;
    Alternativa* alternativas;
    int num_alternativas;
    int resposta_correta; // Índice (0, 1, 2...)
    char* dica;
    int nivel;
} Pergunta;

// Estrutura para agrupar perguntas por nível
typedef struct {
    int* indices_perguntas; // Array de índices para o g_todas_perguntas
    int num_perguntas;
} NivelGrupo;

// Estrutura para o estado do jogo
typedef struct {
    int vidas;
    int nivel_atual;
    int acao_pular;   // 1 = disponível, 0 = usado
    int acao_trocar;  // 1 = disponível, 0 = usado
    int acao_dica;    // 1 = disponível, 0 = usado
} EstadoJogo;


// --- VARIÁVEIS GLOBAIS PARA DADOS DO JOGO ---
Pergunta* g_todas_perguntas = NULL;
int g_num_total_perguntas = 0;
NivelGrupo* g_niveis = NULL;
int g_max_nivel = 0;


// --- FUNÇÕES UTILITÁRIAS (algumas novas) ---

void limpar_tela() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pausar_tela() {
    printf("\nPressione Enter para continuar...");
    int c;
    while ((c = getchar()) != '\n' && c != EOF); // Limpa buffer antigo
    getchar(); // Espera pelo Enter
}

void limpar_buffer_entrada() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int get_random_int(int max) {
    if (max <= 0) return 0;
    return rand() % max;
}

void ler_string(char* buffer, int tamanho) {
    if (fgets(buffer, tamanho, stdin) != NULL) {
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') {
            buffer[len - 1] = '\0';
        } else {
            limpar_buffer_entrada();
        }
    }
}

// Nova função: aloca e copia uma string
char* alocar_e_copiar_string(const char* str) {
    if (str == NULL) return NULL;
    char* nova_str = (char*)malloc(strlen(str) + 1);
    if (nova_str) {
        strcpy(nova_str, str);
    }
    return nova_str;
}

// Nova função: remove espaços em branco e \n do início e fim
// E retorna um ponteiro para o início do conteúdo
char* trim_e_pegar_valor(char* linha, const char* prefixo) {
    size_t len_prefixo = strlen(prefixo);
    if (strncmp(linha, prefixo, len_prefixo) != 0) {
        return NULL; // Não é o prefixo esperado
    }
    
    char* inicio_valor = linha + len_prefixo;
    
    // Remove espaço em branco do início
    while (isspace((unsigned char)*inicio_valor)) {
        inicio_valor++;
    }
    
    // Remove \n ou \r do fim
    char* fim_valor = inicio_valor + strlen(inicio_valor) - 1;
    while (fim_valor > inicio_valor && (*fim_valor == '\n' || *fim_valor == '\r')) {
        *fim_valor = '\0';
        fim_valor--;
    }
    
    return inicio_valor;
}

// --- FUNÇÕES DE CARREGAMENTO E LIBERAÇÃO DE MEMÓRIA ---

// *** ESTA É A FUNÇÃO COMPLETAMENTE MODIFICADA ***
int carregar_perguntas_do_txt(const char* nome_arquivo) {
    FILE* f = fopen(nome_arquivo, "r");
    if (!f) {
        perror("Erro ao abrir o arquivo de perguntas");
        return 0;
    }

    char linha[1024];
    int capacidade_perguntas = 10;
    g_num_total_perguntas = 0;
    g_max_nivel = 0;
    
    // Alocação inicial
    g_todas_perguntas = (Pergunta*)malloc(capacidade_perguntas * sizeof(Pergunta));
    if (!g_todas_perguntas) {
        fprintf(stderr, "Erro de alocacao inicial\n");
        fclose(f);
        return 0;
    }

    // Inicializa a primeira pergunta
    Pergunta* p_atual = &g_todas_perguntas[0];
    // Zera a estrutura
    memset(p_atual, 0, sizeof(Pergunta)); 
    int capacidade_alts = 4;
    p_atual->alternativas = (Alternativa*)malloc(capacidade_alts * sizeof(Alternativa));

    while (fgets(linha, sizeof(linha), f)) {
        char* valor;

        if ((valor = trim_e_pegar_valor(linha, "NIVEL:"))) {
            p_atual->nivel = atoi(valor);
            if (p_atual->nivel > g_max_nivel) {
                g_max_nivel = p_atual->nivel;
            }
        } 
        else if ((valor = trim_e_pegar_valor(linha, "PERGUNTA:"))) {
            p_atual->enunciado = alocar_e_copiar_string(valor);
        } 
        else if ((valor = trim_e_pegar_valor(linha, "DICA:"))) {
            p_atual->dica = alocar_e_copiar_string(valor);
        } 
        else if ((valor = trim_e_pegar_valor(linha, "RESPOSTA:"))) {
            p_atual->resposta_correta = atoi(valor);
        } 
        else if ((valor = trim_e_pegar_valor(linha, "ALT:"))) {
            // Checa se precisa realocar o array de alternativas
            if (p_atual->num_alternativas >= capacidade_alts) {
                capacidade_alts *= 2;
                p_atual->alternativas = (Alternativa*)realloc(p_atual->alternativas, capacidade_alts * sizeof(Alternativa));
                if (!p_atual->alternativas) {
                    fprintf(stderr, "Erro ao realocar alternativas\n");
                    fclose(f);
                    return 0;
                }
            }
            // Adiciona a alternativa
            p_atual->alternativas[p_atual->num_alternativas].texto = alocar_e_copiar_string(valor);
            p_atual->num_alternativas++;
        } 
        else if (strncmp(linha, "%%", 2) == 0) {
            // Fim da pergunta, valida e passa para a próxima
            if (p_atual->enunciado != NULL && p_atual->num_alternativas > 0) {
                g_num_total_perguntas++;
                
                // Checa se precisa realocar o array principal de perguntas
                if (g_num_total_perguntas >= capacidade_perguntas) {
                    capacidade_perguntas *= 2;
                    g_todas_perguntas = (Pergunta*)realloc(g_todas_perguntas, capacidade_perguntas * sizeof(Pergunta));
                    if (!g_todas_perguntas) {
                         fprintf(stderr, "Erro ao realocar perguntas\n");
                         fclose(f);
                         return 0;
                    }
                }
                
                // Prepara a próxima struct de pergunta
                p_atual = &g_todas_perguntas[g_num_total_perguntas];
                memset(p_atual, 0, sizeof(Pergunta));
                capacidade_alts = 4;
                p_atual->alternativas = (Alternativa*)malloc(capacidade_alts * sizeof(Alternativa));
            } else {
                // Pergunta mal formatada, reutiliza a struct atual
                fprintf(stderr, "Aviso: Pergunta mal formatada ou incompleta. Pulando.\n");
                // Limpa o que foi alocado para esta pergunta inválida
                if(p_atual->enunciado) free(p_atual->enunciado);
                if(p_atual->dica) free(p_atual->dica);
                for(int i=0; i < p_atual->num_alternativas; i++) {
                    if(p_atual->alternativas[i].texto) free(p_atual->alternativas[i].texto);
                }
                // Não precisa free(p_atual->alternativas), pois será usado na próxima
                memset(p_atual, 0, sizeof(Pergunta));
            }
        }
    }
    
    // Libera a memória da última pergunta "em branco" que foi alocada
    free(p_atual->alternativas);

    fclose(f);

    // Organizar perguntas em grupos de níveis
    if (g_max_nivel == 0) {
         fprintf(stderr, "Erro: Nenhum nível válido encontrado nas perguntas.\n");
         return 0;
    }

    g_niveis = (NivelGrupo*)calloc(g_max_nivel + 1, sizeof(NivelGrupo));
    if (!g_niveis) {
         fprintf(stderr, "Erro ao alocar grupos de níveis.\n");
         return 0;
    }

    // Passagem 1: contar perguntas por nível
    for (int i = 0; i < g_num_total_perguntas; i++) {
        int nivel = g_todas_perguntas[i].nivel;
        if (nivel > 0 && nivel <= g_max_nivel) {
            g_niveis[nivel].num_perguntas++;
        }
    }

    // Passagem 2: alocar e preencher os índices
    for (int n = 1; n <= g_max_nivel; n++) {
        if (g_niveis[n].num_perguntas > 0) {
            g_niveis[n].indices_perguntas = (int*)malloc(g_niveis[n].num_perguntas * sizeof(int));
            int idx_atual = 0;
            for (int i = 0; i < g_num_total_perguntas; i++) {
                 if (g_todas_perguntas[i].nivel == n) {
                     g_niveis[n].indices_perguntas[idx_atual] = i;
                     idx_atual++;
                 }
            }
        } else {
             fprintf(stderr, "Aviso: Nível %d não tem perguntas.\n", n);
        }
    }
    
    return 1; // Sucesso
}


// Função de liberar memória (igual à anterior)
void liberar_memoria() {
    for (int i = 0; i < g_num_total_perguntas; i++) {
        free(g_todas_perguntas[i].enunciado);
        free(g_todas_perguntas[i].dica);

        for (int j = 0; j < g_todas_perguntas[i].num_alternativas; j++) {
            free(g_todas_perguntas[i].alternativas[j].texto);
        }
        free(g_todas_perguntas[i].alternativas);
    }
    free(g_todas_perguntas);

    for (int n = 1; n <= g_max_nivel; n++) {
        if (g_niveis[n].indices_perguntas) {
            free(g_niveis[n].indices_perguntas);
        }
    }
    free(g_niveis);
}

// --- FUNÇÕES DE LÓGICA DO JOGO (iguais) ---

Pergunta* get_pergunta_aleatoria(int nivel, Pergunta* pergunta_anterior) {
    if (nivel > g_max_nivel || g_niveis[nivel].num_perguntas == 0) {
        return NULL;
    }

    NivelGrupo* grupo = &g_niveis[nivel];
    int idx_no_grupo = get_random_int(grupo->num_perguntas);
    int idx_global = grupo->indices_perguntas[idx_no_grupo];

    Pergunta* nova_pergunta = &g_todas_perguntas[idx_global];

    if (grupo->num_perguntas == 1 || nova_pergunta != pergunta_anterior) {
        return nova_pergunta;
    }

    idx_no_grupo = (idx_no_grupo + 1) % grupo->num_perguntas;
    idx_global = grupo->indices_perguntas[idx_no_grupo];
    return &g_todas_perguntas[idx_global];
}

void exibir_pergunta(Pergunta* p) {
    if (!p) return;
    printf("----------------------------------------\n");
    printf("NÍVEL: %d\n", p->nivel);
    printf("----------------------------------------\n\n");
    printf("PERGUNTA: %s\n\n", p->enunciado);

    for (int i = 0; i < p->num_alternativas; i++) {
        printf("  %c) %s\n", (char)('a' + i), p->alternativas[i].texto);
    }
    printf("\n");
}

void exibir_estado(EstadoJogo* estado) {
    printf("--- ESTADO DO JOGO ---\n");
    printf("  Nível Atual: %d / %d\n", estado->nivel_atual, g_max_nivel);
    printf("  Vidas: %d\n", estado->vidas);
    printf("  Ações Especiais Disponíveis:\n");
    printf("    [P]ular: %s\n", (estado->acao_pular ? "Sim" : "Não"));
    printf("    [T]rocar: %s\n", (estado->acao_trocar ? "Sim" : "Não"));
    printf("    [D]ica: %s\n", (estado->acao_dica ? "Sim" : "Não"));
    printf("----------------------\n");
    pausar_tela();
}

void exibir_menu_principal() {
    printf("Escolha uma opção:\n");
    printf("  1. Responder pergunta\n");
    printf("  2. Sair do jogo\n");
    printf("  3. Utilizar ação especial\n");
    printf("  4. Mostrar estado do jogo\n");
    printf("  5. Exibir pergunta atual novamente\n");
    printf("> ");
}

char exibir_menu_acoes(EstadoJogo* estado) {
    char buffer[10];
    char escolha;
    
    printf("\n--- AÇÕES ESPECIAIS ---\n");
    printf("Escolha uma ação:\n");
    if (estado->acao_pular)  printf("  [P]ular Questão\n");
    if (estado->acao_trocar) printf("  [T]rocar Questão\n");
    if (estado->acao_dica)   printf("  [D]ica\n");
    printf("  [C]ancelar\n");
    printf("> ");

    ler_string(buffer, 10);
    escolha = toupper(buffer[0]);

    switch (escolha) {
        case 'P':
            if (!estado->acao_pular) escolha = ' '; // Inválido
            break;
        case 'T':
            if (!estado->acao_trocar) escolha = ' '; // Inválido
            break;
        case 'D':
            if (!estado->acao_dica) escolha = ' '; // Inválido
            break;
        case 'C':
            break;
        default:
            escolha = ' '; // Inválido
    }
    
    if (escolha == ' ') {
        printf("Ação inválida ou já utilizada.\n");
        pausar_tela();
    }
    
    return escolha;
}


// --- FUNÇÃO PRINCIPAL (igual) ---

int main() {
    srand(time(NULL));

    // 1. Carregar dados (agora do .txt)
    if (!carregar_perguntas_do_txt("perguntas.txt")) {
        fprintf(stderr, "Não foi possível carregar o jogo. Verifique o arquivo 'perguntas.txt'.\n");
        return 1;
    }
    
    if (g_niveis[1].num_perguntas == 0) {
        fprintf(stderr, "Erro: O nível 1 não possui perguntas. O jogo não pode começar.\n");
        liberar_memoria();
        return 1;
    }

    // 2. Inicializar estado do jogo
    EstadoJogo estado;
    estado.vidas = 1;
    estado.nivel_atual = 1;
    estado.acao_pular = 1;
    estado.acao_trocar = 1;
    estado.acao_dica = 1;

    int loop_jogo = 1;
    Pergunta* pergunta_atual = get_pergunta_aleatoria(estado.nivel_atual, NULL);

    limpar_tela();
    printf("BEM-VINDO AO JOGO DE PERGUNTAS E RESPOSTAS!\n");
    pausar_tela();

    // 3. Loop principal do jogo
    while (loop_jogo) {
        limpar_tela();
        exibir_pergunta(pergunta_atual);
        exibir_menu_principal();

        char buffer[10];
        ler_string(buffer, 10);
        char escolha = buffer[0];

        switch (escolha) {
            // 1. RESPONDER
            case '1': {
                printf("\nQual a sua resposta (a, b, c...)? ");
                ler_string(buffer, 10);
                char resposta_char = tolower(buffer[0]);

                int resposta_idx = (int)resposta_char - 'a';

                if (resposta_idx < 0 || resposta_idx >= pergunta_atual->num_alternativas) {
                    printf("Resposta inválida. Tente novamente.\n");
                    pausar_tela();
                    continue;
                }

                if (resposta_idx == pergunta_atual->resposta_correta) {
                    printf("\n*** RESPOSTA CORRETA! ***\n");
                    estado.nivel_atual++;

                    if (estado.nivel_atual > g_max_nivel) {
                        printf("\nPARABÉNS! Você respondeu todas as perguntas e VENCEU O JOGO!\n");
                        loop_jogo = 0;
                    } else {
                        // Próxima pergunta (lidando com níveis vazios)
                         while (estado.nivel_atual <= g_max_nivel && g_niveis[estado.nivel_atual].num_perguntas == 0) {
                            printf("Aviso: Nível %d não tem perguntas. Pulando para o próximo.\n", estado.nivel_atual);
                            estado.nivel_atual++;
                         }
                         
                         if (estado.nivel_atual > g_max_nivel) {
                            printf("\nPARABÉNS! Você respondeu todas as perguntas e VENCEU O JOGO!\n");
                            loop_jogo = 0;
                         } else {
                            pergunta_atual = get_pergunta_aleatoria(estado.nivel_atual, NULL);
                         }
                    }
                } else {
                    printf("\n*** RESPOSTA ERRADA! ***\n");
                    printf("A resposta correta era: %c) %s\n", 
                           (char)('a' + pergunta_atual->resposta_correta), 
                           pergunta_atual->alternativas[pergunta_atual->resposta_correta].texto);
                    
                    estado.vidas--;

                    if (estado.vidas <= 0) {
                        printf("\nGAME OVER! Você não tem mais vidas.\n");
                        loop_jogo = 0;
                    }
                }
                pausar_tela();
                break;
            }

            // 2. SAIR
            case '2':
                printf("Obrigado por jogar. Até mais!\n");
                loop_jogo = 0;
                break;

            // 3. AÇÃO ESPECIAL
            case '3': {
                char acao = exibir_menu_acoes(&estado);
                switch (acao) {
                    case 'P': // Pular
                        estado.acao_pular = 0;
                        printf("\nVocê pulou o nível %d!\n", estado.nivel_atual);
                        estado.nivel_atual++;
                        if (estado.nivel_atual > g_max_nivel) {
                            printf("\nPARABÉNS! Você pulou o último nível e VENCEU O JOGO!\n");
                            loop_jogo = 0;
                        } else {
                             while (estado.nivel_atual <= g_max_nivel && g_niveis[estado.nivel_atual].num_perguntas == 0) {
                                printf("Aviso: Nível %d não tem perguntas. Pulando para o próximo.\n", estado.nivel_atual);
                                estado.nivel_atual++;
                             }
                             if (estado.nivel_atual > g_max_nivel) {
                                printf("\nPARABÉNS! Você pulou o último nível e VENCEU O JOGO!\n");
                                loop_jogo = 0;
                             } else {
                                pergunta_atual = get_pergunta_aleatoria(estado.nivel_atual, NULL);
                             }
                        }
                        pausar_tela();
                        break;
                    
                    case 'T': // Trocar
                        estado.acao_trocar = 0;
                        printf("\nVocê trocou a pergunta!\n");
                        pergunta_atual = get_pergunta_aleatoria(estado.nivel_atual, pergunta_atual);
                        pausar_tela();
                        break;

                    case 'D': // Dica
                        estado.acao_dica = 0;
                        printf("\n--- DICA ---\n");
                        printf("  %s\n", pergunta_atual->dica);
                        printf("--------------\n");
                        pausar_tela();
                        break;
                    
                    case 'C': // Cancelar
                    default:
                        break;
                }
                break;
            }

            // 4. MOSTRAR ESTADO
            case '4':
                exibir_estado(&estado);
                break;

            // 5. EXIBIR PERGUNTA NOVAMENTE
            case '5':
                break;

            default:
                printf("Opção inválida. Tente novamente.\n");
                pausar_tela();
                break;
        }
    }

    // 4. Limpar memória
    liberar_memoria();
    return 0;
}