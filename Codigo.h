/*
 * Modulo: Codigo
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Monta e desenha o painel de feedback textual com comandos OpenGL.
 */

#include "Codigo.h"
#include "Objetos.h"
#include "Transformacoes.h"
#include "Projecao.h"
#include "Iluminacao.h"
#include "Texturas.h"

#include <GL/freeglut.h>
#include <cctype>
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>

// Fonte bitmap utilizada para exibicao das linhas no painel inferior.
static void* gFonteCodigo = GLUT_BITMAP_8_BY_13;

/*
 * Objetivo: Desenhar um retangulo preenchido no painel de feedback.
 * O que faz: Renderiza um quad 2D com a cor indicada.
 * Parametros: x0, y0, x1, y1 (limites) e r, g, b (cor).
 * Retorno: nenhum.
 */
static void DesenhaRetanguloPreenchido(int x0, int y0, int x1, int y1, float r, float g, float b)
{
    // glColor3f define a cor aplicada aos vertices emitidos em seguida.
    glColor3f(r, g, b);
    // glBegin(GL_QUADS) inicia desenho de quadrilatero preenchido.
    glBegin(GL_QUADS);
    glVertex2i(x0, y0);
    glVertex2i(x1, y0);
    glVertex2i(x1, y1);
    glVertex2i(x0, y1);
    glEnd();
}

/*
 * Objetivo: Desenhar a borda retangular do painel.
 * O que faz: Emite uma linha fechada com os quatro vertices do contorno.
 * Parametros: x0, y0, x1, y1 (limites) e r, g, b (cor).
 * Retorno: nenhum.
 */
static void DesenhaBordaRetangulo(int x0, int y0, int x1, int y1, float r, float g, float b)
{
    glColor3f(r, g, b);
    // GL_LINE_LOOP conecta os vertices e fecha automaticamente o contorno.
    glBegin(GL_LINE_LOOP);
    glVertex2i(x0, y0);
    glVertex2i(x1, y0);
    glVertex2i(x1, y1);
    glVertex2i(x0, y1);
    glEnd();
}

/*
 * Objetivo: Renderizar uma linha de texto simples na interface 2D.
 * O que faz: Posiciona o raster e desenha caractere por caractere.
 * Parametros: texto e coordenadas x, y em pixels.
 * Retorno: nenhum.
 */
static void DesenhaTextoSimples(const char* texto, int x, int y)
{
    // glRasterPos2i define o ponto inicial para a escrita bitmap.
    glRasterPos2i(x, y);
    for (const char* c = texto; *c != '\0'; ++c) {
        glutBitmapCharacter(gFonteCodigo, *c);
    }
}

/*
 * Objetivo: Desenhar um trecho de texto com cor especifica.
 * O que faz: Renderiza uma substring e avanca a posicao x conforme a largura dos caracteres.
 * Parametros: inicio, tamanho, x (referencia), y e componentes r, g, b.
 * Retorno: nenhum.
 */
static void DesenhaTrechoColorido(const char* inicio, int tamanho, int& x, int y, float r, float g, float b)
{
    glColor3f(r, g, b);
    glRasterPos2i(x, y);
    for (int i = 0; i < tamanho; ++i) {
        glutBitmapCharacter(gFonteCodigo, inicio[i]);
        x += glutBitmapWidth(gFonteCodigo, inicio[i]);
    }
}

/*
 * Objetivo: Detectar inicio de literal numerico durante a colorizacao.
 * O que faz: Reconhece digitos e sinal opcional seguido de digito.
 * Parametros: texto completo e indice i da varredura.
 * Retorno: true quando i representa inicio de numero.
 */
static bool EhInicioNumero(const char* texto, int i)
{
    const unsigned char atual = (unsigned char)texto[i];
    const unsigned char prox = (unsigned char)texto[i + 1];
    if (std::isdigit(atual)) {
        return true;
    }
    if ((texto[i] == '-' || texto[i] == '+') && std::isdigit(prox)) {
        return true;
    }
    return false;
}

/*
 * Objetivo: Aplicar colorizacao sintatica em uma linha do feedback.
 * O que faz: Diferencia comentarios, numeros, tokens GL_* e chamadas gl*.
 * Parametros: texto da linha e coordenadas x, y de desenho.
 * Retorno: nenhum.
 */
static void DesenhaLinhaCodigoColorida(const char* texto, int x, int y)
{
    // Comentarios do pseudo-codigo recebem cor dedicada para legibilidade.
    if (texto[0] == '/' && texto[1] == '/') {
        int tamanho = 0;
        while (texto[tamanho] != '\0') {
            ++tamanho;
        }
        const bool comentarioAtivo = std::strstr(texto, "[ATIVO]") != NULL;
        if (comentarioAtivo) {
            DesenhaTrechoColorido(texto, tamanho, x, y, 0.59f, 0.82f, 0.98f);
        } else {
            DesenhaTrechoColorido(texto, tamanho, x, y, 0.40f, 0.78f, 0.44f);
        }
        return;
    }

    int i = 0;
    while (texto[i] != '\0') {
        // Nao agrupa apenas caracteres; identifica tambem floats com sufixo f/F.
        if (EhInicioNumero(texto, i)) {
            int inicio = i;
            if (texto[i] == '-' || texto[i] == '+') {
                ++i;
            }
            while (std::isdigit((unsigned char)texto[i]) || texto[i] == '.') {
                ++i;
            }
            if (texto[i] == 'f' || texto[i] == 'F') {
                ++i;
            }
            DesenhaTrechoColorido(texto + inicio, i - inicio, x, y, 0.95f, 0.74f, 0.36f);
            continue;
        }

        if (std::isalpha((unsigned char)texto[i]) || texto[i] == '_') {
            int inicio = i;
            while (std::isalnum((unsigned char)texto[i]) || texto[i] == '_') {
                ++i;
            }

            // Destaca simbolos OpenGL para aproximar a leitura de um editor de codigo.
            if (i - inicio >= 3 && texto[inicio] == 'G' && texto[inicio + 1] == 'L' && texto[inicio + 2] == '_') {
                DesenhaTrechoColorido(texto + inicio, i - inicio, x, y, 0.67f, 0.58f, 0.95f);
            } else if ((i - inicio >= 2 && texto[inicio] == 'g' && texto[inicio + 1] == 'l') && texto[i] == '(') {
                DesenhaTrechoColorido(texto + inicio, i - inicio, x, y, 0.43f, 0.70f, 0.98f);
            } else {
                DesenhaTrechoColorido(texto + inicio, i - inicio, x, y, 0.92f, 0.93f, 0.95f);
            }
            continue;
        }

        DesenhaTrechoColorido(texto + i, 1, x, y, 0.92f, 0.93f, 0.95f);
        ++i;
    }
}

/*
 * Objetivo: Retornar comando GLUT textual do objeto selecionado.
 * O que faz: Mapeia enum do objeto para a chamada de desenho correspondente.
 * Parametros: objeto selecionado na aplicacao.
 * Retorno: String constante com comando de desenho.
 */
static const char* NomeObjeto(ObjetoTipo objeto)
{
    switch (objeto) {
        case OBJ_CUBO: return "glutSolidCube(2.0);";
        case OBJ_CONE: return "glutSolidCone(1.2, 2.0, 32, 32);";
        case OBJ_ESFERA: return "glutSolidSphere(1.0, 32, 32);";
        case OBJ_TORUS: return "glutSolidTorus(0.3, 0.7, 32, 32);";
        case OBJ_TEAPOT: return "glutSolidTeapot(1.0);";
        default: return "glutSolidCube(2.0);";
    }
}

/*
 * Objetivo: Retornar nome textual da textura ativa.
 * O que faz: Mapeia enum TexturaTipo para identificador usado no feedback.
 * Parametros: textura selecionada.
 * Retorno: String constante com nome da textura.
 */
static const char* NomeTextura(TexturaTipo textura)
{
    switch (textura) {
        case TEX_MADEIRA: return "TEX_MADEIRA";
        case TEX_TIJOLOS: return "TEX_TIJOLOS";
        case TEX_CONCRETO: return "TEX_CONCRETO";
        case TEX_METAL: return "TEX_METAL";
        case TEX_MARMORE: return "TEX_MARMORE";
        case TEX_PEDRA: return "TEX_PEDRA";
        case TEX_TERRA: return "TEX_TERRA";
        case TEX_LUA: return "TEX_LUA";
        default: return "TEX_NENHUMA";
    }
}

/*
 * Objetivo: Gerar o bloco de feedback do modulo de objetos.
 * O que faz: Insere comentario de contexto e comando do objeto ativo.
 * Parametros: linhas, vetor de saida do pseudo-codigo.
 * Retorno: nenhum.
 */
static void GeraCodigoObjetos(std::vector<std::string>& linhas)
{
    linhas.push_back("// Configuracao do objeto");
    linhas.push_back(NomeObjeto(objetoSelecionado));
}

/*
 * Objetivo: Gerar o bloco de transformacoes para o painel de feedback.
 * O que faz: Converte estado dos sliders em chamadas de transformacao OpenGL.
 * Parametros: linhas, vetor de saida do pseudo-codigo.
 * Retorno: nenhum.
 */
static void GeraCodigoTransformacoes(std::vector<std::string>& linhas)
{
    TransformacoesEstado estado;
    ObtemEstadoTransformacoes(estado);

    char buffer[256];
    linhas.push_back("// Configuracao das transformacoes");
    linhas.push_back("glMatrixMode(GL_MODELVIEW);");
    linhas.push_back("glLoadIdentity();");
    // glPushMatrix/glPopMatrix isolam as transformacoes do objeto no exemplo didatico.
    linhas.push_back("glPushMatrix();");
    snprintf(buffer, sizeof(buffer), "glTranslatef(%.2ff, %.2ff, 0.0f);", estado.translacaoX, estado.translacaoY);
    linhas.push_back(buffer);
    snprintf(buffer, sizeof(buffer), "glRotatef(%.2ff, 1.0f, 0.0f, 0.0f);", estado.rotacaoX);
    linhas.push_back(buffer);
    snprintf(buffer, sizeof(buffer), "glRotatef(%.2ff, 0.0f, 1.0f, 0.0f);", estado.rotacaoY);
    linhas.push_back(buffer);
    snprintf(buffer, sizeof(buffer), "glRotatef(%.2ff, 0.0f, 0.0f, 1.0f);", estado.rotacaoZ);
    linhas.push_back(buffer);
    snprintf(buffer, sizeof(buffer), "GLfloat escala = %.2ff;", estado.escala);
    linhas.push_back(buffer);
    linhas.push_back("glScalef(escala, escala, escala);");
    snprintf(buffer, sizeof(buffer), "// Equivalente numerico: glScalef(%.2ff, %.2ff, %.2ff);", estado.escala, estado.escala, estado.escala);
    linhas.push_back(buffer);
    linhas.push_back(NomeObjeto(objetoSelecionado));
    linhas.push_back("glPopMatrix();");
}

/*
 * Objetivo: Gerar o bloco de projecao e camera no feedback.
 * O que faz: Monta comandos de matriz de projecao e posicionamento da camera.
 * Parametros: linhas, vetor de saida do pseudo-codigo.
 * Retorno: nenhum.
 */
static void GeraCodigoProjecao(std::vector<std::string>& linhas)
{
    char buffer[256];
    const float aspect = (float)Tela_3D_Largura / (float)Tela_3D_Altura;

    CameraEstado cam;
    ObtemEstadoCamera(cam);

    linhas.push_back("// Configuracao da projecao e da camera");
    // glMatrixMode(GL_PROJECTION) seleciona a matriz responsavel pelo volume de visao.
    linhas.push_back("glMatrixMode(GL_PROJECTION);");
    linhas.push_back("glLoadIdentity();");
    if (projecaoAtual == PROJ_PERSPECTIVA) {
        // gluPerspective aplica projecao com perspectiva e profundidade aparente.
        snprintf(buffer, sizeof(buffer), "gluPerspective(60.0, %.3ff, 1.0, 100.0);", aspect);
        linhas.push_back(buffer);
    } else {
        // glOrtho aplica projecao ortografica sem convergencia de linhas.
        snprintf(buffer, sizeof(buffer), "glOrtho(%.3f, %.3f, -5.000, 5.000, 1.0, 100.0);", -5.0f * aspect, 5.0f * aspect);
        linhas.push_back(buffer);
    }
    linhas.push_back("glMatrixMode(GL_MODELVIEW);");
    linhas.push_back("glLoadIdentity();");
    snprintf(buffer, sizeof(buffer),
             "gluLookAt(%.2f, %.2f, %.2f, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0);",
             cam.camX, cam.camY, cam.camZ);
    linhas.push_back(buffer);
}

/*
 * Objetivo: Gerar bloco de feedback da subtela Luz.
 * O que faz: Emite comandos de habilitacao e parametros da GL_LIGHT0.
 * Parametros: linhas (saida) e estado atual de iluminacao.
 * Retorno: nenhum.
 */
static void GeraCodigoIluminacaoLuz(std::vector<std::string>& linhas, const IluminacaoEstado& estado)
{
    char buffer[256];
    linhas.push_back("// Configuracao da iluminacao");
    if (estado.luzLigada) {
        // glEnable ativa o sistema de iluminacao e a fonte de luz principal.
        linhas.push_back("glEnable(GL_LIGHTING);");
        linhas.push_back("glEnable(GL_LIGHT0);");
    } else {
        linhas.push_back("glDisable(GL_LIGHT0);");
        linhas.push_back("glDisable(GL_LIGHTING);");
    }

    snprintf(buffer, sizeof(buffer), "GLfloat luzPosicao[] = { %.2ff, %.2ff, %.2ff, %.2ff };",
             estado.luzPos[0], estado.luzPos[1], estado.luzPos[2], estado.luzDirecional);
    linhas.push_back(buffer);
    // glLightfv envia vetores de parametros para posicao e componentes de luz.
    linhas.push_back("glLightfv(GL_LIGHT0, GL_POSITION, luzPosicao);");
    snprintf(buffer, sizeof(buffer), "GLfloat luzAmbiente[] = { %.2ff, %.2ff, %.2ff, 1.0f };",
             estado.luzCor[0] * estado.luzAmbient * estado.luzIntensidade,
             estado.luzCor[1] * estado.luzAmbient * estado.luzIntensidade,
             estado.luzCor[2] * estado.luzAmbient * estado.luzIntensidade);
    linhas.push_back(buffer);
    linhas.push_back("glLightfv(GL_LIGHT0, GL_AMBIENT, luzAmbiente);");
    snprintf(buffer, sizeof(buffer), "GLfloat luzDifusa[] = { %.2ff, %.2ff, %.2ff, 1.0f };",
             estado.luzCor[0] * estado.luzDifusa * estado.luzIntensidade,
             estado.luzCor[1] * estado.luzDifusa * estado.luzIntensidade,
             estado.luzCor[2] * estado.luzDifusa * estado.luzIntensidade);
    linhas.push_back(buffer);
    linhas.push_back("glLightfv(GL_LIGHT0, GL_DIFFUSE, luzDifusa);");
    snprintf(buffer, sizeof(buffer), "GLfloat intensidadeEspecular = %.2ff;", estado.luzEspecular);
    linhas.push_back(buffer);
    snprintf(buffer, sizeof(buffer), "GLfloat luzEspecular[] = { %.2ff, %.2ff, %.2ff, 1.0f };",
             estado.luzCor[0] * estado.luzEspecular * estado.luzIntensidade,
             estado.luzCor[1] * estado.luzEspecular * estado.luzIntensidade,
             estado.luzCor[2] * estado.luzEspecular * estado.luzIntensidade);
    linhas.push_back(buffer);
    linhas.push_back("glLightfv(GL_LIGHT0, GL_SPECULAR, luzEspecular);");
}

/*
 * Objetivo: Gerar bloco de feedback da subtela Material.
 * O que faz: Converte parametros de material em chamadas glMaterial*.
 * Parametros: linhas (saida) e estado atual de iluminacao.
 * Retorno: nenhum.
 */
static void GeraCodigoIluminacaoMaterial(std::vector<std::string>& linhas, const IluminacaoEstado& estado)
{
    char buffer[256];
    linhas.push_back("// Configuracao do material");
    snprintf(buffer, sizeof(buffer), "GLfloat materialAmbiente[] = { %.2ff, %.2ff, %.2ff, 1.0f };",
             estado.matAmbiente, estado.matAmbiente, estado.matAmbiente);
    linhas.push_back(buffer);
    linhas.push_back("glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, materialAmbiente);");
    snprintf(buffer, sizeof(buffer), "GLfloat materialDifuso[] = { %.2ff, %.2ff, %.2ff, 1.0f };",
             estado.matDifuso, estado.matDifuso, estado.matDifuso);
    linhas.push_back(buffer);
    linhas.push_back("glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, materialDifuso);");
    snprintf(buffer, sizeof(buffer), "GLfloat materialEspecular[] = { %.2ff, %.2ff, %.2ff, 1.0f };",
             estado.matEspecular, estado.matEspecular, estado.matEspecular);
    linhas.push_back(buffer);
    linhas.push_back("glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, materialEspecular);");
    snprintf(buffer, sizeof(buffer), "glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, %.2ff);", estado.matShininess);
    linhas.push_back(buffer);
}

/*
 * Objetivo: Gerar bloco de feedback da subtela Spot.
 * O que faz: Emite comandos de cone do spot e modelo global de iluminacao.
 * Parametros: linhas (saida) e estado atual de iluminacao.
 * Retorno: nenhum.
 */
static void GeraCodigoIluminacaoSpot(std::vector<std::string>& linhas, const IluminacaoEstado& estado)
{
    char buffer[256];
    linhas.push_back("// Configuracao do spot e do modelo de iluminacao");
    snprintf(buffer, sizeof(buffer), "glLighti(GL_LIGHT0, GL_SPOT_EXPONENT, %d);", (int)estado.spotExponent);
    linhas.push_back(buffer);
    snprintf(buffer, sizeof(buffer), "glLightf(GL_LIGHT0, GL_SPOT_CUTOFF, %.2ff);", estado.spotCutoff);
    linhas.push_back(buffer);
    // CUTOFF 180 representa spot desativado (luz distribuida em todas as direcoes).
    if (!estado.spotLigado || estado.spotCutoff > 90.0f) {
        linhas.push_back("glLighti(GL_LIGHT0, GL_SPOT_CUTOFF, 180);");
    } else {
        snprintf(buffer, sizeof(buffer), "glLighti(GL_LIGHT0, GL_SPOT_CUTOFF, %d);", (int)estado.spotCutoff);
        linhas.push_back(buffer);
    }
    snprintf(buffer, sizeof(buffer), "glLightModelf(GL_LIGHT_MODEL_LOCAL_VIEWER, %s);", estado.localViewer ? "1.0f" : "0.0f");
    linhas.push_back(buffer);
    snprintf(buffer, sizeof(buffer), "glLightModelf(GL_LIGHT_MODEL_TWO_SIDE, %s);", estado.twoSideLighting ? "1.0f" : "0.0f");
    linhas.push_back(buffer);
}

/*
 * Objetivo: Gerar bloco de feedback da subtela Fog.
 * O que faz: Monta comandos glFog* conforme estado de nevoa selecionado.
 * Parametros: linhas (saida) e estado atual de iluminacao.
 * Retorno: nenhum.
 */
static void GeraCodigoIluminacaoFog(std::vector<std::string>& linhas, const IluminacaoEstado& estado)
{
    char buffer[256];
    linhas.push_back("// Configuracao do fog");
    snprintf(buffer, sizeof(buffer), "GLfloat fogColor[] = { %.2ff, %.2ff, %.2ff, 1.0f };",
             estado.fogCor[0], estado.fogCor[1], estado.fogCor[2]);
    linhas.push_back(buffer);
    if (estado.fogLigado) {
        // glEnable(GL_FOG) liga o calculo de nevoa no pipeline fixo.
        linhas.push_back("glEnable(GL_FOG);");
        if (estado.fogModo == 0) {
            linhas.push_back("glFogi(GL_FOG_MODE, GL_LINEAR);");
            linhas.push_back("glFogf(GL_FOG_START, 1.0f);");
            snprintf(buffer, sizeof(buffer), "glFogf(GL_FOG_END, %.2ff);", (25.0f - estado.fogDensidade * 100.0f) < 3.0f ? 3.0f : (25.0f - estado.fogDensidade * 100.0f));
            linhas.push_back(buffer);
        } else if (estado.fogModo == 1) {
            linhas.push_back("glFogi(GL_FOG_MODE, GL_EXP);");
        } else {
            linhas.push_back("glFogi(GL_FOG_MODE, GL_EXP2);");
        }
        // glFogfv/glFogf definem cor final e intensidade do efeito de nevoa.
        linhas.push_back("glFogfv(GL_FOG_COLOR, fogColor);");
        snprintf(buffer, sizeof(buffer), "glFogf(GL_FOG_DENSITY, %.2ff);", estado.fogDensidade);
        linhas.push_back(buffer);
    } else {
        linhas.push_back("glDisable(GL_FOG);");
    }
}

/*
 * Objetivo: Selecionar subtela de iluminacao para gerar feedback correspondente.
 * O que faz: Encaminha para Luz, Material, Spot ou Fog conforme estado atual.
 * Parametros: linhas, vetor de saida do pseudo-codigo.
 * Retorno: nenhum.
 */
static void GeraCodigoIluminacao(std::vector<std::string>& linhas)
{
    IluminacaoEstado estado;
    ObtemEstadoIluminacao(estado);

    IluminacaoTela tela = ObtemTelaAtualIluminacao();
    if (tela == ILUM_LUZ) {
        GeraCodigoIluminacaoLuz(linhas, estado);
    } else if (tela == ILUM_MATERIAL) {
        GeraCodigoIluminacaoMaterial(linhas, estado);
    } else if (tela == ILUM_SPOT) {
        GeraCodigoIluminacaoSpot(linhas, estado);
    } else if (tela == ILUM_FOG) {
        GeraCodigoIluminacaoFog(linhas, estado);
    } else {
        linhas.push_back("// Selecione uma subtela de iluminacao (Luz, Material, Spot ou Fog).");
    }
}

/*
 * Objetivo: Gerar bloco de feedback para configuracao de texturas.
 * O que faz: Mostra comandos de habilitacao, bind e parametros de amostragem.
 * Parametros: linhas, vetor de saida do pseudo-codigo.
 * Retorno: nenhum.
 */
static void GeraCodigoTexturas(std::vector<std::string>& linhas)
{
    char buffer[256];

    linhas.push_back("// Configuracao das texturas");
    if (texturaAtual == TEX_NENHUMA) {
        // Sem textura: desativa estagios de texturizacao e volta ao material por cor.
        linhas.push_back("glDisable(GL_TEXTURE_2D);");
        linhas.push_back("glDisable(GL_TEXTURE_GEN_S);");
        linhas.push_back("glDisable(GL_TEXTURE_GEN_T);");
        linhas.push_back("glEnable(GL_COLOR_MATERIAL);");
        return;
    }

    linhas.push_back("glEnable(GL_TEXTURE_2D);");
    // glBindTexture seleciona a textura corrente para amostragem no objeto.
    snprintf(buffer, sizeof(buffer), "glBindTexture(GL_TEXTURE_2D, %s);", NomeTextura(texturaAtual));
    linhas.push_back(buffer);
    linhas.push_back("glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);");
    linhas.push_back("glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);");
    linhas.push_back("glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);");
    linhas.push_back("glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);");
    // glTexEnvi define modulacao entre cor/luz do fragmento e cor da textura.
    linhas.push_back("glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);");
    linhas.push_back("glEnable(GL_TEXTURE_GEN_S);");
    linhas.push_back("glEnable(GL_TEXTURE_GEN_T);");
    linhas.push_back("glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);");
    linhas.push_back("glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);");
}

/*
 * Objetivo: Desenhar o painel inferior de feedback de codigo.
 * O que faz: Gera pseudo-codigo do modulo ativo e renderiza painel com numeracao de linhas.
 * Parametros: menuAtivo identificando o modulo selecionado no menu lateral.
 * Retorno: nenhum.
 */
void DesenhaAreaFeedbackCodigo(int menuAtivo)
{
    std::vector<std::string> linhas;

    if (menuAtivo == CODIGO_MENU_OBJETOS) {
        GeraCodigoObjetos(linhas);
    } else if (menuAtivo == CODIGO_MENU_TRANSFORMACOES) {
        GeraCodigoTransformacoes(linhas);
    } else if (menuAtivo == CODIGO_MENU_PROJECAO) {
        GeraCodigoProjecao(linhas);
    } else if (menuAtivo == CODIGO_MENU_ILUMINACAO) {
        GeraCodigoIluminacao(linhas);
    } else if (menuAtivo == CODIGO_MENU_TEXTURAS) {
        GeraCodigoTexturas(linhas);
    } else {
        linhas.push_back("// Selecione um modulo no menu lateral para ver o feedback de codigo.");
    }

    // Configura projecao ortografica em pixels para renderizacao 2D do painel.
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, Tela_3D_Largura, 0.0, Tela_View_Codigo);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Salva e ajusta estados OpenGL para desenhar UI sem interferencia da cena 3D.
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);

    const int margemPainel = 8;
    const int painelX0 = margemPainel;
    const int painelY0 = margemPainel;
    const int painelX1 = Tela_3D_Largura - margemPainel;
    const int painelY1 = Tela_View_Codigo - margemPainel;
    const int alturaBarra = 24;
    const int padding = 10;
    const int larguraNumeroLinha = 30;
    const int separadorNumero = 6;
    const int lineHeight = 16;

    // Desenha fundo, moldura e barra superior com estilo de editor didatico.
    DesenhaRetanguloPreenchido(painelX0, painelY0, painelX1, painelY1, 0.12f, 0.13f, 0.16f);
    DesenhaBordaRetangulo(painelX0, painelY0, painelX1, painelY1, 0.25f, 0.27f, 0.31f);
    DesenhaRetanguloPreenchido(painelX0, painelY1 - alturaBarra, painelX1, painelY1, 0.18f, 0.19f, 0.23f);

    // Cabecalho do painel com contraste levemente maior para reforcar a hierarquia visual.
    glColor3f(0.84f, 0.87f, 0.92f);
    DesenhaTextoSimples("Codigo.cpp", painelX0 + padding, painelY1 - 16);

    const int xNumero = painelX0 + padding;
    const int xCodigo = xNumero + larguraNumeroLinha + separadorNumero;
    int y = painelY1 - alturaBarra - 14;

    // Renderiza numero da linha e conteudo colorido ate o limite util do painel.
    for (size_t i = 0; i < linhas.size(); ++i) {
        if (y < painelY0 + padding) {
            break;
        }

        char numeroLinha[16];
        snprintf(numeroLinha, sizeof(numeroLinha), "%2d", (int)i + 1);
        glColor3f(0.47f, 0.50f, 0.56f);
        DesenhaTextoSimples(numeroLinha, xNumero, y);

        int xAtual = xCodigo;
        DesenhaLinhaCodigoColorida(linhas[i].c_str(), xAtual, y);
        y -= lineHeight;
    }

    // Restaura os estados modificados para o restante da renderizacao.
    glPopAttrib();
}
