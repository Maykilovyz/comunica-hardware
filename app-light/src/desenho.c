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
/* Atalhos montados na abertura, para não procurar letra e figura a cada desenho. */
#define LETRA_MAX 0x180
static uint8_t onde_letra[2 * N_FONTES][LETRA_MAX];     /* 0: não tem; senão, posição + 1 */
static int16_t mapa_fig[512];                           /* tabela de espalhamento: figura + 1 */
/* Só se desenha dentro do recorte: quando muda só a escolha, o recorte é o cartão que mudou. */
static int rx0, ry0, rx1 = LARG, ry1 = ALT;

static unsigned espalha(const char *s) { unsigned h = 5381; for (int i = 0; i < 16 && s[i]; i++) h = h * 33 ^ (uint8_t)s[i]; return h ^ h >> 9; }
static const Figura *acha_figura(const char *nome, int mascara) { /* cada nome pode ter duas: o símbolo (jeito 1) e a colorida (0) */
  for (unsigned h = espalha(nome); mapa_fig[h & 511]; h++) {
    const Figura *f = figuras + mapa_fig[h & 511] - 1;
    if (f->jeito == mascara && !strncmp(f->nome, nome, 16)) return f;
  }
  return NULL;
}

int d_inicia(const uint8_t *r, size_t tam) {
  uint32_t cab[4];
  if (tam < 16) return 0;
  memcpy(cab, r, 16);
  if (memcmp(r, "CMR2", 4) || cab[1] != 2 * N_FONTES || cab[3] > tam) return 0;
  memcpy(todas, r + 16, sizeof todas);
  figuras = (const Figura *)(const void *)(r + 16 + sizeof todas);
  nfiguras = cab[2];
  corpo = r + cab[3];
  for (int f = 0; f < 2 * N_FONTES; f++) {
    const Letra *l = (const Letra *)(const void *)(corpo + todas[f].pos);
    for (uint32_t i = 0; i < todas[f].n && i < 255; i++) if (l[i].c < LETRA_MAX) onde_letra[f][l[i].c] = i + 1;
  }
  for (int i = 0; i < nfiguras && i < 400; i++) {
    unsigned h = espalha(figuras[i].nome);
    while (mapa_fig[h & 511]) h++;
    mapa_fig[h & 511] = i + 1;
  }
  return 1;
}
void d_recorte(int x, int y, int w, int h) {
  rx0 = x < 0 ? 0 : x; ry0 = y < 0 ? 0 : y;
  rx1 = x + w > LARG ? LARG : x + w; ry1 = y + h > ALT ? ALT : y + h;
}
int d_visivel(int x, int y, int w, int h) { return x < rx1 && y < ry1 && x + w > rx0 && y + h > ry0; }

void d_letra(int infantil) { fontes = todas + (infantil ? N_FONTES : 0); }

static uint16_t c565(uint32_t c) { return (c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x1F); }

static inline void mistura(uint16_t *p, uint32_t novo, int a) { /* a: 0 a 32 */
  uint32_t v = *p;
  v = (v | v << 16) & 0x07E0F81F;
  v = (v + ((novo - v) * a >> 5)) & 0x07E0F81F;
  *p = v | v >> 16;
}
static inline uint32_t abre(uint16_t c) { return (c | (uint32_t)c << 16) & 0x07E0F81F; }

static inline void enche(uint16_t *p, int n, uint16_t c) { /* de dois em dois pontos, oito por volta */
  if (n > 0 && ((uintptr_t)p & 2)) { *p++ = c; n--; }
  uint32_t *q = (uint32_t *)(void *)p, cc = c | (uint32_t)c << 16;
  for (; n >= 8; n -= 8, q += 4) { q[0] = cc; q[1] = cc; q[2] = cc; q[3] = cc; }
  for (; n >= 2; n -= 2) *q++ = cc;
  if (n > 0) *(uint16_t *)(void *)q = c;
}

void d_ret(int x, int y, int w, int h, uint32_t cor) {
  if (x < rx0) { w += x - rx0; x = rx0; }
  if (y < ry0) { h += y - ry0; y = ry0; }
  if (x + w > rx1) w = rx1 - x;
  if (y + h > ry1) h = ry1 - y;
  if (w <= 0 || h <= 0) return;
  uint16_t c = c565(cor), *p = tela + y * LARG + x;
  enche(p, w, c);
  for (int j = 1; j < h; j++) memcpy(p + j * LARG, p, w * 2); /* a primeira linha serve de molde */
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
  if (a && x >= rx0 && x < rx1 && y >= ry0 && y < ry1) mistura(tela + y * LARG + x, novo, a);
}

/* oco > 0: o miolo vai ser coberto por outro cartão; pinta só essa largura de cada lado. */
void d_rret_oco(int x, int y, int w, int h, int r, uint32_t cor, int alfa, int oco) {
  if (w <= 0 || h <= 0 || !d_visivel(x, y, w, h)) return;
  if (r > w / 2) r = w / 2;
  if (r > h / 2) r = h / 2;
  if (r > RMAX) r = RMAX;
  const uint8_t *t = r > 0 ? canto(r) : NULL;
  if (!t) r = 0;
  uint32_t novo = abre(c565(cor));
  for (int j = y < ry0 ? ry0 - y : 0; j < h && y + j < ry1; j++) {
    int lj = j < r ? j : j >= h - r ? h - 1 - j : -1;
    if (lj < 0 && alfa >= 32) { /* linhas do meio: um retângulo só */
      int n = h - r - j;
      if (oco) { d_ret(x, y + j, oco, n, cor); d_ret(x + w - oco, y + j, oco, n, cor); } else d_ret(x, y + j, w, n, cor);
      j += n - 1;
      continue;
    }
    int borda = lj >= 0 ? r : 0;
    for (int i = 0; i < borda; i++) {
      int a = t[lj * r + i] * alfa >> 5;
      ponto(x + i, y + j, novo, a);
      ponto(x + w - 1 - i, y + j, novo, a);
    }
    if (alfa >= 32) { d_ret(x + borda, y + j, w - 2 * borda, 1, cor); continue; }
    for (int i = borda; i < w - borda; i++) ponto(x + i, y + j, novo, alfa);
  }
}
void d_rret(int x, int y, int w, int h, int r, uint32_t cor, int alfa) { d_rret_oco(x, y, w, h, r, cor, alfa, 0); }

void d_fundo(uint32_t cor) { d_ret(0, 0, LARG, ALT, cor); }

void d_cena(int x, int y, int w, int h, int r, uint32_t cor, int veu) {
  const uint16_t *c = NULL;
  for (int i = 0; i < nfiguras; i++) if (figuras[i].jeito == 2) c = (const uint16_t *)(const void *)(corpo + figuras[i].pos);
  if (!c) { d_rret(x, y, w, h, r, cor, 32); return; }
  if (!d_visivel(x, y, w, h)) return;
  const uint8_t *t = r > 0 ? canto(r) : NULL;
  uint32_t novo = abre(c565(cor));
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      int li = i < r ? i : i >= w - r ? w - 1 - i : r, lj = j < r ? j : j >= h - r ? h - 1 - j : r;
      int a = t && li < r && lj < r ? t[lj * r + li] : 32;
      if (!a || x + i < rx0 || x + i >= rx1 || y + j < ry0 || y + j >= ry1) continue;
      uint16_t p = c[(y + j) * LARG + x + i];
      mistura(&p, novo, veu);
      ponto(x + i, y + j, abre(p), a);
    }
}

static const Letra *acha(int f, int c) {
  const uint8_t *onde = onde_letra[fontes - todas + f];
  int i = c < LETRA_MAX ? onde[c] : 0;
  if (!i && c >= LETRA_MAX) { /* reticências e aspas curvas: poucas, no fim da lista */
    const Letra *l = (const Letra *)(const void *)(corpo + fontes[f].pos);
    for (int k = fontes[f].n - 1; k >= 0 && l[k].c >= LETRA_MAX; k--) if (l[k].c == c) return l + k;
  }
  if (!i) i = onde['?'];
  return i ? (const Letra *)(const void *)(corpo + fontes[f].pos) + i - 1 : NULL;
}

int d_altura(int f) { return fontes[f].alt; }

int d_largura(int f, const char *s, int n) {
  const char *fim = n < 0 ? NULL : s + n;
  int w = 0, c;
  while ((!fim || s < fim) && (c = t_ler(&s))) { const Letra *l = acha(f, c); if (l) w += l->avanco; }
  return (w + 63) >> 6;
}

/* Pinta uma máscara (0 a 255) numa cor só, já recortada. */
static void mascara(const uint8_t *m, int w, int h, int x, int y, uint32_t cor) {
  int i0 = x < rx0 ? rx0 - x : 0, i1 = x + w > rx1 ? rx1 - x : w, j0 = y < ry0 ? ry0 - y : 0, j1 = y + h > ry1 ? ry1 - y : h;
  uint16_t c = c565(cor);
  uint32_t novo = abre(c);
  for (int j = j0; j < j1; j++) {
    const uint8_t *o = m + j * w;
    uint16_t *p = tela + (y + j) * LARG + x;
    for (int i = i0; i < i1; i++) { int a = (o[i] + 4) >> 3; if (a >= 32) p[i] = c; else if (a) mistura(p + i, novo, a); }
  }
}

void d_texto(int f, int x, int y, const char *s, int n, uint32_t cor) {
  if (y >= ry1 || y + 2 * d_altura(f) <= ry0) return;
  const char *fim = n < 0 ? NULL : s + n;
  int cx = x * 64 + 32, c;
  while ((!fim || s < fim) && (c = t_ler(&s))) {
    const Letra *l = acha(f, c);
    if (!l) continue;
    mascara(corpo + l->pos, l->w, l->h, (cx >> 6) + l->x, y + l->y, cor);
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

static int procura_tamanho(int w, int h, const char *s, int fmax, int linhas) {
  const char *ini[8];
  int tam[8], f = fmax;
  for (; f >= 0; f--) {
    int n = quebra(f, s, w, linhas, ini, tam);
    if (n >= 1 && n <= linhas && n * d_altura(f) <= h + d_altura(f) / 4) break;
  }
  return f;
}
/* Medir texto é a conta mais repetida do desenho; as últimas 512 respostas ficam guardadas. */
int d_cabe(int w, int h, const char *s, int fmax, int linhas) {
  static struct { uint32_t a, b; int8_t f; } g[512];
  if (linhas > 8) linhas = 8;
  uint32_t a = 2166136261u, b = (uint32_t)w << 16 ^ (uint32_t)h << 4 ^ (uint32_t)fmax << 28 ^ linhas ^ (fontes != todas) << 15;
  for (const char *p = s; *p; p++) { a = (a ^ (uint8_t)*p) * 16777619u; b = b * 31 + (uint8_t)*p; }
  b |= 1; /* zero: vazio */
  unsigned k = (a ^ b ^ b >> 16) & 511;
  if (g[k].b != b || g[k].a != a) { g[k].f = procura_tamanho(w, h, s, fmax, linhas); g[k].a = a; g[k].b = b; }
  return g[k].f;
}

int d_caixa(int x, int y, int w, int h, const char *s, uint32_t cor, int fmax, int linhas, int esq) {
  const char *ini[8];
  int tam[8], n = 0, f = d_cabe(w, h, s, fmax, linhas);
  if (f >= 0 && !d_visivel(x, y - 8, w, h + 16)) return f;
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

int d_tipo(const char *nome) { const Figura *f = acha_figura(nome, 1); return f ? f->tipo : -1; }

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
  const Figura *m = acha_figura(nome, jeito == MASCARA);
  if (!m) return;
  int w = tam < m->w ? tam : m->w, h = m->h * w / m->w, x = cx - w / 2, y = cy - h / 2;
  if (!d_visivel(x, y, w, h)) return;
  const uint8_t *p = no_tamanho(m, w, h);
  if (!p) return;
  if (jeito == MASCARA) { mascara(p, w, h, x, y, cor); return; }
  int i0 = x < rx0 ? rx0 - x : 0, i1 = x + w > rx1 ? rx1 - x : w, j0 = y < ry0 ? ry0 - y : 0, j1 = y + h > ry1 ? ry1 - y : h;
  uint32_t novo = abre(c565(cor));
  for (int j = j0; j < j1; j++) {
    const uint8_t *o = p + (j * w + i0) * 4;
    uint16_t *d = tela + (y + j) * LARG + x + i0;
    for (int i = i0; i < i1; i++, o += 4, d++) {
      int a = (o[3] + 4) >> 3;
      if (!a) continue;
      if (jeito == SILHUETA) { mistura(d, novo, a); continue; }
      uint16_t c = c565(o[0] << 16 | o[1] << 8 | o[2]);
      if (a >= 32) *d = c; else mistura(d, abre(c), a);
    }
  }
}
