// Throughput summary (streamfit.c), Mbps text and URL helpers.
#ifndef NV_VAZAO_H
#define NV_VAZAO_H
#include <stddef.h>

// Amostras por fonte (1 por segundo) e no total (3 fontes).
#define VAZAO_SEG_MAX     16
#define VAZAO_FONTES_MAX  3
#define VAZAO_AMOSTRAS_MAX (VAZAO_SEG_MAX * VAZAO_FONTES_MAX)

typedef struct {
  int n;            // amostras usadas
  int medianaKbps;
  int p20Kbps;
  int otimoKbps;    // p20 x 0,75
  int maximoKbps;   // mediana x 0,9
} VazaoResumo;

// Mediana e p20 (posicao mais proxima: o valor na posicao ceil(0,2 n) da
// lista ordenada) das amostras em kbps. Amostra negativa e ignorada; zero
// CONTA — um segundo sem byte nenhum e exatamente o trecho ruim que o otimo
// precisa enxergar. Devolve 0 (e zera `r`) sem amostra valida.
int vazao_resumir(const int *kbps, int n, VazaoResumo *r);

// "38" / "4,5" / "0,8": uma casa abaixo de 10, inteiro dali para cima.
// `sep` e o separador decimal do idioma (',' ou '.').
void vazao_fmt_mbps(char *dst, size_t n, int kbps, char sep);

// Endereco de AVISO e nao de conteudo, o mesmo criterio da verificacao de
// fonte (streams.c) mais os clipes de erro que o player descarta pela duracao:
// slate do AIOStreams/ElfHosted, downloading.mp4 do Debridio e os clipes por
// codigo de erro do static.debridio.com. Medir um desses mediria o servidor de
// aviso, nao a fonte.
int vazao_url_aviso(const char *url);

// Host publico de um link para a TELA e o RELATORIO: so "host[:porta]", sem
// esquema, sem usuario:senha@, sem caminho, consulta ou fragmento — a chave do
// debrid vai no caminho. Devolve 0 (dst vazio) sem "://".
int vazao_host_publico(const char *url, char *dst, size_t n);

#endif
