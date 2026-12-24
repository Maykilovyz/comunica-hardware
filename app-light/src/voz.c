/* Voz: toca falas gravadas antes no computador (vozes.idx + vozes.dat e vozes-infantil.idx + .dat).
 * Uma frase usa a maior gravação que existir ("eu quero água" inteira); o que faltar é
 * completado com gravações menores e, em último caso, soletrado. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "comunica.h"

typedef struct { uint32_t h1, h2, pos, amostras, texto; } Fala; /* h1:h2 = chave */
/* Duas vozes: a adulta tem tudo; a infantil tem as frases da versão infantil. O que faltar em uma sai na outra. */
static struct { Fala *falas; uint32_t n; char *escritos; uint32_t tam_escritos; FILE *dat; } B[2]; /* escritos: frases por extenso, separadas por zero */
static int preferida;
typedef struct { const Fala *f; int b; } Achada;
static char *dic;               /* dicionário: uma palavra por linha, da mais usada para a menos */
static const char **pal_dic;
static int ndic;

#define MAX_FILA 64
static Achada fila[MAX_FILA];
static int fila_ini, fila_n;
static uint8_t *som;            /* gravação que está tocando (ADPCM de 4 bits, 22050 Hz) */
static uint32_t som_n, som_i;
static int pausa;               /* silêncio entre gravações, em amostras */
static int pred, passo_i, ultimo, atual;
static int meio;

static const int16_t PASSOS[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66,
  73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
  876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894,
  6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
static const int8_t AJUSTE[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static void resumo(const char *s, uint32_t *h1, uint32_t *h2) { /* FNV-1a de 32 bits, duas sementes */
  uint32_t a = 2166136261u, b = 3735928559u;
  for (; *s; s++) { a = (a ^ (uint8_t)*s) * 16777619u; b = (b ^ (uint8_t)*s) * 16777619u; }
  *h1 = a; *h2 = b;
}

static char *le_tudo(const char *pasta, const char *nome, long *tam) {
  char c[320];
  snprintf(c, sizeof c, "%s/%s", pasta, nome);
  FILE *f = fopen(c, "rb");
  char *b = NULL;
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); *tam = ftell(f); rewind(f);
  if (*tam > 0 && (b = malloc(*tam + 1))) {
    if (fread(b, 1, *tam, f) != (size_t)*tam) { free(b); b = NULL; } else b[*tam] = 0;
  }
  fclose(f);
  return b;
}

static int abre_banco(int k, const char *pasta, const char *idx, const char *som_) {
  long tam = 0;
  char c[320];
  char *b = le_tudo(pasta, idx, &tam);
  uint32_t cab[3];
  snprintf(c, sizeof c, "%s/%s", pasta, som_);
  if (b && tam >= 16 && !memcmp(b, "CMV1", 4)) {
    memcpy(cab, b + 4, 12);
    if (16 + (uint64_t)cab[0] * sizeof(Fala) + cab[1] <= (uint64_t)tam && (B[k].dat = fopen(c, "rb"))) {
      B[k].n = cab[0]; B[k].tam_escritos = cab[1];
      B[k].falas = (Fala *)(void *)(b + 16);
      B[k].escritos = b + 16 + B[k].n * sizeof(Fala);
    }
  }
  if (!B[k].n) free(b);
  return B[k].n;
}

int v_inicia(const char *pasta) {
  long tam = 0;
  int n = abre_banco(0, pasta, "vozes.idx", "vozes.dat") + abre_banco(1, pasta, "vozes-infantil.idx", "vozes-infantil.dat");
  if ((dic = le_tudo(pasta, "dicionario.txt", &tam))) {
    int linhas = 0;
    for (char *p = dic; *p; p++) linhas += *p == '\n';
    if ((pal_dic = malloc((linhas + 1) * sizeof *pal_dic)))
      for (char *p = strtok(dic, "\r\n"); p; p = strtok(NULL, "\r\n")) if (ndic <= linhas) pal_dic[ndic++] = p;
  }
  return n;
}
void v_escolhe(int infantil) { preferida = infantil; }

static Achada busca(const char *chave) {
  uint32_t h1, h2;
  resumo(chave, &h1, &h2);
  for (int v = 0; v < 2; v++) {
    int k = v ^ preferida, a = 0, b = (int)B[k].n - 1;
    while (a <= b) {
      int m = (a + b) / 2;
      const Fala *f = B[k].falas + m;
      if (f->h1 == h1 && f->h2 == h2) return (Achada){ f, k };
      if (f->h1 < h1 || (f->h1 == h1 && f->h2 < h2)) a = m + 1; else b = m - 1;
    }
  }
  return (Achada){ NULL, 0 };
}

int v_existe(const char *t) { char k[256]; t_chave(k, sizeof k, t); return busca(k).f != NULL; }

const char *v_escrita(const char *t) {
  char k[256];
  t_chave(k, sizeof k, t);
  Achada a = busca(k);
  return a.f && a.f->texto && a.f->texto < B[a.b].tam_escritos ? B[a.b].escritos + a.f->texto : NULL;
}

/* Campainha de duas notas, feita na hora (não ocupa lugar no cartão). Cada nota é um oscilador de contas inteiras. */
static struct { int resta, a, b, vol, coef; } sino;
static void nota(int coef, int seno) { sino.a = 0; sino.b = -seno; sino.coef = coef; sino.vol = 32767; }
static int sino_amostra(void) {
  if (sino.resta == 25000) nota(32192, 3060);  /* 659 Hz: 2cos e sen em 1/16384 */
  if (sino.resta == 16500) nota(32404, 2434);  /* 523 Hz */
  int y = (int)((int64_t)sino.coef * sino.a >> 14) - sino.b;
  sino.b = sino.a; sino.a = y;
  if (!(sino.resta & 15)) sino.vol -= sino.vol >> 8;
  sino.resta--;
  return (int)((int64_t)y * sino.vol >> 15) * 3 / 2;
}

void v_para(void) { fila_n = 0; som_n = som_i = 0; pausa = 0; sino.resta = 0; }

static void enfileira(Achada a) {
  if (a.f && fila_n < MAX_FILA) fila[(fila_ini + fila_n++) % MAX_FILA] = a;
}

static void soletra(const char *p) {
  int c;
  while ((c = t_ler(&p))) {
    char l[20], *d = l + 6;
    memcpy(l, "letra ", 6);
    if (c != 0xE7) c = t_base(c);
    if (c < 0x80) *d++ = c; else { *d++ = 0xC0 | c >> 6; *d++ = 0x80 | (c & 0x3F); }
    *d = 0;
    enfileira(busca(l));
  }
}

void v_fala(const char *texto) {
  char k[256], *p = k;
  v_para();
  t_chave(k, sizeof k, texto);
  while (*p) {
    char *fim = p + strlen(p);
    Achada a;
    for (;;) { /* a maior sequência de palavras que foi gravada */
      char g = *fim;
      *fim = 0;
      a = busca(p);
      *fim = g;
      if (a.f) break;
      char *q = fim;
      while (q > p && *--q != ' ') {}
      if (q == p) break;
      fim = q;
    }
    if (a.f) enfileira(a);
    else { /* palavra sem gravação: letra por letra */
      char g;
      for (fim = p; *fim && *fim != ' '; fim++) {}
      g = *fim; *fim = 0; soletra(p); *fim = g;
    }
    p = fim;
    while (*p == ' ') p++;
  }
}

void v_campainha(const char *texto) { v_fala(texto); sino.resta = 25000; }

int v_falando(void) { return fila_n > 0 || som_i < som_n || sino.resta > 0; }

static int proxima(void) { /* próxima amostra em 22050 Hz */
  if (sino.resta > 0) return sino_amostra();
  if (pausa > 0) { pausa--; return 0; }
  if (som_i >= som_n) {
    if (!fila_n) return 0;
    const Fala *f = fila[fila_ini].f;
    FILE *dat = B[fila[fila_ini].b].dat;
    static uint32_t cabe;
    uint32_t bytes = (f->amostras + 1) / 2;
    fila_ini = (fila_ini + 1) % MAX_FILA; fila_n--;
    som_n = som_i = 0; pred = passo_i = 0;
    if (bytes > cabe) { uint8_t *n = realloc(som, bytes); if (!n) return 0; som = n; cabe = bytes; }
    if (fseek(dat, f->pos, SEEK_SET) || fread(som, 1, bytes, dat) != bytes) return 0;
    som_n = f->amostras;
    if (!som_n) return 0;
  }
  int b = som[som_i >> 1], n = som_i & 1 ? b >> 4 : b & 15, passo = PASSOS[passo_i], d = passo >> 3;
  if (n & 4) d += passo;
  if (n & 2) d += passo >> 1;
  if (n & 1) d += passo >> 2;
  pred += n & 8 ? -d : d;
  if (pred > 32767) pred = 32767; else if (pred < -32768) pred = -32768;
  passo_i += AJUSTE[n & 7];
  if (passo_i < 0) passo_i = 0; else if (passo_i > 88) passo_i = 88;
  if (++som_i >= som_n) pausa = 1100; /* 50 ms entre uma gravação e outra */
  return pred;
}

void v_mistura(int16_t *s, int n) { /* dobra 22050 para 44100, com a média no meio */
  while (n-- > 0) {
    int v;
    if (meio) v = (ultimo + atual) / 2;
    else { ultimo = atual; v = ultimo; atual = proxima(); }
    if (!meio) { *s++ = v; *s++ = v; } else { *s++ = v; *s++ = v; }
    meio = !meio;
  }
}

int v_sugere(const char *inicio, const char **saida, int max) {
  int n = 0;
  if (!*inicio) return 0;
  for (int i = 0; i < ndic && n < max; i++) {
    const char *a = inicio, *b = pal_dic[i];
    int c;
    while ((c = t_ler(&a))) if (t_base(c) != t_base(t_ler(&b))) break;
    if (!c && *b) saida[n++] = pal_dic[i];
  }
  return n;
}
