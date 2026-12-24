/* Ligação com o console: o Comunica se apresenta ao menu como um "emulador" (padrão libretro).
 * O console entrega os botões e recebe a imagem (854x480, RGB565) e o som (44100 Hz). */
#include <fcntl.h>
#include <dirent.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "comunica.h"

#define API __attribute__((visibility("default")))
extern const uint8_t recursos_ini[], recursos_fim[];
extern const char palavras_ini[], palavras_fim[], infantil_ini[], infantil_fim[];

typedef int (*env_t)(unsigned, void *);
typedef void (*video_t)(const void *, unsigned, unsigned, size_t);
typedef size_t (*som_t)(const int16_t *, size_t);
typedef void (*som1_t)(int16_t, int16_t);
typedef void (*poll_t)(void);
typedef int16_t (*estado_t)(unsigned, unsigned, unsigned, unsigned);
static env_t cb_env;
static video_t cb_video;
static som_t cb_som;
static som1_t cb_som1;
static poll_t cb_poll;
static estado_t cb_estado;

struct info { const char *nome, *versao, *extensoes; uint8_t caminho, sem_extrair; };
struct jogo { const char *caminho; const void *dados; size_t tam; const char *meta; };
struct av { uint32_t w, h, mw, mh; float aspecto; double qps, taxa; };

/* ---- registro para achar problemas sem ver o aparelho ---- */
static FILE *reg;
static int linhas_reg;
void registra(const char *fmt, ...) {
  if (!reg || linhas_reg > 2000) return;
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  va_list ap;
  fprintf(reg, "[%ld.%03ld] ", (long)t.tv_sec, t.tv_nsec / 1000000);
  va_start(ap, fmt); vfprintf(reg, fmt, ap); va_end(ap);
  fputc('\n', reg);
  fflush(reg);
  linhas_reg++;
}

static void mostra_arquivo(const char *c, int max) {
  char b[512];
  FILE *f = fopen(c, "r");
  registra("== %s%s", c, f ? "" : " (não abriu)");
  while (f && max-- > 0 && fgets(b, sizeof b, f)) { b[strcspn(b, "\n")] = 0; registra("  %s", b); }
  if (f) fclose(f);
}
static void mostra_pasta(const char *c) {
  DIR *d = opendir(c);
  registra("== %s%s", c, d ? "" : " (não abriu)");
  for (struct dirent *e; d && (e = readdir(d)); ) if (e->d_name[0] != '.') {
    char p[600]; struct stat s;
    snprintf(p, sizeof p, "%s/%s", c, e->d_name);
    registra("  %s (%ld)", e->d_name, stat(p, &s) ? -1L : (long)s.st_size);
  }
  if (d) closedir(d);
}
static void mostra_programas(void) {
  DIR *d = opendir("/proc");
  registra("== programas abertos");
  for (struct dirent *e; d && (e = readdir(d)); ) if (e->d_name[0] >= '1' && e->d_name[0] <= '9') {
    char p[300], b[200];
    snprintf(p, sizeof p, "/proc/%s/cmdline", e->d_name);
    FILE *f = fopen(p, "r");
    if (!f) continue;
    size_t n = fread(b, 1, sizeof b - 1, f);
    fclose(f);
    if (!n) continue;
    for (size_t i = 0; i < n - 1; i++) if (!b[i]) b[i] = ' ';
    b[n] = 0;
    registra("  %s: %s", e->d_name, b);
  }
  if (d) closedir(d);
}
static void diagnostico(void) {
  char c[320];
  snprintf(c, sizeof c, "%s/diagnostico.txt", pasta_dados);
  reg = fopen(c, "w");
  registra("Comunica %s", VERSAO);
  mostra_arquivo("/proc/version", 1);
  mostra_arquivo("/proc/meminfo", 5);
}
static void diagnostico_longo(void) { /* só depois que a tela já apareceu */
  mostra_arquivo("/proc/cpuinfo", 20);
  mostra_arquivo("/proc/mounts", 20);
  mostra_arquivo("/proc/fb", 5);
  mostra_arquivo("/proc/bus/input/devices", 60);
  mostra_pasta("/tmp");
  mostra_pasta("/tmp/cubegm");
  mostra_programas();
}

/* ---- botões ---- */
static volatile uint32_t *teclas; /* memória do cubevol, usada enquanto o menu não entregar botões */
static int menu_entrega;

static void abre_teclas(void) {
  key_t k = ftok("/tmp/joy_key", 'a');
  int id = k == (key_t)-1 ? -1 : shmget(k, 4, 0);
  void *p = id < 0 ? (void *)-1 : shmat(id, NULL, SHM_RDONLY);
  teclas = p == (void *)-1 ? NULL : p;
  registra("memória dos botões: %s", teclas ? "sim" : "não");
}

static void le_botoes(unsigned *dir, unsigned *bot) {
  /* padrão libretro: 0 B, 1 Y, 2 SELECT, 3 START, 4 a 7 cima/baixo/esq/dir, 8 A, 9 X, 10 L, 11 R, 12 L2, 13 R2 */
  static const uint8_t RETRO[14] = { B_B, B_Y, B_SELECT, B_START, 0, 0, 0, 0, B_A, B_X, B_L, B_R, B_L, B_R };
  /* memória do console, segundo dois projetos que discordam nas direções (2/3 ou 4/6): aceita as duas */
  static const uint8_t CRU_DIR[16] = { [2] = CIMA, [4] = CIMA, [3] = BAIXO, [6] = BAIXO, [7] = ESQUERDA, [5] = DIREITA };
  static const uint8_t CRU_BOT[16] = { [0] = B_SELECT, [1] = B_START, [10] = B_L, [11] = B_R, [12] = B_X, [13] = B_A, [14] = B_B, [15] = B_Y };
  static unsigned antes = ~0u;
  unsigned d = 0, b = 0, cru = 0;
  if (cb_poll) cb_poll();
  if (cb_estado) {
    for (int i = 0; i < 14; i++) if (cb_estado(0, 1, 0, i)) {
      if (i >= 4 && i <= 7) d |= 1u << (i - 4); else b |= RETRO[i];
    }
    int x = cb_estado(0, 5, 0, 0), y = cb_estado(0, 5, 0, 1); /* alavanca analógica, se houver */
    if (x < -16000) d |= ESQUERDA;
    if (x > 16000) d |= DIREITA;
    if (y < -16000) d |= CIMA;
    if (y > 16000) d |= BAIXO;
    if ((d || b) && !menu_entrega) { menu_entrega = 1; registra("o menu entrega os botões"); }
  }
  if (teclas) {
    cru = *teclas & 0xFFFF;
    if (!menu_entrega) for (int i = 0; i < 16; i++) if (cru >> i & 1) { d |= CRU_DIR[i]; b |= CRU_BOT[i]; }
  }
  if ((d & (CIMA | BAIXO)) == (CIMA | BAIXO)) d &= ~(CIMA | BAIXO);
  if ((d & (ESQUERDA | DIREITA)) == (ESQUERDA | DIREITA)) d &= ~(ESQUERDA | DIREITA);
  static int vistos;
  if ((d | b << 4 | cru << 12) != antes && vistos < 400) {
    antes = d | b << 4 | cru << 12; vistos++;
    registra("botões: direções=%x botões=%02x memória=%04x", d, b, cru);
  }
  *dir = d; *bot = b;
}

/* ---- o que o menu chama ---- */
API void retro_set_environment(env_t c) { cb_env = c; }
API void retro_set_video_refresh(video_t c) { cb_video = c; }
API void retro_set_audio_sample(som1_t c) { cb_som1 = c; }
API void retro_set_audio_sample_batch(som_t c) { cb_som = c; }
API void retro_set_input_poll(poll_t c) { cb_poll = c; }
API void retro_set_input_state(estado_t c) { cb_estado = c; }
API unsigned retro_api_version(void) { return 1; }
API void retro_init(void) {}
API void retro_deinit(void) {}

API void retro_get_system_info(struct info *i) {
  i->nome = "Comunica"; i->versao = VERSAO; i->extensoes = "a26|A26"; i->caminho = 1; i->sem_extrair = 1;
}
API void retro_get_system_av_info(struct av *a) {
  static const struct av fixo = { LARG, ALT, LARG, ALT, 854.0f / 480.0f, QPS, TAXA };
  memcpy(a, &fixo, sizeof fixo);
}

API uint8_t retro_load_game(const struct jogo *j) {
  const char *p = getenv("COMUNICA_PASTA");
  char c[256] = "/mnt/sdcard/comunica";
  int formato = 2; /* RGB565 */
  if (p) t_copia(c, sizeof c, p);
  else if (access(c, F_OK) && j && j->caminho) { /* cartão montado em outro lugar: ao lado da pasta do "jogo" */
    char b[256];
    t_copia(b, sizeof b, j->caminho);
    for (int i = 0; i < 2; i++) { char *q = strrchr(b, '/'); if (q) *q = 0; }
    snprintf(c, sizeof c, "%.240s/comunica", b);
  }
  t_copia(pasta_dados, sizeof pasta_dados, c);
  diagnostico();
  int ok = cb_env ? cb_env(10, &formato) : 0;
  registra("aberto por: %s; pasta: %s; RGB565: %s", j && j->caminho ? j->caminho : "?", c, ok ? "aceito" : "recusado");
  if (!d_inicia(recursos_ini, recursos_fim - recursos_ini)) { registra("recursos estragados"); return 0; }
  registra("falas gravadas: %d", v_inicia(c));
  const Padrao padrao[2] = { { palavras_ini, palavras_fim - palavras_ini }, { infantil_ini, infantil_fim - infantil_ini } };
  dados_inicia(c, padrao);
  registra("versão %s", versao == INFANTIL ? "infantil" : "adulta");
  abre_teclas();
  telas_inicia();
  return 1;
}

/* Quanto o aparelho gasta, em microssegundos. Vai para o diagnostico.txt: é a única medida feita no console de verdade. */
static struct { const char *nome; long n, soma, maior; } GASTO[3] = { { "desenhar", 0, 0, 0 }, { "mandar a imagem", 0, 0, 0 }, { "som", 0, 0, 0 } };
static long agora_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (t.tv_sec % 1000000) * 1000 + t.tv_nsec / 1000; }
static void mede_gasto(int k, long desde) {
  long d = agora_us() - desde;
  GASTO[k].n++; GASTO[k].soma += d;
  if (d > GASTO[k].maior) GASTO[k].maior = d;
}
static void registra_gasto(void) {
  for (int k = 0; k < 3; k++) if (GASTO[k].n) registra("%s: %ld vezes, média %ld us, maior %ld us", GASTO[k].nome, GASTO[k].n, GASTO[k].soma / GASTO[k].n, GASTO[k].maior);
}

API void retro_run(void) {
  static int quadro, reenvio, longo;
  static struct timespec ini;
  static int16_t som[TAXA / QPS * 2];
  unsigned d, b;
  le_botoes(&d, &b);
  long t0 = agora_us();
  telas_quadro(d, b);
  /* O driver pode descartar um quadro se o anterior ainda não saiu: repete algumas vezes e depois de vez em quando. */
  if (telas_mudou()) { reenvio = 8; mede_gasto(0, t0); }
  if (cb_video && (reenvio > 0 || quadro % 30 == 0)) {
    t0 = agora_us();
    cb_video(tela, LARG, ALT, LARG * 2);
    if (reenvio) reenvio--;
    mede_gasto(1, t0);
  }
  t0 = agora_us();
  v_mistura(som, TAXA / QPS);
  if (v_falando()) mede_gasto(2, t0);
  if (cb_som) cb_som(som, TAXA / QPS);
  else if (cb_som1) for (int i = 0; i < TAXA / QPS; i++) cb_som1(som[2 * i], som[2 * i + 1]);

  if (quadro == 0) clock_gettime(CLOCK_MONOTONIC, &ini);
  static int medir;
  if (quadro == 3600 || quadro == 36000) medir = 1; /* com 1 e com 10 minutos de uso */
  if (medir && !v_falando()) { medir = 0; registra_gasto(); if (reg) fsync(fileno(reg)); }
  if (++quadro == 300) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    long ms = (t.tv_sec - ini.tv_sec) * 1000 + (t.tv_nsec - ini.tv_nsec) / 1000000;
    registra("300 quadros em %ld ms (o certo é 5000)", ms);
    if (!longo && !getenv("COMUNICA_PASTA")) { longo = 1; diagnostico_longo(); }
  }
}

API void retro_unload_game(void) { v_para(); dados_salva_ajustes(); dados_salva_uso(); registra_gasto(); registra("fechado pelo menu"); }
API void retro_reset(void) { telas_inicia(); }
API unsigned retro_get_region(void) { return 0; }
API uint8_t retro_load_game_special(unsigned t, const void *i, size_t n) { (void)t; (void)i; (void)n; return 0; }
API size_t retro_serialize_size(void) { return 0; }
API uint8_t retro_serialize(void *d, size_t n) { (void)d; (void)n; return 0; }
API uint8_t retro_unserialize(const void *d, size_t n) { (void)d; (void)n; return 0; }
API void retro_cheat_reset(void) {}
API void retro_cheat_set(unsigned i, uint8_t e, const char *c) { (void)i; (void)e; (void)c; }
API void *retro_get_memory_data(unsigned i) { (void)i; return NULL; }
API size_t retro_get_memory_size(unsigned i) { (void)i; return 0; }
API void retro_set_controller_port_device(unsigned p, unsigned d) { (void)p; (void)d; }
API const char *comunica_estado(void) { return telas_estado(); }
