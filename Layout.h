/*
 * Modulo: Iluminacao
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Declara estruturas e funcoes para configuracao de iluminacao, material e fog.
 */

#ifndef ILUMINACAO_H
#define ILUMINACAO_H

#include <GL/freeglut.h>
#include "Layout.h"
#include "Objetos.h"

// Telas internas do menu de iluminacao.
enum IluminacaoTela {
    ILUM_MENU = 0,
    ILUM_LUZ,
    ILUM_MATERIAL,
    ILUM_SPOT,
    ILUM_FOG
};

// Resultado do processamento de mouse no menu de iluminacao.
enum IluminacaoMouseResult {
    ILUM_A_NONE = 0,
    ILUM_A_VOLTAR,
    ILUM_A_MODIFICADO
};

// Estado atual do modulo de iluminacao para feedback de codigo.
struct IluminacaoEstado {
    bool luzLigada;
    float luzPos[3];
    float luzDirecional;
    float luzAmbient;
    float luzDifusa;
    float luzEspecular;
    float luzIntensidade;
    float luzCor[3];
    float matAmbiente;
    float matDifuso;
    float matEspecular;
    float matShininess;
    bool spotLigado;
    float spotCutoff;
    float spotExponent;
    bool localViewer;
    bool twoSideLighting;
    bool fogLigado;
    int fogModo;
    float fogDensidade;
    float fogCor[3];
};

/*
 * Objetivo: Inicializar todos os estados de iluminacao, material e nevoa.
 * O que faz: Define valores padrao usados na primeira renderizacao.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void InicializaIluminacao(void);

/*
 * Objetivo: Desenhar a tela atual do menu de iluminacao.
 * O que faz: Renderiza submenu principal, luz, material, spot ou nevoa.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaBotoesMenuIluminacao(void);

/*
 * Objetivo: Tratar cliques no menu de iluminacao.
 * O que faz: Altera parametros de luz/material/fog ou navega entre telas internas.
 * Parametros: botao, estado, x e y do evento de mouse do GLUT.
 * Retorno: Codigo IluminacaoMouseResult indicando a acao executada.
 */
IluminacaoMouseResult OnMouseIluminacao(int botao, int estado, int x, int y);

/*
 * Objetivo: Atualizar sliders enquanto o mouse esta sendo arrastado.
 * O que faz: Recalcula o valor do controle ativo e solicita redesenho.
 * Parametros: x e y atuais do cursor.
 * Retorno: nenhum.
 */
void OnMouseMotionIluminacao(int x, int y);

/*
 * Objetivo: Atualizar destaque visual de hover na tela atual de iluminacao.
 * O que faz: Marca o botao sob o cursor para desenho com realce de interacao.
 * Parametros: x e y atuais do cursor na janela GLUT.
 * Retorno: nenhum.
 */
void AtualizaHoverIluminacao(int x, int y);

/*
 * Objetivo: Configurar o pipeline fixo de iluminacao da cena.
 * O que faz: Atualiza estados OpenGL de luz, material e nevoa conforme o menu.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void AplicaIluminacao(void);

/*
 * Objetivo: Ajustar a cor de fundo para coerencia visual com a nevoa.
 * O que faz: Usa a cor do fog quando ativo, mantendo fundo neutro quando inativo.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void AjustaClearColorFog(void);

/*
 * Objetivo: Informar se um slider de iluminacao esta em arraste.
 * O que faz: Permite ao controlador principal manter a captura de movimento.
 * Parametros: nenhum.
 * Retorno: true quando ha arraste ativo; caso contrario false.
 */
bool TemArrasteAtivoIluminacao(void);

/*
 * Objetivo: Desenhar um marcador visual da fonte de luz na cena 3D.
 * O que faz: Renderiza uma pequena esfera branca na posicao atual da luz quando ela esta ligada.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaIndicadorLuz(void);

/*
 * Objetivo: Fornecer os parametros atuais de iluminacao/material/fog.
 * O que faz: Copia o estado interno para uso no feedback textual de codigo.
 * Parametros: estado (saida por referencia).
 * Retorno: nenhum.
 */
void ObtemEstadoIluminacao(IluminacaoEstado& estado);

/*
 * Objetivo: Informar qual subtela de iluminacao esta ativa no momento.
 * O que faz: Retorna ILUM_MENU, ILUM_LUZ, ILUM_MATERIAL, ILUM_SPOT ou ILUM_FOG.
 * Parametros: nenhum.
 * Retorno: Valor IluminacaoTela correspondente a tela atual.
 */
IluminacaoTela ObtemTelaAtualIluminacao(void);

#endif // ILUMINACAO_H
