/* Peças de desenho usadas por todas as telas: cartão de palavra, botão, cabeçalho e abas.
 * Tudo segue a mesma grade: margem 16, vão 12, linha de cima 72 (telas.h). */
#include "telas.h"

Alvo alvos[MAX_ALVOS];
int nalvos;
const Alvo *alvo_de(int id) { for (int i = 0; i < nalvos; i++) if (alvos[i].id == id) return &alvos[i]; return NULL; }
uint32_t cor_simbolo;  /* cor do símbolo na última placa */
Alvo *alvo(int id, int x, int y, int w, int h, int grupo, const char *nome) {
  Alvo *a = &alvos[nalvos < MAX_ALVOS ? nalvos++ : MAX_ALVOS - 1];
  a->id = id; a->x = x; a->y = y; a->w = w; a->h = h; a->grupo = grupo;
  t_copia(a->nome, sizeof a->nome, nome);
  return a;
}
/* Fundo de qualquer coisa que se escolhe. Adulto: cartão reto. Infantil: bloco de brinquedo, com a borda de baixo mais grossa.
 * O escolhido inverte as cores e ganha um anel. Devolve a cor do texto. */
uint32_t placa(int id, int x, int y, int w, int h, int tipo, int estilo) {
  int raio = KIDS ? 24 : 12, b = KIDS ? 3 : 2, pe = KIDS ? 4 : 0;
  const Cor *c = &C->tipo[tipo < 0 ? NEUTRO : tipo];
  if (h < 66 && raio > h / 3) raio = h / 3;
  if (id == foco() && !S.exibindo[0]) {
    d_rret_oco(x - 7, y - 7, w + 14, h + 14, raio + 7, C->fundo, 32, 3);
    d_rret_oco(x - 5, y - 5, w + 10, h + 10, raio + 5, C->anel, 32, 6);
    d_rret(x, y, w, h, raio, C->sel, 32);
    return cor_simbolo = C->sel_tinta;
  }
  if (estilo == E_PRINCIPAL) { d_rret(x, y, w, h, raio, C->prim, 32); return cor_simbolo = C->prim_tinta; }
  d_rret_oco(x, y, w, h, raio, c->borda, estilo == E_FRACO ? 11 : 32, b + 1);
  d_rret(x + b, y + b, w - 2 * b, h - 2 * b - pe, raio - b, estilo >= E_FRACO ? C->fundo : c->fundo, 32);
  if (estilo >= E_FRACO) return cor_simbolo = C->tinta2;
  cor_simbolo = c->simbolo;
  return C->tinta;
}
/* Figura de uma palavra: símbolo no adulto, desenho colorido no infantil. */
void figura(const char *nome, int cx, int cy, int tam) {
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
/* A pontinha de balão embaixo do cartão: "isto é falado na hora". */
void balao(int id, int x, int y, int w, int h, int tipo) {
  uint32_t c = id == foco() && !S.exibindo[0] ? C->anel : C->tipo[tipo < 0 ? NEUTRO : tipo].borda;
  int px = x + w / 2 - 9, py = y + h + (c == C->anel ? 4 : 0);
  for (int i = 0; i < (c == C->anel ? 4 : 7); i++) d_ret(px + i, py + i, 18 - 2 * i, 1, c);
}
/* Ajusta a medida ao texto. Numa linha só fica a figura grande; se a letra passar a ser menor que F24, usa duas linhas
 * com a figura menor; se nem assim couber, só o texto. Devolve em f a letra usada. */
static Medida mede_texto(int w, int h, const char *txt, int com_fig, int frase, int *f) {
  Medida m = mede(w, h, com_fig);
  if (frase && !com_fig) m.linhas = 3;
  int n = d_cabe(m.tw, m.th, txt, *f, m.linhas);
  if (com_fig && n < F24 && !m.deitado && h >= 100) {
    m.fig = 40; m.ty = 47; m.th = h - 53; m.linhas = 2;
    n = d_cabe(m.tw, m.th, txt, *f, 2);
  }
  if (n < F24) { m = mede(w, h, 0); m.linhas = 3; n = d_cabe(m.tw, m.th, txt, *f, 3); }
  if (n < F20) { m.ty = 4; m.th = h - 8; m.linhas = 4; n = d_cabe(m.tw, m.th, txt, F20, 4); } /* frase comprida da pessoa */
  *f = n < 0 ? 0 : n;
  return m;
}
/* A letra que serve para todos os cartões da tela: ninguém fica maior ou menor que o vizinho. */
int letra_do_grupo(int f, const char *txt, int w, int h, int com_fig) { mede_texto(w, h, txt, com_fig, 0, &f); return f; }
int letra_da_frase(int f, const char *fig, const char *txt, int w, int h, int com_fig) { mede_texto(w, h, txt, com_fig && d_tipo(fig) >= 0, 1, &f); return f; }
static void cartao_de(int id, int x, int y, int w, int h, int grupo, const char *fig, const char *txt, int estilo, int f, int com_fig, int frase) {
  alvo(id, x, y, w, h, grupo, txt);
  if (!d_visivel(x - 8, y - 8, w + 16, h + 16)) return;
  int tipo = d_tipo(fig), sobe = KIDS ? 2 : 0; /* o pé do bloco de brinquedo empurra o conteúdo para cima */
  uint32_t c = placa(id, x, y, w, h, tipo, estilo);
  Medida m = mede_texto(w, h, txt, com_fig && tipo >= 0, frase, &f);
  if (m.fig) figura(fig, m.deitado ? x + 12 + m.fig / 2 : x + w / 2, (m.deitado ? y + h / 2 : m.linhas == 2 ? y + 9 + m.fig / 2 : y + (h - m.fig - m.th) / 3 + m.fig / 2) - sobe, m.fig);
  d_caixa(x + m.tx, y + m.ty - sobe, m.tw, m.th, txt, c, f, m.linhas, m.deitado);
  if (frase) balao(id, x, y, w, h, tipo);
#ifdef TESTE
  if (f < F24 && !frase) registra("PEQUENA: %s (%dx%d)", txt, w, h);
#endif
}
void cartao(int id, int x, int y, int w, int h, int grupo, const char *fig, const char *txt, int estilo, int f, int com_fig) {
  cartao_de(id, x, y, w, h, grupo, fig, txt, estilo, f, com_fig, 0);
}
void cartao_frase(int id, int x, int y, int w, int h, int grupo, const char *fig, const char *txt, int f, int com_fig) {
  cartao_de(id, x, y, w, h, grupo, fig, txt, E_NORMAL, f, com_fig, 1);
}
/* Campainha: no canto de cima, à esquerda. No infantil é o próprio Guri, com um sininho. */
void botao_chamar(int id, int grupo) {
  alvo(id, MARGEM, MARGEM, TOPO, TOPO, grupo, "Chamar alguém");
  if (!d_visivel(MARGEM - 8, MARGEM - 8, TOPO + 16, TOPO + 16)) return;
  uint32_t c = placa(id, MARGEM, MARGEM, TOPO, TOPO, NEUTRO, E_NORMAL);
  if (!KIDS) { d_icone("i-chamar", MASCARA, MARGEM + TOPO / 2, MARGEM + TOPO / 2, 40, c); return; }
  d_icone("guricabeca", COLORIDO, MARGEM + TOPO / 2 - 3, MARGEM + TOPO / 2 - 4, 58, 0);
  d_rret(MARGEM + 41, MARGEM + 37, 30, 30, 15, C->prim, 32);
  d_icone("i-chamar", MASCARA, MARGEM + 56, MARGEM + 52, 22, C->prim_tinta);
}
/* Botão do programa: símbolo em cima e nome embaixo; nas linhas baixas, lado a lado e centralizado. */
void botao(int id, int x, int y, int w, int h, int grupo, const char *ico, const char *txt, int estilo) {
  alvo(id, x, y, w, h, grupo, txt);
  if (!d_visivel(x - 8, y - 8, w + 16, h + 16)) return;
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
void cabecalho(const char *titulo) {
  botao(I_VOLTAR, MARGEM, MARGEM, 154, TOPO, 0, "i-voltar", "Voltar", E_NORMAL);
  if (titulo) d_caixa(194, MARGEM, 360, TOPO, titulo, C->tinta, F34, 1, 1);
}
void abas(int primeira, const char *a, const char *b, int atual) { /* duas abas no cabeçalho */
  for (int i = 0; i < 2; i++) {
    int x = 194 + i * 190;
    alvo(primeira + i, x, MARGEM, 178, TOPO, 0, i ? b : a);
    uint32_t c = placa(primeira + i, x, MARGEM, 178, TOPO, NEUTRO, i == atual ? E_NORMAL : E_ABA);
    d_caixa(x + 8, MARGEM, 162, TOPO - 6, i ? b : a, c, F28, 1, 0);
    if (i == atual) d_rret(x + 49, MARGEM + TOPO - 18, 80, 6, 3, primeira + i == foco() ? c : C->prim, 32);
  }
}
/* Pontinhos que mostram em que página a pessoa está. */
void pontinhos(int cx, int cy, int n, int atual, uint32_t cor) {
  if (n < 2) return;
  if (n > 8) { atual = atual * 8 / n; n = 8; }
  for (int i = 0; i < n; i++) {
    int r = i == atual ? 5 : 3;
    d_rret(cx - (n - 1) * 7 + i * 14 - r, cy - r, 2 * r, 2 * r, r, cor, i == atual ? 32 : 20);
  }
}
void botao_mais(int x, int y, int w, int h, int grupo, int n, int atual) { /* sempre o último cartão da grade */
  botao(I_MAIS, x, y, w, h, grupo, "i-mais", "Mais", E_NORMAL);
  pontinhos(x + w / 2, y + h - (KIDS ? 15 : 11), n, atual, I_MAIS == foco() ? C->sel_tinta : C->tinta2);
}
const char *figura_de(const char *palavra) { /* a figura de uma palavra que já está na frase */
  for (int i = 0; i < D.npal; i++) if (!strcmp(D.pal[i].txt, palavra) || !strcmp(D.pal[i].fem, palavra)) return D.pal[i].fig;
  return "";
}
