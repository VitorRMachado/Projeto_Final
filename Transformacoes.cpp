/*
 * Modulo: Texturas
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Carrega texturas, associa por objeto e controla estados de texturizacao no render.
 */

#include "Texturas.h"
#include "Objetos.h"
#include "glm.h"
#include <cstdio>
#include <cstdlib>

// Rotulos de menu: opcoes de textura, opcao sem textura e opcao voltar.
static const char* texturaLabels[TEX_TOTAL_OPCOES + 2] = {
    "Madeira",
    "Tijolos",
    "Concreto",
    "Metal",
    "Marmore",
    "Pedra",
    "Terra",
    "Lua",
    "Sem textura",
    "Voltar"
};

// Estrutura que descreve a origem da textura no disco.
struct TexturaDef {
    const char* caminhoArquivo;
};

// Lista de arquivos PPM associados a cada opcao de textura.
static const TexturaDef texturaDefs[TEX_TOTAL_OPCOES] = {
    {"Texturas/WoodFloor067B_1K-JPG_Color.ppm"},
    {"Texturas/Bricks085_1K-JPG_Color.ppm"},
    {"Texturas/Concrete032_1K-JPG_Color.ppm"},
    {"Texturas/Metal061A_1K-JPG_Color.ppm"},
    {"Texturas/Marble023_1K-JPG_Color.ppm"},
    {"Texturas/Rock062_1K-JPG_Color.ppm"},
    {"Texturas/2k_earth_daymap.ppm"},
    {"Texturas/2k_moon.ppm"}
};

// Quantidade real de texturas carregaveis (exclui TEX_NENHUMA).
static const int NUM_TEXTURE_OPTIONS = TEX_TOTAL_OPCOES - 1;

// Total de botoes visiveis no menu (texturas + sem textura + voltar).
static const int NUM_TEXTURA_BOTOES = NUM_TEXTURE_OPTIONS + 2;

// IDs OpenGL de textura gerados com glGenTextures.
static GLuint texturaIds[NUM_TEXTURE_OPTIONS];

// Areas clicaveis dos botoes do submenu de texturas.
static Botao texturaButtons[NUM_TEXTURA_BOTOES];

// Estado visual de interacao (hover e pressionado) do submenu.
static int texturaHoverIndex = -1;
static int texturaPressedIndex = -1;

/*
 * Objetivo: Desenhar botao com relevo 3D discreto.
 * O que faz: Renderiza preenchimento e bisel, invertendo o sentido quando pressionado.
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

// Associacao de textura por tipo de objeto (estado persistente por objeto).
static TexturaTipo texturaPorObjeto[OBJ_TEAPOT + 1];

// Textura atualmente em uso para o objeto selecionado.
TexturaTipo texturaAtual = TEX_NENHUMA;

/*
 * Objetivo: Desenhar texto no submenu de texturas.
 * O que faz: Renderiza string bitmap em coordenadas de tela.
 * Parametros: texto, x e y.
 * Retorno: nenhum.
 */
static void DesenhaTextoTexturas(const char* texto, int x, int y)
{
    glRasterPos2i(x, y);
    for (const char* c = texto; *c != '\0'; ++c) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }
}

/*
 * Objetivo: Gerar textura procedural de contingencia.
 * O que faz: Cria padrao xadrez quando o arquivo PPM nao pode ser carregado.
 * Parametros: index da textura de destino no array de IDs.
 * Retorno: nenhum.
 */
static void GeraTexturaFallback(int index)
{
    const int tamanho = 64;
    GLubyte data[tamanho][tamanho][3];

    for (int y = 0; y < tamanho; ++y) {
        for (int x = 0; x < tamanho; ++x) {
            int bloco = ((x / 8) + (y / 8) + index) % 2;
            GLubyte valor = bloco ? 220 : 70;
            data[y][x][0] = valor;
            data[y][x][1] = valor;
            data[y][x][2] = valor;
        }
    }

    // glBindTexture define qual objeto de textura sera configurado.
    glBindTexture(GL_TEXTURE_2D, texturaIds[index]);
    // glTexParameteri define filtro e wrapping para amostragem da textura.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // gluBuild2DMipmaps cria niveis de mipmap para melhor qualidade em diferentes escalas.
    gluBuild2DMipmaps(GL_TEXTURE_2D, 3, tamanho, tamanho, GL_RGB, GL_UNSIGNED_BYTE, data);
}

/*
 * Objetivo: Carregar uma textura PPM para a GPU.
 * O que faz: Le imagem com glmReadPPM e envia para OpenGL; em falha usa fallback.
 * Parametros: index da textura na tabela de definicoes.
 * Retorno: nenhum.
 */
static void CarregaTexturaPPM(int index)
{
    int largura = 0;
    int altura = 0;
    GLubyte* image = glmReadPPM((char*)texturaDefs[index].caminhoArquivo, &largura, &altura);

    if (!image) {
        printf("Falha ao carregar PPM: %s\n", texturaDefs[index].caminhoArquivo);
        GeraTexturaFallback(index);
        return;
    }

    // Envia pixels para o objeto de textura selecionado.
    glBindTexture(GL_TEXTURE_2D, texturaIds[index]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    gluBuild2DMipmaps(GL_TEXTURE_2D, 3, largura, altura, GL_RGB, GL_UNSIGNED_BYTE, image);

    free(image);
}

/*
 * Objetivo: Recuperar a textura associada ao objeto selecionado.
 * O que faz: Valida faixa do objeto e retorna sua textura persistida.
 * Parametros: nenhum.
 * Retorno: Valor TexturaTipo do objeto atual, ou TEX_NENHUMA quando invalido.
 */
static TexturaTipo TexturaObjetoAtual(void)
{
    if (objetoSelecionado < OBJ_CUBO || objetoSelecionado > OBJ_TEAPOT) {
        return TEX_NENHUMA;
    }
    return texturaPorObjeto[objetoSelecionado];
}

/*
 * Objetivo: Definir textura para o objeto selecionado.
 * O que faz: Atualiza tabela por objeto e espelha valor em texturaAtual.
 * Parametros: t, textura a associar.
 * Retorno: nenhum.
 */
static void DefineTexturaObjetoAtual(TexturaTipo t)
{
    if (objetoSelecionado < OBJ_CUBO || objetoSelecionado > OBJ_TEAPOT) {
        return;
    }

    texturaPorObjeto[objetoSelecionado] = t;
    texturaAtual = t;
}

/*
 * Objetivo: Inicializar os recursos de textura da aplicacao.
 * O que faz: Zera associacoes por objeto, cria IDs e carrega texturas PPM.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void InicializaTexturas(void)
{
    texturaAtual = TEX_NENHUMA;

    for (int i = 0; i <= OBJ_TEAPOT; ++i) {
        texturaPorObjeto[i] = TEX_NENHUMA;
    }

    // glGenTextures reserva IDs de textura no contexto OpenGL.
    glGenTextures(NUM_TEXTURE_OPTIONS, texturaIds);
    for (int i = 0; i < NUM_TEXTURE_OPTIONS; ++i) {
        CarregaTexturaPPM(i);
    }
}

/*
 * Objetivo: Desenhar submenu de selecao de texturas.
 * O que faz: Exibe botoes em coluna e destaca textura aplicada ao objeto atual.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaBotoesMenuTexturas(void)
{
    const int margem = 20;
    const int espaco = 8;
    const int alturaUtil = Tela_Menu_Altura - 2 * margem;
    const int alturaBotao = (alturaUtil - (NUM_TEXTURA_BOTOES - 1) * espaco) / NUM_TEXTURA_BOTOES;
    const int larguraBotao = Tela_Menu_Largura - margem * 2;
    TexturaTipo texturaDoObjetoAtual = TexturaObjetoAtual();

    // Projecao ortografica em pixels para interface 2D responsiva ao clique.
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, Tela_Menu_Largura, 0.0, Tela_Menu_Altura);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Desliga teste de profundidade para nao ocultar elementos do menu.
    glDisable(GL_DEPTH_TEST);

    for (int i = 0; i < NUM_TEXTURA_BOTOES; ++i) {
        int y1 = Tela_Menu_Altura - margem - i * (alturaBotao + espaco);
        int y2 = y1 - alturaBotao;
        int x1 = margem;
        int x2 = margem + larguraBotao;

        texturaButtons[i] = {x1, y1, x2, y2};

        bool ativo = false;
        if (i < NUM_TEXTURE_OPTIONS) {
            ativo = (texturaDoObjetoAtual == static_cast<TexturaTipo>(i + 1));
        } else {
            ativo = (i == NUM_TEXTURE_OPTIONS && texturaDoObjetoAtual == TEX_NENHUMA);
        }

        if (ativo) {
            glColor3f(0.24f, 0.48f, 0.85f);
        } else {
            glColor3f(0.12f, 0.28f, 0.6f);
        }

        float r = ativo ? 0.24f : 0.12f;
        float g = ativo ? 0.48f : 0.28f;
        float bl = ativo ? 0.85f : 0.60f;
        if (texturaHoverIndex == i) {
            r += 0.07f;
            g += 0.07f;
            bl += 0.07f;
            if (r > 1.0f) r = 1.0f;
            if (g > 1.0f) g = 1.0f;
            if (bl > 1.0f) bl = 1.0f;
        }
        DesenhaFundoBotao3D(texturaButtons[i], r, g, bl, texturaPressedIndex == i);

        glColor3f(1.0f, 1.0f, 1.0f);
        int deslocamento = (texturaPressedIndex == i) ? 1 : 0;
        DesenhaTextoTexturas(texturaLabels[i], x1 + 15 + deslocamento, y2 + (y1 - y2) / 2 - 8 - deslocamento);
    }

    glEnable(GL_DEPTH_TEST);
}

/*
 * Objetivo: Processar clique do mouse no menu de texturas.
 * O que faz: Define textura do objeto atual, remove textura ou retorna ao menu principal.
 * Parametros: botao, estado, x e y do evento de mouse.
 * Retorno: Codigo TexturasMouseResult descrevendo a acao executada.
 */
TexturasMouseResult OnMouseTexturas(int botao, int estado, int x, int y)
{
    if (botao != GLUT_LEFT_BUTTON || (estado != GLUT_DOWN && estado != GLUT_UP)) {
        return TEX_A_NONE;
    }

    if (x > Tela_Menu_Largura) {
        texturaPressedIndex = -1;
        return TEX_A_NONE;
    }

    int yInvertido = Tela_Altura - y;

    if (estado == GLUT_UP) {
        texturaPressedIndex = -1;
        return TEX_A_NONE;
    }

    for (int i = 0; i < NUM_TEXTURA_BOTOES; ++i) {
        const Botao& b = texturaButtons[i];
        if (x >= b.x1 && x <= b.x2 && yInvertido >= b.y2 && yInvertido <= b.y1) {
            texturaPressedIndex = i;
            if (i == NUM_TEXTURE_OPTIONS) {
                DefineTexturaObjetoAtual(TEX_NENHUMA);
                texturaPressedIndex = -1;
                return TEX_A_SELECIONADA;
            }
            if (i == NUM_TEXTURE_OPTIONS + 1) {
                texturaPressedIndex = -1;
                return TEX_A_VOLTAR;
            }
            DefineTexturaObjetoAtual(static_cast<TexturaTipo>(i + 1));
            texturaPressedIndex = -1;
            return TEX_A_SELECIONADA;
        }
    }

    return TEX_A_NONE;
}

/*
 * Objetivo: Atualizar destaque de hover no submenu de texturas.
 * O que faz: Detecta o botao sob o cursor e agenda redesenho quando houver mudanca.
 * Parametros: x e y atuais do cursor na janela GLUT.
 * Retorno: nenhum.
 */
void AtualizaHoverTexturas(int x, int y)
{
    int novoHover = -1;
    if (x <= Tela_Menu_Largura) {
        int yInvertido = Tela_Altura - y;
        for (int i = 0; i < NUM_TEXTURA_BOTOES; ++i) {
            const Botao& b = texturaButtons[i];
            if (x >= b.x1 && x <= b.x2 && yInvertido >= b.y2 && yInvertido <= b.y1) {
                novoHover = i;
                break;
            }
        }
    }

    if (novoHover != texturaHoverIndex) {
        texturaHoverIndex = novoHover;
        glutPostRedisplay();
    }
}

/*
 * Objetivo: Ativar texturizacao para o objeto em renderizacao.
 * O que faz: Configura bind, ambiente de textura e geracao automatica de coordenadas.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void AplicaTexturas(void)
{
    TexturaTipo texturaObjetoAtual = TexturaObjetoAtual();
    texturaAtual = texturaObjetoAtual;

    if (texturaObjetoAtual == TEX_NENHUMA) {
        // glDisable desativa estagios de textura quando o objeto deve usar apenas cor/material.
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glEnable(GL_COLOR_MATERIAL);
        return;
    }

    // Desativa color material para evitar conflito entre cor direta e amostragem da textura.
    glDisable(GL_COLOR_MATERIAL);
    // glEnable(GL_TEXTURE_2D) habilita o uso de textura no pipeline fixo.
    glEnable(GL_TEXTURE_2D);
    // glBindTexture seleciona a textura do objeto atual para amostragem.
    glBindTexture(GL_TEXTURE_2D, texturaIds[texturaObjetoAtual - 1]);
    // GL_MODULATE combina cor/luz do fragmento com o texel amostrado.
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    // Coordenadas geradas automaticamente simplificam mapeamento em primitivas GLUT.
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    GLfloat sPlane[4] = {1.0f, 0.0f, 0.0f, 0.0f};
    GLfloat tPlane[4] = {0.0f, 1.0f, 0.0f, 0.0f};
    glTexGenfv(GL_S, GL_OBJECT_PLANE, sPlane);
    glTexGenfv(GL_T, GL_OBJECT_PLANE, tPlane);

    glColor3f(1.0f, 1.0f, 1.0f);
}

/*
 * Objetivo: Restaurar estado OpenGL apos desenho texturizado.
 * O que faz: Desativa geracao automatica e texturizacao, reabilitando color material.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesativaTexturas(void)
{
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_COLOR_MATERIAL);
}
