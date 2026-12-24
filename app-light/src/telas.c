/* Telas do Comunica: feitas para joystick (8 direções, liga/desliga) e um botão de confirmar.
 * Toda tela usa a mesma grade (margem 16, vão 12, linha de cima 72) e as mesmas peças: cartão de palavra, botão e cabeçalho. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "comunica.h"
#include "temas.h"

enum { T_ABERTURA, T_COMUNICAR, T_FRASES, T_FAVORITAS, T_LETRAS, T_MENU, T_AJUSTES, T_DESAFIO, T_AJUDA, T_TESTE, T_QUEM, T_GURI, N_TELAS };
static const char *const NOMES[N_TELAS] = { "abertura", "comunicar", "frases", "favoritas", "letras", "menu", "ajustes", "desafio", "ajuda", "teste", "quem", "guri" };
#define KIDS (versao == INFANTIL)
#define C (&TEMAS[(KIDS ? 2 : 0) + (A.claro ? 1 : 0)])

/* ---- estado ---- */
static struct {
  int tela, foco[N_TELAS], sujo, mudou;
  char frase[MAX_FRASE][TXT]; int nfrase, falada;
  int cat, pag;             /* cat: -1 sugestões, -2 lista de categorias, >=0 uma categoria */
  int car;                  /* posição no carrossel */
  char exibindo[256]; int exibe_t, exibe_viu_voz;
  char aviso[96]; int aviso_t;
  char digitado[TXT];
  int apagando;             /* em Guardadas: o próximo toque apaga */
  int fr_pag, fav_pag;      /* páginas de Frases */
  int aba;                  /* aba dos Ajustes */
  int des, des_ok, des_erro, des_op[6]; int des_fim;
  int salvar_em;            /* quadros até gravar os ajustes */
  int t;                    /* quadros desde que a tela abriu */
  unsigned relogio;         /* quadros desde que o programa abriu */
  int subiu;                /* o Guri mudou de fase com a última frase */
} S;
static struct { char frase[MAX_FRASE][TXT]; int nfrase, falada; } guardada[2]; /* a frase em andamento de cada versão */

/* ---- o Guri: cresce conforme a criança se comunica (mesmas fases e pontos do Comunica Infantil original) ---- */
static const struct { const char *nome, *fig; int xp; } GURI[10] = {
  { "Filhote", "guri1", 0 }, { "Curioso", "guri2", 30 }, { "Falante", "guri3", 80 }, { "Explorador", "guri4", 150 }, { "Comunicador", "guri5", 250 },
  { "Craque", "guri6", 380 }, { "Mestre", "guri7", 550 }, { "Campeão", "guri8", 760 }, { "Lenda", "guri9", 1010 }, { "Guri Supremo", "guri10", 1300 } };
static int guri_fase(void) { int n = 9; while (n && A.xp < GURI[n].xp) n--; return n; }

/* ---- alvos: tudo que pode ser escolhido na tela ---- */
typedef struct { int16_t x, y, w, h, id, grupo; char nome[TXT]; } Alvo;
#define MAX_ALVOS 64
static Alvo alvos[MAX_ALVOS];
static int nalvos;

enum { I_FALAR = 1, I_APAGAR, I_MAIS, I_FRASES, I_MENU, I_VOLTAR, I_OUVIR, I_POR, I_GUARDAR, I_APLETRA, I_SALVAR, I_MODOAPAGAR,
       I_OUTRO, I_TESTAR, I_ACENTO, I_ESPACO, I_CENTRO, I_ABA = 30, I_ITEM = 100, I_LETRA = 200, I_SUG = 300 };
/* Uma lista do que mostrar no centro da tela Comunicar. */
enum { IT_PALAVRA, IT_CATEGORIA, IT_FALAR, IT_LETRAS, IT_MINHA };
typedef struct { int tipo, ref; const char *txt, *fig; } Item;
static Item itens[MAX_MINHAS + 40];
static int nitens;

static struct { int nivel, g, i, voltas, t; } V; /* varredura */
static int ultimo_foco_lido = -1;

static void suja(void) { S.sujo = 1; }
static void avisa(const char *s) { t_copia(S.aviso, sizeof S.aviso, s); S.aviso_t = 150; suja(); }
static int foco(void) { return S.foco[S.tela]; }
static void foca(int id) { if (S.foco[S.tela] != id) { S.foco[S.tela] = id; suja(); } }
static void salva_logo(void) { S.salvar_em = 2 * QPS; }
static void ganha(int pontos) {
  int antes = guri_fase();
  A.xp += pontos;
  if (A.xp > 99999) A.xp = 99999;
  S.subiu = guri_fase() > antes;
  salva_logo();
}
static void conta_fala(const char *texto) { /* 5 pontos + 2 por palavra, até 15; repetir a mesma frase em menos de 8 s não conta */
  static char ultima[256];
  static unsigned quando;
  S.subiu = 0;
  if (!KIDS) return;
  int repete = quando && S.relogio - quando < 8 * QPS && !strcmp(ultima, texto), n = 1;
  t_copia(ultima, sizeof ultima, texto); quando = S.relogio;
  if (repete) return;
  for (const char *p = texto; *p; p++) n += *p == ' ';
  if (A.falas < 999999) A.falas++;
  ganha(n > 5 ? 15 : 5 + 2 * n);
}
static int em_roda(void) { return A.modo == MODO_RODA8 || A.modo == MODO_RODA4; }
static int por_pagina(void) { return A.modo == MODO_RODA8 ? 8 : A.modo == MODO_RODA4 ? 4 : A.modo == MODO_PRANCHA ? 11 : 1000; }
static void varre_reinicia(void) { V.nivel = 1; V.g = V.i = -1; V.voltas = 0; V.t = 0; }

static void vai(int tela) {
  S.tela = tela; S.t = 0; S.aviso_t = 0; S.apagando = 0;
  ultimo_foco_lido = -1;
  varre_reinicia();
  suja();
}

/* ---- frase ---- */
static void frase_crua(char *d, size_t n) {
  *d = 0;
  for (int i = 0; i < S.nfrase; i++) { if (i) t_junta(d, n, " "); t_junta(d, n, S.frase[i]); }
}
/* Texto mostrado e falado: por extenso se houver gravação ("Eu quero ir ao banheiro."). */
static const char *frase_final(const char *crua) {
  static char r[256];
  const char *e = A.por_extenso ? v_escrita(crua) : NULL;
  if (e) return e;
  t_copia(r, sizeof r, crua);
  for (char *p = r; *p; p++) if (p > r && p[-1] == ' ') { /* só a primeira palavra fica com maiúscula */
    if (*p >= 'A' && *p <= 'Z') *p += 32;
    else if ((uint8_t)*p == 0xC3 && (uint8_t)p[1] >= 0x80 && (uint8_t)p[1] <= 0x9E) p[1] += 32;
  }
  return r;
}
static void exibe(const char *texto, const char *fala) {
  t_copia(S.exibindo, sizeof S.exibindo, texto);
  S.exibe_t = 0; S.exibe_viu_voz = 0;
  v_fala(fala);
  suja();
}
static void fala_frase(void) {
  char c[256];
  if (!S.nfrase) { avisa("Escolha uma palavra primeiro"); return; }
  frase_crua(c, sizeof c);
  conta_fala(c);
  exibe(frase_final(c), c);
  S.falada = 1; S.cat = -1; S.pag = 0; S.car = 0;
}
static void poe_palavra(const char *p) {
  if (S.falada) { S.nfrase = 0; S.falada = 0; } /* depois de falar, começa uma frase nova */
  if (S.nfrase == MAX_FRASE) { avisa("A frase está cheia"); return; }
  t_copia(S.frase[S.nfrase++], TXT, p);
  S.cat = -1; S.pag = 0; S.car = 0;
  if (A.falar_palavra) v_fala(p);
  suja();
}
static void apaga_palavra(void) {
  if (!S.nfrase) { avisa("Não há palavra para apagar"); return; }
  S.nfrase--; S.falada = 0; S.cat = -1; S.pag = 0; S.car = 0;
  v_para();
  suja();
}

/* ---- lista do centro ---- */
static void poe_item(int tipo, int ref, const char *txt, const char *fig) {
  if (nitens < (int)(sizeof itens / sizeof *itens)) itens[nitens++] = (Item){ tipo, ref, txt, fig };
}
static void monta_itens(void) {
  nitens = 0;
  if (S.cat == -2) {
    for (int i = 0; i < D.ncat; i++) poe_item(IT_CATEGORIA, i, D.cat[i].nome, D.cat[i].fig);
    if (D.nminhas) poe_item(IT_CATEGORIA, D.ncat, "Minhas palavras", "minhas");
    poe_item(IT_LETRAS, 0, "Letras", "letras");
    return;
  }
  if (S.cat >= 0) {
    if (S.cat == D.ncat) { for (int i = 0; i < D.nminhas; i++) poe_item(IT_MINHA, i, D.minhas[i], ""); return; }
    const Lista *l = &D.cat[S.cat];
    for (int i = 0; i < l->n; i++) poe_item(IT_PALAVRA, l->ini + i, pal_txt(&D.pal[l->ini + i]), D.pal[l->ini + i].fig);
    return;
  }
  int comeco = !S.nfrase || S.falada;
  const Lista *l = dados_depois(comeco ? "inicio" : S.frase[S.nfrase - 1]);
  if (!comeco && l && (!strcmp(l->nome, "*") || !strcmp(l->fig, "falar"))) poe_item(IT_FALAR, 0, "Falar", ""); /* frase pronta: falar fica à mão */
  if (l) for (int i = 0; i < l->n; i++) poe_item(IT_PALAVRA, l->ini + i, pal_txt(&D.pal[l->ini + i]), D.pal[l->ini + i].fig);
}
static int paginas(void) { int p = por_pagina(); return nitens ? (nitens + p - 1) / p : 1; }
static void mais_palavras(void) { /* próxima página; no fim, as categorias; depois, de volta às sugestões */
  monta_itens();
  if (S.pag + 1 < paginas()) S.pag++;
  else { S.cat = S.cat == -2 ? -1 : -2; S.pag = 0; }
  S.car = 0;
  suja();
}

/* ---- grade ---- */
enum { MARGEM = 16, VAO = 12, TOPO = 72, Y0 = 104, L3 = 112, L4 = 81, AREA = 640, COLX = 672, COLW = 166, TODA = 822 };
#define LIN3(i) (Y0 + (i) * (L3 + VAO))  /* 3 linhas: a coluna de botões, a roda, a prancha e as frases ficam alinhadas */
#define LIN4(i) (Y0 + (i) * (L4 + VAO))

/* ---- peças de desenho ---- */
static uint32_t cor_simbolo;  /* cor do símbolo na última placa */
static Alvo *alvo(int id, int x, int y, int w, int h, int grupo, const char *nome) {
  Alvo *a = &alvos[nalvos < MAX_ALVOS ? nalvos++ : MAX_ALVOS - 1];
  a->id = id; a->x = x; a->y = y; a->w = w; a->h = h; a->grupo = grupo;
  t_copia(a->nome, sizeof a->nome, nome);
  return a;
}
enum { E_NORMAL, E_PRINCIPAL, E_FRACO, E_ABA }; /* fraco: agora não faz nada; aba: fechada, mas dá para abrir */
/* Fundo de qualquer coisa que se escolhe. Adulto: cartão reto. Infantil: bloco de brinquedo, com a borda de baixo mais grossa.
 * O escolhido inverte as cores e ganha um anel. Devolve a cor do texto. */
static uint32_t placa(int id, int x, int y, int w, int h, int tipo, int estilo) {
  int raio = KIDS ? 24 : 12, b = KIDS ? 3 : 2, pe = KIDS ? 4 : 0;
  const Cor *c = &C->tipo[tipo < 0 ? NEUTRO : tipo];
  if (h < 66 && raio > h / 3) raio = h / 3;
  if (id == foco() && !S.exibindo[0]) {
    d_rret(x - 7, y - 7, w + 14, h + 14, raio + 7, C->fundo, 32);
    d_rret(x - 5, y - 5, w + 10, h + 10, raio + 5, C->anel, 32);
    d_rret(x, y, w, h, raio, C->sel, 32);
    return cor_simbolo = C->sel_tinta;
  }
  if (estilo == E_PRINCIPAL) { d_rret(x, y, w, h, raio, C->prim, 32); return cor_simbolo = C->prim_tinta; }
  d_rret(x, y, w, h, raio, c->borda, estilo == E_FRACO ? 11 : 32);
  d_rret(x + b, y + b, w - 2 * b, h - 2 * b - pe, raio - b, estilo >= E_FRACO ? C->fundo : c->fundo, 32);
  if (estilo >= E_FRACO) return cor_simbolo = C->tinta2;
  cor_simbolo = c->simbolo;
  return C->tinta;
}
/* Figura de uma palavra: símbolo no adulto, desenho colorido no infantil. */
static void figura(const char *nome, int cx, int cy, int tam) {
  if (KIDS) d_icone(nome, COLORIDO, cx, cy, tam, 0); else d_icone(nome, MASCARA, cx, cy, tam, cor_simbolo);
}
/* Medidas de um cartão com figura: deitado (figura à esquerda) quando é largo ou baixo, em pé nos outros casos. */
typedef struct { int deitado, fig, tx, ty, tw, th, linhas; } Medida;
static Medida mede(int w, int h, int com_fig) {
  Medida m = { 0, 0, 10, 6, w - 20, h - 12, 2 };
  if (!com_fig) return m;
  if (w >= 240 && h < 150) { m.deitado = 1; m.fig = h >= 100 ? 68 : 48; m.tx = m.fig + 22; m.tw = w - m.tx - 8; return m; }
  m.fig = h >= 250 ? 132 : h >= 150 ? 84 : h >= 100 ? 54 : 40;
  int linha = h >= 150 ? 46 : 32, sobe = (h - m.fig - linha) / 3;
  m.linhas = 1; m.tx = 6; m.tw = w - 12; m.ty = sobe + m.fig + sobe / 2; m.th = linha;
  return m;
}
/* A letra que serve para todos os cartões da tela: ninguém fica maior ou menor que o vizinho. */
static int letra_do_grupo(int f, const char *txt, int w, int h, int com_fig) {
  Medida m = mede(w, h, com_fig);
  int n = d_cabe(m.tw, m.th, txt, f, m.linhas);
  return n < 0 ? 0 : n;
}
static void cartao(int id, int x, int y, int w, int h, int grupo, const char *fig, const char *txt, int estilo, int f, int com_fig) {
  alvo(id, x, y, w, h, grupo, txt);
  int tipo = d_tipo(fig);
  uint32_t c = placa(id, x, y, w, h, tipo, estilo);
  Medida m = mede(w, h, com_fig && tipo >= 0);
  int sobe = KIDS ? 2 : 0; /* o pé do bloco de brinquedo empurra o conteúdo para cima */
  if (m.fig) figura(fig, m.deitado ? x + 12 + m.fig / 2 : x + w / 2, (m.deitado ? y + h / 2 : y + (h - m.fig - m.th) / 3 + m.fig / 2) - sobe, m.fig);
  d_caixa(x + m.tx, y + m.ty - sobe, m.tw, m.th, txt, c, f, m.linhas, m.deitado);
#ifdef TESTE
  if (d_cabe(m.tw, m.th, txt, f, m.linhas) < F24) registra("PEQUENA: %s (%dx%d)", txt, w, h);
#endif
}
/* Botão do programa: símbolo em cima e nome embaixo; nas linhas baixas, lado a lado e centralizado. */
static void botao(int id, int x, int y, int w, int h, int grupo, const char *ico, const char *txt, int estilo) {
  alvo(id, x, y, w, h, grupo, txt);
  uint32_t c = placa(id, x, y, w, h, NEUTRO, estilo);
  int sobe = KIDS && estilo != E_PRINCIPAL ? 2 : 0;
  if (!ico) { d_caixa(x + 8, y - sobe, w - 16, h, txt, c, F28, 1, 0); return; }
  if (h >= 100) {
    int t = h >= 150 ? 72 : 44, linha = h >= 150 ? 44 : 32, s = (h - t - linha) / 3;
    if (!strcmp(ico, "i-guri")) d_icone("guricabeca", COLORIDO, x + w / 2, y + s + t / 2 - sobe, t + 16, 0);
    else d_icone(ico, MASCARA, x + w / 2, y + s + t / 2 - sobe, t, c);
    d_caixa(x + 6, y + s + t + s / 2 - sobe, w - 12, linha, txt, c, h >= 150 ? F34 : F24, 1, 0);
    return;
  }
  int f = d_cabe(w - 64, h - 8, txt, F28, 1), l;
  if (f < F24) f = F24;
  l = d_largura(f, txt, -1);
  if (l > w - 64) { /* duas linhas */
    d_icone(ico, MASCARA, x + 30, y + h / 2 - sobe, 32, c);
    d_caixa(x + 52, y - sobe, w - 58, h, txt, c, F24, 2, 1);
    return;
  }
  d_icone(ico, MASCARA, x + (w - l - 42) / 2 + 16, y + h / 2 - sobe, 32, c);
  d_texto(f, x + (w - l - 42) / 2 + 42, y + (h - d_altura(f)) / 2 - sobe, txt, -1, c);
}
static void cabecalho(const char *titulo) {
  botao(I_VOLTAR, MARGEM, MARGEM, 154, TOPO, 0, "i-voltar", "Voltar", E_NORMAL);
  if (titulo) d_caixa(194, MARGEM, 360, TOPO, titulo, C->tinta, F34, 1, 1);
}
static void abas(int primeira, const char *a, const char *b, int atual) { /* duas abas no cabeçalho */
  for (int i = 0; i < 2; i++) {
    int x = 194 + i * 190;
    alvo(primeira + i, x, MARGEM, 178, TOPO, 0, i ? b : a);
    uint32_t c = placa(primeira + i, x, MARGEM, 178, TOPO, NEUTRO, i == atual ? E_NORMAL : E_ABA);
    d_caixa(x + 8, MARGEM, 162, TOPO - 6, i ? b : a, c, F28, 1, 0);
    if (i == atual) d_rret(x + 49, MARGEM + TOPO - 18, 80, 6, 3, primeira + i == foco() ? c : C->prim, 32);
  }
}
/* Pontinhos que mostram em que página a pessoa está. */
static void pontinhos(int cx, int cy, int n, int atual, uint32_t cor) {
  if (n < 2) return;
  if (n > 8) { atual = atual * 8 / n; n = 8; }
  for (int i = 0; i < n; i++) {
    int r = i == atual ? 5 : 3;
    d_rret(cx - (n - 1) * 7 + i * 14 - r, cy - r, 2 * r, 2 * r, r, cor, i == atual ? 32 : 20);
  }
}
static void botao_mais(int x, int y, int w, int h, int grupo, int n, int atual) { /* sempre o último cartão da grade */
  botao(I_MAIS, x, y, w, h, grupo, "i-mais", "Mais", E_NORMAL);
  pontinhos(x + w / 2, y + h - (KIDS ? 15 : 11), n, atual, I_MAIS == foco() ? C->sel_tinta : C->tinta2);
}
static const char *figura_de(const char *palavra) { /* a figura de uma palavra que já está na frase */
  for (int i = 0; i < D.npal; i++) if (!strcmp(D.pal[i].txt, palavra) || !strcmp(D.pal[i].fem, palavra)) return D.pal[i].fig;
  return "";
}

/* ---- tela Comunicar ---- */
static void frase_adulto(void) { /* a frase como vai ser falada, em texto corrido */
  char c[256], t[256];
  if (!S.nfrase) { d_caixa(MARGEM + 6, MARGEM, AREA - 12, TOPO, "Escolha as palavras da sua frase", C->tinta2, F28, 1, 1); return; }
  frase_crua(c, sizeof c);
  t_copia(t, sizeof t, frase_final(c));
  size_t n = strlen(t);
  if (n && t[n - 1] == '.') t[n - 1] = 0;
  const char *p = t;
  while (d_cabe(AREA - 12, TOPO, p, F42, 2) < 0 && strchr(p, ' ')) p = strchr(p, ' ') + 1; /* frase enorme: mostra o fim */
  d_caixa(MARGEM + 6, MARGEM, AREA - 12, TOPO, p, S.falada ? C->tinta2 : C->tinta, d_cabe(AREA - 12, TOPO, p, F42, 1) >= F28 ? F42 : F24, 2, 1);
}
static void frase_infantil(void) { /* o Guri fala: as palavras entram no balão dele */
  const int bx = 104, bw = MARGEM + AREA - 104;
  d_icone("guricabeca", COLORIDO, 52, 52, 76, 0);
  for (int i = 0; i < 14; i++) d_ret(bx - 13 + i, 52 - i / 2 - 1, 2, i + 2, C->tipo[NEUTRO].borda);
  d_rret(bx, MARGEM, bw, TOPO, 24, C->tipo[NEUTRO].borda, 32);
  d_rret(bx + 3, MARGEM + 3, bw - 6, TOPO - 6, 21, C->tipo[NEUTRO].fundo, 32);
  for (int i = 0; i < 12; i++) d_ret(bx - 7 + i, 52 - i / 2 - 1, 2, i + 2, C->tipo[NEUTRO].fundo);
  if (!S.nfrase) { d_caixa(bx + 20, MARGEM, bw - 40, TOPO, "O que você quer dizer?", C->tinta2, F28, 1, 1); return; }
  int w[MAX_FRASE], soma = 0, ini = S.nfrase;
  for (int i = S.nfrase - 1; i >= 0; i--) { /* mostra o que couber, a partir do fim */
    w[i] = d_largura(F24, S.frase[i], -1) + (A.figuras && d_tipo(figura_de(S.frase[i])) >= 0 ? 62 : 28);
    if (soma + w[i] > bw - 20) break;
    soma += w[i] + 6; ini = i;
  }
  for (int i = ini, x = bx + 10; i < S.nfrase; x += w[i++] + 6) {
    const char *f = figura_de(S.frase[i]);
    int tipo = d_tipo(f), com = w[i] > d_largura(F24, S.frase[i], -1) + 40;
    const Cor *c = &C->tipo[S.falada || tipo < 0 ? NEUTRO : tipo];
    d_rret(x, 26, w[i], 52, 16, c->borda, 32);
    d_rret(x + 2, 28, w[i] - 4, 48, 14, c->fundo, 32);
    if (com) d_icone(f, COLORIDO, x + 26, 52, 36, 0);
    d_texto(F24, x + (com ? 48 : 14), 52 - d_altura(F24) / 2, S.frase[i], -1, S.falada ? C->tinta2 : C->tinta);
  }
}
static void d_coluna(void) { /* igual em todos os modos, alinhada com as três linhas de palavras */
  int tem = S.nfrase > 0;
  botao(I_FALAR, COLX, MARGEM, COLW, TOPO, 2, "i-falar", "Falar", tem ? E_PRINCIPAL : E_FRACO);
  botao(I_APAGAR, COLX, LIN3(0), COLW, L3, 3, "i-apagar", "Apagar", tem ? E_NORMAL : E_FRACO);
  botao(I_FRASES, COLX, LIN3(1), COLW, L3, 3, "i-frases", "Frases", E_NORMAL);
  botao(I_MENU, COLX, LIN3(2), COLW, L3, 3, "i-menu", "Menu", E_NORMAL);
}
static int item_tem_figura(const Item *it) { return it->fig[0] && (A.figuras || it->tipo == IT_CATEGORIA || it->tipo == IT_LETRAS); }
static int letra_dos_itens(int ini, int n, int w, int h, int fmax) {
  int f = fmax;
  for (int i = ini; i < ini + n && i < nitens; i++) if (itens[i].tipo != IT_FALAR) f = letra_do_grupo(f, itens[i].txt, w, h, item_tem_figura(&itens[i]));
  return f;
}
static void d_item(int k, int x, int y, int w, int h, int f) {
  Item *it = &itens[k];
  if (it->tipo == IT_FALAR) botao(I_ITEM + k, x, y, w, h, 1, "i-falar", "Falar", E_PRINCIPAL);
  else cartao(I_ITEM + k, x, y, w, h, 1, it->fig, it->txt, E_NORMAL, f, item_tem_figura(it));
}
/* Direção de cada posição da roda: primeiro as 4 fáceis, depois as diagonais. */
static const int8_t RX[8] = { 0, 1, 0, -1, 1, 1, -1, -1 }, RY[8] = { -1, 0, 1, 0, -1, 1, 1, -1 };
static void d_roda(void) { /* 3 x 3: cada direção do joystick é um cartão, e o meio é "Mais" */
  int p = por_pagina(), ini = S.pag * p, w = p == 4 ? 250 : 205, cx = MARGEM + AREA / 2, cy = LIN3(1) + L3 / 2, dx = (AREA - w) / 2;
  int id = foco(), k = id - I_ITEM - ini, f = letra_dos_itens(ini, p, w, L3, F42);
  for (int volta = 0; volta < 2; volta++) /* o escolhido por último, por cima */
    for (int i = 0; i < p && ini + i < nitens; i++)
      if ((id == I_ITEM + ini + i) == volta) d_item(ini + i, cx + RX[i] * dx - w / 2, cy + RY[i] * (L3 + VAO) - L3 / 2, w, L3, f);
  /* centro: um joystick que mostra para onde a pessoa apontou */
  alvo(I_CENTRO, cx - 54, cy - 54, 108, 108, 1, "Mais palavras");
  int aceso = id == I_CENTRO && !S.exibindo[0], apontou = k >= 0 && k < p && id >= I_ITEM;
  d_rret(cx - 54, cy - 54, 108, 108, 54, aceso ? C->anel : C->tipo[NEUTRO].borda, 32);
  d_rret(cx - (aceso ? 49 : 51), cy - (aceso ? 49 : 51), aceso ? 98 : 102, aceso ? 98 : 102, 51, aceso ? C->sel : C->tipo[NEUTRO].fundo, 32);
  if (apontou) { d_rret(cx + RX[k] * (RY[k] ? 17 : 24) - 20, cy + RY[k] * (RX[k] ? 17 : 24) - 20, 40, 40, 20, C->anel, 32); return; }
  uint32_t c = aceso ? C->sel_tinta : C->tinta;
  d_icone("i-mais", MASCARA, cx, cy - 22, 36, c);
  d_caixa(cx - 44, cy - 6, 88, 32, "Mais", c, F24, 1, 0);
  pontinhos(cx, cy + 34, paginas(), S.pag, c);
}
static void d_prancha(void) { /* 4 x 3; o último lugar é sempre "Mais" */
  int p = por_pagina(), ini = S.pag * p, w = (AREA - 3 * VAO) / 4, f = letra_dos_itens(ini, p, w, L3, A.figuras ? F28 : F34);
  for (int volta = 0; volta < 2; volta++) {
    for (int i = 0; i < p && ini + i < nitens; i++)
      if ((foco() == I_ITEM + ini + i) == volta) d_item(ini + i, MARGEM + (i % 4) * (w + VAO), LIN3(i / 4), w, L3, f);
    if ((foco() == I_MAIS) == volta) botao_mais(MARGEM + 3 * (w + VAO), LIN3(2), w, L3, 1, paginas(), S.pag);
  }
}
static void d_carrossel(void) { /* uma palavra por vez, bem grande */
  int cx = MARGEM + AREA / 2, n = nitens, h = 2 * L3 + VAO + 30;
  if (!n) return;
  if (S.car >= n) S.car = 0;
  for (int d = -1; d <= 1 && n > 1; d += 2) { /* as vizinhas, só para saber o que vem */
    Item *it = &itens[(S.car + d + n) % n];
    int x = cx + d * 245 - 75;
    uint32_t c = placa(-99, x, Y0 + 54, 150, h - 108, d_tipo(it->fig), E_NORMAL);
    d_caixa(x + 8, Y0 + 54, 134, h - 108, it->txt, c, F24, 2, 0);
  }
  Item *it = &itens[S.car];
  if (it->tipo == IT_FALAR) botao(I_ITEM + S.car, cx - 152, Y0, 304, h, 1, "i-falar", "Falar", E_PRINCIPAL);
  else cartao(I_ITEM + S.car, cx - 152, Y0, 304, h, 1, it->fig, it->txt, E_NORMAL, F42, item_tem_figura(it));
  botao(I_MAIS, cx - 152, Y0 + h + VAO, 304, 360 - h - VAO, 4, "i-mais", "Mais", E_NORMAL);
  pontinhos(cx - 245, Y0 + h + VAO + (360 - h - VAO) / 2, n, S.car, C->tinta2);
}
static void d_comunicar(void) {
  monta_itens();
  if (S.pag >= paginas()) S.pag = 0;
  if (KIDS) frase_infantil(); else frase_adulto();
  d_coluna();
  if (em_roda()) d_roda(); else if (A.modo == MODO_PRANCHA) d_prancha(); else d_carrossel();
}
static int foco_inicial(void) {
  if (S.tela == T_COMUNICAR) return em_roda() ? I_CENTRO : A.modo == MODO_PRANCHA ? I_ITEM + S.pag * por_pagina() : I_ITEM + S.car;
  if (S.tela == T_LETRAS) return I_LETRA;
  if (S.tela == T_AJUDA) return I_VOLTAR;
  if (S.tela == T_GURI) return I_OUTRO;
  if (S.tela == T_AJUSTES) return I_ABA + S.aba;
  return I_ITEM;
}

/* ---- Frases: prontas e guardadas ---- */
#define FR_PAG 11
static void d_frases(void) {
  int w = (TODA - 3 * VAO) / 4, np = (D.nfr + FR_PAG - 1) / FR_PAG, ini = S.fr_pag * FR_PAG, f = F28;
  cabecalho(NULL);
  abas(I_ABA, "Prontas", "Guardadas", 0);
  for (int i = ini; i < ini + FR_PAG && i < D.nfr; i++) f = letra_do_grupo(f, D.fr[i].nome, w, L3, 1);
  for (int i = 0; i < FR_PAG && ini + i < D.nfr; i++)
    cartao(I_ITEM + ini + i, MARGEM + (i % 4) * (w + VAO), LIN3(i / 4), w, L3, 1 + i / 4, D.fr[ini + i].fig, D.fr[ini + i].nome, E_NORMAL, f, 1);
  if (np > 1) botao_mais(MARGEM + 3 * (w + VAO), LIN3(2), w, L3, 3, np, S.fr_pag);
}
#define FAV_PAG 6
static void d_favoritas(void) {
  char txt[FAV_PAG][256];
  int np = (D.nfav + FAV_PAG - 1) / FAV_PAG, ini = S.fav_pag * FAV_PAG, w = (TODA - VAO) / 2, f = F28, n = 0;
  cabecalho(NULL);
  abas(I_ABA, "Prontas", "Guardadas", 1);
  for (; n < FAV_PAG && ini + n < D.nfav; n++) { t_copia(txt[n], sizeof txt[n], frase_final(D.fav[ini + n])); f = letra_do_grupo(f, txt[n], w, L4, 0); }
  for (int i = 0; i < n; i++) cartao(I_ITEM + ini + i, MARGEM + (i % 2) * (w + VAO), LIN4(i / 2), w, L4, 1 + i / 2, "", txt[i], E_NORMAL, f, 0);
  if (!n) d_caixa(120, LIN4(0), 614, 2 * L4, "Monte uma frase e volte aqui para guardar.", C->tinta2, F34, 2, 0);
  w = (TODA - 2 * VAO) / 3;
  botao(I_SALVAR, MARGEM, LIN4(3), w, L4, 5, "i-guardar", "Guardar a atual", S.nfrase ? E_NORMAL : E_FRACO);
  botao(I_MODOAPAGAR, MARGEM + w + VAO, LIN4(3), w, L4, 5, "i-limpar", S.apagando ? "Qual apagar?" : "Apagar uma", !D.nfav ? E_FRACO : S.apagando ? E_PRINCIPAL : E_NORMAL);
  if (np > 1) botao_mais(MARGEM + 2 * (w + VAO), LIN4(3), w, L4, 5, np, S.fav_pag);
}

/* ---- Escrever ---- */
static const char *const TECLAS[27] = { "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S",
  "T", "U", "V", "W", "X", "Y", "Z", "Ç" };
static const char *sugeridas[4];
static int nsug;
static void d_letras(void) {
  char t[TXT + 4];
  int w = 71, h = 62, tem = S.digitado[0] != 0, e = tem ? E_NORMAL : E_FRACO, f = F28;
  cabecalho(NULL);
  snprintf(t, sizeof t, "%s_", S.digitado);
  d_caixa(194, MARGEM, 462, TOPO, tem ? t : "Escolha as letras", tem ? C->tinta : C->tinta2, tem ? F42 : F28, 1, 1);
  nsug = v_sugere(S.digitado, sugeridas, 4);
  for (int i = 0; i < nsug; i++) f = letra_do_grupo(f, sugeridas[i], 151, h, 0);
  for (int i = 0; i < nsug; i++) cartao(I_SUG + i, MARGEM + i * 163, Y0, 151, h, 1, "", sugeridas[i], E_NORMAL, f, 0);
  if (!nsug) d_caixa(MARGEM + 6, Y0, AREA - 12, h, tem ? "Sem sugestão para estas letras" : "As sugestões aparecem aqui", C->tinta2, F24, 1, 1);
  for (int i = 0; i < 28; i++)
    cartao(i < 27 ? I_LETRA + i : I_ACENTO, MARGEM + (i % 8) * (w + 10), Y0 + (1 + i / 8) * (h + VAO) + 2, w, h, 2 + i / 8, "", i < 27 ? TECLAS[i] : "´~^", E_NORMAL, F34, 0);
  t_copia(alvos[nalvos - 1].nome, TXT, "acento"); /* o que "Ler ao passar" diz */
  botao(I_ESPACO, MARGEM + 4 * (w + 10), Y0 + 4 * (h + VAO) + 2, 4 * w + 30, h, 5, "i-espaco", "Espaço", e);
  botao(I_POR, COLX, MARGEM, COLW, TOPO, 6, "i-ok", "Pôr na frase", tem ? E_PRINCIPAL : E_FRACO);
  botao(I_APLETRA, COLX, LIN3(0), COLW, L3, 6, "i-apagar", "Apagar", e);
  botao(I_OUVIR, COLX, LIN3(1), COLW, L3, 6, "i-falar", "Ouvir", e);
  botao(I_GUARDAR, COLX, LIN3(2), COLW, L3, 6, "i-guardar", "Guardar", e);
}

/* ---- Menu e Ajustes ---- */
enum { M_ESCREVER, M_DESAFIO, M_LIMPAR, M_AJUSTES, M_AJUDA, M_TROCAR, N_MENU }; /* no infantil, o Desafio fica dentro de Meu Guri */
static void d_menu(void) {
  static const struct { const char *ico, *txt; } M[N_MENU] = {
    { "i-escrever", "Escrever" }, { "i-desafio", "Desafio" }, { "i-limpar", "Limpar a frase" }, { "i-ajustes", "Ajustes" }, { "i-ajuda", "Ajuda" }, { "i-trocar", "Trocar versão" } };
  int w = (TODA - 2 * VAO) / 3, h = (360 - VAO) / 2;
  cabecalho("Menu");
  for (int i = 0; i < N_MENU; i++) {
    int guri = KIDS && i == M_DESAFIO;
    botao(I_ITEM + i, MARGEM + (i % 3) * (w + VAO), Y0 + (i / 3) * (h + VAO), w, h, 1 + i / 3, guri ? "i-guri" : M[i].ico, guri ? "Meu Guri" : M[i].txt, i == M_LIMPAR && !S.nfrase ? E_FRACO : E_NORMAL);
  }
}
static const char *const ABAS[3] = { "Tela", "Voz", "Controle" }, *const ABA_ICO[3] = { "i-tela", "i-falar", "i-joystick" };
static const struct { int aba; const char *nome; int *v; int n; const char *op[5]; } AJ[] = {
  { 0, "Cores", &A.claro, 2, { "Escuras", "Claras" } },
  { 0, "Escolher palavras", &A.modo, 4, { "Roda de 8", "Roda de 4", "Prancha", "Carrossel" } },
  { 0, "Figuras nas palavras", &A.figuras, 2, { "Não", "Sim" } },
  { 1, "Falar cada palavra", &A.falar_palavra, 2, { "Não", "Sim" } },
  { 1, "Ler ao passar", &A.ler, 2, { "Não", "Sim" } },
  { 1, "Completar a frase", &A.por_extenso, 2, { "Não", "Sim" } },
  { 1, "Quem fala diz", &A.fem, 2, { "obrigado", "obrigada" } },
  { 1, "Voz", &A.voz_adulta, 2, { "De criança", "De adulto" } }, /* só no infantil */
  { 2, "Varredura", &A.varredura, 5, { "Desligada", "Muito lenta", "Lenta", "Média", "Rápida" } },
  { 2, "Confirmar com", &A.botao, 3, { "A B X Y", "Só o A", "Qualquer botão" } },
  { 2, "Pausa ao confirmar", &A.pausa, 4, { "Nenhuma", "Curta", "Média", "Longa" } },
  { 2, "Joystick segurado", &A.segurar, 2, { "Anda 1 vez", "Continua" } },
};
#define N_AJ (int)(sizeof AJ / sizeof *AJ)
static int ajuste_vale(int i) { return AJ[i].aba == S.aba && (KIDS || AJ[i].v != &A.voz_adulta); }
static void d_ajustes(void) {
  char t[96];
  cabecalho("Ajustes");
  snprintf(t, sizeof t, KIDS ? "Versão infantil" : "Versão adulta");
  d_texto(F24, MARGEM + TODA - d_largura(F24, t, -1), 52 - d_altura(F24) / 2, t, -1, C->tinta2);
  for (int i = 0; i < 3; i++) {
    alvo(I_ABA + i, MARGEM, LIN3(i), 178, L3, 1, ABAS[i]);
    uint32_t c = placa(I_ABA + i, MARGEM, LIN3(i), 178, L3, NEUTRO, i == S.aba ? E_NORMAL : E_ABA);
    d_icone(ABA_ICO[i], MASCARA, MARGEM + 89, LIN3(i) + 40, 44, c);
    d_caixa(MARGEM + 8, LIN3(i) + 64, 162, 34, ABAS[i], c, F24, 1, 0);
    if (i == S.aba) d_rret(MARGEM + 59, LIN3(i) + 97, 60, 6, 3, I_ABA + i == foco() ? c : C->prim, 32);
  }
  for (int i = 0, l = 0; i < N_AJ; i++) if (ajuste_vale(i)) {
    int x = 214, w = 624, h = 64, y = Y0 + l++ * (h + 10), v = *AJ[i].v, liga = !strcmp(AJ[i].op[0], "Não");
    snprintf(t, sizeof t, "%s: %s", AJ[i].nome, AJ[i].op[v]);
    alvo(I_ITEM + i, x, y, w, h, 2, t);
    uint32_t c = placa(I_ITEM + i, x, y, w, h, NEUTRO, E_NORMAL), s = cor_simbolo;
    int ym = y + (h - d_altura(F28)) / 2 - (KIDS ? 2 : 0), lv = d_largura(F28, AJ[i].op[v], -1), xv = x + w - 20;
    d_texto(F28, x + 20, ym, AJ[i].nome, -1, c);
    if (liga) { /* chave de ligar */
      int yc = y + h / 2 - 17 - (KIDS ? 2 : 0), escolhido = I_ITEM + i == foco();
      xv -= 64;
      d_rret(xv, yc, 64, 34, 17, escolhido ? c : v ? C->bom : C->tipo[NEUTRO].borda, 32);
      d_rret(xv + (v ? 33 : 3), yc + 3, 28, 28, 14, escolhido ? C->sel : 0xffffff, 32);
      xv -= 14;
    } else { xv -= 26; d_icone("i-proximo", MASCARA, xv + 14, y + h / 2 - (KIDS ? 2 : 0), 24, s); xv -= 12; }
    d_texto(F28, xv - lv, ym, AJ[i].op[v], -1, s);
  }
}

/* ---- Desafio, Ajuda e teste ---- */
static void d_desafio(void) {
  char t[24];
  const Desafio *d = &D.des[S.des];
  cabecalho("Desafio");
  snprintf(t, sizeof t, "%d", A.estrelas);
  int l = d_largura(F34, t, -1);
  d_texto(F34, MARGEM + TODA - l, 52 - d_altura(F34) / 2, t, -1, C->tinta);
  cor_simbolo = C->tipo[PESSOA].simbolo;
  figura("minhas", MARGEM + TODA - l - 38, 52, 48);
  if (KIDS && S.des_fim) d_icone(GURI[guri_fase()].fig, COLORIDO, 60, LIN4(0) + 40, 84, 0);
  else { cor_simbolo = C->tinta; figura(d->fig, 60, LIN4(0) + 40, 64); }
  d_caixa(112, LIN4(0), 726, L4, S.des_fim ? "Muito bem! Você conseguiu." : d->pergunta, C->tinta, F28, 2, 1);
  for (int i = 0; i < d->n; i++) { /* a resposta: vai se enchendo */
    int w = 197, x = LARG / 2 - (d->n * (w + VAO) - VAO) / 2 + i * (w + VAO), ok = i < S.des_ok;
    d_rret(x, LIN4(1) + 4, w, L4 - 14, 14, ok ? C->bom : C->tipo[NEUTRO].borda, 32);
    d_rret(x + 3, LIN4(1) + 7, w - 6, L4 - 20, 11, C->fundo, 32);
    if (ok) d_caixa(x + 8, LIN4(1) + 4, w - 16, L4 - 14, d->alvo[i], C->tinta, F28, 1, 0);
  }
  if (S.des_fim) { botao(I_OUTRO, 227, LIN4(2) + 20, 400, 112, 1, "i-desafio", "Outro desafio", E_PRINCIPAL); return; }
  const char *p[6];
  int w = (TODA - 2 * VAO) / 3, f = F34;
  for (int i = 0; i < 6; i++) {
    p[i] = S.des_op[i] >= 0 ? D.pal[S.des_op[i]].txt : d->alvo[-1 - S.des_op[i]];
    f = letra_do_grupo(f, p[i], w, L4, A.figuras && d_tipo(figura_de(p[i])) >= 0);
  }
  for (int i = 0; i < 6; i++)
    cartao(I_ITEM + i, MARGEM + (i % 3) * (w + VAO), LIN4(2 + i / 3), w, L4, 1 + i / 3, figura_de(p[i]), p[i], (S.des_erro >> i & 1) ? E_FRACO : E_NORMAL, f, A.figuras);
}
static void d_ajuda(void) {
  static const struct { const char *ico, *t, *s; } P[3] = {
    { "i-joystick", "Aponte", "Joystick esquerdo ou setas" }, { "i-botao", "Confirme", "A B X Y ou joystick direito" }, { "i-falar", "Fale", "O botão azul, no canto de cima" } };
  static const char *const N[6] = { "Pessoas", "Ações", "Sentimentos", "Coisas", "Lugares", "Conversa" };
  int w = (TODA - 2 * VAO) / 3;
  cabecalho("Ajuda");
  for (int i = 0; i < 3; i++) {
    int x = MARGEM + i * (w + VAO);
    d_icone(P[i].ico, MASCARA, x + w / 2, Y0 + 34, 68, C->tipo[NEUTRO].simbolo);
    d_caixa(x, Y0 + 74, w, 44, P[i].t, C->tinta, F34, 1, 0);
    d_caixa(x + 10, Y0 + 116, w - 20, 60, P[i].s, C->tinta2, F24, 2, 0);
  }
  for (int i = 0; i < 6; i++) { /* o que cada cor quer dizer */
    int x = MARGEM + i * 138;
    d_rret(x, LIN4(2) + 14, 132, 52, 12, C->tipo[i + 1].borda, 32);
    d_rret(x + 2, LIN4(2) + 16, 128, 48, 10, C->tipo[i + 1].fundo, 32);
    d_caixa(x + 4, LIN4(2) + 14, 124, 52, N[i], C->tinta, F20, 1, 0);
  }
  botao(I_TESTAR, MARGEM, LIN4(3), 2 * w + VAO, L4, 1, "i-joystick", "Testar o controle", E_NORMAL);
  d_caixa(MARGEM + 2 * (w + VAO), LIN4(3), w, L4, "Comunica " VERSAO, C->tinta2, F24, 1, 0);
}
static unsigned teste_dir, teste_bot; static int teste_quieto, teste_seg;
static void d_teste(void) {
  static const struct { const char *n; int bit, dx, dy, dir; } P[] = {
    { "Cima", CIMA, 140, 104, 1 }, { "Baixo", BAIXO, 140, 288, 1 }, { "Esquerda", ESQUERDA, 16, 196, 1 }, { "Direita", DIREITA, 264, 196, 1 },
    { "X", B_X, 608, 104, 0 }, { "B", B_B, 608, 288, 0 }, { "Y", B_Y, 502, 196, 0 }, { "A", B_A, 714, 196, 0 },
    { "L", B_L, 502, 16, 0 }, { "R", B_R, 714, 16, 0 }, { "START", B_START, 440, 376, 0 }, { "SELECT", B_SELECT, 660, 376, 0 } };
  d_caixa(MARGEM, MARGEM, 420, TOPO, "Teste do controle", C->tinta, F34, 1, 1);
  for (int i = 0; i < (int)(sizeof P / sizeof *P); i++) {
    int on = ((P[i].dir ? teste_dir : teste_bot) & P[i].bit) != 0, w = P[i].dir ? 136 : strlen(P[i].n) > 1 ? 178 : 100;
    d_rret(P[i].dx, P[i].dy, w, 76, 14, on ? C->anel : C->tipo[NEUTRO].borda, 32);
    d_rret(P[i].dx + 3, P[i].dy + 3, w - 6, 70, 11, on ? C->sel : C->tipo[NEUTRO].fundo, 32);
    d_caixa(P[i].dx + 6, P[i].dy, w - 12, 76, P[i].n, on ? C->sel_tinta : C->tinta, F28, 1, 0);
  }
  d_caixa(MARGEM, 456, TODA, 22, "Para sair, segure um botão por 3 segundos ou espere 15 segundos.", C->tinta2, F20, 1, 0);
}

/* ---- abertura, escolha da versão, Guri e frase falada ---- */
static void d_abertura(void) {
  if (KIDS) {
    d_cena(0, 0, LARG, ALT, 0, C->fundo, A.claro ? 13 : 20);
    d_icone("logo", COLORIDO, 300, 200, 440, 0);
    d_icone(GURI[guri_fase()].fig, COLORIDO, 690, 236, 230, 0);
  } else d_icone("logo", COLORIDO, LARG / 2, 210, 440, 0);
  d_caixa(60, 380, 734, 50, "Aponte com o joystick e confirme com um botão", C->tinta, F28, 1, 0);
}
static void d_quem(void) { /* escolha da versão */
  static const char *const NOME[2] = { "Adulto", "Infantil" };
  int w = (TODA - VAO) / 2, h = 304;
  if (versao_escolhida) cabecalho(NULL);
  d_caixa(versao_escolhida ? 194 : MARGEM, MARGEM, versao_escolhida ? 640 : TODA, TOPO, "Quem vai usar?", C->tinta, F42, 1, versao_escolhida);
  for (int i = 0; i < 2; i++) {
    int x = MARGEM + i * (w + VAO);
    alvo(I_ITEM + i, x, Y0, w, h, 1 + i, i ? "Versão infantil" : "Versão adulta");
    uint32_t c = placa(I_ITEM + i, x, Y0, w, h, NEUTRO, E_NORMAL);
    if (i) { d_cena(x + 10, Y0 + 10, w - 20, 220, KIDS ? 16 : 6, 0xd8efff, 13); d_icone("guri1", COLORIDO, x + w / 2, Y0 + 122, 206, 0); }
    else { /* a prancha do adulto em miniatura */
      static const char *const M[6] = { "eu", "quero", "agua", "sim", "feliz", "casa" };
      d_rret(x + 10, Y0 + 10, w - 20, 220, KIDS ? 16 : 6, TEMAS[0].fundo, 32);
      for (int k = 0; k < 6; k++) {
        const Cor *q = &TEMAS[0].tipo[d_tipo(M[k])];
        int mx = x + 30 + (k % 3) * 117, my = Y0 + 28 + (k / 3) * 94;
        d_rret(mx, my, 109, 86, 10, q->borda, 32); d_rret(mx + 2, my + 2, 105, 82, 8, q->fundo, 32);
        d_icone(M[k], MASCARA, mx + 54, my + 43, 56, q->simbolo);
      }
    }
    d_caixa(x + 10, Y0 + 234, w - 20, 60, NOME[i], c, F42, 1, 0);
    if (versao_escolhida && versao == i) d_icone("i-ok", MASCARA, x + w - 44, Y0 + 264, 40, c);
  }
  d_caixa(MARGEM, 418, TODA, 46, "Para trocar depois: Menu, Trocar versão", C->tinta2, F24, 1, 0);
}
static void d_guri(void) {
  char t[96];
  int n = guri_fase(), falta = n < 9 ? GURI[n + 1].xp - A.xp : 0, x = 300, w = 538;
  cabecalho("Meu Guri");
  botao(I_OUTRO, 560, MARGEM, 278, TOPO, 0, "i-desafio", "Fazer desafio", E_PRINCIPAL);
  d_cena(MARGEM, Y0, 266, 262, 24, C->fundo, A.claro ? 13 : 20);
  d_icone(GURI[n].fig, COLORIDO, MARGEM + 133, Y0 + 136, 230, 0);
  d_caixa(x, Y0, w, 60, GURI[n].nome, C->tinta, F42, 1, 1);
  snprintf(t, sizeof t, "Fase %d de 10", n + 1);
  d_caixa(x, Y0 + 58, w, 34, t, C->tinta2, F24, 1, 1);
  d_rret(x, Y0 + 104, w, 34, 17, C->tipo[NEUTRO].borda, 32);
  d_rret(x + 3, Y0 + 107, w - 6, 28, 14, C->tipo[NEUTRO].fundo, 32);
  int cheio = n < 9 ? (w - 6) * (A.xp - GURI[n].xp) / (GURI[n + 1].xp - GURI[n].xp) : w - 6;
  if (cheio > 0) d_rret(x + 3, Y0 + 107, cheio < 28 ? 28 : cheio, 28, 14, C->bom, 32);
  if (n < 9) snprintf(t, sizeof t, falta == 1 ? "Falta %d ponto para virar %s" : "Faltam %d pontos para virar %s", falta, GURI[n + 1].nome); else snprintf(t, sizeof t, "O Guri chegou na última fase!");
  d_caixa(x, Y0 + 146, w, 36, t, C->tinta, F24, 1, 1);
  d_icone("oi", COLORIDO, x + 24, Y0 + 230, 48, 0);
  snprintf(t, sizeof t, "%d %s", A.falas, A.falas == 1 ? "frase" : "frases");
  d_caixa(x + 60, Y0 + 206, 190, 48, t, C->tinta, F28, 1, 1);
  d_icone("minhas", COLORIDO, x + 294, Y0 + 230, 48, 0);
  snprintf(t, sizeof t, "%d %s", A.estrelas, A.estrelas == 1 ? "desafio" : "desafios");
  d_caixa(x + 330, Y0 + 206, 208, 48, t, C->tinta, F28, 1, 1);
  for (int i = 0; i < 10; i++) d_icone(GURI[i].fig, i <= n ? COLORIDO : SILHUETA, 52 + i * 83, 422, 80, C->tipo[NEUTRO].borda); /* as próximas fases aparecem só como sombra */
}
static void d_exibe(void) { /* a frase, bem grande, para quem está ouvindo também ler. O azul é o mesmo do botão Falar. */
  char t[96];
  d_fundo(C->prim);
  if (KIDS) {
    d_icone(GURI[guri_fase()].fig, COLORIDO, 132, 262, 230, 0);
    for (int i = 0; i < 28; i++) d_ret(262 + i, 210 - i / 2, 2, i + 2, 0xffffff);
    d_rret(288, 48, 534, 340, 40, 0xffffff, 32);
    d_caixa(312, 60, 486, 316, S.exibindo, 0x17324d, F60, 4, 0);
  } else {
    d_icone("i-falar", MASCARA, LARG / 2, 70, 64, C->prim_tinta);
    d_caixa(40, 110, 774, 290, S.exibindo, C->prim_tinta, F60, 4, 0);
  }
  if (S.subiu) snprintf(t, sizeof t, "O Guri cresceu! Agora ele é %s.", GURI[guri_fase()].nome);
  d_caixa(40, 408, 774, 50, S.subiu ? t : "Confirme para fechar", C->prim_tinta, S.subiu ? F34 : F24, 1, 0);
}
static void d_varredura(void) { /* contorno do grupo que está na vez */
  if (!A.varredura || V.nivel != 1 || V.g < 0) return;
  int x0 = 9999, y0 = 9999, x1 = 0, y1 = 0, n = 0, o = 0;
  for (int g = 0; g < 16; g++) {
    int tem = 0;
    for (int i = 0; i < nalvos; i++) tem |= alvos[i].grupo == g;
    if (!tem || o++ != V.g) continue;
    for (int i = 0; i < nalvos; i++) if (alvos[i].grupo == g) {
      Alvo *a = &alvos[i]; n++;
      if (a->x < x0) x0 = a->x;
      if (a->y < y0) y0 = a->y;
      if (a->x + a->w > x1) x1 = a->x + a->w;
      if (a->y + a->h > y1) y1 = a->y + a->h;
    }
  }
  if (n < 2) return;
  x0 -= 8; y0 -= 8; x1 += 8; y1 += 8;
  d_rret(x0, y0, x1 - x0, 6, 3, C->anel, 32); d_rret(x0, y1 - 6, x1 - x0, 6, 3, C->anel, 32);
  d_rret(x0, y0, 6, y1 - y0, 3, C->anel, 32); d_rret(x1 - 6, y0, 6, y1 - y0, 3, C->anel, 32);
}
static void d_aviso(void) {
  if (!S.aviso_t) return;
  int w = d_largura(F28, S.aviso, -1) + 64;
  if (w > 820) w = 820;
  d_rret((LARG - w) / 2 - 3, 397, w + 6, 70, 35, C->fundo, 32);
  d_rret((LARG - w) / 2, 400, w, 64, 32, C->sel, 32);
  d_caixa((LARG - w) / 2 + 20, 400, w - 40, 64, S.aviso, C->sel_tinta, F28, 1, 0);
}

static void desenha_tudo(void) {
  if (S.tela == T_AJUSTES && foco() >= I_ABA && foco() < I_ABA + 3) S.aba = foco() - I_ABA; /* a aba abre só de apontar */
  static void (*const T[N_TELAS])(void) = { d_abertura, d_comunicar, d_frases, d_favoritas, d_letras, d_menu, d_ajustes, d_desafio, d_ajuda, d_teste, d_quem, d_guri };
  nalvos = 0;
  d_letra(KIDS);
  d_fundo(C->fundo);
  T[S.tela]();
  d_varredura();
  d_aviso();
  if (S.exibindo[0]) d_exibe();
}
static const Alvo *alvo_de(int id) { for (int i = 0; i < nalvos; i++) if (alvos[i].id == id) return &alvos[i]; return NULL; }
static void desenha(void) {
  desenha_tudo();
  if (nalvos && !alvo_de(foco()) && !(A.varredura && V.nivel == 1)) { /* o que estava escolhido sumiu */
    int id = foco_inicial();
    S.foco[S.tela] = alvo_de(id) ? id : alvos[0].id;
    desenha_tudo();
  }
  S.sujo = 0; S.mudou = 1;
}

/* ---- desafio ---- */
static unsigned acaso = 2463534242u;
static unsigned sorteia(unsigned n) { acaso ^= acaso << 13; acaso ^= acaso >> 17; acaso ^= acaso << 5; return acaso % n; }
static int na_lista(const Lista *l, const char *t) {
  for (int i = 0; i < l->n; i++) if (!strcmp(D.pal[l->ini + i].txt, t)) return 1;
  return 0;
}
/* "Banana" também serve para quem está com fome: palavras parecidas com a resposta não entram como erradas. */
static int parecida(const char *t, const char *resposta) {
  const Lista *l = dados_depois(resposta);
  if (l && strcmp(l->nome, "*") && na_lista(l, t)) return 1;
  for (int i = 0; i < D.ncat; i++) if (na_lista(&D.cat[i], t) && na_lista(&D.cat[i], resposta)) return 1;
  return 0;
}
static void desafio_novo(int qual) {
  if (!D.ndes) return;
  S.des = qual % D.ndes; S.des_ok = S.des_erro = S.des_fim = 0;
  const Desafio *d = &D.des[S.des];
  int n = 0;
  for (; n < d->n; n++) S.des_op[n] = -1 - n;
  for (int volta = 0; n < 6 && volta < 5000; volta++) { /* completa com palavras curtas de outras listas */
    int p = sorteia(D.npal), repete = strlen(D.pal[p].txt) > 9 || strchr(D.pal[p].txt, ' ') || strchr(D.pal[p].txt, '?') || parecida(D.pal[p].txt, d->alvo[d->n - 1]);
    for (int i = 0; i < n && !repete; i++) repete = !strcmp(D.pal[p].txt, S.des_op[i] >= 0 ? D.pal[S.des_op[i]].txt : d->alvo[-1 - S.des_op[i]]);
    if (!repete) S.des_op[n++] = p;
  }
  while (n < 6) S.des_op[n++] = 0;
  for (int i = 5; i > 0; i--) { int j = sorteia(i + 1), t = S.des_op[i]; S.des_op[i] = S.des_op[j]; S.des_op[j] = t; }
  S.foco[T_DESAFIO] = I_ITEM;
  v_fala(d->pergunta);
  suja();
}
static void desafio_toca(int i) {
  const Desafio *d = &D.des[S.des];
  const char *p = S.des_op[i] >= 0 ? D.pal[S.des_op[i]].txt : d->alvo[-1 - S.des_op[i]];
  if (strcmp(p, d->alvo[S.des_ok])) { S.des_erro |= 1 << i; v_fala("tente outra palavra"); avisa("Tente outra palavra"); return; }
  S.des_erro = 0;
  if (++S.des_ok < d->n) { v_fala(p); suja(); return; }
  char c[256] = "";
  for (int k = 0; k < d->n; k++) { if (k) t_junta(c, sizeof c, " "); t_junta(c, sizeof c, d->alvo[k]); }
  t_junta(c, sizeof c, " muito bem");
  S.des_fim = 1; if (A.estrelas < 9999) A.estrelas++;
  if (KIDS) { ganha(25); if (S.subiu) { char a[96]; snprintf(a, sizeof a, "O Guri cresceu! Agora ele é %s.", GURI[guri_fase()].nome); avisa(a); } }
  salva_logo();
  S.foco[T_DESAFIO] = I_OUTRO;
  v_fala(c);
  suja();
}

/* ---- escolher ---- */
static void acentua(void) { /* troca o acento da última letra: a á â ã à */
  static const char *const CICLO[] = { "aáâãà", "eéê", "ií", "oóôõ", "uú", "cç" };
  size_t n = strlen(S.digitado), i = n;
  if (!n) return;
  while (i && (S.digitado[--i] & 0xC0) == 0x80) {}
  const char *p = S.digitado + i;
  int c = t_ler(&p);
  for (int k = 0; k < 6; k++) {
    const char *q = CICLO[k];
    int x;
    while ((x = t_ler(&q))) if (x == t_minuscula(c)) {
      const char *r = *q ? q : CICLO[k], *f = r;
      t_ler(&f);
      char l[4] = "";
      memcpy(l, r, f - r);
      S.digitado[i] = 0;
      t_junta(S.digitado, sizeof S.digitado, l);
      suja();
      return;
    }
  }
  avisa("Esta letra não tem acento");
}
static void escolhe_item(int k) {
  if (k < 0 || k >= nitens) return;
  Item it = itens[k];
  switch (it.tipo) {
    case IT_FALAR: fala_frase(); break;
    case IT_CATEGORIA: S.cat = it.ref; S.pag = S.car = 0; if (A.falar_palavra) v_fala(it.txt); suja(); break;
    case IT_LETRAS: vai(T_LETRAS); S.foco[T_LETRAS] = I_LETRA; return;
    default: poe_palavra(it.txt);
  }
  S.foco[T_COMUNICAR] = foco_inicial();
}
static void guarda_favorita(void) {
  char c[200];
  if (!S.nfrase) { avisa("Monte uma frase em Comunicar primeiro"); return; }
  frase_crua(c, sizeof c);
  for (int i = 0; i < D.nfav; i++) if (!strcmp(D.fav[i], c)) { avisa("Esta frase já está guardada"); return; }
  if (D.nfav == MAX_FAV) { avisa("A lista está cheia: apague uma frase"); return; }
  t_copia(D.fav[D.nfav++], sizeof D.fav[0], c);
  dados_salva_favoritas();
  S.fav_pag = (D.nfav - 1) / FAV_PAG;
  avisa("Frase guardada");
}
/* Abre a versão escolhida. A frase que estava sendo montada na outra fica guardada até voltar. */
static void abre_versao(int qual) {
  int outra = qual != versao || !versao_escolhida;
  memcpy(guardada[versao].frase, S.frase, sizeof S.frase); guardada[versao].nfrase = S.nfrase; guardada[versao].falada = S.falada;
  dados_troca(qual);
  memcpy(S.frase, guardada[versao].frase, sizeof S.frase); S.nfrase = guardada[versao].nfrase; S.falada = guardada[versao].falada;
  S.salvar_em = 0; S.cat = -1; S.pag = S.car = S.fav_pag = S.fr_pag = S.subiu = 0; S.digitado[0] = 0;
  v_escolhe(KIDS && !A.voz_adulta);
  vai(T_COMUNICAR);
  S.foco[T_COMUNICAR] = foco_inicial();
  if (outra) { v_fala(KIDS ? "guri ola" : "versão adulta"); avisa(KIDS ? "Versão infantil" : "Versão adulta"); }
}
static void aciona(int id) {
  int k = id - I_ITEM;
  switch (S.tela) {
    case T_ABERTURA: return;
    case T_COMUNICAR:
      switch (id) {
        case I_FALAR: fala_frase(); return;
        case I_APAGAR: apaga_palavra(); return;
        case I_CENTRO: case I_MAIS: mais_palavras(); return;
        case I_FRASES: vai(T_FRASES); S.fr_pag = 0; S.foco[T_FRASES] = I_ITEM; return;
        case I_MENU: vai(T_MENU); S.foco[T_MENU] = I_ITEM; return;
        default: if (id >= I_ITEM) escolhe_item(k); return;
      }
    case T_FRASES:
      if (id == I_VOLTAR) { vai(T_COMUNICAR); return; }
      if (id == I_ABA + 1) { vai(T_FAVORITAS); S.foco[T_FAVORITAS] = D.nfav ? I_ITEM + S.fav_pag * FAV_PAG : I_SALVAR; return; }
      if (id == I_MAIS) { S.fr_pag = (S.fr_pag + 1) * FR_PAG < D.nfr ? S.fr_pag + 1 : 0; suja(); return; }
      if (k >= 0 && k < D.nfr) { const char *f = A.fem && D.fr[k].fem[0] ? D.fr[k].fem : D.fr[k].fala; conta_fala(f); exibe(f, f); }
      return;
    case T_FAVORITAS:
      if (id == I_VOLTAR) { vai(T_COMUNICAR); return; }
      if (id == I_ABA) { vai(T_FRASES); S.fr_pag = 0; S.foco[T_FRASES] = I_ITEM; return; }
      if (id == I_SALVAR) { guarda_favorita(); return; }
      if (id == I_MODOAPAGAR) { if (D.nfav) S.apagando = !S.apagando; else avisa("Não há frase guardada"); suja(); return; }
      if (id == I_MAIS) { S.fav_pag = (S.fav_pag + 1) * FAV_PAG < D.nfav ? S.fav_pag + 1 : 0; suja(); return; }
      if (k < 0 || k >= D.nfav) return;
      if (S.apagando) {
        memmove(D.fav[k], D.fav[k + 1], (D.nfav - k - 1) * sizeof D.fav[0]);
        D.nfav--; S.apagando = 0;
        if (S.fav_pag * FAV_PAG >= D.nfav && S.fav_pag) S.fav_pag--;
        dados_salva_favoritas();
        S.foco[T_FAVORITAS] = I_MODOAPAGAR;
        avisa("Frase apagada");
      } else { conta_fala(D.fav[k]); exibe(frase_final(D.fav[k]), D.fav[k]); }
      return;
    case T_LETRAS:
      if (id == I_VOLTAR) { vai(T_COMUNICAR); return; }
      if (id >= I_SUG && id < I_SUG + nsug) { t_copia(S.digitado, sizeof S.digitado, sugeridas[id - I_SUG]); v_fala(S.digitado); foca(I_POR); suja(); return; }
      if (id >= I_LETRA && id < I_LETRA + 27) {
        if (strlen(S.digitado) > 36) { avisa("A palavra está muito comprida"); return; }
        char l[4], nome[12];
        const char *p = TECLAS[id - I_LETRA];
        int c = t_minuscula(t_ler(&p));
        if (c < 0x80) { l[0] = c; l[1] = 0; } else { l[0] = 0xC0 | c >> 6; l[1] = 0x80 | (c & 0x3F); l[2] = 0; }
        t_junta(S.digitado, sizeof S.digitado, l);
        snprintf(nome, sizeof nome, "letra %s", l);
        v_fala(nome);
        suja();
        return;
      }
      if (!S.digitado[0]) { avisa("Escolha uma letra primeiro"); return; }
      if (id == I_ACENTO) acentua();
      else if (id == I_OUVIR) v_fala(S.digitado);
      else if (id == I_ESPACO) { if (S.digitado[strlen(S.digitado) - 1] != ' ') t_junta(S.digitado, sizeof S.digitado, " "); suja(); }
      else if (id == I_APLETRA) { size_t i = strlen(S.digitado); while (i && (S.digitado[--i] & 0xC0) == 0x80) {} S.digitado[i] = 0; suja(); }
      else if (id == I_GUARDAR || id == I_POR) {
        char p[TXT];
        t_copia(p, sizeof p, S.digitado);
        while (*p && p[strlen(p) - 1] == ' ') p[strlen(p) - 1] = 0;
        if (id == I_POR) { S.digitado[0] = 0; poe_palavra(p); vai(T_COMUNICAR); S.foco[T_COMUNICAR] = foco_inicial(); return; }
        for (int i = 0; i < D.nminhas; i++) if (!strcmp(D.minhas[i], p)) { avisa("Esta palavra já está guardada"); return; }
        if (D.nminhas == MAX_MINHAS) { avisa("A lista de palavras está cheia"); return; }
        t_copia(D.minhas[D.nminhas++], TXT, p);
        dados_salva_minhas();
        avisa("Guardada em Categorias, Minhas palavras");
      }
      return;
    case T_MENU:
      if (id == I_VOLTAR) { vai(T_COMUNICAR); return; }
      switch (k) {
        case M_ESCREVER: vai(T_LETRAS); S.foco[T_LETRAS] = I_LETRA; break;
        case M_DESAFIO:
          if (KIDS) { vai(T_GURI); S.foco[T_GURI] = I_OUTRO; }
          else if (D.ndes) { vai(T_DESAFIO); desafio_novo(S.des + 1); }
          break;
        case M_LIMPAR:
          if (!S.nfrase) { avisa("A frase já está vazia"); break; }
          S.nfrase = S.falada = 0; S.cat = -1; S.pag = S.car = 0; v_para(); avisa("Frase limpa");
          break;
        case M_AJUSTES: vai(T_AJUSTES); S.aba = 0; S.foco[T_AJUSTES] = I_ABA; break;
        case M_AJUDA: vai(T_AJUDA); S.foco[T_AJUDA] = I_VOLTAR; break;
        case M_TROCAR: vai(T_QUEM); S.foco[T_QUEM] = I_ITEM + !versao; break; /* já aponta para a outra versão */
      }
      return;
    case T_AJUSTES:
      if (id == I_VOLTAR) { vai(T_COMUNICAR); S.foco[T_COMUNICAR] = foco_inicial(); return; }
      if (id >= I_ABA && id < I_ABA + 3) { /* abre a aba e já vai para a primeira opção dela */
        S.aba = id - I_ABA;
        for (int i = N_AJ - 1; i >= 0; i--) if (ajuste_vale(i)) S.foco[T_AJUSTES] = I_ITEM + i;
        suja();
        return;
      }
      if (k >= 0 && k < N_AJ && ajuste_vale(k)) {
        *AJ[k].v = (*AJ[k].v + 1) % AJ[k].n;
        S.pag = S.car = 0;
        if (AJ[k].v == &A.varredura) varre_reinicia();
        if (AJ[k].v == &A.voz_adulta) { v_escolhe(!A.voz_adulta); v_fala("Oi"); }
        salva_logo(); suja();
      }
      return;
    case T_DESAFIO:
      if (id == I_VOLTAR) { v_para(); vai(KIDS ? T_GURI : T_MENU); return; }
      if (id == I_OUTRO) { desafio_novo(S.des + 1); return; }
      if (k >= 0 && k < 6) desafio_toca(k);
      return;
    case T_AJUDA:
      if (id == I_TESTAR) { vai(T_TESTE); teste_quieto = teste_seg = 0; return; }
      vai(T_COMUNICAR);
      return;
    case T_QUEM:
      if (id == I_VOLTAR) vai(T_MENU); else if (k == 0 || k == 1) abre_versao(k);
      return;
    case T_GURI:
      if (id == I_OUTRO && D.ndes) { vai(T_DESAFIO); desafio_novo(S.des + 1); } else vai(T_MENU);
      return;
  }
}

/* ---- joystick ---- */
static void anda(int dir) { /* para o alvo mais perto naquela direção */
  const Alvo *a = alvo_de(foco()), *m = NULL;
  if (!a) { if (nalvos) foca(alvos[0].id); return; }
  if (S.tela == T_COMUNICAR && A.modo == MODO_CARROSSEL && a->id >= I_ITEM) {
    if (dir & (ESQUERDA | DIREITA)) { S.car = (S.car + (dir == DIREITA ? 1 : nitens - 1)) % (nitens ? nitens : 1); foca(I_ITEM + S.car); suja(); return; }
    foca(dir == CIMA ? I_FALAR : I_MAIS);
    return;
  }
  if (S.tela == T_COMUNICAR && em_roda() && dir == ESQUERDA && a->x > 660) { foca(I_CENTRO); return; }
  if (S.tela == T_AJUSTES && dir == ESQUERDA && a->id >= I_ITEM) { foca(I_ABA + S.aba); return; } /* volta para a aba aberta, não para a mais perto */
  int melhor = 1 << 30;
  for (int i = 0; i < nalvos; i++) {
    const Alvo *b = &alvos[i];
    int cx = 2 * (b->x - a->x) + b->w - a->w, cy = 2 * (b->y - a->y) + b->h - a->h; /* dobro da distância entre centros */
    int frente = dir == DIREITA ? cx : dir == ESQUERDA ? -cx : dir == BAIXO ? cy : -cy, lado = dir & (ESQUERDA | DIREITA) ? cy : cx;
    int vao = dir & (ESQUERDA | DIREITA) ? a->h + b->h : a->w + b->w, fora;
    if (b == a || frente <= 8) continue;
    if (lado < 0) lado = -lado;
    fora = lado - vao; /* >0: não estão nem em parte alinhados */
    int p = frente + lado / 4 + (fora > 0 ? fora * 6 : 0);
    if (dir & (ESQUERDA | DIREITA) && fora > 0) p += 4000; /* para os lados, prefere ficar na mesma linha */
    if (p < melhor) { melhor = p; m = b; }
  }
  if (m) foca(m->id);
}

static int setor(unsigned d) { /* direção -> posição na roda, ou -1 */
  int x = (d & DIREITA ? 1 : 0) - (d & ESQUERDA ? 1 : 0), y = (d & BAIXO ? 1 : 0) - (d & CIMA ? 1 : 0);
  for (int i = 0; i < 8; i++) if (RX[i] == x && RY[i] == y) return i;
  return -1;
}
static struct { unsigned trava, cand, primeira; int t, solto, seg; } J;
static void joystick(unsigned d) {
  if (!d) { if (++J.solto >= 3) { J.trava = J.cand = J.primeira = 0; J.t = J.seg = 0; } return; }
  J.solto = 0;
  if (!J.primeira) J.primeira = d;
  if (d != J.cand) { J.cand = d; J.t = 0; }
  J.t++;
  int f = foco();
  if (S.tela == T_COMUNICAR && em_roda() && (f == I_CENTRO || f >= I_ITEM)) {
    unsigned q = d;
    if (A.modo == MODO_RODA4 && setor(q) > 3) q = setor(J.primeira) <= 3 ? J.primeira : q & (ESQUERDA | DIREITA);
    /* Ao soltar uma diagonal, um lado costuma soltar antes do outro: exige mais tempo para não trocar a escolha. */
    int espera = J.trava && (J.trava & q) == q && J.trava != q ? 14 : 4;
    if (J.t < espera || q == J.trava) return;
    int s = setor(q), p = por_pagina(), atual = f - I_ITEM - S.pag * p;
    if (s < 0) return;
    if (!J.trava && s == atual) { /* apontou de novo para onde já estava: sai da roda */
      if (q == DIREITA) foca(S.nfrase ? I_FALAR : I_FRASES);
    } else if (S.pag * p + s < nitens) foca(I_ITEM + S.pag * p + s);
    else if (q == DIREITA && !J.trava) foca(S.nfrase ? I_FALAR : I_FRASES);
    J.trava = q;
    return;
  }
  unsigned um = setor(d) <= 3 ? d : setor(J.primeira) <= 3 ? J.primeira : d & (ESQUERDA | DIREITA);
  if (!J.trava) {
    if (J.t < 3) return;
    anda(um); J.trava = um; J.seg = 0;
  } else if (!(d & J.trava)) { if (J.t >= 6) { J.primeira = d; anda(setor(d) <= 3 ? d : d & (ESQUERDA | DIREITA)); J.trava = d; J.seg = 0; } }
  else if (A.segurar && ++J.seg >= 45 && (J.seg - 45) % 24 == 0) anda(setor(J.trava) <= 3 ? J.trava : J.trava & (ESQUERDA | DIREITA));
}

/* ---- varredura: o aparelho anda sozinho e a pessoa só confirma ---- */
static int grupo_da_vez(int ordem, int *qtd) { /* número do grupo na posição "ordem"; em qtd, quantos alvos ele tem */
  for (int g = 0, o = 0; g < 16; g++) {
    int n = 0;
    for (int i = 0; i < nalvos; i++) n += alvos[i].grupo == g;
    if (n && o++ == ordem) { *qtd = n; return g; }
  }
  *qtd = 0;
  return -1;
}
/* O k-ésimo alvo do grupo, sempre na mesma ordem (a de desenho muda com a escolha). O centro da roda fica por último. */
static int ordem(int id) { return id == I_CENTRO ? 9999 : id; }
static int alvo_do_grupo(int g, int k) {
  for (int antes = -1;; k--) {
    int m = -1;
    for (int i = 0; i < nalvos; i++) if (alvos[i].grupo == g && ordem(alvos[i].id) > antes && (m < 0 || ordem(alvos[i].id) < ordem(m))) m = alvos[i].id;
    if (m < 0 || !k) return m;
    antes = ordem(m);
  }
}
static int tempo_varredura(void) { static const int T[5] = { 0, 210, 150, 90, 54 }; return T[A.varredura]; }
static void varre_passo(void) {
  int n, g;
  if (V.nivel == 1) {
    if ((g = grupo_da_vez(++V.g, &n)) < 0) g = grupo_da_vez(V.g = 0, &n);
    S.foco[S.tela] = n == 1 ? alvo_do_grupo(g, 0) : -1;
  } else {
    g = grupo_da_vez(V.g, &n);
    if (++V.i >= n) { V.i = 0; V.voltas++; }
    if (V.voltas >= 2) { V.nivel = 1; V.g--; V.voltas = 0; varre_passo(); return; } /* ninguém escolheu: volta aos grupos */
    S.foco[S.tela] = alvo_do_grupo(g, V.i);
  }
  suja();
}
static void varre_confirma(void) {
  int n, g = grupo_da_vez(V.g, &n);
  if (g < 0) return;
  if (V.nivel == 1 && n > 1) { V.nivel = 2; V.i = -1; V.voltas = 0; V.t = 0; varre_passo(); return; }
  int id = foco();
  aciona(id);
  varre_reinicia();
}

/* ---- um quadro ---- */
void telas_inicia(void) {
  memset(&S, 0, sizeof S);
  memset(&J, 0, sizeof J);
  S.cat = -1;
  for (int i = 0; i < N_TELAS; i++) S.foco[i] = I_ITEM;
  S.foco[T_COMUNICAR] = em_roda() ? I_CENTRO : I_ITEM;
  memset(guardada, 0, sizeof guardada);
  v_escolhe(KIDS && !A.voz_adulta);
  vai(T_ABERTURA);
  if (KIDS) v_fala("guri ola");
}
int telas_mudou(void) { int m = S.mudou; S.mudou = 0; return m; }

void telas_quadro(unsigned d, unsigned b) {
  static const unsigned CONFIRMA[3] = { B_A | B_B | B_X | B_Y | B_START, B_A, B_A | B_B | B_X | B_Y | B_START | B_L | B_R };
  static int solto = 99, pausa;
  static const int PAUSA[4] = { 0, 18, 36, 60 };
  S.t++; S.relogio++;
  acaso += d * 7 + b * 13 + 1; if (!acaso) acaso = 1;
  if (S.salvar_em && !--S.salvar_em) dados_salva_ajustes();
  if (S.aviso_t && !--S.aviso_t) suja();

  if (S.tela == T_TESTE) {
    if (d != teste_dir || b != teste_bot) { teste_dir = d; teste_bot = b; suja(); }
    teste_seg = b ? teste_seg + 1 : 0;
    teste_quieto = d || b ? 0 : teste_quieto + 1;
    if (teste_seg > 3 * QPS || teste_quieto > 15 * QPS) { vai(T_AJUDA); solto = 0; }
    if (S.sujo) desenha();
    return;
  }

  int aperta = (b & CONFIRMA[A.botao]) != 0 && !(b & B_SELECT), agora = aperta && solto >= 3 && !pausa;
  solto = aperta ? 0 : solto + 1;
  if (pausa) pausa--;
  if (agora) pausa = PAUSA[A.pausa];

  if (S.exibindo[0]) {
    int fim;
    S.exibe_t++;
    if (v_falando()) { S.exibe_viu_voz = 1; fim = 0; S.exibe_t = 0; }
    else fim = S.exibe_t > (S.exibe_viu_voz ? 90 : 240); /* sem gravação, a frase fica 4 s na tela */
    if (agora || fim) {
      if (agora) v_para();
      S.exibindo[0] = 0;
      if (S.tela == T_COMUNICAR) S.foco[T_COMUNICAR] = foco_inicial();
      varre_reinicia();
      suja();
    }
    joystick(0);
  } else if (S.tela == T_ABERTURA) {
    if (agora || (S.t > 150 && !v_falando()) || S.t > 600) {
      if (agora) v_para();
      if (versao_escolhida) vai(T_COMUNICAR); else { vai(T_QUEM); S.foco[T_QUEM] = I_ITEM; }
    }
  } else {
    if (A.varredura) {
      if (agora) varre_confirma();
      else if (++V.t >= (V.g < 0 ? 30 : tempo_varredura())) { V.t = 0; varre_passo(); }
    } else {
      if (d & (CIMA | BAIXO | ESQUERDA | DIREITA) || J.trava || J.primeira) joystick(d);
      if (agora) { if (S.sujo) desenha(); aciona(foco()); }
    }
  }
  if (S.sujo) desenha();
  if (!S.exibindo[0] && S.tela != T_ABERTURA && foco() != ultimo_foco_lido) { /* ler ao passar */
    const Alvo *a = alvo_de(foco());
    if (A.ler && a && ultimo_foco_lido != -1 && !v_falando()) v_fala(a->nome);
    else if (A.ler && a && ultimo_foco_lido != -1 && d) v_fala(a->nome);
    ultimo_foco_lido = foco();
  }
}

const char *telas_estado(void) {
  static char r[760];
  char c[256];
  const Alvo *a = alvo_de(foco());
  frase_crua(c, sizeof c);
  snprintf(r, sizeof r, "{\"tela\":\"%s\",\"foco\":%d,\"nome\":\"%s\",\"frase\":\"%s\",\"falada\":%d,\"cat\":%d,\"pag\":%d,\"itens\":%d,\"exibindo\":\"%s\",\"aviso\":\"%s\",\"digitado\":\"%s\",\"falando\":%d,\"alvos\":%d,\"modo\":%d,\"nivel\":%d,\"grupo\":%d,\"versao\":%d,\"fase\":%d,\"xp\":%d}",
    NOMES[S.tela], foco(), a ? a->nome : "", c, S.falada, S.cat, S.pag, nitens, S.exibindo, S.aviso_t ? S.aviso : "", S.digitado, v_falando(), nalvos, A.modo, V.nivel, V.g, versao, guri_fase(), A.xp);
  return r;
}
