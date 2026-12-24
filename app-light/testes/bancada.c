/* Bancada de testes: faz o papel do menu do console, no PC ou no emulador de MIPS.
 * uso: bancada programa.so < roteiro
 *   j CIMA/BAIXO/ESQ/DIR (combinações com +)  empurra o joystick e solta (com calma: 14 quadros solto)
 *   s DIR N                                    segura N quadros e solta
 *   b [A|B|X|Y|START|L|R|SELECT]               aperta e solta (A se não disser)
 *   m N        aperta por N quadros
 *   w N        espera N quadros
 *   f ARQ      salva a tela em PPM
 *   e          mostra o estado em JSON
 *   som ARQ    começa a gravar o som em PCM
 *   macaco N SEMENTE   N quadros de uso ao acaso
 *   tempo      mostra o tempo por quadro
 *   resumo     mostra um número que muda se qualquer ponto da imagem mudar
 *   mede       o mesmo, só dos quadros em que a imagem mudou (o custo de desenhar) */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static uint16_t tela[854 * 480];
static unsigned botoes; /* um bit por botão libretro */
static uint16_t antes[854 * 480];
static long enviados, quadros, mudados; static double soma_mudados, maior_mudado; static unsigned long picos; static double soma, maior; static FILE *som;
static int env(unsigned c, void *d) { return c == 10 && *(int *)d == 2; }
static void video(const void *p, unsigned w, unsigned h, size_t passo) {
  if (w != 854 || h != 480 || passo != 1708) { fprintf(stderr, "imagem errada %ux%u %zu\n", w, h, passo); exit(2); }
  memcpy(tela, p, sizeof tela); enviados++;
}
static size_t audio(const int16_t *s, size_t n) {
  if (som) fwrite(s, 4, n, som);
  for (size_t i = 0; i < n; i++) if (s[2 * i] > 30000 || s[2 * i] < -30000) picos++;
  return n;
}
static void poll(void) {}
static int16_t estado(unsigned porta, unsigned disp, unsigned ind, unsigned id) { (void)ind; return porta == 0 && disp == 1 && id < 16 ? botoes >> id & 1 : 0; }
static void (*roda)(void);
static const char *(*est)(void);
static double agora(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void anda(int n) {
  while (n-- > 0) {
    double a = agora(); roda(); a = agora() - a;
    soma += a; if (a > maior) maior = a; quadros++;
    if (!memcmp(antes, tela, sizeof tela)) continue;
    memcpy(antes, tela, sizeof tela); mudados++; soma_mudados += a; if (a > maior_mudado) maior_mudado = a;
  }
}
static unsigned nome(const char *s) {
  static const struct { const char *n; int b; } N[] = { { "CIMA", 4 }, { "BAIXO", 5 }, { "ESQ", 6 }, { "DIR", 7 }, { "A", 8 }, { "B", 0 }, { "X", 9 }, { "Y", 1 }, { "START", 3 }, { "SELECT", 2 }, { "L", 10 }, { "R", 11 } };
  unsigned r = 0; char c[64]; snprintf(c, sizeof c, "%s", s);
  for (char *p = strtok(c, "+"); p; p = strtok(NULL, "+")) for (size_t i = 0; i < sizeof N / sizeof *N; i++) if (!strcmp(N[i].n, p)) r |= 1u << N[i].b;
  return r;
}
#define P(n) (*(void **)&n##_ = dlsym(h, "retro_" #n), n##_ ? 0 : (fprintf(stderr, "falta retro_" #n "\n"), exit(2), 0))
int main(int c, char **v) {
  void *h = dlopen(v[c > 1 ? 1 : 0], RTLD_NOW);
  if (!h) { fprintf(stderr, "%s\n", dlerror()); return 2; }
  static const char *const TODAS[] = { "set_environment", "set_video_refresh", "set_audio_sample", "set_audio_sample_batch", "set_input_poll", "set_input_state", "init", "deinit", "api_version", "get_system_info", "get_system_av_info", "set_controller_port_device", "reset", "run", "serialize_size", "serialize", "unserialize", "cheat_reset", "cheat_set", "load_game", "load_game_special", "unload_game", "get_region", "get_memory_data", "get_memory_size" };
  for (size_t i = 0; i < sizeof TODAS / sizeof *TODAS; i++) { char n[64]; snprintf(n, sizeof n, "retro_%s", TODAS[i]); if (!dlsym(h, n)) { fprintf(stderr, "falta %s\n", n); return 2; } }
  void (*set_environment_)(void *), (*set_video_refresh_)(void *), (*set_audio_sample_batch_)(void *), (*set_input_poll_)(void *), (*set_input_state_)(void *), (*init_)(void), (*run_)(void), (*unload_game_)(void), (*get_system_av_info_)(void *);
  uint8_t (*load_game_)(const void *);
  P(set_environment); P(set_video_refresh); P(set_audio_sample_batch); P(set_input_poll); P(set_input_state); P(init); P(run); P(unload_game); P(load_game); P(get_system_av_info);
  *(void **)&est = dlsym(h, "comunica_estado");
  set_environment_(env); set_video_refresh_(video); set_audio_sample_batch_(audio); set_input_poll_(poll); set_input_state_(estado);
  init_();
  struct { const char *p; const void *d; size_t t; const char *m; } j = { "/mnt/sdcard/ATARI/Comunica.A26", 0, 0, 0 };
  double t0 = agora();
  if (!load_game_(&j)) { fprintf(stderr, "não abriu\n"); return 2; }
  struct { uint32_t w, h, mw, mh; float a; double q, t; } av; get_system_av_info_(&av);
  if (av.w != 854 || av.h != 480 || av.q != 60 || av.t != 44100) { fprintf(stderr, "medidas erradas\n"); return 2; }
  double abrir = agora() - t0;
  roda = run_;
  char l[400], a[300], b[60]; int n;
  while (fgets(l, sizeof l, stdin)) {
    l[strcspn(l, "\n")] = 0; a[0] = b[0] = 0;
    if (!*l || *l == '#') continue;
    if (sscanf(l, "j %299s", a) == 1) { botoes = nome(a); anda(8); botoes = 0; anda(14); }
    else if (sscanf(l, "s %299s %d", a, &n) == 2) { botoes = nome(a); anda(n); botoes = 0; anda(6); }
    else if (l[0] == 'b' && (l[1] == ' ' || !l[1])) { botoes = nome(l[1] ? l + 2 : "A"); anda(6); botoes = 0; anda(24); }
    else if (sscanf(l, "macaco %d %59s", &n, b) == 2) {
      srand(atoi(b)); unsigned ant = 0;
      while (n > 0) { int k = 1 + rand() % 20; botoes = rand() % 3 ? rand() % 5 ? 1u << (rand() % 5 == 0 ? 8 : 4 + rand() % 4) : rand() & 0xFFFF : 0; if (rand() % 4 == 0) botoes = ant; ant = botoes; anda(k); n -= k; }
      botoes = 0; anda(30);
    }
    else if (sscanf(l, "m %d", &n) == 1) { botoes = nome("A"); anda(n); botoes = 0; anda(24); }
    else if (sscanf(l, "w %d", &n) == 1) anda(n);
    else if (sscanf(l, "som %299s", a) == 1) { if (som) fclose(som); som = strcmp(a, "fim") ? fopen(a, "wb") : NULL; }
    else if (sscanf(l, "f %299[^\n]", a) == 1) {
      FILE *f = fopen(a, "wb"); if (!f) return 2;
      fprintf(f, "P6\n854 480\n255\n");
      for (int i = 0; i < 854 * 480; i++) { int p = tela[i], r = p >> 11, g = p >> 5 & 63, z = p & 31; fputc(r << 3 | r >> 2, f); fputc(g << 2 | g >> 4, f); fputc(z << 3 | z >> 2, f); }
      fclose(f);
    }
    else if (!strcmp(l, "e")) { puts(est()); fflush(stdout); }
    else if (!strcmp(l, "tempo")) { printf("{\"abrir_ms\":%.0f,\"media_ms\":%.2f,\"maior_ms\":%.1f,\"quadros\":%ld,\"enviados\":%ld,\"picos\":%lu}\n", abrir, soma / (quadros ? quadros : 1), maior, quadros, enviados, picos); fflush(stdout); soma = maior = 0; quadros = 0; }
    else if (!strcmp(l, "resumo")) { uint64_t x = 14695981039346656037ull; for (int i = 0; i < 854 * 480; i++) x = (x ^ tela[i]) * 1099511628211ull; printf("%016llx\n", (unsigned long long)x); fflush(stdout); }
    else if (!strcmp(l, "mede")) { printf("{\"desenhos\":%ld,\"media_ms\":%.3f,\"maior_ms\":%.3f}\n", mudados, soma_mudados / (mudados ? mudados : 1), maior_mudado); fflush(stdout); soma_mudados = maior_mudado = 0; mudados = 0; }
    else { fprintf(stderr, "comando desconhecido: %s\n", l); return 2; }
  }
  unload_game_();
  return 0;
}
