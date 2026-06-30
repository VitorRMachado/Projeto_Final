/*
 * Modulo: Layout
 * Projeto: Simulador Interativo de Comandos OpenGL
 * Disciplina: Computacao Grafica
 * Descricao: Centraliza constantes de dimensao da janela, viewport 3D, menu e painel de feedback.
 */

#ifndef LAYOUT_H
#define LAYOUT_H

// Dimensoes padrao usadas na criacao inicial da janela.
const int Tela_Largura_Padrao = 1280;
const int Tela_Altura_Padrao = 720;
const int Tela_Menu_Largura_Padrao = 300;
const int Tela_3D_Altura_Padrao = 500;

// Dimensoes atuais da janela/layout (atualizadas no callback de reshape).
extern int Tela_Largura;
extern int Tela_Altura;
extern int Tela_3D_Largura;
extern int Tela_3D_Altura;
extern int Tela_Menu_Largura;
extern int Tela_Menu_Altura;
extern int Tela_View_Codigo;

#endif // LAYOUT_H
