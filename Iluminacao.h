/*
 * Modulo: Iluminacao
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Mantem estados de luz, material, spot e nevoa, alem do menu de configuracao.
 */

#include "Iluminacao.h"
#include <cstdio>
#include <cmath>

// Rotulos do menu principal de iluminacao.
static const char* menuLabels[5] = {
    "Configurar Luz",
    "Configurar Material",
    "Configurar Spot",
    "Configurar Nevoa",
    "Voltar"
};

// Rotulos do submenu de parametros da luz principal.
static const char* luzLabels[9] = {
    "Estado da Luz",
    "Posicao X",
    "Posicao Y",
    "Posicao Z",
    "Tipo da Luz",
    "Intensidade Ambiente",
    "Intensidade Difusa",
    "Intensidade Especular",
    "Voltar"
};

// Rotulos do submenu de material.
static const char* materialLabels[5] = {
    "Ambiente",
    "Difusa",
    "Especular",
    "Brilho",
    "Voltar"
};

// Rotulos do submenu de spotlight.
static const char* spotLabels[6] = {
    "Estado do Spot",
    "Angulo do Spot",
    "Concentracao do Spot",
    "Observador Local",
    "Iluminacao em Duas Faces",
    "Voltar"
};

// Rotulos do submenu de nevoa (fog).
static const char* fogLabels[4] = {
    "Estado da Nevoa",
    "Modo da Nevoa",
    "Densidade",
    "Voltar"
};

// Retangulos clicaveis para cada tela/submenu de iluminacao.
static Botao iluminacaoButtons[5];
static Botao ilumLuzButtons[9];
static Botao ilumMaterialButtons[5];
static Botao ilumSpotButtons[6];
static Botao ilumFogButtons[4];
static Botao ilumLuzColorButtons[6];
static Botao ilumFogColorButtons[6];

// Paletas pre-definidas para selecao rapida de cor da luz e da nevoa.
// Mantem somente tons didaticos de alto contraste, sem opcao preta.
static const int NUM_COLOR_OPTIONS = 5;
// Ordem das opcoes: vermelho, verde, azul, amarelo e branco.
static const float luzColorOptions[NUM_COLOR_OPTIONS][3] = {
    {1.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 1.0f},
    {1.0f, 1.0f, 0.0f},
    {1.0f, 1.0f, 1.0f}
};
// Mesma paleta da luz para manter consistencia visual no ajuste do fog.
static const float fogColorOptions[NUM_COLOR_OPTIONS][3] = {
    {1.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 1.0f},
    {1.0f, 1.0f, 0.0f},
    {1.0f, 1.0f, 1.0f}
};

enum FogMode {
    FOG_LINEAR = 0,
    FOG_EXP,
    FOG_EXP2
};

// Estado global da navegacao interna e parametros fisicos de iluminacao.
static IluminacaoTela iluminacaoTelaAtual = ILUM_MENU;
static bool luzLigada = true;
static float luzPos[3] = {-2.0f, 2.0f, 2.0f};
static float luzDirecional = 1.0f;
static float luzAmbient = 0.0f;
static float luzDifusa = 1.0f;
static float luzEspecular = 1.0f;
static float luzIntensidade = 1.0f;
static float luzCor[3] = {1.0f, 1.0f, 1.0f};
static float matAmbiente = 0.2f;
static float matDifuso = 0.8f;
static float matEspecular = 1.0f;
static float matShininess = 50.0f;
static bool spotLigado = false;
static float spotCutoff = 91.0f;
static float spotExponent = 30.0f;
static bool localViewer = false;
static bool twoSideLighting = false;
static bool fogLigado = false;
static int fogModo = FOG_EXP2;
static float fogDensidade = 0.05f;
static float fogCor[3] = {0.5f, 0.5f, 0.5f};

// Indice do slider em arraste; -1 indica ausencia de drag.
static int ilumArrastando = -1;

// Estado visual de interacao (hover e pressionado) da tela atual de iluminacao.
static int ilumHoverIndex = -1;
static int ilumPressedIndex = -1;

/*
 * Objetivo: Desenhar fundo de botao com relevo 3D discreto.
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

/*
 * Objetivo: Desenhar texto na interface de iluminacao.
 * O que faz: Posiciona raster 2D e emite caracteres com fonte bitmap GLUT.
 * Parametros: texto e coordenadas x, y.
 * Retorno: nenhum.
 */
static void DesenhaTextoIlum(const char* texto, int x, int y)
{
    glRasterPos2i(x, y);
    for (const char* c = texto; *c != '\0'; ++c) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }
}

/*
 * Objetivo: Renderizar botao padrao do menu de iluminacao.
 * O que faz: Desenha fundo com destaque opcional e escreve rotulo.
 * Parametros: retangulo do botao, texto e flag de estado ativo.
 * Retorno: nenhum.
 */
static void DesenhaBotaoIlum(const Botao& b, const char* texto, bool ativo, bool hover, bool pressionado)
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
    DesenhaTextoIlum(texto, b.x1 + 15 + deslocamento, b.y2 + (b.y1 - b.y2) / 2 - 8 - deslocamento);
}

/*
 * Objetivo: Converter coordenada x do mouse em valor de slider.
 * O que faz: Faz mapeamento linear do trilho do slider para intervalo [minVal, maxVal].
 * Parametros: x atual, botao/area do slider e limites numericos do controle.
 * Retorno: Valor continuo correspondente a posicao horizontal do cursor.
 */
static float AtualizaValorSliderIlum(int x, const Botao& b, float minVal, float maxVal)
{
    const int padding = 10;
    int trackX1 = b.x1 + padding;
    int trackX2 = b.x2 - padding;
    if (x < trackX1) x = trackX1;
    if (x > trackX2) x = trackX2;
    float t = float(x - trackX1) / float(trackX2 - trackX1);
    return t * (maxVal - minVal) + minVal;
}

/*
 * Objetivo: Quantizar valor continuo para passos discretos.
 * O que faz: Arredonda o valor para o passo definido, mantendo-o no intervalo permitido.
 * Parametros: valor original, minVal, maxVal e passo de quantizacao.
 * Retorno: Valor ajustado e limitado.
 */
static float QuantizaValorSliderIlum(float valor, float minVal, float maxVal, float passo)
{
    if (passo <= 0.0f) {
        return valor;
    }

    float passos = floorf(((valor - minVal) / passo) + 0.5f);
    float quantizado = minVal + passos * passo;
    if (quantizado < minVal) quantizado = minVal;
    if (quantizado > maxVal) quantizado = maxVal;
    return quantizado;
}

/*
 * Objetivo: Desenhar slider de parametro no menu de iluminacao.
 * O que faz: Renderiza trilho, preenchimento, cursor e valor textual do controle.
 * Parametros: indice, rotulo, retangulo, valor atual, intervalo, estado ativo e formato.
 * Retorno: nenhum.
 */
static void DesenhaSliderIlum(int index, const char* label, int x1, int y1, int x2, int y2,
                              float valor, float minVal, float maxVal, bool ativo,
                              const char* format = "%.2f", const char* textoValor = nullptr)
{
    const int trackHeight = 8;
    const int padding = 10;
    int trackX1 = x1 + padding;
    int trackX2 = x2 - padding;
    int trackY = y2 + 20;
    float normalized = (maxVal - minVal) != 0.0f ? (valor - minVal) / (maxVal - minVal) : 0.0f;
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;
    float trackWidth = float(trackX2 - trackX1);
    if (trackWidth < 0.0f) trackWidth = 0.0f;
    float knobX = trackX1 + trackWidth * normalized;
    if (knobX < float(trackX1)) knobX = float(trackX1);
    if (knobX > float(trackX2)) knobX = float(trackX2);
    float knobY = float(trackY);
    float knobRadius = 8.0f;

    Botao area = {x1, y1, x2, y2};
    float fundo = (ilumHoverIndex == index) ? 0.21f : 0.15f;
    bool pressionado = (ilumPressedIndex == index || ilumArrastando == index || ativo);
    DesenhaFundoBotao3D(area, fundo, fundo, fundo, pressionado);

    glColor3f(1.0f, 1.0f, 1.0f);
    DesenhaTextoIlum(label, x1 + 5, y1 - 14);

    glColor3f(0.2f, 0.2f, 0.2f);
    glBegin(GL_QUADS);
        glVertex2f(float(trackX1), float(trackY - trackHeight / 2));
        glVertex2f(float(trackX1), float(trackY + trackHeight / 2));
        glVertex2f(float(trackX2), float(trackY + trackHeight / 2));
        glVertex2f(float(trackX2), float(trackY - trackHeight / 2));
    glEnd();

    glColor3f(0.24f, 0.48f, 0.85f);
    glBegin(GL_QUADS);
        glVertex2f(float(trackX1), float(trackY - trackHeight / 2));
        glVertex2f(float(trackX1), float(trackY + trackHeight / 2));
        glVertex2f(knobX, float(trackY + trackHeight / 2));
        glVertex2f(knobX, float(trackY - trackHeight / 2));
    glEnd();

    if (pressionado) glColor3f(0.95f, 0.95f, 0.5f);
    else glColor3f(0.9f, 0.9f, 0.9f);

    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(knobX, knobY);
        for (int i = 0; i <= 20; ++i) {
            float angle = i * 3.14159265f * 2.0f / 20.0f;
            glVertex2f(knobX + cos(angle) * knobRadius, knobY + sin(angle) * knobRadius);
        }
    glEnd();

    char textValue[32];
    if (textoValor != nullptr) {
        glColor3f(0.75f, 0.90f, 1.0f);
        DesenhaTextoIlum(textoValor, x2 - 55, y1 - 14);
    } else {
        snprintf(textValue, sizeof(textValue), format, valor);
        glColor3f(0.75f, 0.90f, 1.0f);
        DesenhaTextoIlum(textValue, x2 - 55, y1 - 14);
    }

    // Atribui area clicavel do slider para a tela atualmente exibida.
    if (iluminacaoTelaAtual == ILUM_LUZ) {
        ilumLuzButtons[index] = area;
    } else if (iluminacaoTelaAtual == ILUM_MATERIAL) {
        ilumMaterialButtons[index] = area;
    } else if (iluminacaoTelaAtual == ILUM_SPOT) {
        ilumSpotButtons[index] = area;
    } else if (iluminacaoTelaAtual == ILUM_FOG) {
        ilumFogButtons[index] = area;
    }
}

/*
 * Objetivo: Comparar duas cores RGB com tolerancia.
 * O que faz: Evita erros de comparacao exata de ponto flutuante no color picker.
 * Parametros: vetores a e b com tres componentes.
 * Retorno: true quando as cores sao suficientemente proximas.
 */
static bool CoresIguais(const float a[3], const float b[3])
{
    const float epsilon = 0.01f;
    return fabs(a[0] - b[0]) < epsilon && fabs(a[1] - b[1]) < epsilon && fabs(a[2] - b[2]) < epsilon;
}

/*
 * Objetivo: Desenhar seletor de cores para luz ou nevoa.
 * O que faz: Renderiza quadrados coloridos, destaca cor selecionada e registra areas de clique.
 * Parametros: texto, posicao, tamanho, espacamento, lista de cores e vetor de botoes.
 * Retorno: nenhum.
 */
static void DesenhaColorPicker(const char* label, int x, int y, int squareSize, int spacing,
                               int numColors, const float colors[][3], const float selectedColor[3], Botao buttons[])
{
    DesenhaTextoIlum(label, x, y);
    int top = y - 25;
    int xPos = x;

    for (int i = 0; i < numColors; ++i) {
        buttons[i] = {xPos, top, xPos + squareSize, top - squareSize};

        glColor3f(colors[i][0], colors[i][1], colors[i][2]);
        glBegin(GL_QUADS);
            glVertex2i(xPos, top);
            glVertex2i(xPos, top - squareSize);
            glVertex2i(xPos + squareSize, top - squareSize);
            glVertex2i(xPos + squareSize, top);
        glEnd();

        if (CoresIguais(colors[i], selectedColor)) {
            float brightness = colors[i][0] * 0.299f + colors[i][1] * 0.587f + colors[i][2] * 0.114f;
            glColor3f(brightness > 0.6f ? 0.0f : 1.0f,
                      brightness > 0.6f ? 0.0f : 1.0f,
                      brightness > 0.6f ? 0.0f : 1.0f);
            glLineWidth(4.0f);
            glBegin(GL_LINE_LOOP);
                glVertex2i(xPos - 2, top + 2);
                glVertex2i(xPos - 2, top - squareSize - 2);
                glVertex2i(xPos + squareSize + 2, top - squareSize - 2);
                glVertex2i(xPos + squareSize + 2, top + 2);
            glEnd();
            glLineWidth(1.0f);
        }

        glColor3f(1.0f, 1.0f, 1.0f);
        glBegin(GL_LINE_LOOP);
            glVertex2i(xPos, top);
            glVertex2i(xPos, top - squareSize);
            glVertex2i(xPos + squareSize, top - squareSize);
            glVertex2i(xPos + squareSize, top);
        glEnd();

        xPos += squareSize + spacing;
    }
}

/*
 * Objetivo: Obter texto do modo de fog atual.
 * O que faz: Converte valor interno de fog em string amigavel para o menu.
 * Parametros: nenhum.
 * Retorno: Ponteiro para string constante com o modo atual.
 */
static const char* NomeModoFog(void)
{
    if (fogModo == FOG_LINEAR) return "Modo da Nevoa: Linear";
    if (fogModo == FOG_EXP) return "Modo da Nevoa: Exp";
    return "Modo da Nevoa: Exp2";
}

/*
 * Objetivo: Obter texto representando tipo da luz.
 * O que faz: Interpreta componente w da posicao para diferenciar direcional/posicional.
 * Parametros: nenhum.
 * Retorno: String constante com tipo de luz atual.
 */
static const char* NomeTipoLuz(void)
{
    return (luzDirecional < 0.5f) ? "Direcional" : "Posicional";
}

/*
 * Objetivo: Retornar texto de estado ligado/desligado.
 * O que faz: Seleciona uma de duas descricoes conforme booleano informado.
 * Parametros: flag ligado e textos para estado ligado/desligado.
 * Retorno: String correspondente ao estado atual.
 */
static const char* NomeEstado(bool ligado, const char* ligadoTexto, const char* desligadoTexto)
{
    return ligado ? ligadoTexto : desligadoTexto;
}

/*
 * Objetivo: Calcular direcao do cone de spotlight.
 * O que faz: Aponta o spot da posicao da luz para a origem, normalizando o vetor.
 * Parametros: dir, vetor de saida com direcao normalizada.
 * Retorno: nenhum.
 */
static void CalculaSpotDirection(GLfloat dir[3])
{
    dir[0] = -luzPos[0];
    dir[1] = -luzPos[1];
    dir[2] = -luzPos[2];

    float comprimento = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    if (comprimento < 0.0001f) {
        dir[0] = 0.0f;
        dir[1] = 0.0f;
        dir[2] = -1.0f;
        return;
    }

    dir[0] /= comprimento;
    dir[1] /= comprimento;
    dir[2] /= comprimento;
}

/*
 * Objetivo: Inicializar estados do modulo de iluminacao.
 * O que faz: Configura valores padrao para luz, material, spot, fog e tela ativa.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void InicializaIluminacao(void)
{
    iluminacaoTelaAtual = ILUM_MENU;
    luzLigada = true;
    luzPos[0] = -2.0f;
    luzPos[1] = 2.0f;
    luzPos[2] = 2.0f;
    luzDirecional = 1.0f;
    luzAmbient = 0.0f;
    luzDifusa = 1.0f;
    luzEspecular = 1.0f;
    luzIntensidade = 1.0f;
    luzCor[0] = luzCor[1] = luzCor[2] = 1.0f;
    matAmbiente = 0.2f;
    matDifuso = 0.8f;
    matEspecular = 1.0f;
    matShininess = 50.0f;
    spotLigado = false;
    spotCutoff = 91.0f;
    spotExponent = 30.0f;
    localViewer = false;
    twoSideLighting = false;
    fogLigado = false;
    fogModo = FOG_EXP2;
    fogDensidade = 0.05f;
    fogCor[0] = fogCor[1] = fogCor[2] = 0.5f;
    ilumArrastando = -1;
}

/*
 * Objetivo: Ajustar cor de limpeza da janela conforme fog.
 * O que faz: Usa a cor da nevoa como fundo quando fog esta ativo.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void AjustaClearColorFog(void)
{
    if (fogLigado) {
        glClearColor(fogCor[0], fogCor[1], fogCor[2], 1.0f);
    } else {
        glClearColor(0.12f, 0.12f, 0.12f, 1.0f);
    }
}

/*
 * Objetivo: Aplicar configuracoes de luz, material e fog na pipeline fixa.
 * O que faz: Atualiza estados OpenGL para renderizacao coerente com controles do menu.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void AplicaIluminacao(void)
{
    GLfloat lightPos[4] = {luzPos[0], luzPos[1], luzPos[2], luzDirecional};
    GLfloat lightAmbient[4] = {
        luzCor[0] * luzAmbient * luzIntensidade,
        luzCor[1] * luzAmbient * luzIntensidade,
        luzCor[2] * luzAmbient * luzIntensidade,
        1.0f
    };
    GLfloat lightDiffuse[4] = {
        luzCor[0] * luzDifusa * luzIntensidade,
        luzCor[1] * luzDifusa * luzIntensidade,
        luzCor[2] * luzDifusa * luzIntensidade,
        1.0f
    };
    GLfloat lightSpecular[4] = {
        luzCor[0] * luzEspecular * luzIntensidade,
        luzCor[1] * luzEspecular * luzIntensidade,
        luzCor[2] * luzEspecular * luzIntensidade,
        1.0f
    };
    GLfloat globalAmbient[4] = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat materialAmbient[4] = {matAmbiente, matAmbiente, matAmbiente, 1.0f};
    GLfloat materialDiffuse[4] = {matDifuso, matDifuso, matDifuso, 1.0f};
    GLfloat materialSpecular[4] = {matEspecular, matEspecular, matEspecular, 1.0f};
    GLfloat spotDirection[3];
    GLfloat fogColor[4] = {fogCor[0], fogCor[1], fogCor[2], 1.0f};

    // Direcao do spotlight depende da posicao atual da luz na cena.
    CalculaSpotDirection(spotDirection);

    if (luzLigada) {
        // GL_NORMALIZE garante normais unitarias apos escalas, evitando artefatos de iluminacao.
        glEnable(GL_NORMALIZE);
        // GL_LIGHTING e GL_LIGHT0 ativam o calculo de iluminacao da luz principal.
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
    } else {
        glDisable(GL_LIGHT0);
        glDisable(GL_LIGHTING);
        glDisable(GL_NORMALIZE);
    }

    // glLightfv envia parametros vetoriais da luz (posicao, componentes e direcao spot).
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);
    glLightfv(GL_LIGHT0, GL_SPOT_DIRECTION, spotDirection);
    glLighti(GL_LIGHT0, GL_SPOT_EXPONENT, (int)spotExponent);
    if (!spotLigado || spotCutoff > 90.0f) {
        glLighti(GL_LIGHT0, GL_SPOT_CUTOFF, 180);
    } else {
        glLighti(GL_LIGHT0, GL_SPOT_CUTOFF, (int)spotCutoff);
    }

    // glLightModelf/glLightModelfv configuram modelo global de iluminacao da cena.
    glLightModelf(GL_LIGHT_MODEL_LOCAL_VIEWER, localViewer ? 1.0f : 0.0f);
    glLightModelf(GL_LIGHT_MODEL_TWO_SIDE, twoSideLighting ? 1.0f : 0.0f);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);

    // glMaterialfv/glMaterialf definem resposta do objeto a luz ambiente/difusa/especular.
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, materialAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, materialDiffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, materialSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);

    if (fogLigado) {
        // glEnable(GL_FOG) ativa atenuacao por distancia para profundidade atmosferica.
        glEnable(GL_FOG);
        if (fogModo == FOG_LINEAR) {
            float fogEnd = 25.0f - fogDensidade * 100.0f;
            if (fogEnd < 3.0f) fogEnd = 3.0f;
            glFogi(GL_FOG_MODE, GL_LINEAR);
            glFogf(GL_FOG_START, 1.0f);
            glFogf(GL_FOG_END, fogEnd);
        } else if (fogModo == FOG_EXP) {
            glFogi(GL_FOG_MODE, GL_EXP);
        } else {
            glFogi(GL_FOG_MODE, GL_EXP2);
        }
        // glFog* define cor e densidade da nevoa aplicada ao fragmento.
        glFogfv(GL_FOG_COLOR, fogColor);
        glFogf(GL_FOG_DENSITY, fogDensidade);
        glHint(GL_FOG_HINT, GL_NICEST);
    } else {
        glDisable(GL_FOG);
    }
}

/*
 * Objetivo: Informar se algum slider de iluminacao esta em arraste.
 * O que faz: Permite ao controlador principal manter atualizacao por movimento.
 * Parametros: nenhum.
 * Retorno: true quando ha drag ativo; false caso contrario.
 */
bool TemArrasteAtivoIluminacao(void)
{
    return ilumArrastando != -1;
}

/*
 * Objetivo: Desenhar menu raiz da secao de iluminacao.
 * O que faz: Exibe botoes para acesso a luz, material, spot e nevoa.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
static void DesenhaMenuIluminacao(void)
{
    const int margem = 20;
    const int alturaBotao = 60;
    const int espaco = 15;
    const int larguraBotao = Tela_Menu_Largura - margem * 2;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, Tela_Menu_Largura, 0.0, Tela_Menu_Altura);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);

    for (int i = 0; i < 5; ++i) {
        int y1 = Tela_Altura - margem - i * (alturaBotao + espaco);
        int y2 = y1 - alturaBotao;
        int x1 = margem;
        int x2 = margem + larguraBotao;

        iluminacaoButtons[i] = {x1, y1, x2, y2};
        DesenhaBotaoIlum(iluminacaoButtons[i], menuLabels[i], false, ilumHoverIndex == i, ilumPressedIndex == i);
    }

    glEnable(GL_DEPTH_TEST);
}

/*
 * Objetivo: Desenhar tela de configuracao da luz principal.
 * O que faz: Exibe controles de estado, posicao, tipo, intensidades e cor da luz.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
static void DesenhaTelaLuz(void)
{
    const int margem = 20;
    const int alturaBotao = 46;
    const int espaco = 13;
    const int larguraBotao = Tela_Menu_Largura - margem * 2;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, Tela_Menu_Largura, 0.0, Tela_Menu_Altura);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);

    for (int i = 0; i < 9; ++i) {
        int y1 = Tela_Altura - margem - i * (alturaBotao + espaco);
        int y2 = y1 - alturaBotao;
        int x1 = margem;
        int x2 = margem + larguraBotao;

        ilumLuzButtons[i] = {x1, y1, x2, y2};
        if (i == 0) {
            DesenhaBotaoIlum(ilumLuzButtons[i], NomeEstado(luzLigada, "Luz Ligada", "Luz Desligada"), luzLigada, ilumHoverIndex == i, ilumPressedIndex == i);
        } else if (i == 8) {
            DesenhaBotaoIlum(ilumLuzButtons[i], "Voltar", false, ilumHoverIndex == i, ilumPressedIndex == i);
        } else {
            float valor = 0.0f;
            float minVal = 0.0f;
            float maxVal = 1.0f;
            const char* format = "%.2f";
            const char* textoValor = nullptr;
            if (i == 1) {
                valor = luzPos[0];
                minVal = -5.0f;
                maxVal = 5.0f;
            } else if (i == 2) {
                valor = luzPos[1];
                minVal = -5.0f;
                maxVal = 5.0f;
            } else if (i == 3) {
                valor = luzPos[2];
                minVal = -5.0f;
                maxVal = 5.0f;
            } else if (i == 4) {
                valor = luzDirecional;
                textoValor = NomeTipoLuz();
            } else if (i == 5) {
                valor = luzAmbient;
            } else if (i == 6) {
                valor = luzDifusa;
            } else if (i == 7) {
                valor = luzEspecular;
            }
            DesenhaSliderIlum(i, luzLabels[i], x1, y1, x2, y2, valor, minVal, maxVal,
                              (ilumHoverIndex == i || ilumArrastando == i || ilumPressedIndex == i), format, textoValor);
        }
    }

    int colorX = margem;
    int colorY = Tela_Altura - margem - 9 * (alturaBotao + espaco) - 60;
    if (colorY < 60) colorY = 60;
    DesenhaColorPicker("Cor da Luz", colorX, colorY, 30, 8, NUM_COLOR_OPTIONS, luzColorOptions, luzCor, ilumLuzColorButtons);

    glEnable(GL_DEPTH_TEST);
}

/*
 * Objetivo: Desenhar tela de configuracao de material.
 * O que faz: Exibe sliders de ambiente, difusa, especular e brilho.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
static void DesenhaTelaMaterial(void)
{
    const int margem = 20;
    const int alturaBotao = 50;
    const int espaco = 16;
    const int larguraBotao = Tela_Menu_Largura - margem * 2;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, Tela_Menu_Largura, 0.0, Tela_Menu_Altura);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);

    for (int i = 0; i < 5; ++i) {
        int y1 = Tela_Altura - margem - i * (alturaBotao + espaco);
        int y2 = y1 - alturaBotao;
        int x1 = margem;
        int x2 = margem + larguraBotao;

        ilumMaterialButtons[i] = {x1, y1, x2, y2};
        if (i == 4) {
            DesenhaBotaoIlum(ilumMaterialButtons[i], "Voltar", false, ilumHoverIndex == i, ilumPressedIndex == i);
        } else {
            float valor = (i == 0) ? matAmbiente : (i == 1) ? matDifuso : (i == 2) ? matEspecular : matShininess;
            float maxVal = (i == 3) ? 128.0f : 1.0f;
            const char* format = (i == 3) ? "%.0f" : "%.2f";
            DesenhaSliderIlum(i, materialLabels[i], x1, y1, x2, y2, valor, 0.0f, maxVal,
                              (ilumHoverIndex == i || ilumArrastando == i || ilumPressedIndex == i), format);
        }
    }

    glEnable(GL_DEPTH_TEST);
}

/*
 * Objetivo: Desenhar tela de configuracao de spotlight.
 * O que faz: Exibe controles de cone, concentracao e opcoes do modelo de iluminacao.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
static void DesenhaTelaSpot(void)
{
    const int margem = 20;
    const int alturaBotao = 52;
    const int espaco = 16;
    const int larguraBotao = Tela_Menu_Largura - margem * 2;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, Tela_Menu_Largura, 0.0, Tela_Menu_Altura);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);

    for (int i = 0; i < 6; ++i) {
        int y1 = Tela_Altura - margem - i * (alturaBotao + espaco);
        int y2 = y1 - alturaBotao;
        int x1 = margem;
        int x2 = margem + larguraBotao;

        ilumSpotButtons[i] = {x1, y1, x2, y2};
        if (i == 0) {
            DesenhaBotaoIlum(ilumSpotButtons[i], NomeEstado(spotLigado, "Spot Ligado", "Spot Desligado"), spotLigado, ilumHoverIndex == i, ilumPressedIndex == i);
        } else if (i == 1) {
            DesenhaSliderIlum(i, spotLabels[i], x1, y1, x2, y2, spotCutoff, 0.0f, 91.0f,
                              (ilumHoverIndex == i || ilumArrastando == i || ilumPressedIndex == i), "%.0f");
        } else if (i == 2) {
            DesenhaSliderIlum(i, spotLabels[i], x1, y1, x2, y2, spotExponent, 0.0f, 128.0f,
                              (ilumHoverIndex == i || ilumArrastando == i || ilumPressedIndex == i), "%.0f");
        } else if (i == 3) {
            DesenhaBotaoIlum(ilumSpotButtons[i], NomeEstado(localViewer, "Observador Local: Ligado", "Observador Local: Desligado"), localViewer, ilumHoverIndex == i, ilumPressedIndex == i);
        } else if (i == 4) {
            DesenhaBotaoIlum(ilumSpotButtons[i], NomeEstado(twoSideLighting, "Duas Faces: Ligada", "Duas Faces: Desligada"), twoSideLighting, ilumHoverIndex == i, ilumPressedIndex == i);
        } else {
            DesenhaBotaoIlum(ilumSpotButtons[i], "Voltar", false, ilumHoverIndex == i, ilumPressedIndex == i);
        }
    }

    glEnable(GL_DEPTH_TEST);
}

/*
 * Objetivo: Desenhar tela de configuracao de nevoa.
 * O que faz: Exibe estado, modo, densidade e seletor de cor do fog.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
static void DesenhaTelaFog(void)
{
    const int numFogButtons = 4;
    const int margem = 20;
    const int alturaBotao = 50;
    const int espaco = 16;
    const int larguraBotao = Tela_Menu_Largura - margem * 2;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, Tela_Menu_Largura, 0.0, Tela_Menu_Altura);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);

    for (int i = 0; i < numFogButtons; ++i) {
        int y1 = Tela_Altura - margem - i * (alturaBotao + espaco);
        int y2 = y1 - alturaBotao;
        int x1 = margem;
        int x2 = margem + larguraBotao;

        ilumFogButtons[i] = {x1, y1, x2, y2};
        if (i == 0) {
            DesenhaBotaoIlum(ilumFogButtons[i], NomeEstado(fogLigado, "Nevoa Ligada", "Nevoa Desligada"), fogLigado, ilumHoverIndex == i, ilumPressedIndex == i);
        } else if (i == 1) {
            DesenhaBotaoIlum(ilumFogButtons[i], NomeModoFog(), false, ilumHoverIndex == i, ilumPressedIndex == i);
        } else if (i == 2) {
            DesenhaSliderIlum(i, fogLabels[i], x1, y1, x2, y2, fogDensidade, 0.0f, 0.2f,
                              (ilumHoverIndex == i || ilumArrastando == i || ilumPressedIndex == i), "%.2f");
        } else {
            DesenhaBotaoIlum(ilumFogButtons[i], "Voltar", false, ilumHoverIndex == i, ilumPressedIndex == i);
        }
    }

    int colorX = margem;
    int colorY = Tela_Altura - margem - numFogButtons * (alturaBotao + espaco) - 60;
    if (colorY < 60) colorY = 60;
    DesenhaColorPicker("Cor da Nevoa", colorX, colorY, 30, 8, NUM_COLOR_OPTIONS, fogColorOptions, fogCor, ilumFogColorButtons);

    glEnable(GL_DEPTH_TEST);
}

/*
 * Objetivo: Encaminhar desenho para a tela ativa do modulo de iluminacao.
 * O que faz: Seleciona submenu conforme estado de navegacao interna.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaBotoesMenuIluminacao(void)
{
    if (iluminacaoTelaAtual == ILUM_MENU) {
        DesenhaMenuIluminacao();
    } else if (iluminacaoTelaAtual == ILUM_LUZ) {
        DesenhaTelaLuz();
    } else if (iluminacaoTelaAtual == ILUM_MATERIAL) {
        DesenhaTelaMaterial();
    } else if (iluminacaoTelaAtual == ILUM_SPOT) {
        DesenhaTelaSpot();
    } else if (iluminacaoTelaAtual == ILUM_FOG) {
        DesenhaTelaFog();
    }
}

/*
 * Objetivo: Testar se um ponto esta dentro de um botao retangular.
 * O que faz: Realiza comparacao de limites em coordenadas de tela.
 * Parametros: botao e coordenadas x, y.
 * Retorno: true quando ponto esta dentro do retangulo.
 */
static bool EstaNoBotao(const Botao& b, int x, int y)
{
    return x >= b.x1 && x <= b.x2 && y >= b.y2 && y <= b.y1;
}

/*
 * Objetivo: Tratar cliques do mouse em todas as telas de iluminacao.
 * O que faz: Navega entre telas, alterna estados e ajusta valores de sliders/cores.
 * Parametros: botao, estado, x e y do evento de mouse.
 * Retorno: Codigo IluminacaoMouseResult indicando alteracao ou retorno.
 */
IluminacaoMouseResult OnMouseIluminacao(int botao, int estado, int x, int y)
{
    if (botao != GLUT_LEFT_BUTTON || (estado != GLUT_DOWN && estado != GLUT_UP)) {
        return ILUM_A_NONE;
    }

    if (x > Tela_Menu_Largura) {
        return ILUM_A_NONE;
    }

    // Conversao para coordenada com origem no canto inferior esquerdo, igual ao OpenGL 2D.
    int yInvertido = Tela_Altura - y;

    if (estado == GLUT_UP) {
        ilumPressedIndex = -1;
        if (ilumArrastando != -1) {
            ilumArrastando = -1;
            return ILUM_A_MODIFICADO;
        }
        return ILUM_A_NONE;
    }

    if (iluminacaoTelaAtual == ILUM_MENU) {
        for (int i = 0; i < 5; ++i) {
            if (EstaNoBotao(iluminacaoButtons[i], x, yInvertido)) {
                ilumPressedIndex = i;
                if (i == 0) iluminacaoTelaAtual = ILUM_LUZ;
                if (i == 1) iluminacaoTelaAtual = ILUM_MATERIAL;
                if (i == 2) iluminacaoTelaAtual = ILUM_SPOT;
                if (i == 3) iluminacaoTelaAtual = ILUM_FOG;
                if (i == 4) return ILUM_A_VOLTAR;
                return ILUM_A_MODIFICADO;
            }
        }
    } else if (iluminacaoTelaAtual == ILUM_LUZ) {
        for (int i = 0; i < 9; ++i) {
            if (!EstaNoBotao(ilumLuzButtons[i], x, yInvertido)) {
                continue;
            }

            if (i == 0) {
                ilumPressedIndex = i;
                luzLigada = !luzLigada;
                return ILUM_A_MODIFICADO;
            }
            if (i == 8) {
                ilumPressedIndex = i;
                iluminacaoTelaAtual = ILUM_MENU;
                return ILUM_A_MODIFICADO;
            }
            if (i == 1) {
                luzPos[0] = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[i], -5.0f, 5.0f), -5.0f, 5.0f, 0.01f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
            if (i == 2) {
                luzPos[1] = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[i], -5.0f, 5.0f), -5.0f, 5.0f, 0.01f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
            if (i == 3) {
                luzPos[2] = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[i], -5.0f, 5.0f), -5.0f, 5.0f, 0.01f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
            if (i == 4) {
                luzDirecional = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[i], 0.0f, 1.0f), 0.0f, 1.0f, 1.0f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
            if (i == 5) {
                luzAmbient = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[i], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
            if (i == 6) {
                luzDifusa = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[i], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
            if (i == 7) {
                luzEspecular = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[i], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
        }

        for (int j = 0; j < NUM_COLOR_OPTIONS; ++j) {
            if (EstaNoBotao(ilumLuzColorButtons[j], x, yInvertido)) {
                luzCor[0] = luzColorOptions[j][0];
                luzCor[1] = luzColorOptions[j][1];
                luzCor[2] = luzColorOptions[j][2];
                return ILUM_A_MODIFICADO;
            }
        }
    } else if (iluminacaoTelaAtual == ILUM_MATERIAL) {
        for (int i = 0; i < 5; ++i) {
            if (!EstaNoBotao(ilumMaterialButtons[i], x, yInvertido)) {
                continue;
            }
            if (i == 4) {
                ilumPressedIndex = i;
                iluminacaoTelaAtual = ILUM_MENU;
                return ILUM_A_MODIFICADO;
            }
            if (i == 0) matAmbiente = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumMaterialButtons[i], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
            if (i == 1) matDifuso = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumMaterialButtons[i], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
            if (i == 2) matEspecular = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumMaterialButtons[i], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
            if (i == 3) matShininess = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumMaterialButtons[i], 0.0f, 128.0f), 0.0f, 128.0f, 1.0f);
            ilumArrastando = i;
            return ILUM_A_MODIFICADO;
        }
    } else if (iluminacaoTelaAtual == ILUM_SPOT) {
        for (int i = 0; i < 6; ++i) {
            if (!EstaNoBotao(ilumSpotButtons[i], x, yInvertido)) {
                continue;
            }
            if (i == 0) {
                ilumPressedIndex = i;
                spotLigado = !spotLigado;
                return ILUM_A_MODIFICADO;
            }
            if (i == 1) {
                spotCutoff = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumSpotButtons[i], 0.0f, 91.0f), 0.0f, 91.0f, 1.0f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
            if (i == 2) {
                spotExponent = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumSpotButtons[i], 0.0f, 128.0f), 0.0f, 128.0f, 1.0f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
            if (i == 3) {
                ilumPressedIndex = i;
                localViewer = !localViewer;
                return ILUM_A_MODIFICADO;
            }
            if (i == 4) {
                ilumPressedIndex = i;
                twoSideLighting = !twoSideLighting;
                return ILUM_A_MODIFICADO;
            }
            if (i == 5) {
                ilumPressedIndex = i;
                iluminacaoTelaAtual = ILUM_MENU;
                return ILUM_A_MODIFICADO;
            }
        }
    } else if (iluminacaoTelaAtual == ILUM_FOG) {
        for (int i = 0; i < 4; ++i) {
            if (!EstaNoBotao(ilumFogButtons[i], x, yInvertido)) {
                continue;
            }
            if (i == 0) {
                ilumPressedIndex = i;
                fogLigado = !fogLigado;
                return ILUM_A_MODIFICADO;
            }
            if (i == 1) {
                ilumPressedIndex = i;
                fogModo = (fogModo + 1) % 3;
                return ILUM_A_MODIFICADO;
            }
            if (i == 2) {
                fogDensidade = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumFogButtons[i], 0.0f, 0.2f), 0.0f, 0.2f, 0.01f);
                ilumArrastando = i;
                return ILUM_A_MODIFICADO;
            }
            if (i == 3) {
                ilumPressedIndex = i;
                iluminacaoTelaAtual = ILUM_MENU;
                return ILUM_A_MODIFICADO;
            }
        }

        for (int j = 0; j < NUM_COLOR_OPTIONS; ++j) {
            if (EstaNoBotao(ilumFogColorButtons[j], x, yInvertido)) {
                fogCor[0] = fogColorOptions[j][0];
                fogCor[1] = fogColorOptions[j][1];
                fogCor[2] = fogColorOptions[j][2];
                return ILUM_A_MODIFICADO;
            }
        }
    }

    return ILUM_A_NONE;
}

/*
 * Objetivo: Atualizar sliders de iluminacao durante arraste continuo.
 * O que faz: Recalcula parametro do controle ativo conforme movimento horizontal do mouse.
 * Parametros: x e y atuais do cursor.
 * Retorno: nenhum.
 */
void OnMouseMotionIluminacao(int x, int y)
{
    if (ilumArrastando == -1) {
        return;
    }

    if (iluminacaoTelaAtual == ILUM_LUZ) {
        if (ilumArrastando == 1) {
            luzPos[0] = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[1], -5.0f, 5.0f), -5.0f, 5.0f, 0.01f);
        } else if (ilumArrastando == 2) {
            luzPos[1] = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[2], -5.0f, 5.0f), -5.0f, 5.0f, 0.01f);
        } else if (ilumArrastando == 3) {
            luzPos[2] = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[3], -5.0f, 5.0f), -5.0f, 5.0f, 0.01f);
        } else if (ilumArrastando == 4) {
            luzDirecional = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[4], 0.0f, 1.0f), 0.0f, 1.0f, 1.0f);
        } else if (ilumArrastando == 5) {
            luzAmbient = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[5], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
        } else if (ilumArrastando == 6) {
            luzDifusa = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[6], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
        } else if (ilumArrastando == 7) {
            luzEspecular = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumLuzButtons[7], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
        }
        glutPostRedisplay();
    } else if (iluminacaoTelaAtual == ILUM_MATERIAL && ilumArrastando >= 0 && ilumArrastando <= 3) {
        if (ilumArrastando == 0) {
            matAmbiente = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumMaterialButtons[0], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
        }
        if (ilumArrastando == 1) {
            matDifuso = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumMaterialButtons[1], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
        }
        if (ilumArrastando == 2) {
            matEspecular = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumMaterialButtons[2], 0.0f, 1.0f), 0.0f, 1.0f, 0.01f);
        }
        if (ilumArrastando == 3) {
            matShininess = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumMaterialButtons[3], 0.0f, 128.0f), 0.0f, 128.0f, 1.0f);
        }
        glutPostRedisplay();
    } else if (iluminacaoTelaAtual == ILUM_SPOT) {
        if (ilumArrastando == 1) {
            spotCutoff = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumSpotButtons[1], 0.0f, 91.0f), 0.0f, 91.0f, 1.0f);
        } else if (ilumArrastando == 2) {
            spotExponent = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumSpotButtons[2], 0.0f, 128.0f), 0.0f, 128.0f, 1.0f);
        }
        glutPostRedisplay();
    } else if (iluminacaoTelaAtual == ILUM_FOG && ilumArrastando == 2) {
        fogDensidade = QuantizaValorSliderIlum(AtualizaValorSliderIlum(x, ilumFogButtons[2], 0.0f, 0.2f), 0.0f, 0.2f, 0.01f);
        glutPostRedisplay();
    }
}

/*
 * Objetivo: Atualizar destaque de hover na tela atual de iluminacao.
 * O que faz: Detecta botoes sob o cursor conforme a subtela ativa e atualiza realce visual.
 * Parametros: x e y atuais do cursor na janela GLUT.
 * Retorno: nenhum.
 */
void AtualizaHoverIluminacao(int x, int y)
{
    int novoHover = -1;
    if (x <= Tela_Menu_Largura) {
        int yInvertido = Tela_Altura - y;
        if (iluminacaoTelaAtual == ILUM_MENU) {
            for (int i = 0; i < 5; ++i) {
                if (EstaNoBotao(iluminacaoButtons[i], x, yInvertido)) {
                    novoHover = i;
                    break;
                }
            }
        } else if (iluminacaoTelaAtual == ILUM_LUZ) {
            for (int i = 0; i < 9; ++i) {
                if (EstaNoBotao(ilumLuzButtons[i], x, yInvertido)) {
                    novoHover = i;
                    break;
                }
            }
        } else if (iluminacaoTelaAtual == ILUM_MATERIAL) {
            for (int i = 0; i < 5; ++i) {
                if (EstaNoBotao(ilumMaterialButtons[i], x, yInvertido)) {
                    novoHover = i;
                    break;
                }
            }
        } else if (iluminacaoTelaAtual == ILUM_SPOT) {
            for (int i = 0; i < 6; ++i) {
                if (EstaNoBotao(ilumSpotButtons[i], x, yInvertido)) {
                    novoHover = i;
                    break;
                }
            }
        } else if (iluminacaoTelaAtual == ILUM_FOG) {
            for (int i = 0; i < 4; ++i) {
                if (EstaNoBotao(ilumFogButtons[i], x, yInvertido)) {
                    novoHover = i;
                    break;
                }
            }
        }
    }

    if (novoHover != ilumHoverIndex) {
        ilumHoverIndex = novoHover;
        glutPostRedisplay();
    }
}

/*
 * Objetivo: Desenhar um indicador da posicao da luz na cena.
 * O que faz: Renderiza uma pequena esfera branca em (luzPos[0], luzPos[1], luzPos[2])
 *            somente quando a iluminacao esta ligada.
 * Parametros: nenhum.
 * Retorno: nenhum.
 */
void DesenhaIndicadorLuz(void)
{
    if (!luzLigada) {
        return;
    }

    GLboolean lightingAtiva = glIsEnabled(GL_LIGHTING);
    GLboolean textura2DAtiva = glIsEnabled(GL_TEXTURE_2D);
    GLboolean texGenSAtivo = glIsEnabled(GL_TEXTURE_GEN_S);
    GLboolean texGenTAtivo = glIsEnabled(GL_TEXTURE_GEN_T);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);

    glPushMatrix();
    glTranslatef(luzPos[0], luzPos[1], luzPos[2]);
    glColor3f(1.0f, 1.0f, 1.0f);
    glutSolidSphere(0.12, 16, 16);
    glPopMatrix();

    if (lightingAtiva) glEnable(GL_LIGHTING);
    if (textura2DAtiva) glEnable(GL_TEXTURE_2D);
    if (texGenSAtivo) glEnable(GL_TEXTURE_GEN_S);
    if (texGenTAtivo) glEnable(GL_TEXTURE_GEN_T);
}

/*
 * Objetivo: Retornar snapshot do estado atual da iluminacao.
 * O que faz: Copia parametros internos para estrutura de leitura sem alterar comportamento.
 * Parametros: estado (saida por referencia).
 * Retorno: nenhum.
 */
void ObtemEstadoIluminacao(IluminacaoEstado& estado)
{
    estado.luzLigada = luzLigada;
    estado.luzPos[0] = luzPos[0];
    estado.luzPos[1] = luzPos[1];
    estado.luzPos[2] = luzPos[2];
    estado.luzDirecional = luzDirecional;
    estado.luzAmbient = luzAmbient;
    estado.luzDifusa = luzDifusa;
    estado.luzEspecular = luzEspecular;
    estado.luzIntensidade = luzIntensidade;
    estado.luzCor[0] = luzCor[0];
    estado.luzCor[1] = luzCor[1];
    estado.luzCor[2] = luzCor[2];
    estado.matAmbiente = matAmbiente;
    estado.matDifuso = matDifuso;
    estado.matEspecular = matEspecular;
    estado.matShininess = matShininess;
    estado.spotLigado = spotLigado;
    estado.spotCutoff = spotCutoff;
    estado.spotExponent = spotExponent;
    estado.localViewer = localViewer;
    estado.twoSideLighting = twoSideLighting;
    estado.fogLigado = fogLigado;
    estado.fogModo = fogModo;
    estado.fogDensidade = fogDensidade;
    estado.fogCor[0] = fogCor[0];
    estado.fogCor[1] = fogCor[1];
    estado.fogCor[2] = fogCor[2];
}

IluminacaoTela ObtemTelaAtualIluminacao(void)
{
    return iluminacaoTelaAtual;
}
