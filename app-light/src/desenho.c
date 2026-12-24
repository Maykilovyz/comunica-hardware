/* Desenho em RGB565, só com números inteiros. */
#include <stdlib.h>
#include <string.h>
#include "comunica.h"

uint16_t tela[ALT * LARG];

typedef struct { uint32_t px, alt, n, pos; } Fonte;
typedef struct { uint16_t c; int16_t x, y; uint16_t w, h, avanco; uint32_t pos; } Letra;
typedef struct { char nome[16]; uint16_t jeito, w, h, tipo; uint32_t pos; } Figura; /* jeito: 0 colorida, 1 máscara, 2 fundo RGB565 */
static const uint8_t *corpo;
static Fonte todas[2 * N_FONTES], *fontes = todas; /* as do adulto e, depois, as do infantil */
static const Figura *figuras;
static int nfiguras;

int d_inicia(const uint8_t *r, size_t tam) {
  uint32_t cab[4];
  if (tam < 16) return 0;
  memcpy(cab, r, 16);
  if (memcmp(r, "CMR2", 4) || cab[1] != 2 * N_FONTES || cab[3] > tam) return 0;
  memcpy(todas, r + 16, sizeof todas);
  figuras = (const Figura *)(const void *)(r + 16 + sizeof todas);
  nfiguras = cab[2];
  corpo = r + cab[3];
  return 1;
}

void d_letra(int infantil) { fontes = todas + (infantil ? N_FONTES : 0); }

static uint16_t c565(uint32_t c) { return (c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x1F); }

static inline void mistura(uint16_t *p, uint32_t novo, int a) { /* a: 0 a 32 */
  uint32_t v = *p;
  v = (v | v << 16) & 0x07E0F81F;
  v = (v + ((novo - v) * a >> 5)) & 0x07E0F81F;
  *p = v | v >> 16;
}
static inline uint32_t abre(uint16_t c) { return (c | (uint32_t)c << 16) & 0x07E0F81F; }

void d_ret(int x, int y, int w, int h, uint32_t cor) {
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > LARG) w = LARG - x;
  if (y + h > ALT) h = ALT - y;
  uint16_t c = c565(cor);
  for (int j = 0; j < h; j++) {
    uint16_t *p = tela + (y + j) * LARG + x;
    for (int i = 0; i < w; i++) p[i] = c;
  }
}

/* Cobertura (0 a 32) dos pontos de um canto arredondado, guardada por raio. */
#define RMAX 64
static const uint8_t *canto(int r) {
  static uint8_t *tab[RMAX + 1];
  if (tab[r]) return tab[r];
  uint8_t *t = malloc(r * r);
  if (!t) return NULL;
  for (int j = 0; j < r; j++)
    for (int i = 0; i < r; i++) {
      int dentro = 0;
      for (int k = 0; k < 16; k++) { /* 16 amostras por ponto, em oitavos */
        int dx = 8 * r - (8 * i + 1 + 2 * (k & 3)), dy = 8 * r - (8 * j + 1 + 2 * (k >> 2));
        dentro += dx * dx + dy * dy <= 64 * r * r;
      }
      t[j * r + i] = dentro * 2;
    }
  return tab[r] = t;
}

static inline void ponto(int x, int y, uint32_t novo, int a) {
  if (a && (unsigned)x < LARG && (unsigned)y < ALT) mistura(tela + y * LARG + x, novo, a);
}

void d_rret(int x, int y, int w, int h, int r, uint32_t cor, int alfa) {
  if (w <= 0 || h <= 0) return;
  if (r > w / 2) r = w / 2;
  if (r > h / 2) r = h / 2;
  if (r > RMAX) r = RMAX;
  const uint8_t *t = r > 0 ? canto(r) : NULL;
  if (!t) r = 0;
  uint32_t novo = abre(c565(cor));
  for (int j = 0; j < h; j++) {
    int lj = j < r ? j : j >= h - r ? h - 1 - j : -1, borda = lj >= 0 ? r : 0;
    if (borda)
      for (int i = 0; i < r; i++) {
        int a = t[lj * r + i] * alfa >> 5;
        ponto(x + i, y + j, novo, a);
        ponto(x + w - 1 - i, y + j, novo, a);
      }
    if (alfa >= 32) { d_ret(x + borda, y + j, w - 2 * borda, 1, cor); continue; }
    for (int i = borda; i < w - borda; i++) ponto(x + i, y + j, novo, alfa);
  }
}

void d_fundo(uint32_t cor) { d_ret(0, 0, LARG, ALT, cor); }

void d_cena(int x, int y, int w, int h, int r, uint32_t cor, int veu) {
  const uint16_t *c = NULL;
  for (int i = 0; i < nfiguras; i++) if (figuras[i].jeito == 2) c = (const uint16_t *)(const void *)(corpo + figuras[i].pos);
  if (!c) { d_rret(x, y, w, h, r, cor, 32); return; }
  const uint8_t *t = r > 0 ? canto(r) : NULL;
  uint32_t novo = abre(c565(cor));
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      int li = i < r ? i : i >= w - r ? w - 1 - i : r, lj = j < r ? j : j >= h - r ? h - 1 - j : r;
      int a = t && li < r && lj < r ? t[lj * r + li] : 32;
      if (!a || (unsigned)(x + i) >= LARG || (unsigned)(y + j) >= ALT) continue;
      uint16_t p = c[(y + j) * LARG + x + i];
      mistura(&p, novo, veu);
      ponto(x + i, y + j, abre(p), a);
    }
}

static const Letra *acha(int f, int c) {
  const Letra *l = (const Letra *)(const void *)(corpo + fontes[f].pos);
  int a = 0, b = fontes[f].n - 1;
  while (a <= b) {
    int m = (a + b) / 2;
    if (l[m].c == c) return l + m;
    if (l[m].c < c) a = m + 1; else b = m - 1;
  }
  return c == '?' ? NULL : acha(f, '?');
}

int d_altura(int f) { return fontes[f].alt; }

int d_largura(int f, const char *s, int n) {
  const char *fim = n < 0 ? NULL : s + n;
  int w = 0, c;
  while ((!fim || s < fim) && (c = t_ler(&s))) { const Letra *l = acha(f, c); if (l) w += l->avanco; }
  return (w + 63) >> 6;
}

void d_texto(int f, int x, int y, const char *s, int n, uint32_t cor) {
  const char *fim = n < 0 ? NULL : s + n;
  uint32_t novo = abre(c565(cor));
  int cx = x * 64 + 32, c;
  while ((!fim || s < fim) && (c = t_ler(&s))) {
    const Letra *l = acha(f, c);
    if (!l) continue;
    const uint8_t *m = corpo + l->pos;
    int px = (cx >> 6) + l->x, py = y + l->y;
    for (int j = 0; j < l->h; j++)
      for (int i = 0; i < l->w; i++) { int a = *m++; if (a) ponto(px + i, py + j, novo, (a + 4) >> 3); }
    cx += l->avanco;
  }
}

/* Quebra o texto em linhas de até w. Devolve quantas linhas deu, ou 0 se alguma palavra não cabe. */
static int quebra(int f, const char *s, int w, int max, const char **ini, int *tam) {
  int n = 0;
  while (*s) {
    while (*s == ' ') s++;
    if (!*s) break;
    if (n == max) return max + 1;
    const char *p = s, *ultimo = NULL;
    for (;;) {
      const char *q = p;
      while (*q && *q != ' ') q++;
      if (d_largura(f, s, q - s) > w) break;
      ultimo = q;
      p = q;
      while (*p == ' ') p++;
      if (!*p) break;
    }
    if (!ultimo) return 0;
    ini[n] = s; tam[n++] = ultimo - s;
    s = ultimo;
  }
  return n;
}

int d_cabe(int w, int h, const char *s, int fmax, int linhas) {
  const char *ini[8];
  int tam[8], f = fmax;
  if (linhas > 8) linhas = 8;
  for (; f >= 0; f--) {
    int n = quebra(f, s, w, linhas, ini, tam);
    if (n >= 1 && n <= linhas && n * d_altura(f) <= h + d_altura(f) / 4) break;
  }
  return f;
}

int d_caixa(int x, int y, int w, int h, const char *s, uint32_t cor, int fmax, int linhas, int esq) {
  const char *ini[8];
  int tam[8], n = 0, f = d_cabe(w, h, s, fmax, linhas);
  char curto[160];
  if (linhas > 8) linhas = 8;
  if (f >= 0) n = quebra(f, s, w, linhas, ini, tam);
  else { /* nem na menor letra: corta com reticências */
#ifdef TESTE
    registra("CORTADO: %s (%dx%d)", s, w, h);
#endif
    f = 0; n = 1;
    t_copia(curto, sizeof curto - 4, s);
    size_t k = strlen(curto);
    while (k && d_largura(f, curto, -1) + d_largura(f, "…", -1) > w) {
      do k--; while (k && (curto[k] & 0xC0) == 0x80);
      curto[k] = 0;
    }
    t_junta(curto, sizeof curto, "…");
    ini[0] = curto; tam[0] = strlen(curto);
  }
  int a = d_altura(f), ty = y + (h - n * a) / 2;
  for (int i = 0; i < n; i++, ty += a)
    d_texto(f, esq ? x : x + (w - d_largura(f, ini[i], tam[i])) / 2, ty, ini[i], tam[i], cor);
  return f;
}

int d_tipo(const char *nome) {
  for (int i = 0; i < nfiguras; i++) if (figuras[i].jeito == 1 && !strncmp(figuras[i].nome, nome, 16)) return figuras[i].tipo;
  return -1;
}

/* Diminui uma figura pela média dos pontos (c = 1 máscara, 4 colorida com transparência). */
static void diminui(const uint8_t *o, int ow, int oh, int c, uint8_t *d, int w, int h) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++, d += c) {
      int x0 = i * ow * 16 / w, x1 = (i + 1) * ow * 16 / w, y0 = j * oh * 16 / h, y1 = (j + 1) * oh * 16 / h; /* em 16 avos de ponto */
      uint32_t s[4] = { 0 }, peso = 0;
      for (int y = y0 >> 4; y << 4 < y1; y++)
        for (int x = x0 >> 4; x << 4 < x1; x++) {
          int px = (x1 < (x + 1) * 16 ? x1 : (x + 1) * 16) - (x0 > x * 16 ? x0 : x * 16), py = (y1 < (y + 1) * 16 ? y1 : (y + 1) * 16) - (y0 > y * 16 ? y0 : y * 16);
          const uint8_t *p = o + (y * ow + x) * c;
          uint32_t q = px * py, a = c == 1 ? p[0] : p[3];
          peso += q; s[3] += a * q;
          if (c == 4) for (int k = 0; k < 3; k++) s[k] += p[k] * (a * q >> 4);
        }
      if (c == 1) { *d = s[3] / peso; continue; }
      for (int k = 0; k < 3; k++) d[k] = s[3] >> 4 ? s[k] / (s[3] >> 4) > 255 ? 255 : s[k] / (s[3] >> 4) : 0;
      d[3] = s[3] / peso;
    }
}

/* Os pontos da figura no tamanho pedido. As últimas usadas ficam guardadas, para o joystick responder na hora. */
static const uint8_t *no_tamanho(const Figura *f, int w, int h) {
  static struct { const Figura *f; int w; uint8_t *px; } g[96];
  static int vez;
  if (w == f->w) return corpo + f->pos;
  for (int i = 0; i < 96; i++) if (g[i].f == f && g[i].w == w) return g[i].px;
  int c = f->jeito ? 1 : 4;
  uint8_t *px = malloc(w * h * c);
  if (!px) return NULL;
  diminui(corpo + f->pos, f->w, f->h, c, px, w, h);
  free(g[vez].px);
  g[vez].f = f; g[vez].w = w; g[vez].px = px;
  vez = (vez + 1) % 96;
  return px;
}

void d_icone(const char *nome, int jeito, int cx, int cy, int tam, uint32_t cor) { /* tam: a largura */
  const Figura *m = NULL;
  for (int i = 0; i < nfiguras && !m; i++) if (figuras[i].jeito == (jeito == MASCARA) && !strncmp(figuras[i].nome, nome, 16)) m = figuras + i;
  if (!m) return;
  int w = tam < m->w ? tam : m->w, h = m->h * w / m->w;
  const uint8_t *p = no_tamanho(m, w, h);
  if (!p) return;
  int x0 = cx - w / 2, y0 = cy - h / 2;
  uint32_t novo = abre(c565(cor));
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      if (jeito == MASCARA) { ponto(x0 + i, y0 + j, novo, (*p++ + 4) >> 3); continue; }
      if (p[3]) ponto(x0 + i, y0 + j, jeito == SILHUETA ? novo : abre(c565(p[0] << 16 | p[1] << 8 | p[2])), (p[3] + 4) >> 3);
      p += 4;
    }
}
