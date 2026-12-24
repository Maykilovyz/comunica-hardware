/* Comunica para o console SF3000: declarações comuns. */
#ifndef COMUNICA_H
#define COMUNICA_H
#include <stdint.h>
#include <stddef.h>

#define VERSAO "0.4.0"
#define LARG 854
#define ALT 480
#define QPS 60          /* quadros por segundo */
#define TAXA 44100      /* som entregue ao console */

/* ---- desenho.c ---- */
extern uint16_t tela[ALT * LARG];
enum { F20, F24, F28, F34, F42, F60, N_FONTES };
int  d_inicia(const uint8_t *rec, size_t tam);
void d_letra(int infantil);                               /* Atkinson Hyperlegible no adulto, Baloo no infantil */
void d_recorte(int x, int y, int w, int h);                /* daqui em diante, só desenha dentro deste pedaço da tela */
int  d_visivel(int x, int y, int w, int h);               /* tem alguma parte dentro do recorte? */
void d_ret(int x, int y, int w, int h, uint32_t cor);
void d_rret(int x, int y, int w, int h, int r, uint32_t cor, int alfa);
void d_rret_oco(int x, int y, int w, int h, int r, uint32_t cor, int alfa, int oco);
void d_fundo(uint32_t cor);
/* Pedaço do cenário do quarto, na mesma posição em que ele fica na tela cheia. Com véu de 0 a 32 da cor dada. */
void d_cena(int x, int y, int w, int h, int r, uint32_t cor, int veu);
int  d_largura(int fonte, const char *s, int n);
int  d_altura(int fonte);
void d_texto(int fonte, int x, int y, const char *s, int n, uint32_t cor);
/* A maior letra (até fmax) em que o texto cabe, ou -1 se não cabe nem na menor. */
int  d_cabe(int w, int h, const char *s, int fmax, int linhas);
/* Escreve centralizado (ou à esquerda, se esq) com a maior letra que couber. Devolve a fonte usada. */
int  d_caixa(int x, int y, int w, int h, const char *s, uint32_t cor, int fmax, int linhas, int esq);
/* O que a figura representa: dá a cor do cartão. -1 se a figura não existe. */
enum { NEUTRO, PESSOA, ACAO, SENTIMENTO, COISA, LUGAR, CONVERSA, N_TIPOS };
int  d_tipo(const char *nome);
enum { COLORIDO, MASCARA, SILHUETA };                     /* máscara: símbolo numa cor só; silhueta: a sombra de uma figura colorida */
void d_icone(const char *nome, int jeito, int cx, int cy, int tam, uint32_t cor);

/* ---- texto.c ---- */
int  t_ler(const char **s);                               /* próxima letra UTF-8 */
int  t_minuscula(int c);
int  t_base(int c);                                       /* minúscula sem acento */
void t_chave(char *dest, size_t n, const char *orig);     /* minúsculas, sem pontuação, espaços simples */
void t_copia(char *dest, size_t n, const char *orig);     /* corta sem quebrar uma letra UTF-8 */
void t_junta(char *dest, size_t n, const char *mais);

/* ---- voz.c ---- */
int  v_inicia(const char *pasta);                         /* devolve quantas falas há */
void v_escolhe(int infantil);                             /* qual voz tem preferência */
int  v_existe(const char *texto);
const char *v_escrita(const char *texto);                 /* frase por extenso ("Eu quero ir ao banheiro."), ou NULL */
void v_para(void);
void v_fala(const char *texto);                           /* interrompe e fala */
void v_campainha(const char *texto);                      /* dim-dom e, em seguida, a fala */
int  v_falando(void);
void v_mistura(int16_t *estereo, int quadros);
int  v_sugere(const char *inicio, const char **saida, int max); /* palavras do dicionário */

/* ---- dados.c ---- */
enum { ADULTO, INFANTIL };                                /* as duas versões; cada uma tem palavras, ajustes e favoritas próprios */
extern int versao, versao_escolhida;                      /* escolhida: 0 até a pessoa dizer quem vai usar */
#define TXT 48
typedef struct { char txt[TXT], fem[TXT], fig[16]; int na_hora; } Palavra; /* na_hora: está em [respostas] */
typedef struct { char nome[TXT], fig[16]; int ini, n; } Lista;
typedef struct { char nome[TXT], fig[16], fala[96], fem[96]; } Frase;
typedef struct { char txt[120], fig[16]; int n, lugar; } Uso; /* quantas vezes falou; lugar na página de rápidas, ou -1 */
typedef struct { char pergunta[128], fig[16]; char alvo[4][TXT]; int n; } Desafio;
#define MAX_PAL 700
#define MAX_LISTAS 60
#define MAX_FRASES 33         /* três páginas */
#define MAX_DESAFIOS 16
#define MAX_FAV 24
#define MAX_MINHAS 60
#define MAX_FRASE 12
#define MAX_RAP 8             /* frases rápidas */
#define MAX_USO 60            /* frases que o aparelho lembra que a pessoa falou */
typedef struct {
  Palavra pal[MAX_PAL]; int npal;
  Lista cat[MAX_LISTAS]; int ncat;
  Lista dep[MAX_LISTAS]; int ndep;
  Frase fr[MAX_FRASES]; int nfr;
  Desafio des[MAX_DESAFIOS]; int ndes;
  Lista resp, rap;                                        /* respostas faladas na hora e frases rápidas de fábrica */
  char chamar[96];                                        /* o que a campainha diz */
  Uso uso[MAX_USO]; int nuso, uso_mudou;
  char fav[MAX_FAV][200]; int nfav;
  char minhas[MAX_MINHAS][TXT]; int nminhas;
} Dados;
extern Dados D;
enum { MODO_RODA8, MODO_RODA4, MODO_PRANCHA, MODO_CARROSSEL, N_MODOS };
typedef struct {
  int claro, modo, figuras, fem, falar_palavra, ler, por_extenso, varredura, botao, segurar, pausa, voz_adulta, aprende, estrelas, xp, falas;
} Ajustes;
extern Ajustes A;
extern char pasta_dados[256];
typedef struct { const char *texto; size_t tam; } Padrao; /* vocabulário que veio dentro do programa */
void dados_inicia(const char *pasta, const Padrao padrao[2]);
void dados_troca(int qual);                               /* guarda uma versão e abre a outra */
void dados_salva_ajustes(void);
void dados_salva_favoritas(void);
void dados_salva_minhas(void);
void dados_salva_uso(void);
int  dados_resposta(const char *palavra);                 /* é falada na hora? */
const Lista *dados_depois(const char *palavra);
const char *pal_txt(const Palavra *p);                    /* no masculino ou no feminino */

/* ---- aprende.c ---- */
int  rapidas(void);                                       /* quantas frases rápidas há */
const char *rapida(int i, const char **fig);
void figura_da_frase(const char *txt, char *fig, size_t n);
void aprende(const char *txt);                            /* a pessoa falou esta frase */

/* ---- telas.c ---- */
enum { CIMA = 1, BAIXO = 2, ESQUERDA = 4, DIREITA = 8 };
enum { B_A = 1, B_B = 2, B_X = 4, B_Y = 8, B_START = 16, B_L = 32, B_R = 64, B_SELECT = 128 };
void telas_inicia(void);
void telas_quadro(unsigned direcoes, unsigned botoes);    /* um quadro: entrada, tempo e desenho */
int  telas_mudou(void);                                   /* 1 se a imagem mudou neste quadro */
const char *telas_estado(void);                           /* para os testes */

/* ---- plataforma.c ---- */
void registra(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
#endif
