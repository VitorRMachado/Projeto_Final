/*
 * Modulo: Objetos
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Define tipos, estados e assinaturas do modulo de selecao/desenho de objetos.
 */

#ifndef OBJETOS_H
#define OBJETOS_H

#include <GL/freeglut.h>
#include "Layout.h"

// Enumera os objetos geometricos disponiveis para renderizacao.
enum ObjetoTipo {
    OBJ_NENHUM = 0,
    OBJ_CUBO,
    OBJ_CONE,
    OBJ_ESFERA,
    OBJ_TORUS,
    OBJ_TEAPOT
};

// Define uma area retangular clicavel usada pelos menus 2D.
struct Botao {
    int x1, y1, x2, y2;
};

// Resultado semantico do processamento de clique no menu de objetos.
enum ObjetosMouseResult {
    OBJ_A_NONE = 0,
    OBJ_A_SELECIONADO,
    OBJ_A_VOLTAR
};

// Armazena o objeto atualmente selecionado no menu.
extern ObjetoTipo objetoSelecionado;

/*
 * Objetivo: Inicializar o estado do modulo de objetos.
 * O que faz: Define o objeto inicial exibido quando a aplicacao inicia.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void InicializaObjetos(void);

/*
 * Objetivo: Renderizar os botoes do menu lateral de objetos.
 * O que faz: Desenha os botoes, destacando o objeto atualmente ativo.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaBotoesMenuObjetos(void);

/*
 * Objetivo: Desenhar o objeto selecionado na viewport 3D.
 * O que faz: Emite a geometria GLUT correspondente e ajusta cor base.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaObjetoSelecionado(void);

/*
 * Objetivo: Tratar cliques do mouse no menu de objetos.
 * O que faz: Seleciona um novo objeto ou solicita retorno ao menu principal.
 * Parametros: botao, estado, x e y do evento de mouse do GLUT.
 * Retorno: Codigo ObjetosMouseResult indicando a acao executada.
 */
ObjetosMouseResult OnMouseObjetos(int botao, int estado, int x, int y);

/*
 * Objetivo: Atualizar destaque visual de hover no menu de objetos.
 * O que faz: Marca o botao atualmente sob o cursor para desenho com realce.
 * Parametros: x e y atuais do cursor na janela GLUT.
 * Retorno: nenhum.
 */
void AtualizaHoverObjetos(int x, int y);

#endif // OBJETOS_H
