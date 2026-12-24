/* Joystick (8 direções, liga/desliga) e varredura: decidem o que está escolhido na tela. */
#include "telas.h"

enum { SEM_TREMOR = 12 };         /* quadros soltos (0,2 s) para dois empurrões iguais valerem como dois */
struct Varre V;
void varre_reinicia(void) { V.nivel = 1; V.g = V.i = -1; V.voltas = 0; V.t = 0; }
/* ---- joystick ---- */
static void anda(int dir) { /* para o alvo mais perto naquela direção */
  const Alvo *a = alvo_de(foco()), *m = NULL;
  if (!a) { if (nalvos) foca(alvos[0].id); return; }
  if (S.tela == T_COMUNICAR && A.modo == MODO_CARROSSEL && a->id >= I_ITEM) {
    if (dir & (ESQUERDA | DIREITA)) { S.car = (S.car + (dir == DIREITA ? 1 : nitens - 1)) % (nitens ? nitens : 1); foca(I_ITEM + S.car); S.sujo |= SUJO_MEIO; return; }
    foca(dir == CIMA ? I_FALAR : I_MAIS);
    return;
  }
  if (S.tela == T_COMUNICAR && em_roda() && ((dir == ESQUERDA && a->x > 660) || (dir == BAIXO && a->id == I_CHAMAR))) { foca(I_CENTRO); return; }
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
static struct { unsigned trava, cand, primeira, visto; int t, solto, seg, calma; } J;
void joystick_inicia(void) { memset(&J, 0, sizeof J); }
int  joystick_ativo(void) { return J.trava || J.primeira; }
void joystick(unsigned d) {
  if (!d) { if (++J.solto >= 3) { J.trava = J.cand = J.primeira = 0; J.t = J.seg = 0; } return; }
  J.solto = 0;
  if (!J.primeira) { J.primeira = d; J.calma = S.relogio - J.visto; } /* quanto tempo ficou solto antes deste empurrão */
  J.visto = S.relogio;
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
    if (!J.trava && s == atual) { /* apontou de novo para onde já estava: sai da roda. Logo em seguida é tremor, não vale. */
      if (J.calma >= SEM_TREMOR && q == DIREITA) foca(tem_frase() ? I_FALAR : I_FRASES);
      if (J.calma >= SEM_TREMOR && q == CIMA) foca(I_CHAMAR);
    } else if (S.pag * p + s < nitens) foca(I_ITEM + S.pag * p + s);
    else if (q == DIREITA && !J.trava) foca(tem_frase() ? I_FALAR : I_FRASES);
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
int tempo_varredura(void) { static const int T[5] = { 0, 210, 150, 90, 54 }; return T[A.varredura]; }
void varre_passo(void) {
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
void varre_confirma(void) {
  int n, g = grupo_da_vez(V.g, &n);
  if (g < 0) return;
  if (V.nivel == 1 && n > 1) { V.nivel = 2; V.i = -1; V.voltas = 0; V.t = 0; varre_passo(); return; }
  int id = foco();
  aciona(id);
  varre_reinicia();
}
