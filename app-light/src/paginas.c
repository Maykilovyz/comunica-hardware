/* O desenho de cada tela, uma função por tela. */
#include "telas.h"

/* ---- tela Comunicar ---- */
static void frase_adulto(void) { /* a frase como vai ser falada, em texto corrido */
  char c[256], t[256];
  const int x = MARGEM + TOPO + VAO, w = MARGEM + AREA - x;
  if (!d_visivel(x, MARGEM, w, TOPO)) return;
  if (!tem_frase()) { d_caixa(x, MARGEM, w, TOPO, "Escolha as palavras da sua frase", C->tinta2, F28, 1, 1); return; }
  if (S.nfrase) frase_crua(c, sizeof c); else t_copia(c, sizeof c, S.dita);
  t_copia(t, sizeof t, frase_final(c));
  size_t n = strlen(t);
  if (n && t[n - 1] == '.') t[n - 1] = 0;
  const char *p = t;
  while (d_cabe(w, TOPO, p, F42, 2) < 0 && strchr(p, ' ')) p = strchr(p, ' ') + 1; /* frase enorme: mostra o fim */
  d_caixa(x, MARGEM, w, TOPO, p, S.falada || !S.nfrase ? C->tinta2 : C->tinta, d_cabe(w, TOPO, p, F42, 1) >= F28 ? F42 : F24, 2, 1);
}
static void frase_infantil(void) { /* o Guri fala: as palavras entram no balão dele */
  const int bx = 104, bw = MARGEM + AREA - 104;
  if (!d_visivel(bx - 13, MARGEM, bw + 13, TOPO)) return;
  for (int i = 0; i < 14; i++) d_ret(bx - 13 + i, 52 - i / 2 - 1, 2, i + 2, C->tipo[NEUTRO].borda);
  d_rret(bx, MARGEM, bw, TOPO, 24, C->tipo[NEUTRO].borda, 32);
  d_rret(bx + 3, MARGEM + 3, bw - 6, TOPO - 6, 21, C->tipo[NEUTRO].fundo, 32);
  for (int i = 0; i < 12; i++) d_ret(bx - 7 + i, 52 - i / 2 - 1, 2, i + 2, C->tipo[NEUTRO].fundo);
  if (S.dita[0]) { d_caixa(bx + 20, MARGEM, bw - 40, TOPO, frase_final(S.dita), C->tinta2, F28, 2, 1); return; }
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
  int tem = tem_frase();
  botao(I_FALAR, COLX, MARGEM, COLW, TOPO, 2, "i-falar", "Falar", tem ? E_PRINCIPAL : E_FRACO);
  botao(I_APAGAR, COLX, LIN3(0), COLW, L3, 3, "i-apagar", "Apagar", tem ? E_NORMAL : E_FRACO);
  botao(I_FRASES, COLX, LIN3(1), COLW, L3, 3, "i-frases", "Frases", E_NORMAL);
  botao(I_MENU, COLX, LIN3(2), COLW, L3, 3, "i-menu", "Menu", E_NORMAL);
}
static int item_tem_figura(const Item *it) { return it->fig[0] && (A.figuras || it->tipo == IT_CATEGORIA || it->tipo == IT_LETRAS); }
static int letra_dos_itens(int ini, int n, int w, int h, int fmax) {
  int f = fmax;
  for (int i = ini; i < ini + n && i < nitens; i++) if (itens[i].tipo != IT_FALAR && itens[i].tipo != IT_RAPIDA) f = letra_do_grupo(f, itens[i].txt, w, h, item_tem_figura(&itens[i]));
  return f;
}
static int letra_das_frases(int ini, int n, int w, int h, int fmax) {
  for (int i = ini; i < ini + n && i < nitens; i++) if (itens[i].tipo == IT_RAPIDA) fmax = letra_da_frase(fmax, itens[i].fig, itens[i].txt, w, h, item_tem_figura(&itens[i]));
  return fmax;
}
static void d_item(int k, int x, int y, int w, int h, int f, int ff) { /* f: letra das palavras; ff: das frases */
  Item *it = &itens[k];
  if (it->tipo == IT_FALAR) botao(I_ITEM + k, x, y, w, h, 1, "i-falar", "Falar", E_PRINCIPAL);
  else if (it->tipo == IT_RAPIDA) cartao_frase(I_ITEM + k, x, y, w, h, 1, it->fig, it->txt, ff, item_tem_figura(it));
  else {
    cartao(I_ITEM + k, x, y, w, h, 1, it->fig, it->txt, E_NORMAL, f, item_tem_figura(it));
    if (it->tipo == IT_PALAVRA && D.pal[it->ref].na_hora && (!S.nfrase || S.falada)) balao(I_ITEM + k, x, y, w, h, d_tipo(it->fig));
  }
}
/* Direção de cada posição da roda: primeiro as 4 fáceis, depois as diagonais. */
const int8_t RX[8] = { 0, 1, 0, -1, 1, 1, -1, -1 }, RY[8] = { -1, 0, 1, 0, -1, 1, 1, -1 };
static void d_roda(void) { /* 3 x 3: cada direção do joystick é um cartão, e o meio é "Mais" */
  int p = por_pagina(), ini = S.pag * p, w = p == 4 ? 250 : 205, cx = MARGEM + AREA / 2, cy = LIN3(1) + L3 / 2, dx = (AREA - w) / 2;
  int id = foco(), k = id - I_ITEM - ini, f = letra_dos_itens(ini, p, w, L3, F42), ff = letra_das_frases(ini, p, w, L3, F34);
  for (int volta = 0; volta < 2; volta++) /* o escolhido por último, por cima */
    for (int i = 0; i < p && ini + i < nitens; i++)
      if ((id == I_ITEM + ini + i) == volta) d_item(ini + i, cx + RX[i] * dx - w / 2, cy + RY[i] * (L3 + VAO) - L3 / 2, w, L3, f, ff);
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
  int p = por_pagina(), ini = S.pag * p, w = (AREA - 3 * VAO) / 4, f = letra_dos_itens(ini, p, w, L3, A.figuras ? F28 : F34), ff = letra_das_frases(ini, p, w, L3, F28);
  for (int volta = 0; volta < 2; volta++) {
    for (int i = 0; i < p && ini + i < nitens; i++)
      if ((foco() == I_ITEM + ini + i) == volta) d_item(ini + i, MARGEM + (i % 4) * (w + VAO), LIN3(i / 4), w, L3, f, ff);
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
    int com = item_tem_figura(it) && d_tipo(it->fig) >= 0;
    uint32_t c = placa(-99, x, Y0 + 54, 150, h - 108, d_tipo(it->fig), E_NORMAL);
    if (com) figura(it->fig, x + 75, Y0 + 92, 52);
    d_caixa(x + 8, Y0 + (com ? 114 : 54), 134, h - (com ? 176 : 108), it->txt, c, F24, 2, 0);
  }
  Item *it = &itens[S.car];
  if (it->tipo == IT_FALAR) botao(I_ITEM + S.car, cx - 152, Y0, 304, h, 1, "i-falar", "Falar", E_PRINCIPAL);
  else if (it->tipo == IT_RAPIDA) cartao_frase(I_ITEM + S.car, cx - 152, Y0, 304, h, 1, it->fig, it->txt, F42, item_tem_figura(it));
  else cartao(I_ITEM + S.car, cx - 152, Y0, 304, h, 1, it->fig, it->txt, E_NORMAL, item_tem_figura(it) ? F42 : F60, item_tem_figura(it));
  botao(I_MAIS, cx - 152, Y0 + h + VAO, 304, 360 - h - VAO, 4, "i-mais", "Mais", E_NORMAL);
  pontinhos(cx - 245, Y0 + h + VAO + (360 - h - VAO) / 2, n, S.car, C->tinta2);
}
static void d_comunicar(void) {
  monta_itens();
  if (S.pag >= paginas()) S.pag = 0;
  botao_chamar(I_CHAMAR, 5); /* na varredura, por último */
  if (KIDS) frase_infantil(); else frase_adulto();
  d_coluna();
  if (em_roda()) d_roda(); else if (A.modo == MODO_PRANCHA) d_prancha(); else d_carrossel();
}
int foco_inicial(void) {
  if (S.tela == T_COMUNICAR) return em_roda() ? I_CENTRO : A.modo == MODO_PRANCHA ? I_ITEM + S.pag * por_pagina() : I_ITEM + S.car;
  if (S.tela == T_LETRAS) return I_LETRA;
  if (S.tela == T_AJUDA) return I_VOLTAR;
  if (S.tela == T_GURI) return I_OUTRO;
  if (S.tela == T_AJUSTES) return I_ABA + S.aba;
  return I_ITEM;
}

/* ---- Frases: prontas e guardadas ---- */
static void d_frases(void) {
  int w = (TODA - 3 * VAO) / 4, np = (D.nfr + FR_PAG - 1) / FR_PAG, ini = S.fr_pag * FR_PAG, f = F28;
  cabecalho(NULL);
  abas(I_ABA, "Prontas", "Guardadas", 0);
  for (int i = ini; i < ini + FR_PAG && i < D.nfr; i++) f = letra_do_grupo(f, D.fr[i].nome, w, L3, 1);
  for (int i = 0; i < FR_PAG && ini + i < D.nfr; i++)
    cartao(I_ITEM + ini + i, MARGEM + (i % 4) * (w + VAO), LIN3(i / 4), w, L3, 1 + i / 4, D.fr[ini + i].fig, D.fr[ini + i].nome, E_NORMAL, f, 1);
  if (np > 1) botao_mais(MARGEM + 3 * (w + VAO), LIN3(2), w, L3, 3, np, S.fr_pag);
}
static void d_favoritas(void) {
  char txt[FAV_PAG][256];
  int np = (D.nfav + FAV_PAG - 1) / FAV_PAG, ini = S.fav_pag * FAV_PAG, w = (TODA - VAO) / 2, f = F28, n = 0;
  cabecalho(NULL);
  abas(I_ABA, "Prontas", "Guardadas", 1);
  for (; n < FAV_PAG && ini + n < D.nfav; n++) { t_copia(txt[n], sizeof txt[n], frase_final(D.fav[ini + n])); f = letra_do_grupo(f, txt[n], w, L4, 0); }
  for (int i = 0; i < n; i++) cartao(I_ITEM + ini + i, MARGEM + (i % 2) * (w + VAO), LIN4(i / 2), w, L4, 1 + i / 2, "", txt[i], E_NORMAL, f, 0);
  if (!n) d_caixa(120, LIN4(0), 614, 2 * L4, "Monte uma frase e volte aqui para guardar.", C->tinta2, F34, 2, 0);
  w = (TODA - 2 * VAO) / 3;
  botao(I_SALVAR, MARGEM, LIN4(3), w, L4, 5, "i-guardar", "Guardar a atual", tem_frase() ? E_NORMAL : E_FRACO);
  botao(I_MODOAPAGAR, MARGEM + w + VAO, LIN4(3), w, L4, 5, "i-limpar", S.apagando ? "Qual apagar?" : "Apagar uma", !D.nfav ? E_FRACO : S.apagando ? E_PRINCIPAL : E_NORMAL);
  if (np > 1) botao_mais(MARGEM + 2 * (w + VAO), LIN4(3), w, L4, 5, np, S.fav_pag);
}

/* ---- Escrever ---- */
const char *const TECLAS[27] = { "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S",
  "T", "U", "V", "W", "X", "Y", "Z", "Ç" };
const char *sugeridas[4];
int nsug;
static void d_letras(void) {
  char t[TXT + 4];
  int w = 71, h = 62, tem = S.digitado[0] != 0, e = tem ? E_NORMAL : E_FRACO, f = F28;
  cabecalho(NULL);
  snprintf(t, sizeof t, "%s_", S.digitado);
  d_caixa(194, MARGEM, 462, TOPO, tem ? t : "Escolha as letras", tem ? C->tinta : C->tinta2, tem ? F42 : F28, 1, 1);
  static char feita[TXT] = "?"; /* procurar no dicionário custa caro: só quando a palavra muda */
  if (strcmp(feita, S.digitado)) { nsug = v_sugere(S.digitado, sugeridas, 4); t_copia(feita, sizeof feita, S.digitado); }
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
static void d_menu(void) {
  static const struct { const char *ico, *txt; } M[N_MENU] = {
    { "i-escrever", "Escrever" }, { "i-desafio", "Desafio" }, { "i-limpar", "Limpar a frase" }, { "i-ajustes", "Ajustes" }, { "i-ajuda", "Ajuda" }, { "i-trocar", "Trocar versão" } };
  int w = (TODA - 2 * VAO) / 3, h = (360 - VAO) / 2;
  cabecalho("Menu");
  for (int i = 0; i < N_MENU; i++) {
    int guri = KIDS && i == M_DESAFIO;
    botao(I_ITEM + i, MARGEM + (i % 3) * (w + VAO), Y0 + (i / 3) * (h + VAO), w, h, 1 + i / 3, guri ? "i-guri" : M[i].ico, guri ? "Meu Guri" : M[i].txt, i == M_LIMPAR && !tem_frase() ? E_FRACO : E_NORMAL);
  }
}
static const char *const ABAS[3] = { "Tela", "Voz", "Controle" }, *const ABA_ICO[3] = { "i-tela", "i-falar", "i-joystick" };
const Ajuste AJ[] = {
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
  { 0, "Frases rápidas", &A.aprende, 2, { "Fixas", "Aprendem" } },
};
const int N_AJ = sizeof AJ / sizeof *AJ;
int ajuste_vale(int i) { return AJ[i].aba == S.aba && (KIDS || AJ[i].v != &A.voz_adulta); }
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
    { "i-joystick", "Aponte", "Joystick esquerdo ou setas" }, { "i-botao", "Confirme", "A B X Y ou joystick direito" }, { "i-falar", "Fale", "Botão azul ou cartão com pontinha" } };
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
static void d_teste(void) {
  static const struct { const char *n; int bit, dx, dy, dir; } P[] = {
    { "Cima", CIMA, 140, 104, 1 }, { "Baixo", BAIXO, 140, 288, 1 }, { "Esquerda", ESQUERDA, 16, 196, 1 }, { "Direita", DIREITA, 264, 196, 1 },
    { "X", B_X, 608, 104, 0 }, { "B", B_B, 608, 288, 0 }, { "Y", B_Y, 502, 196, 0 }, { "A", B_A, 714, 196, 0 },
    { "L", B_L, 502, 16, 0 }, { "R", B_R, 714, 16, 0 }, { "START", B_START, 440, 376, 0 }, { "SELECT", B_SELECT, 660, 376, 0 } };
  d_caixa(MARGEM, MARGEM, 420, TOPO, "Teste do controle", C->tinta, F34, 1, 1);
  for (int i = 0; i < (int)(sizeof P / sizeof *P); i++) {
    int on = ((P[i].dir ? S.teste_dir : S.teste_bot) & P[i].bit) != 0, w = P[i].dir ? 136 : strlen(P[i].n) > 1 ? 178 : 100;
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
    d_icone(S.chamando ? "i-chamar" : "i-falar", MASCARA, LARG / 2, 70, 64, C->prim_tinta);
    d_caixa(40, 110, 774, 290, S.exibindo, C->prim_tinta, F60, 4, 0);
  }
  if (S.subiu) snprintf(t, sizeof t, "O Guri cresceu! Agora ele é %s.", GURI[guri_fase()].nome);
  d_caixa(40, 408, 774, 50, S.subiu ? t : S.chamando ? "Confirme quando alguém chegar" : "Confirme para fechar. Joystick fala de novo.", C->prim_tinta, S.subiu ? F34 : F24, 1, 0);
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
/* Mudou só a escolha: refaz o cartão que era o escolhido, o novo e, na roda, o centro. O resto da tela fica como está. */
static int desenha_parte(void) {
  static const Alvo *de[2];
  int x[3], y[3], w[3], h[3], n = 0;
  if (S.sujo >= SUJO_TUDO || S.exibindo[0] || A.varredura || (S.tela == T_AJUSTES && foco() >= I_ABA && foco() < I_ABA + 3)) return 0;
  if (S.sujo & SUJO_MEIO) { x[0] = MARGEM - 8; y[0] = Y0 - 8; w[0] = AREA + 16; h[0] = ALT - y[0]; n = 1; }
  de[0] = alvo_de(S.foco_visto); de[1] = alvo_de(foco());
  if (!de[0] || (!de[1] && !n)) return 0;
  if (n && S.foco_visto != foco() && (de[0]->y < Y0 || de[0]->x >= COLX)) return 0; /* o que estava escolhido fica fora do meio */
  for (; n < 2 && !(S.sujo & SUJO_MEIO); n++) { x[n] = de[n]->x - 8; y[n] = de[n]->y - 8; w[n] = de[n]->w + 16; h[n] = de[n]->h + 16; }
  if (S.tela == T_COMUNICAR && em_roda() && n == 2) { x[n] = MARGEM + AREA / 2 - 62; y[n] = LIN3(1) + L3 / 2 - 62; w[n] = h[n] = 124; n++; }
  for (int i = 0; i < n; i++) { d_recorte(x[i], y[i], w[i], h[i]); desenha_tudo(); }
  d_recorte(0, 0, LARG, ALT);
#ifdef TESTE
  static uint16_t copia[ALT * LARG]; /* tem que dar o mesmo que desenhar tudo */
  memcpy(copia, tela, sizeof copia);
  desenha_tudo();
  if (memcmp(copia, tela, sizeof copia)) { fprintf(stderr, "desenho parcial diferente do completo: tela %d, de %d para %d\n", S.tela, S.foco_visto, foco()); abort(); }
#endif
  return 1;
}
void desenha(void) {
  if (!desenha_parte()) desenha_tudo();
  if (nalvos && !alvo_de(foco()) && !(A.varredura && V.nivel == 1)) { /* o que estava escolhido sumiu */
    int id = foco_inicial();
    S.foco[S.tela] = alvo_de(id) ? id : alvos[0].id;
    desenha_tudo();
  }
  S.sujo = 0; S.mudou = 1; S.foco_visto = foco();
}
