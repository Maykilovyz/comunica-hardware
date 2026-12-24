/* O que cada escolha faz: montar e falar a frase, trocar de lista, escrever, desafio. */
#include "telas.h"

Item itens[MAX_MINHAS + 40];
int nitens;

static void ganha(int pontos) {
  int antes = guri_fase();
  A.xp += pontos;
  if (A.xp > 99999) A.xp = 99999;
  S.subiu = guri_fase() > antes;
  salva_logo();
}
/* Conta para a página de rápidas e, no infantil, para o Guri: 5 pontos + 2 por palavra, até 15.
 * Repetir a mesma frase em menos de 8 s não conta. */
static void conta_fala(const char *texto) {
  static char ultima[256];
  static unsigned quando;
  int repete = quando && S.relogio - quando < 8 * QPS && !strcmp(ultima, texto), n = 1;
  S.subiu = 0;
  t_copia(ultima, sizeof ultima, texto); quando = S.relogio;
  if (repete) return;
  const Lista *l = dados_depois("inicio");
  int perto = 0; /* o que já está na primeira página não precisa de atalho */
  for (int i = 0; l && i < l->n && i < (por_pagina() == 4 ? 4 : 8); i++) perto |= !strcmp(pal_txt(&D.pal[l->ini + i]), texto);
  if (!perto) aprende(texto);
  salva_logo();
  if (!KIDS) return;
  for (const char *p = texto; *p; p++) n += *p == ' ';
  if (A.falas < 999999) A.falas++;
  ganha(n > 5 ? 15 : 5 + 2 * n);
}

/* ---- frase ---- */
void frase_crua(char *d, size_t n) {
  *d = 0;
  for (int i = 0; i < S.nfrase; i++) { if (i) t_junta(d, n, " "); t_junta(d, n, S.frase[i]); }
}
/* Texto mostrado e falado: por extenso se houver gravação ("Eu quero ir ao banheiro."). */
const char *frase_final(const char *crua) {
  static char r[256];
  const char *e = A.por_extenso ? v_escrita(crua) : NULL;
  if (e) return e;
  for (int i = 0; i < D.nfr; i++) if (!strcmp(D.fr[i].fala, crua) || !strcmp(D.fr[i].fem, crua)) return crua; /* frase pronta: já está bem escrita */
  t_copia(r, sizeof r, crua);
  for (char *p = r; *p; p++) if (p > r && p[-1] == ' ') { /* só a primeira palavra fica com maiúscula */
    if (*p >= 'A' && *p <= 'Z') *p += 32;
    else if ((uint8_t)*p == 0xC3 && (uint8_t)p[1] >= 0x80 && (uint8_t)p[1] <= 0x9E) p[1] += 32;
  }
  return r;
}
static void exibe(const char *texto, const char *fala) {
  t_copia(S.exibindo, sizeof S.exibindo, texto);
  t_copia(S.exibe_fala, sizeof S.exibe_fala, fala);
  S.exibe_t = 0; S.exibe_viu_voz = 0; S.exibe_ini = S.relogio;
  v_fala(fala);
  suja();
}
int tem_frase(void) { return S.nfrase || S.dita[0]; }
static void recomeca(void) { S.cat = -1; S.pag = 0; S.car = 0; }
/* Resposta ou frase rápida: sai na hora, sem passar por "Falar". A curta não cobre a tela, para a conversa seguir. */
static void fala_ja(const char *texto, int curta) {
  char t[256];
  t_copia(t, sizeof t, texto); /* o texto pode mudar de lugar quando a página de rápidas aprende */
  S.nfrase = S.falada = 0;
  t_copia(S.dita, sizeof S.dita, t);
  recomeca();
  conta_fala(t);
  if (curta) { v_fala(t); suja(); } else exibe(frase_final(t), t);
}
static void campainha(void) {
  exibe(D.chamar, D.chamar);
  v_campainha(D.chamar);
  S.chamando = 1;
}
void fecha_exibicao(void) { /* a conversa continua sempre na tela Comunicar */
  S.exibindo[0] = 0; S.chamando = 0;
  if (S.tela == T_FRASES || S.tela == T_FAVORITAS) vai(T_COMUNICAR);
  if (S.tela == T_COMUNICAR) S.foco[T_COMUNICAR] = foco_inicial();
  varre_reinicia();
  suja();
}
static void fala_frase(void) {
  char c[256];
  if (!S.nfrase && S.dita[0]) { exibe(frase_final(S.dita), S.dita); return; }
  if (!S.nfrase) { avisa("Escolha uma palavra primeiro"); return; }
  frase_crua(c, sizeof c);
  conta_fala(c);
  exibe(frase_final(c), c);
  S.falada = 1;
  recomeca();
}
static void poe_palavra(const char *p) {
  if (S.falada) { S.nfrase = 0; S.falada = 0; } /* depois de falar, começa uma frase nova */
  if (!S.nfrase && dados_resposta(p)) { fala_ja(p, 1); return; }
  S.dita[0] = 0;
  if (S.nfrase == MAX_FRASE) { avisa("A frase está cheia"); return; }
  t_copia(S.frase[S.nfrase++], TXT, p);
  recomeca();
  if (A.falar_palavra) v_fala(p);
  suja();
}
static void apaga_palavra(void) {
  if (!tem_frase()) { avisa("Não há palavra para apagar"); return; }
  if (S.nfrase) S.nfrase--; else S.dita[0] = 0;
  S.falada = 0;
  recomeca();
  v_para();
  suja();
}

/* ---- lista do centro ---- */
/* O que aparece no cartão de uma frase rápida: ela mesma ou, se for comprida, o nome curto que tem em Frases. */
static const char *rotulo(int i, const char *texto) {
  static char r[MAX_RAP][120];
  t_copia(r[i], sizeof r[i], frase_final(texto));
  size_t n = strlen(r[i]);
  if (n > 40) for (int k = 0; k < D.nfr; k++) if (!strcmp(D.fr[k].fala, texto) || !strcmp(D.fr[k].fem, texto)) return D.fr[k].nome;
  if (n && r[i][n - 1] == '.') r[i][n - 1] = 0;
  return r[i];
}
static void poe_item(int tipo, int ref, const char *txt, const char *fig) {
  if (nitens < (int)(sizeof itens / sizeof *itens)) itens[nitens++] = (Item){ tipo, ref, txt, fig };
}
void monta_itens(void) {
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
  if (comeco) { /* palavras, frases rápidas, mais palavras: uma página (ou meia) de cada */
    const char *t, *f;
    int b = por_pagina() == 4 ? 4 : 8;
    for (int i = 0; (l && i < l->n) || i < rapidas(); i += b) {
      for (int k = i; l && k < l->n && k < i + b; k++) poe_item(IT_PALAVRA, l->ini + k, pal_txt(&D.pal[l->ini + k]), D.pal[l->ini + k].fig);
      for (int k = i; k < rapidas() && k < i + b; k++) { t = rapida(k, &f); poe_item(IT_RAPIDA, k, rotulo(k, t), f); }
    }
    return;
  }
  if (l && (!strcmp(l->nome, "*") || !strcmp(l->fig, "falar"))) poe_item(IT_FALAR, 0, "Falar", ""); /* frase pronta: falar fica à mão */
  if (l) for (int i = 0; i < l->n; i++) poe_item(IT_PALAVRA, l->ini + i, pal_txt(&D.pal[l->ini + i]), D.pal[l->ini + i].fig);
}
int paginas(void) { int p = por_pagina(); return nitens ? (nitens + p - 1) / p : 1; }
static void mais_palavras(void) { /* próxima página; no fim, as categorias; depois, de volta às sugestões */
  monta_itens();
  if (S.pag + 1 < paginas()) S.pag++;
  else { S.cat = S.cat == -2 ? -1 : -2; S.pag = 0; }
  S.car = 0;
  S.sujo |= SUJO_MEIO;
}

/* ---- desafio ---- */
static unsigned acaso = 2463534242u;
unsigned mexe_acaso(unsigned n) { acaso += n; if (!acaso) acaso = 1; return acaso; }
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
    case IT_RAPIDA: { const char *f, *t = rapida(it.ref, &f); fala_ja(t, dados_resposta(t)); break; }
    case IT_CATEGORIA: S.cat = it.ref; S.pag = S.car = 0; if (A.falar_palavra) v_fala(it.txt); suja(); break;
    case IT_LETRAS: vai(T_LETRAS); S.foco[T_LETRAS] = I_LETRA; return;
    default: poe_palavra(it.txt);
  }
  S.foco[T_COMUNICAR] = foco_inicial();
}
static void guarda_favorita(void) {
  char c[200];
  if (!tem_frase()) { avisa("Monte uma frase em Comunicar primeiro"); return; }
  if (S.nfrase) frase_crua(c, sizeof c); else t_copia(c, sizeof c, S.dita);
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
  memcpy(S.guardada[versao].frase, S.frase, sizeof S.frase); S.guardada[versao].nfrase = S.nfrase; S.guardada[versao].falada = S.falada; t_copia(S.guardada[versao].dita, sizeof S.dita, S.dita);
  dados_troca(qual);
  memcpy(S.frase, S.guardada[versao].frase, sizeof S.frase); S.nfrase = S.guardada[versao].nfrase; S.falada = S.guardada[versao].falada; t_copia(S.dita, sizeof S.dita, S.guardada[versao].dita);
  S.salvar_em = 0; S.cat = -1; S.pag = S.car = S.fav_pag = S.fr_pag = S.subiu = 0; S.digitado[0] = 0;
  v_escolhe(KIDS && !A.voz_adulta);
  vai(T_COMUNICAR);
  S.foco[T_COMUNICAR] = foco_inicial();
  if (outra) { v_fala(KIDS ? "guri ola" : "versão adulta"); avisa(KIDS ? "Versão infantil" : "Versão adulta"); }
}
void aciona(int id) {
  int k = id - I_ITEM;
  switch (S.tela) {
    case T_ABERTURA: return;
    case T_COMUNICAR:
      switch (id) {
        case I_FALAR: fala_frase(); return;
        case I_APAGAR: apaga_palavra(); return;
        case I_CHAMAR: campainha(); return;
        case I_CENTRO: case I_MAIS: mais_palavras(); return;
        case I_FRASES: vai(T_FRASES); S.fr_pag = 0; S.foco[T_FRASES] = I_ITEM; return;
        case I_MENU: vai(T_MENU); S.foco[T_MENU] = I_ITEM; return;
        default: if (id >= I_ITEM) escolhe_item(k); return;
      }
    case T_FRASES:
      if (id == I_VOLTAR) { vai(T_COMUNICAR); return; }
      if (id == I_ABA + 1) { vai(T_FAVORITAS); S.foco[T_FAVORITAS] = D.nfav ? I_ITEM + S.fav_pag * FAV_PAG : I_SALVAR; return; }
      if (id == I_MAIS) { S.fr_pag = (S.fr_pag + 1) * FR_PAG < D.nfr ? S.fr_pag + 1 : 0; suja(); return; }
      if (k >= 0 && k < D.nfr) { const char *f = A.fem && D.fr[k].fem[0] ? D.fr[k].fem : D.fr[k].fala; fala_ja(f, 0); }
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
      } else fala_ja(D.fav[k], 0);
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
          if (!tem_frase()) { avisa("A frase já está vazia"); break; }
          S.nfrase = S.falada = S.dita[0] = 0; recomeca(); v_para(); avisa("Frase limpa");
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
      if (id == I_TESTAR) { vai(T_TESTE); S.teste_quieto = S.teste_seg = 0; return; }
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
