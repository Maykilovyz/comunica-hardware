/* Frases rápidas: a segunda página do começo. Vêm da seção [rapidas] do vocabulário e, com o uso, as que a pessoa
 * mais fala tomam o lugar das que ela não usa. Regras, escolhidas comparando simulações (docs/ESTUDO-ESFORCO.md):
 *   - só as frases rápidas mudam; as palavras ficam sempre no mesmo lugar, para a mão decorar o caminho;
 *   - uma frase só entra se foi falada pelo menos 2 vezes a mais que a menos usada da página;
 *   - quem já está na página não troca de posição.
 * Fica tudo em uso.txt, no cartão: apagar o arquivo esquece tudo. */
#include <string.h>
#include "comunica.h"

static int mesma(const char *a, const char *b) {
  char x[256], y[256];
  t_chave(x, sizeof x, a); t_chave(y, sizeof y, b);
  return !strcmp(x, y);
}
static Uso *uso_de(const char *txt) {
  for (int i = 0; i < D.nuso; i++) if (mesma(D.uso[i].txt, txt)) return &D.uso[i];
  return NULL;
}
static Uso *no_lugar(int i) {
  for (int k = 0; k < D.nuso; k++) if (D.uso[k].lugar == i) return &D.uso[k];
  return NULL;
}
static int vezes(const char *txt) { const Uso *u = uso_de(txt); return u ? u->n : 0; }

int rapidas(void) { return D.rap.n < MAX_RAP ? D.rap.n : MAX_RAP; }

const char *rapida(int i, const char **fig) {
  const Uso *u = A.aprende ? no_lugar(i) : NULL;
  const Palavra *p = &D.pal[D.rap.ini + i];
  *fig = u ? u->fig : p->fig;
  return u ? u->txt : pal_txt(p);
}

/* A figura da frase é a do último pedaço que tem figura: "Quero Água" usa a da água. */
void figura_da_frase(const char *txt, char *fig, size_t n) {
  *fig = 0;
  for (int i = 0; i < D.nfr; i++) if (mesma(D.fr[i].fala, txt) || mesma(D.fr[i].fem, txt)) { t_copia(fig, n, D.fr[i].fig); return; }
  char k[256], q[TXT * 2];
  t_chave(k, sizeof k, txt);
  static const char *const EDUCADAS[] = { " por favor", " agora", " depois", " obrigado", " obrigada" }; /* "Quero café, por favor": vale o café */
  for (int i = 0; i < 5; i++) { size_t a = strlen(k), b = strlen(EDUCADAS[i]); if (a > b && !strcmp(k + a - b, EDUCADAS[i])) k[a - b] = 0; }
  for (const char *p = k; p; p = strchr(p, ' ') ? strchr(p, ' ') + 1 : NULL)
    for (int i = 0; i < D.npal; i++) if (D.pal[i].fig[0]) {
      t_chave(q, sizeof q, D.pal[i].txt);
      if (!strcmp(q, p)) { t_copia(fig, n, D.pal[i].fig); return; }
    }
}

void aprende(const char *txt) {
  const char *f;
  int n = rapidas(), pior = 0, menos = 1 << 30;
  if (!A.aprende || !n || strlen(txt) >= sizeof D.uso[0].txt) return;
  Uso *u = uso_de(txt);
  if (!u) {
    if (D.nuso == MAX_USO) { /* cheio: sai a menos falada que não está na página */
      int m = -1;
      for (int i = 0; i < D.nuso; i++) if (D.uso[i].lugar < 0 && (m < 0 || D.uso[i].n < D.uso[m].n)) m = i;
      memmove(&D.uso[m], &D.uso[m + 1], (D.nuso - m - 1) * sizeof D.uso[0]);
      D.nuso--;
    }
    u = &D.uso[D.nuso++];
    t_copia(u->txt, sizeof u->txt, txt);
    figura_da_frase(txt, u->fig, sizeof u->fig);
    u->n = 0; u->lugar = -1;
  }
  D.uso_mudou = 1;
  if (++u->n >= 40) for (int i = 0; i < D.nuso; i++) D.uso[i].n /= 2; /* o passado vai perdendo força */
  for (int i = 0; i < n; i++) {
    const char *t = rapida(i, &f);
    if (mesma(t, txt)) return; /* já está na página */
    int v = vezes(t);
    if (v <= menos) { menos = v; pior = i; }
  }
  if (u->n < menos + 2) return;
  Uso *sai = no_lugar(pior);
  if (sai) sai->lugar = -1;
  u->lugar = pior;
}
