/*
 * Modulo: Codigo
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Declara a interface do painel de feedback textual de comandos OpenGL.
 */

#ifndef CODIGO_H
#define CODIGO_H

#include "Layout.h"

// IDs de tela para escolher qual bloco de codigo didatico sera exibido.
enum CodigoMenuTela {
    CODIGO_MENU_PRINCIPAL = 0,
    CODIGO_MENU_OBJETOS = 1,
    CODIGO_MENU_TRANSFORMACOES = 2,
    CODIGO_MENU_PROJECAO = 3,
    CODIGO_MENU_ILUMINACAO = 4,
    CODIGO_MENU_TEXTURAS = 5
};

/*
 * Objetivo: Desenhar feedback textual de comandos OpenGL no painel inferior.
 * O que faz: Gera e renderiza, em tempo real, os comandos correspondentes ao modulo ativo.
 * Parametros: menuAtivo (valor inteiro do menu atual da aplicacao).
 * Retorno: nenhum.
 */
void DesenhaAreaFeedbackCodigo(int menuAtivo);

#endif // CODIGO_H
