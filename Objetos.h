/*
 * Modulo: Objetos
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Gerencia a selecao e a renderizacao dos objetos geometricos da cena.
 */

#include "Objetos.h"
#include "Layout.h"
#include "Texturas.h"
#include <cstdio>

// Rotulos dos botoes exibidos no menu de objetos.
const char* objetosLabels[6] = {
    "Cubo",
    "Cone",
    "Esfera",
    "Torus",
    "Teapot",
    "Voltar"
};

// Estado global com o objeto atual da cena.
ObjetoTipo objetoSelecionado = OBJ_CUBO;

// Retangulos clicaveis de cada botao do submenu.
static Botao objectButtons[6];

// Estado visual de interacao (hover e pressionado) do submenu.
static int objetoHoverIndex = -1;
static int objetoPressedIndex = -1;

/*
 * Objetivo: Desenhar fundo e borda com relevo 3D discreto.
 * O que faz: Renderiza preenchimento e bisel claro/escuro, invertendo quando pressionado.
 * Parametros: retangulo, cor de fundo e flag de pressionamento.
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

    glLineWidth(1.0f);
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

/*
 * Objetivo: Desenhar texto no submenu de objetos.
 * O que faz: Posiciona o raster 2D e emite caracteres usando fonte bitmap GLUT.
 * Parametros: texto e coordenadas x, y em pixels.
 * Retorno: nenhum.
 */
static void DesenhaTexto(const char* texto, int x, int y)
{
    glRasterPos2i(x, y);
    for (const char* c = texto; *c != '\0'; ++c) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }
}

/*
 * Objetivo: Desenhar um botao visual do menu.
 * O que faz: Renderiza fundo com destaque de estado ativo e desenha o rotulo.
 * Parametros: area do botao, texto do botao e flag ativo.
 * Retorno: nenhum.
 */
static void DesenhaBotao(const Botao& b, const char* texto, bool ativo, bool hover, bool pressionado)
{
    float r = 0.12f;
    float g = 0.28f;
    float bl = 0.60f;

    if (ativo) {
        r = 0.24f;
        g = 0.48f;
        bl = 0.85f;
    }
    if (hover) {
        r += 0.07f;
        g += 0.07f;
        bl += 0.07f;
        if (r > 1.0f) r = 1.0f;
        if (g > 1.0f) g = 1.0f;
        if (bl > 1.0f) bl = 1.0f;
    }

    DesenhaFundoBotao3D(b, r, g, bl, pressionado);

    glColor3f(1.0f, 1.0f, 1.0f);
    int deslocamento = pressionado ? 1 : 0;
    DesenhaTexto(texto, b.x1 + 15 + deslocamento, b.y2 + (b.y1 - b.y2) / 2 - 8 - deslocamento);
}

/*
 * Objetivo: Inicializar o modulo de objetos.
 * O que faz: Define o cubo como objeto padrao de abertura.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void InicializaObjetos(void)
{
    objetoSelecionado = OBJ_CUBO;
}

/*
 * Objetivo: Desenhar botoes do submenu de objetos.
 * O que faz: Configura projecao 2D em pixels e destaca o objeto atualmente selecionado.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaBotoesMenuObjetos(void)
{
    const int margem = 20;
    const int alturaBotao = 60;
    const int espaco = 15;
    const int larguraBotao = Tela_Menu_Largura - margem * 2;

    // glMatrixMode/glLoadIdentity preparam projecao ortografica para interface 2D.
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, Tela_Menu_Largura, 0.0, Tela_Menu_Altura);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // glDisable(GL_DEPTH_TEST) impede o z-buffer de ocultar elementos da interface.
    glDisable(GL_DEPTH_TEST);

    for (int i = 0; i < 6; ++i) {
        int y1 = Tela_Altura - margem - i * (alturaBotao + espaco);
        int y2 = y1 - alturaBotao;
        int x1 = margem;
        int x2 = margem + larguraBotao;

        objectButtons[i] = {x1, y1, x2, y2};
        bool ativo = (i + 1 == objetoSelecionado);
        if (i == 5) {
            ativo = false; // Voltar não é um objeto
        }
        bool hover = (objetoHoverIndex == i);
        bool pressionado = (objetoPressedIndex == i);
        DesenhaBotao(objectButtons[i], objetosLabels[i], ativo, hover, pressionado);
    }

    glEnable(GL_DEPTH_TEST);
}

/*
 * Objetivo: Renderizar o objeto geometrico selecionado.
 * O que faz: Escolhe primitiva GLUT por tipo e ajusta cor base conforme uso de textura.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaObjetoSelecionado(void)
{
    // Quando ha textura ativa, a cor branca evita tingimento da textura no modo modulacao.
    const bool texturaAtiva = (texturaAtual != TEX_NENHUMA);

    switch (objetoSelecionado) {
        case OBJ_CUBO:
            if (texturaAtiva) glColor3f(1.0f, 1.0f, 1.0f);
            else glColor3f(0.7f, 0.1f, 0.1f);
            glutSolidCube(2.0);
            break;
        case OBJ_CONE:
            if (texturaAtiva) glColor3f(1.0f, 1.0f, 1.0f);
            else glColor3f(0.1f, 0.7f, 0.1f);
            glutSolidCone(1.2, 2.0, 32, 32);
            break;
        case OBJ_ESFERA:
            if (texturaAtiva) glColor3f(1.0f, 1.0f, 1.0f);
            else glColor3f(0.1f, 0.1f, 0.7f);
            glutSolidSphere(1.0, 32, 32);
            break;
        case OBJ_TORUS:
            if (texturaAtiva) glColor3f(1.0f, 1.0f, 1.0f);
            else glColor3f(0.7f, 0.7f, 0.1f);
            glutSolidTorus(0.3, 0.7, 32, 32);
            break;
        case OBJ_TEAPOT:
            if (texturaAtiva) glColor3f(1.0f, 1.0f, 1.0f);
            else glColor3f(0.7f, 0.5f, 0.1f);
            glutSolidTeapot(1.0);
            break;
        default:
            if (texturaAtiva) glColor3f(1.0f, 1.0f, 1.0f);
            else glColor3f(0.7f, 0.1f, 0.1f);
            glutSolidCube(2.0);
            break;
    }
}

/*
 * Objetivo: Processar clique no submenu de objetos.
 * O que faz: Seleciona objeto para renderizacao ou retorna ao menu principal.
 * Parametros: botao, estado, x e y do evento de mouse do GLUT.
 * Retorno: Codigo ObjetosMouseResult com o efeito da acao.
 */
ObjetosMouseResult OnMouseObjetos(int botao, int estado, int x, int y)
{
    if (botao != GLUT_LEFT_BUTTON || (estado != GLUT_DOWN && estado != GLUT_UP)) {
        return OBJ_A_NONE;
    }

    if (x > Tela_Menu_Largura) {
        objetoPressedIndex = -1;
        return OBJ_A_NONE;
    }

    int yInvertido = Tela_Altura - y;

    if (estado == GLUT_UP) {
        objetoPressedIndex = -1;
        return OBJ_A_NONE;
    }

    for (int i = 0; i < 6; ++i) {
        const Botao& b = objectButtons[i];
        if (x >= b.x1 && x <= b.x2 && yInvertido >= b.y2 && yInvertido <= b.y1) {
            objetoPressedIndex = i;
            if (i == 5) {
                printf("Voltar clicado\n");
                objetoPressedIndex = -1;
                return OBJ_A_VOLTAR;
            }
            objetoSelecionado = static_cast<ObjetoTipo>(i + 1);
            printf("Objeto clicado: %s\n", objetosLabels[i]);
            objetoPressedIndex = -1;
            return OBJ_A_SELECIONADO;
        }
    }

    return OBJ_A_NONE;
}

/*
 * Objetivo: Atualizar destaque de hover no submenu de objetos.
 * O que faz: Detecta qual botao esta sob o cursor e solicita redesenho quando houver mudanca.
 * Parametros: x e y atuais do cursor na janela GLUT.
 * Retorno: nenhum.
 */
void AtualizaHoverObjetos(int x, int y)
{
    int novoHover = -1;
    if (x <= Tela_Menu_Largura) {
        int yInvertido = Tela_Altura - y;
        for (int i = 0; i < 6; ++i) {
            const Botao& b = objectButtons[i];
            if (x >= b.x1 && x <= b.x2 && yInvertido >= b.y2 && yInvertido <= b.y1) {
                novoHover = i;
                break;
            }
        }
    }

    if (novoHover != objetoHoverIndex) {
        objetoHoverIndex = novoHover;
        glutPostRedisplay();
    }
}
