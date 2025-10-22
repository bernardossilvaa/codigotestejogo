# Jogo de Perguntas e Respostas em C

Implementação de um jogo de quiz (perguntas e respostas) com interface puramente textual, desenvolvido em linguagem C.

O jogo carrega suas perguntas dinamicamente de um arquivo `perguntas.txt` simples, permitindo total flexibilidade na quantidade de níveis, perguntas por nível e alternativas por pergunta. O código utiliza alocação dinâmica (`malloc`, `realloc`, `free`) para gerenciar a memória e não depende de nenhuma biblioteca externa.

## Funcionalidades

* Sistema de Vidas (jogador começa com 1 vida).
* Progressão de Nível a cada acerto.
* Carregamento de perguntas de um arquivo `perguntas.txt`.
* Estruturas de dados dinâmicas (sem limites fixos de níveis, perguntas ou alternativas).
* Ações Especiais (usáveis uma vez por jogo):
    * **Pular:** Avança para o próximo nível sem responder.
    * **Trocar:** Sorteia uma nova pergunta do mesmo nível.
    * **Dica:** Exibe uma dica para a pergunta atual.
* Menu de jogo completo para interação.

## Instruções para Compilação

Este projeto usa apenas as bibliotecas padrão do C. Você precisará de um compilador C, como o `gcc`.

**No Linux ou macOS:**
```bash
gcc quiz.c -o quiz_game -Wall -std=c99