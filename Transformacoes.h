/*
 * Modulo: Texturas
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Define tipos e interfaces para gerenciamento de texturas da aplicacao.
 */

#ifndef TEXTURAS_H
#define TEXTURAS_H

#include <GL/freeglut.h>
#include "Layout.h"

// Opcoes de textura disponiveis no menu lateral.
enum TexturaTipo {
    TEX_NENHUMA = 0,
    TEX_MADEIRA,
    TEX_TIJOLOS,
    TEX_CONCRETO,
    TEX_METAL,
    TEX_MARMORE,
    TEX_PEDRA,
    TEX_TERRA,
    TEX_LUA,
    TEX_TOTAL_OPCOES
};

// Resultado do processamento de clique no menu de texturas.
enum TexturasMouseResult {
    TEX_A_NONE = 0,
    TEX_A_SELECIONADA,
    TEX_A_VOLTAR
};

// Textura atualmente associada ao objeto ativo no render.
extern TexturaTipo texturaAtual;

/*
 * Objetivo: Inicializar o subsistema de texturas.
 * O que faz: Gera IDs OpenGL, carrega texturas PPM e limpa associacoes por objeto.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void InicializaTexturas(void);

/*
 * Objetivo: Desenhar os botoes de selecao de textura.
 * O que faz: Exibe opcoes de textura, opcao sem textura e opcao de voltar.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaBotoesMenuTexturas(void);

/*
 * Objetivo: Tratar cliques no menu de texturas.
 * O que faz: Associa uma textura ao objeto atual ou retorna ao menu principal.
 * Parametros: botao, estado, x e y do evento de mouse do GLUT.
 * Retorno: Codigo TexturasMouseResult descrevendo a acao.
 */
TexturasMouseResult OnMouseTexturas(int botao, int estado, int x, int y);

/*
 * Objetivo: Atualizar destaque visual de hover no menu de texturas.
 * O que faz: Marca o botao atualmente sob o cursor para desenho destacado.
 * Parametros: x e y atuais do cursor na janela GLUT.
 * Retorno: nenhum.
 */
void AtualizaHoverTexturas(int x, int y);

/*
 * Objetivo: Ativar e configurar textura para renderizacao do objeto atual.
 * O que faz: Liga GL_TEXTURE_2D, faz bind da textura e define geracao automatica de coordenadas.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void AplicaTexturas(void);

/*
 * Objetivo: Restaurar estado OpenGL apos desenhar objeto texturizado.
 * O que faz: Desliga texturizacao e reativa coloracao por material.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesativaTexturas(void);

#endif // TEXTURAS_H
