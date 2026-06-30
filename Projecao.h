/*
 * Modulo: Projecao
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Gerencia o tipo de projecao da viewport 3D e o menu correspondente.
 */

#include "Projecao.h"
#include <cstdio>
#include <cmath>

// Rotulos dos botoes de tipo de projecao.
static const char* projLabels[2] = {
    "Perspectiva",
    "Ortografica"
};

// Rotulos dos sliders de posicao da camera.
static const char* camLabels[3] = {
    "Camera X",
    "Camera Y",
    "Camera Z"
};

// Limites e valores dos sliders de posicao da camera.
static const float camMin[3] = { -15.0f, -15.0f,  1.0f };
static const float camMax[3] = {  15.0f,  15.0f, 30.0f };
static float camValues[3]    = {   4.0f,   4.0f,  8.0f };

// Numero total de controles: 2 proj + 3 sliders + reset + voltar.
static const int NUM_PROJ_CONTROLES = 7;

// Areas clicaveis de todos os controles do menu.
static Botao projButtons[NUM_PROJ_CONTROLES];

// Slider de camera em arraste; -1 indica ausencia de arraste.
static int projSliderArrastando = -1;

// Estado visual de interacao (hover e pressionado) do menu.
static int projHoverIndex = -1;
static int projPressedIndex = -1;

/*
 * Objetivo: Desenhar botao com relevo 3D discreto.
 * O que faz: Renderiza preenchimento e bordas claro/escuro, invertendo quando pressionado.
 * Parametros: retangulo, cor de fundo e flag pressionado.
 * Retorno: nenhum.
 */
static void DesenhaFundoBotao3D(const Botao& b, float r, float g, float bl, bool pressionado)
{
    glColor3f(r, g, bl);
    glBegin(GL_QUADS);
        glVertex2i(b.x1, b.y1);
        glVertex2i(b.x1, b.y2);
        glVertex2i(b.x2, b.y2);
        glVertex2i(b.x2, b.y1);
    glEnd();

    float claro[3] = {r + 0.14f, g + 0.14f, bl + 0.14f};
    float escuro[3] = {r - 0.16f, g - 0.16f, bl - 0.16f};
    for (int i = 0; i < 3; ++i) {
        if (claro[i] > 1.0f) claro[i] = 1.0f;
        if (escuro[i] < 0.0f) escuro[i] = 0.0f;
    }

    const float* corSupEsq = pressionado ? escuro : claro;
    const float* corInfDir = pressionado ? claro : escuro;

    glColor3f(corSupEsq[0], corSupEsq[1], corSupEsq[2]);
    glBegin(GL_LINES);
        glVertex2i(b.x1, b.y1);
        glVertex2i(b.x2, b.y1);
        glVertex2i(b.x1, b.y1);
        glVertex2i(b.x1, b.y2);
    glEnd();

    glColor3f(corInfDir[0], corInfDir[1], corInfDir[2]);
    glBegin(GL_LINES);
        glVertex2i(b.x1, b.y2);
        glVertex2i(b.x2, b.y2);
        glVertex2i(b.x2, b.y1);
        glVertex2i(b.x2, b.y2);
    glEnd();
}

// Estado global com o tipo de projecao atualmente ativo.
ProjecaoTipo projecaoAtual = PROJ_PERSPECTIVA;

/*
 * Objetivo: Converter posicao horizontal do mouse em valor de slider de camera.
 * O que faz: Mapeamento linear entre extremidades do trilho e intervalo [min, max].
 * Parametros: x do mouse, indice do slider e limites x1/x2 da area do controle.
 * Retorno: Novo valor do slider correspondente a posicao informada.
 */
static float CalculaValorSliderProj(int x, int sliderIndex, int x1, int x2)
{
    const int padding = 10;
    int trackX1 = x1 + padding;
    int trackX2 = x2 - padding;
    if (x < trackX1) x = trackX1;
    if (x > trackX2) x = trackX2;
    float t = float(x - trackX1) / float(trackX2 - trackX1);
    return t * (camMax[sliderIndex] - camMin[sliderIndex]) + camMin[sliderIndex];
}

/*
 * Objetivo: Renderizar texto no menu de projecao.
 * O que faz: Posiciona raster 2D e desenha cada caractere com fonte bitmap GLUT.
 * Parametros: texto a desenhar e coordenadas x, y em pixels.
 * Retorno: nenhum.
 */
static void DesenhaTextoProj(const char* texto, int x, int y)
{
    glRasterPos2i(x, y);
    for (const char* c = texto; *c != '\0'; ++c) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }
}

/*
 * Objetivo: Desenhar um slider de posicao de camera no menu lateral.
 * O que faz: Renderiza fundo, trilho, preenchimento, knob, rotulo e valor.
 * Parametros: camIndex (0=X,1=Y,2=Z), ctrlIndex (posicao no array global), area do controle.
 * Retorno: nenhum.
 */
static void DesenhaSliderProj(int camIndex, int ctrlIndex, int x1, int y1, int x2, int y2)
{
    const int trackHeight = 8;
    const int padding = 10;
    int trackX1 = x1 + padding;
    int trackX2 = x2 - padding;
    int trackY  = y2 + 20;
    float normalized = (camMax[camIndex] - camMin[camIndex]) != 0.0f
        ? (camValues[camIndex] - camMin[camIndex]) / (camMax[camIndex] - camMin[camIndex])
        : 0.0f;
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;
    int trackWidth = trackX2 - trackX1;
    if (trackWidth < 0) trackWidth = 0;
    int knobX = trackX1 + (int)(trackWidth * normalized);
    if (knobX < trackX1) knobX = trackX1;
    if (knobX > trackX2) knobX = trackX2;
    int knobY = trackY;
    const int knobRadius = 10;

    Botao area = {x1, y1, x2, y2};
    float fundo = (projHoverIndex == ctrlIndex) ? 0.21f : 0.15f;
    bool pressionado = (projSliderArrastando == camIndex);
    DesenhaFundoBotao3D(area, fundo, fundo, fundo, pressionado);

    char valueText[32];
    snprintf(valueText, sizeof(valueText), "%.2f", camValues[camIndex]);
    glColor3f(1.0f, 1.0f, 1.0f);
    DesenhaTextoProj(camLabels[camIndex], x1 + 5, y1 - 14);
    glColor3f(0.75f, 0.90f, 1.0f);
    DesenhaTextoProj(valueText, x2 - 55, y1 - 14);

    glColor3f(0.2f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
        glVertex2i(trackX1, trackY - trackHeight / 2);
        glVertex2i(trackX1, trackY + trackHeight / 2);
        glVertex2i(trackX2, trackY + trackHeight / 2);
        glVertex2i(trackX2, trackY - trackHeight / 2);
    glEnd();

    glColor3f(0.24f, 0.48f, 0.85f);
    glBegin(GL_QUADS);
        glVertex2i(trackX1, trackY - trackHeight / 2);
        glVertex2i(trackX1, trackY + trackHeight / 2);
        glVertex2i(knobX,   trackY + trackHeight / 2);
        glVertex2i(knobX,   trackY - trackHeight / 2);
    glEnd();

    if (projSliderArrastando == camIndex) glColor3f(0.95f, 0.95f, 0.5f);
    else glColor3f(0.9f, 0.9f, 0.9f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2i(knobX, knobY);
        for (int i = 0; i <= 20; ++i) {
            float angle = i * 3.14159265f * 2.0f / 20.0f;
            glVertex2i(knobX + (int)(cosf(angle) * knobRadius),
                       knobY + (int)(sinf(angle) * knobRadius));
        }
    glEnd();

    projButtons[ctrlIndex] = area;
}

/*
 * Objetivo: Inicializar o tipo de projecao do modulo.
 * O que faz: Define perspectiva como modo padrao e restaura camera inicial.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void InicializaProjecao(void)
{
    projecaoAtual = PROJ_PERSPECTIVA;
    camValues[0] = 4.0f;
    camValues[1] = 4.0f;
    camValues[2] = 8.0f;
    projSliderArrastando = -1;
}

/*
 * Objetivo: Desenhar o menu lateral de selecao de projecao e camera.
 * O que faz: Renderiza botoes de tipo, sliders de camera, reset e voltar.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaBotoesMenuProjecao(void)
{
    const int margem    = 20;
    const int altBotao  = 50;
    const int espaco    = 10;
    const int largura   = Tela_Menu_Largura - margem * 2;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, Tela_Menu_Largura, 0.0, Tela_Menu_Altura);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);

    const char* labelsSufixo[2] = { "Resetar Camera", "Voltar" };

    for (int i = 0; i < NUM_PROJ_CONTROLES; ++i) {
        int y1 = Tela_Altura - margem - i * (altBotao + espaco);
        int y2 = y1 - altBotao;
        int x1 = margem;
        int x2 = margem + largura;

        if (i == 2 || i == 3 || i == 4) {
            // Sliders de Camera X, Y, Z.
            DesenhaSliderProj(i - 2, i, x1, y1, x2, y2);
            continue;
        }

        if (i == 5 || i == 6) {
            // Botoes Resetar Camera e Voltar.
            float r = 0.12f, g = 0.28f, bl = 0.60f;
            if (projHoverIndex == i) {
                r += 0.07f; g += 0.07f; bl += 0.07f;
                if (r > 1.0f) r = 1.0f;
                if (g > 1.0f) g = 1.0f;
                if (bl > 1.0f) bl = 1.0f;
            }
            projButtons[i] = {x1, y1, x2, y2};
            DesenhaFundoBotao3D(projButtons[i], r, g, bl, projPressedIndex == i);
            glColor3f(1.0f, 1.0f, 1.0f);
            int d = (projPressedIndex == i) ? 1 : 0;
            DesenhaTextoProj(labelsSufixo[i - 5], x1 + 15 + d, y2 + (y1 - y2) / 2 - 8 - d);
            continue;
        }

        // Botoes de tipo de projecao (i == 0 ou 1).
        bool ativo = (i == 0 && projecaoAtual == PROJ_PERSPECTIVA) ||
                     (i == 1 && projecaoAtual == PROJ_ORTOGRAFICA);
        float r  = ativo ? 0.24f : 0.12f;
        float g  = ativo ? 0.48f : 0.28f;
        float bl = ativo ? 0.85f : 0.60f;
        if (projHoverIndex == i) {
            r += 0.07f; g += 0.07f; bl += 0.07f;
            if (r > 1.0f) r = 1.0f;
            if (g > 1.0f) g = 1.0f;
            if (bl > 1.0f) bl = 1.0f;
        }
        projButtons[i] = {x1, y1, x2, y2};
        DesenhaFundoBotao3D(projButtons[i], r, g, bl, projPressedIndex == i);
        glColor3f(1.0f, 1.0f, 1.0f);
        int d = (projPressedIndex == i) ? 1 : 0;
        DesenhaTextoProj(projLabels[i], x1 + 15 + d, y2 + (y1 - y2) / 2 - 8 - d);
    }

    glEnable(GL_DEPTH_TEST);
}

/*
 * Objetivo: Tratar clique do mouse no menu de projecao e camera.
 * O que faz: Alterna projecao, inicia arraste de slider, reseta camera ou retorna.
 * Parametros: botao, estado, x e y do evento de mouse do GLUT.
 * Retorno: Codigo ProjecaoMouseResult com o resultado da interacao.
 */
ProjecaoMouseResult OnMouseProjecao(int botao, int estado, int x, int y)
{
    if (botao != GLUT_LEFT_BUTTON || (estado != GLUT_DOWN && estado != GLUT_UP)) {
        return PROJ_A_NONE;
    }

    if (x > Tela_Menu_Largura) {
        if (estado == GLUT_UP) projSliderArrastando = -1;
        projPressedIndex = -1;
        return PROJ_A_NONE;
    }

    int yInvertido = Tela_Altura - y;

    if (estado == GLUT_UP) {
        projSliderArrastando = -1;
        projPressedIndex = -1;
        return PROJ_A_NONE;
    }

    for (int i = 0; i < NUM_PROJ_CONTROLES; ++i) {
        const Botao& b = projButtons[i];
        if (x >= b.x1 && x <= b.x2 && yInvertido >= b.y2 && yInvertido <= b.y1) {
            if (i == 2 || i == 3 || i == 4) {
                // Inicia arraste do slider de camera X, Y ou Z.
                projSliderArrastando = i - 2;
                camValues[i - 2] = CalculaValorSliderProj(x, i - 2, b.x1, b.x2);
                glutPostRedisplay();
                return PROJ_A_TROCADO;
            }
            projPressedIndex = i;
            if (i == 5) {
                // Reseta posicao da camera para o valor padrao.
                camValues[0] = 4.0f;
                camValues[1] = 4.0f;
                camValues[2] = 8.0f;
                projPressedIndex = -1;
                glutPostRedisplay();
                return PROJ_A_TROCADO;
            }
            if (i == 6) {
                projPressedIndex = -1;
                return PROJ_A_VOLTAR;
            }
            projecaoAtual = (i == 0) ? PROJ_PERSPECTIVA : PROJ_ORTOGRAFICA;
            projPressedIndex = -1;
            return PROJ_A_TROCADO;
        }
    }

    return PROJ_A_NONE;
}

/*
 * Objetivo: Atualizar destaque de hover no menu de projecao.
 * O que faz: Detecta o botao sob o cursor e solicita redesenho quando necessario.
 * Parametros: x e y atuais do cursor na janela GLUT.
 * Retorno: nenhum.
 */
void AtualizaHoverProjecao(int x, int y)
{
    int novoHover = -1;
    if (x <= Tela_Menu_Largura) {
        int yInvertido = Tela_Altura - y;
        for (int i = 0; i < NUM_PROJ_CONTROLES; ++i) {
            const Botao& b = projButtons[i];
            if (x >= b.x1 && x <= b.x2 && yInvertido >= b.y2 && yInvertido <= b.y1) {
                novoHover = i;
                break;
            }
        }
    }

    if (novoHover != projHoverIndex) {
        projHoverIndex = novoHover;
        glutPostRedisplay();
    }
}

/*
 * Objetivo: Configurar a projecao da viewport 3D conforme selecao atual.
 * O que faz: Reinicia a matriz de projecao e aplica gluPerspective ou glOrtho.
 * Parametros: largura e altura da viewport para calculo de aspecto.
 * Retorno: nenhum.
 */
void AjustaProjecaoParaViewport(int largura, int altura)
{
    double aspect = (double)largura / (double)altura;

    // glMatrixMode(GL_PROJECTION) seleciona a matriz de projecao da camera.
    glMatrixMode(GL_PROJECTION);
    // glLoadIdentity evita acumulacao de projecoes entre frames.
    glLoadIdentity();

    if (projecaoAtual == PROJ_PERSPECTIVA) {
        // gluPerspective cria volume piramidal de visao com profundidade realista.
        gluPerspective(60.0, aspect, 1.0, 100.0);
    } else {
        // glOrtho remove efeito de perspectiva, util para comparacao de formas e medidas.
        double orthoSize = 5.0;
        glOrtho(-orthoSize * aspect, orthoSize * aspect, -orthoSize, orthoSize, 1.0, 100.0);
    }
}

/*
 * Objetivo: Verificar se existe arraste de slider de camera ativo.
 * O que faz: Retorna true enquanto o usuario arrasta um dos tres sliders.
 * Parametros: nenhum.
 * Retorno: true em arraste ativo; false caso contrario.
 */
bool TemArrasteAtivoProjecao(void)
{
    return projSliderArrastando != -1;
}

/*
 * Objetivo: Atualizar slider de camera durante arraste do mouse.
 * O que faz: Recalcula o valor do slider ativo e solicita redesenho.
 * Parametros: x e y atuais do cursor.
 * Retorno: nenhum.
 */
void OnMouseMotionProjecao(int x, int y)
{
    if (projSliderArrastando < 0 || projSliderArrastando >= 3) return;
    int ctrlIndex = projSliderArrastando + 2;
    const Botao& b = projButtons[ctrlIndex];
    camValues[projSliderArrastando] = CalculaValorSliderProj(x, projSliderArrastando, b.x1, b.x2);
    glutPostRedisplay();
}

/*
 * Objetivo: Retornar a posicao atual da camera.
 * O que faz: Expoe os valores dos sliders para outros modulos.
 * Parametros: estado (saida por referencia).
 * Retorno: nenhum.
 */
void ObtemEstadoCamera(CameraEstado& estado)
{
    estado.camX = camValues[0];
    estado.camY = camValues[1];
    estado.camZ = camValues[2];
}
