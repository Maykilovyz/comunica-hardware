/* Telas do Comunica: feitas para joystick (8 direções, liga/desliga) e um botão de confirmar.
 * Aqui ficam o estado e o que acontece a cada quadro; as outras partes estão descritas em telas.h. */
#include "telas.h"

static const char *const NOMES[N_TELAS] = { "abertura", "comunicar", "frases", "favoritas", "letras", "menu", "ajustes", "desafio", "ajuda", "teste", "quem", "guri" };

Estado S;

/* ---- o Guri: cresce conforme a criança se comunica (mesmas fases e pontos do Comunica Infantil original) ---- */
const struct Fase GURI[10] = {
  { "Filhote", "guri1", 0 }, { "Curioso", "guri2", 30 }, { "Falante", "guri3", 80 }, { "Explorador", "guri4", 150 }, { "Comunicador", "guri5", 250 },
  { "Craque", "guri6", 380 }, { "Mestre", "guri7", 550 }, { "Campeão", "guri8", 760 }, { "Lenda", "guri9", 1010 }, { "Guri Supremo", "guri10", 1300 } };
int guri_fase(void) { int n = 9; while (n && A.xp < GURI[n].xp) n--; return n; }

static int ultimo_foco_lido = -1;

void suja(void) { S.sujo |= SUJO_TUDO; }
void avisa(const char *s) { t_copia(S.aviso, sizeof S.aviso, s); S.aviso_t = 150; suja(); }
int foco(void) { return S.foco[S.tela]; }
void foca(int id) { if (S.foco[S.tela] != id) { S.foco[S.tela] = id; S.sujo |= SUJO_FOCO; } }
void salva_logo(void) { S.salvar_em = 2 * QPS; }
int em_roda(void) { return A.modo == MODO_RODA8 || A.modo == MODO_RODA4; }
int por_pagina(void) { return A.modo == MODO_RODA8 ? 8 : A.modo == MODO_RODA4 ? 4 : A.modo == MODO_PRANCHA ? 11 : 1000; }

void vai(int tela) {
  S.tela = tela; S.t = 0; S.aviso_t = 0; S.apagando = 0;
  ultimo_foco_lido = -1;
  varre_reinicia();
  suja();
}


/* ---- um quadro ---- */
void telas_inicia(void) {
  memset(&S, 0, sizeof S);
  joystick_inicia();
  S.cat = -1;
  for (int i = 0; i < N_TELAS; i++) S.foco[i] = I_ITEM;
  S.foco[T_COMUNICAR] = em_roda() ? I_CENTRO : I_ITEM;
  v_escolhe(KIDS && !A.voz_adulta);
  vai(T_ABERTURA);
  if (KIDS) v_fala("guri ola");
}
int telas_mudou(void) { int m = S.mudou; S.mudou = 0; return m; }

void telas_quadro(unsigned d, unsigned b) {
  static const unsigned CONFIRMA[3] = { B_A | B_B | B_X | B_Y | B_START, B_A, B_A | B_B | B_X | B_Y | B_START | B_L | B_R };
  static int solto = 99, pausa;
  static const int PAUSA[4] = { 0, 18, 36, 60 };
  S.t++; S.relogio++;
  mexe_acaso(d * 7 + b * 13 + 1);
  S.quieto = d || b ? 0 : S.quieto + 1;
  if (S.salvar_em > 1) { S.salvar_em--; S.adiado = 0; }
  else if (S.salvar_em && ((!v_falando() && S.quieto > QPS / 2) || ++S.adiado > 60 * QPS)) { /* gravar prende o som por um instante: espera o silêncio */
    S.salvar_em = 0;
    dados_salva_ajustes(); dados_salva_uso();
  }
  if (S.aviso_t && !--S.aviso_t) suja();

  if (S.tela == T_TESTE) {
    if (d != S.teste_dir || b != S.teste_bot) { S.teste_dir = d; S.teste_bot = b; suja(); }
    S.teste_seg = b ? S.teste_seg + 1 : 0;
    S.teste_quieto = d || b ? 0 : S.teste_quieto + 1;
    if (S.teste_seg > 3 * QPS || S.teste_quieto > 15 * QPS) { vai(T_AJUDA); solto = 0; }
    if (S.sujo) desenha();
    return;
  }

  int aperta = (b & CONFIRMA[A.botao]) != 0 && !(b & B_SELECT), agora = aperta && solto >= 3 && !pausa;
  solto = aperta ? 0 : solto + 1;
  if (pausa) pausa--;
  if (agora) pausa = PAUSA[A.pausa];

  if (S.exibindo[0]) {
    int fim;
    S.exibe_t++;
    if (S.chamando) { /* repete a cada 4 segundos até alguém chegar; desiste depois de 3 minutos */
      if (v_falando()) S.exibe_t = 0;
      else if (S.exibe_t > 4 * QPS) { v_campainha(S.exibe_fala); S.exibe_t = 0; }
      int parar = agora && S.chamando > QPS; /* um toque repetido sem querer não cancela o chamado */
      if (parar) v_para();
      if (parar || ++S.chamando > 180 * QPS) fecha_exibicao();
      S.dir_antes = d;
      if (S.sujo) desenha();
      return;
    }
    if (d && !S.dir_antes && S.relogio - S.exibe_ini > QPS / 2) { v_fala(S.exibe_fala); S.exibe_t = 0; } /* empurrar o joystick: fala de novo */
    if (v_falando()) { S.exibe_viu_voz = 1; fim = 0; S.exibe_t = 0; }
    else fim = S.exibe_t > (S.exibe_viu_voz ? 90 : 240); /* sem gravação, a frase fica 4 s na tela */
    if (agora || fim) {
      if (agora) v_para();
      fecha_exibicao();
    }
    joystick(0);
  } else if (S.tela == T_ABERTURA) {
    if (agora || (d && S.t > 20) || S.t > (KIDS ? 100 : 70)) { /* pouco tempo: quem liga o aparelho quer falar. A saudação do Guri continua. */
      if (versao_escolhida) vai(T_COMUNICAR); else { vai(T_QUEM); S.foco[T_QUEM] = I_ITEM; }
    }
  } else {
    if (A.varredura) {
      if (agora) varre_confirma();
      else if (++V.t >= (V.g < 0 ? 30 : tempo_varredura())) { V.t = 0; varre_passo(); }
    } else {
      if (d & (CIMA | BAIXO | ESQUERDA | DIREITA) || joystick_ativo()) joystick(d);
      if (agora) { if (S.sujo) desenha(); aciona(foco()); }
    }
  }
  S.dir_antes = d;
  if (S.sujo) desenha();
  if (!S.exibindo[0] && S.tela != T_ABERTURA && foco() != ultimo_foco_lido) { /* ler ao passar */
    const Alvo *a = alvo_de(foco());
    if (A.ler && a && ultimo_foco_lido != -1 && !v_falando()) v_fala(a->nome);
    else if (A.ler && a && ultimo_foco_lido != -1 && d) v_fala(a->nome);
    ultimo_foco_lido = foco();
  }
}

const char *telas_estado(void) {
  static char r[1100];
  char c[256];
  const Alvo *a = alvo_de(foco());
  frase_crua(c, sizeof c);
  snprintf(r, sizeof r, "{\"tela\":\"%s\",\"foco\":%d,\"nome\":\"%s\",\"frase\":\"%s\",\"falada\":%d,\"cat\":%d,\"pag\":%d,\"itens\":%d,\"exibindo\":\"%s\",\"aviso\":\"%s\",\"digitado\":\"%s\",\"falando\":%d,\"alvos\":%d,\"modo\":%d,\"nivel\":%d,\"grupo\":%d,\"versao\":%d,\"fase\":%d,\"xp\":%d,\"dita\":\"%s\",\"chamando\":%d}",
    NOMES[S.tela], foco(), a ? a->nome : "", c, S.falada, S.cat, S.pag, nitens, S.exibindo, S.aviso_t ? S.aviso : "", S.digitado, v_falando(), nalvos, A.modo, V.nivel, V.g, versao, guri_fase(), A.xp, S.dita, S.chamando);
  return r;
}
