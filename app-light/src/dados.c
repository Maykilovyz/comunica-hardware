/* Vocabulário (palavras.txt), ajustes, favoritas e palavras da pessoa.
 * A versão infantil usa os mesmos arquivos com "-infantil" no nome: nada de uma aparece na outra. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "comunica.h"

Dados D;
Ajustes A;
char pasta_dados[256];
int versao, versao_escolhida;
static Padrao padroes[2];

static const struct { const char *nome; int *v; int max; int padrao[2]; } CAMPOS[] = { /* padrão: adulto, infantil */
  { "claro", &A.claro, 1, { 0, 1 } }, { "modo", &A.modo, N_MODOS - 1, { MODO_RODA8, MODO_RODA4 } },
  { "figuras", &A.figuras, 1, { 0, 1 } }, { "feminino", &A.fem, 1, { 0, 0 } }, { "falar_palavra", &A.falar_palavra, 1, { 1, 1 } },
  { "ler_ao_passar", &A.ler, 1, { 0, 0 } }, { "por_extenso", &A.por_extenso, 1, { 1, 1 } }, { "varredura", &A.varredura, 4, { 0, 0 } },
  { "botao", &A.botao, 2, { 0, 0 } }, { "segurar", &A.segurar, 1, { 0, 0 } }, { "pausa", &A.pausa, 3, { 1, 1 } }, { "voz_adulta", &A.voz_adulta, 1, { 0, 0 } },
  { "aprende", &A.aprende, 1, { 1, 1 } },
  { "estrelas", &A.estrelas, 9999, { 0, 0 } }, { "xp", &A.xp, 99999, { 0, 0 } }, { "falas", &A.falas, 999999, { 0, 0 } },
};
#define N_CAMPOS (int)(sizeof CAMPOS / sizeof *CAMPOS)

static char *corta(char *s) {
  while (*s == ' ' || *s == '\t') s++;
  char *f = s + strlen(s);
  while (f > s && (f[-1] == ' ' || f[-1] == '\t' || f[-1] == '\r' || f[-1] == '\n')) *--f = 0;
  return s;
}

/* Separa "a | b | c" em partes. */
static int partes(char *s, char **p, int max) {
  int n = 0;
  while (n < max) {
    char *b = strchr(s, '|');
    if (b) *b = 0;
    p[n++] = corta(s);
    if (!b) break;
    s = b + 1;
  }
  for (int i = n; i < max; i++) p[i] = (char *)"";
  return n;
}

const char *pal_txt(const Palavra *p) { return A.fem && p->fem[0] ? p->fem : p->txt; }

const Lista *dados_depois(const char *palavra) {
  char k[TXT * 2], c[TXT * 2];
  t_chave(k, sizeof k, palavra);
  const Lista *outras = NULL;
  if (!strncmp(k, "n\xC3\xA3o ", 5)) memmove(k, k + 5, strlen(k + 5) + 1); /* "Não quero" sugere o mesmo que "quero" */
  for (int i = 0; i < D.ndep; i++) {
    if (!strcmp(D.dep[i].nome, "*")) { outras = &D.dep[i]; continue; }
    t_chave(c, sizeof c, D.dep[i].nome);
    if (!strcmp(c, k)) return &D.dep[i];
  }
  return outras;
}

int dados_resposta(const char *palavra) {
  char k[TXT * 2], c[TXT * 2];
  t_chave(k, sizeof k, palavra);
  for (int i = 0; i < 2 * D.resp.n; i++) { /* no masculino e no feminino */
    const Palavra *p = &D.pal[D.resp.ini + i / 2];
    t_chave(c, sizeof c, i & 1 ? p->fem : p->txt);
    if (*c && !strcmp(c, k)) return 1;
  }
  return 0;
}

static void le_vocabulario(char *t) {
  enum { NADA, PALAVRAS, FRASES, DESAFIOS, CHAMAR } onde = NADA;
  Lista *l = NULL;
  for (char *prox, *s = t; s && *s; s = prox) {
    char *p[4];
    if ((prox = strchr(s, '\n'))) *prox++ = 0;
    if (!strncmp(s, "\xEF\xBB\xBF", 3)) s += 3;
    s = corta(s);
    if (!*s || *s == '#') continue;
    if (*s == '[') {
      char *f = strchr(s, ']');
      if (!f) continue;
      *f = 0;
      partes(f + 1, p, 2);
      onde = NADA; l = NULL;
      if (!strcmp(s + 1, "categoria") && D.ncat < MAX_LISTAS - 1) l = &D.cat[D.ncat++];
      else if (!strcmp(s + 1, "depois") && D.ndep < MAX_LISTAS) l = &D.dep[D.ndep++];
      else if (!strcmp(s + 1, "respostas")) l = &D.resp;
      else if (!strcmp(s + 1, "rapidas")) l = &D.rap;
      else if (!strcmp(s + 1, "chamar")) onde = CHAMAR;
      else if (!strcmp(s + 1, "frases")) onde = FRASES;
      else if (!strcmp(s + 1, "desafios")) onde = DESAFIOS;
      if (l) {
        onde = PALAVRAS;
        t_copia(l->nome, sizeof l->nome, p[0]);
        t_copia(l->fig, sizeof l->fig, p[1]);
        l->ini = D.npal; l->n = 0;
      }
      continue;
    }
    partes(s, p, 4);
    if (onde == PALAVRAS && D.npal < MAX_PAL) {
      Palavra *w = &D.pal[D.npal++];
      t_copia(w->txt, sizeof w->txt, p[0]);
      t_copia(w->fig, sizeof w->fig, p[1]);
      t_copia(w->fem, sizeof w->fem, p[2]);
      l->n++;
    } else if (onde == CHAMAR) t_copia(D.chamar, sizeof D.chamar, p[0]);
    else if (onde == FRASES && D.nfr < MAX_FRASES) {
      Frase *f = &D.fr[D.nfr++];
      t_copia(f->nome, sizeof f->nome, p[0]);
      t_copia(f->fig, sizeof f->fig, p[1]);
      t_copia(f->fala, sizeof f->fala, *p[2] ? p[2] : p[0]);
      t_copia(f->fem, sizeof f->fem, p[3]);
    } else if (onde == DESAFIOS && D.ndes < MAX_DESAFIOS) {
      Desafio *d = &D.des[D.ndes];
      t_copia(d->pergunta, sizeof d->pergunta, p[0]);
      t_copia(d->fig, sizeof d->fig, p[1]);
      for (char *a = p[2]; a && *a && d->n < 4; ) {
        char *v = strchr(a, ',');
        if (v) *v++ = 0;
        t_copia(d->alvo[d->n++], TXT, corta(a));
        a = v;
      }
      if (d->n) D.ndes++;
    }
  }
}

/* "ajustes" -> ".../ajustes.txt" ou, na versão infantil, ".../ajustes-infantil.txt" */
static void caminho(char *c, size_t n, const char *nome) {
  snprintf(c, n, "%s/%s%s.txt", pasta_dados, nome, versao == INFANTIL && strcmp(nome, "versao") ? "-infantil" : "");
}
static FILE *abre(const char *nome) {
  char c[320];
  caminho(c, sizeof c, nome);
  return fopen(c, "rb");
}

/* Grava num arquivo novo e só então troca, para uma queda de energia não estragar o anterior. */
static void grava(const char *nome, void (*escreve)(FILE *)) {
  char novo[340], certo[320];
  caminho(certo, sizeof certo, nome);
  snprintf(novo, sizeof novo, "%s.novo", certo);
  FILE *f = fopen(novo, "wb");
  int ok = f != NULL;
  if (f) {
    escreve(f);
    ok = !ferror(f) && !fflush(f);
    fsync(fileno(f));
    if (fclose(f)) ok = 0;
  }
  if (!ok || rename(novo, certo)) { registra("não gravou %s", certo); return; }
  int d = open(pasta_dados, O_RDONLY); /* sem isto a troca fica na memória por até 30 s, e desligar o console a desfaz */
  if (d >= 0) { fsync(d); close(d); }
}

static void e_ajustes(FILE *f) { for (int i = 0; i < N_CAMPOS; i++) fprintf(f, "%s=%d\n", CAMPOS[i].nome, *CAMPOS[i].v); }
static void e_fav(FILE *f) { for (int i = 0; i < D.nfav; i++) fprintf(f, "%s\n", D.fav[i]); }
static void e_minhas(FILE *f) { for (int i = 0; i < D.nminhas; i++) fprintf(f, "%s\n", D.minhas[i]); }
static void e_uso(FILE *f) { for (int i = 0; i < D.nuso; i++) fprintf(f, "%d | %d | %s\n", D.uso[i].n, D.uso[i].lugar, D.uso[i].txt); }
static void e_versao(FILE *f) { fputs(versao == INFANTIL ? "infantil\n" : "adulto\n", f); }
void dados_salva_ajustes(void) { grava("ajustes", e_ajustes); }
void dados_salva_favoritas(void) { grava("favoritas", e_fav); }
void dados_salva_minhas(void) { grava("minhas-palavras", e_minhas); }
void dados_salva_uso(void) { if (D.uso_mudou) grava("uso", e_uso); D.uso_mudou = 0; }

static void carrega(void) { /* tudo da versão atual */
  char l[256];
  FILE *f;
  memset(&D, 0, sizeof D);
  for (int i = 0; i < N_CAMPOS; i++) *CAMPOS[i].v = CAMPOS[i].padrao[versao];

  char *t = NULL;
  if ((f = abre("palavras"))) {
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    if (n > 0 && n < 1000000 && (t = calloc(1, n + 1)) && fread(t, 1, n, f) != (size_t)n) { free(t); t = NULL; }
    fclose(f);
  }
  if (t) { le_vocabulario(t); free(t); }
  if (!dados_depois("inicio") || !D.ncat || !D.nfr) { /* arquivo ausente ou estragado: usa o que veio no programa */
    registra("lista de palavras ausente ou incompleta; usando a que veio no programa");
    memset(&D, 0, sizeof D);
    if ((t = calloc(1, padroes[versao].tam + 1))) { memcpy(t, padroes[versao].texto, padroes[versao].tam); le_vocabulario(t); free(t); }
  }
  if ((f = abre("ajustes"))) {
    while (fgets(l, sizeof l, f)) {
      char *v = strchr(l, '=');
      if (!v) continue;
      *v++ = 0;
      int n = atoi(v);
      for (int i = 0; i < N_CAMPOS; i++) if (!strcmp(CAMPOS[i].nome, l) && n >= 0 && n <= CAMPOS[i].max) *CAMPOS[i].v = n;
    }
    fclose(f);
  }
  if ((f = abre("favoritas"))) {
    while (D.nfav < MAX_FAV && fgets(l, sizeof l, f)) if (*corta(l)) t_copia(D.fav[D.nfav++], sizeof D.fav[0], corta(l));
    fclose(f);
  }
  if ((f = abre("minhas-palavras"))) {
    while (D.nminhas < MAX_MINHAS && fgets(l, sizeof l, f)) if (*corta(l)) t_copia(D.minhas[D.nminhas++], TXT, corta(l));
    fclose(f);
  }
  for (int i = 0; i < D.npal; i++) D.pal[i].na_hora = dados_resposta(D.pal[i].txt);
  if (!D.chamar[0]) t_copia(D.chamar, sizeof D.chamar, "Venha aqui, por favor");
  if ((f = abre("uso"))) {
    unsigned ocupados = 0;
    while (D.nuso < MAX_USO && fgets(l, sizeof l, f)) {
      char *p[3];
      if (partes(l, p, 3) < 3 || !*p[2] || strlen(p[2]) >= sizeof D.uso[0].txt) continue;
      Uso *u = &D.uso[D.nuso++];
      int n = atoi(p[0]), lugar = atoi(p[1]);
      t_copia(u->txt, sizeof u->txt, p[2]);
      figura_da_frase(u->txt, u->fig, sizeof u->fig);
      u->n = n < 0 ? 0 : n > 40 ? 40 : n;
      u->lugar = lugar < 0 || lugar >= rapidas() || (ocupados >> lugar & 1) ? -1 : lugar;
      if (u->lugar >= 0) ocupados |= 1u << lugar;
    }
    fclose(f);
  }
}

void dados_inicia(const char *pasta, const Padrao padrao[2]) {
  char l[40] = "";
  if (pasta != pasta_dados) t_copia(pasta_dados, sizeof pasta_dados, pasta);
  memcpy(padroes, padrao, sizeof padroes);
  versao = ADULTO; versao_escolhida = 0;
  FILE *f = abre("versao");
  if (f) {
    if (!fgets(l, sizeof l, f)) *l = 0;
    fclose(f);
    char *v = corta(l);
    if (!strcmp(v, "infantil")) { versao = INFANTIL; versao_escolhida = 1; }
    else if (!strcmp(v, "adulto")) versao_escolhida = 1;
  }
  carrega();
}

void dados_troca(int qual) {
  if (versao_escolhida) { dados_salva_ajustes(); dados_salva_uso(); }
  int outra = qual != versao;
  versao = qual; versao_escolhida = 1;
  grava("versao", e_versao);
  if (outra) carrega();
}
