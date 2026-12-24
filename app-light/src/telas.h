/* O que as partes das telas dividem entre si:
 *   telas.c    o estado e o que acontece a cada quadro
 *   entrada.c  joystick, botão e varredura: decidem o que está escolhido
 *   acoes.c    o que cada escolha faz (frase, listas, desafio)
 *   paginas.c  o desenho de cada tela
 *   pecas.c    cartão, botão, cabeçalho: as peças que todas as telas usam
 *   temas.c    as cores */
#ifndef TELAS_H
#define TELAS_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "comunica.h"

enum { T_ABERTURA, T_COMUNICAR, T_FRASES, T_FAVORITAS, T_LETRAS, T_MENU, T_AJUSTES, T_DESAFIO, T_AJUDA, T_TESTE, T_QUEM, T_GURI, N_TELAS };
#define KIDS (versao == INFANTIL)

/* ---- cores (temas.c) ---- */
typedef struct { uint32_t fundo, borda, simbolo; } Cor;
typedef struct {
  uint32_t fundo, tinta, tinta2, prim, prim_tinta, sel, sel_tinta, anel, bom;
  Cor tipo[N_TIPOS]; /* neutro, pessoa, ação, sentimento, coisa, lugar, conversa */
} Tema;
extern const Tema TEMAS[4];
#define C (&TEMAS[(KIDS ? 2 : 0) + (A.claro ? 1 : 0)])

/* ---- estado (telas.c) ---- */
typedef struct {
  int tela, foco[N_TELAS], foco_visto, mudou;
  int sujo;                 /* o que precisa ser desenhado de novo: só a escolha, só a área das palavras ou a tela inteira */
  char frase[MAX_FRASE][TXT]; int nfrase, falada;
  int cat, pag;             /* cat: -1 sugestões, -2 lista de categorias, >=0 uma categoria */
  int car;                  /* posição no carrossel */
  char dita[256];           /* última resposta ou frase rápida falada, enquanto não começa outra */
  char exibindo[256], exibe_fala[256]; int exibe_t, exibe_viu_voz; unsigned exibe_ini;
  int chamando;             /* quadros desde que a campainha foi tocada, ou 0 */
  char aviso[96]; int aviso_t;
  char digitado[TXT];
  int apagando;             /* em Guardadas: o próximo toque apaga */
  int fr_pag, fav_pag;      /* páginas de Frases */
  int aba;                  /* aba dos Ajustes */
  int des, des_ok, des_erro, des_op[6]; int des_fim;
  int salvar_em, adiado;    /* quadros até gravar os ajustes; há quanto tempo espera a hora boa */
  int quieto;               /* quadros sem mexer no controle */
  unsigned dir_antes;
  int t;                    /* quadros desde que a tela abriu */
  unsigned relogio;         /* quadros desde que o programa abriu */
  int subiu;                /* o Guri mudou de fase com a última frase */
  struct { char frase[MAX_FRASE][TXT]; int nfrase, falada; char dita[256]; } guardada[2]; /* a frase em andamento de cada versão */
  unsigned teste_dir, teste_bot; int teste_quieto, teste_seg; /* tela Testar o controle */
} Estado;
enum { SUJO_FOCO = 1, SUJO_MEIO = 2, SUJO_TUDO = 4 };
extern Estado S;
extern struct Varre { int nivel, g, i, voltas, t; } V; /* varredura */
extern const struct Fase { const char *nome, *fig; int xp; } GURI[10];
int  guri_fase(void);
void suja(void);                                          /* a tela inteira precisa ser desenhada de novo */
void avisa(const char *s);
int  foco(void);
void foca(int id);
void salva_logo(void);
void vai(int tela);
int  em_roda(void);
int  por_pagina(void);

/* ---- alvos: tudo que pode ser escolhido na tela ---- */
typedef struct { int16_t x, y, w, h, id, grupo; char nome[TXT]; } Alvo;
#define MAX_ALVOS 64
extern Alvo alvos[MAX_ALVOS];
extern int nalvos;
enum { I_FALAR = 1, I_APAGAR, I_MAIS, I_FRASES, I_MENU, I_VOLTAR, I_OUVIR, I_POR, I_GUARDAR, I_APLETRA, I_SALVAR, I_MODOAPAGAR,
       I_OUTRO, I_TESTAR, I_ACENTO, I_ESPACO, I_CENTRO, I_CHAMAR, I_ABA = 30, I_ITEM = 100, I_LETRA = 200, I_SUG = 300 };
/* Uma lista do que mostrar no centro da tela Comunicar. */
enum { IT_PALAVRA, IT_CATEGORIA, IT_FALAR, IT_LETRAS, IT_MINHA, IT_RAPIDA };
typedef struct { int tipo, ref; const char *txt, *fig; } Item;
extern Item itens[MAX_MINHAS + 40];
extern int nitens;

/* ---- grade ---- */
enum { MARGEM = 16, VAO = 12, TOPO = 72, Y0 = 104, L3 = 112, L4 = 81, AREA = 640, COLX = 672, COLW = 166, TODA = 822 };
#define LIN3(i) (Y0 + (i) * (L3 + VAO))  /* 3 linhas: a coluna de botões, a roda, a prancha e as frases ficam alinhadas */
#define LIN4(i) (Y0 + (i) * (L4 + VAO))

/* ---- pecas.c ---- */
extern uint32_t cor_simbolo;                              /* cor do símbolo na última placa */
Alvo *alvo(int id, int x, int y, int w, int h, int grupo, const char *nome);
const Alvo *alvo_de(int id);
enum { E_NORMAL, E_PRINCIPAL, E_FRACO, E_ABA }; /* fraco: agora não faz nada; aba: fechada, mas dá para abrir */
uint32_t placa(int id, int x, int y, int w, int h, int tipo, int estilo);
void figura(const char *nome, int cx, int cy, int tam);
int  letra_do_grupo(int f, const char *txt, int w, int h, int com_fig);
void cartao(int id, int x, int y, int w, int h, int grupo, const char *fig, const char *txt, int estilo, int f, int com_fig);
void botao(int id, int x, int y, int w, int h, int grupo, const char *ico, const char *txt, int estilo);
/* Cartão de frase: o texto pode ter três linhas. Leva a pontinha de balão, porque fala na hora. */
void balao(int id, int x, int y, int w, int h, int tipo);
int  letra_da_frase(int f, const char *fig, const char *txt, int w, int h, int com_fig);
void cartao_frase(int id, int x, int y, int w, int h, int grupo, const char *fig, const char *txt, int f, int com_fig);
void botao_chamar(int id, int grupo);
void cabecalho(const char *titulo);
void abas(int primeira, const char *a, const char *b, int atual);
void pontinhos(int cx, int cy, int n, int atual, uint32_t cor);
void botao_mais(int x, int y, int w, int h, int grupo, int n, int atual);
const char *figura_de(const char *palavra);

/* ---- paginas.c ---- */
#define FR_PAG 11
#define FAV_PAG 6
extern const int8_t RX[8], RY[8];                         /* direção de cada posição da roda */
extern const char *const TECLAS[27];
extern const char *sugeridas[4];
extern int nsug;
enum { M_ESCREVER, M_DESAFIO, M_LIMPAR, M_AJUSTES, M_AJUDA, M_TROCAR, N_MENU }; /* no infantil, o Desafio fica dentro de Meu Guri */
typedef struct { int aba; const char *nome; int *v; int n; const char *op[5]; } Ajuste;
extern const Ajuste AJ[];
extern const int N_AJ;
int  ajuste_vale(int i);
int  foco_inicial(void);
void desenha(void);

/* ---- acoes.c ---- */
unsigned mexe_acaso(unsigned n);                          /* mistura a hora dos toques no sorteio do desafio */
void frase_crua(char *d, size_t n);
const char *frase_final(const char *crua);
void monta_itens(void);
int  tem_frase(void);                                     /* há o que falar, repetir ou apagar */
void fecha_exibicao(void);
int  paginas(void);
void aciona(int id);

/* ---- entrada.c ---- */
void joystick(unsigned d);
void joystick_inicia(void);
int  joystick_ativo(void);
void varre_reinicia(void);
void varre_passo(void);
void varre_confirma(void);
int  tempo_varredura(void);
#endif
