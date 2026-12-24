/* Texto em UTF-8, só com as letras latinas que o português usa. */
#include <string.h>
#include "comunica.h"

int t_ler(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  int c = *p;
  if (!c) return 0;
  if (c < 0x80) { *s += 1; return c; }
  if ((c & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) { *s += 2; return (c & 0x1F) << 6 | (p[1] & 0x3F); }
  if ((c & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
    *s += 3; return (c & 0x0F) << 12 | (p[1] & 0x3F) << 6 | (p[2] & 0x3F);
  }
  *s += 1;
  return '?';
}

int t_minuscula(int c) {
  if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) return c + 32;
  return c;
}

int t_base(int c) {
  static const char base[] = "aaaaaaaceeeeiiiidnooooo/ouuuuypy"; /* 0xE0 a 0xFF */
  c = t_minuscula(c);
  if (c >= 0xE0 && c <= 0xFF) return base[c - 0xE0];
  return c;
}

static int poe(char *d, size_t n, size_t *i, int c) {
  int t = c < 0x80 ? 1 : c < 0x800 ? 2 : 3;
  if (*i + t >= n) return 0;
  if (t == 1) d[(*i)++] = c;
  else if (t == 2) { d[(*i)++] = 0xC0 | c >> 6; d[(*i)++] = 0x80 | (c & 0x3F); }
  else { d[(*i)++] = 0xE0 | c >> 12; d[(*i)++] = 0x80 | (c >> 6 & 0x3F); d[(*i)++] = 0x80 | (c & 0x3F); }
  return 1;
}

void t_chave(char *d, size_t n, const char *s) {
  size_t i = 0;
  int c, espaco = 0;
  while ((c = t_ler(&s))) {
    c = t_minuscula(c);
    int letra = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c >= 0xDF && c <= 0xFF && c != 0xF7) || c == '-';
    if (!letra) { espaco = i > 0; continue; }
    if (espaco && !poe(d, n, &i, ' ')) break;
    espaco = 0;
    if (!poe(d, n, &i, c)) break;
  }
  d[i] = 0;
}

void t_copia(char *d, size_t n, const char *s) {
  size_t i = 0;
  while (*s) {
    const char *p = s;
    t_ler(&p);
    if (i + (p - s) >= n) break;
    while (s < p) d[i++] = *s++;
  }
  d[i] = 0;
}

void t_junta(char *d, size_t n, const char *s) {
  size_t i = strlen(d);
  if (i < n) t_copia(d + i, n - i, s);
}
