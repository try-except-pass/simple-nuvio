// A CONFERENCIA REAL DE UMA FONTE CONTRA UMA LEGENDA (HANDOFF §4 item 2, fatia 2): "esta legenda sincroniza com ESTA
// fonte?". Le por HTTP Range a faixa de texto embutida da fonte (legref.c, fio e orcamento proprios, cancelavel) e
// compara com a legenda externa na engine do AutoSync (autosync_comparar, funcao pura): aceita = a legenda pode ser
// alinhada a esta fonte (offset, escala ou trechos), a mesma decisao que o legsync toma depois, com a fonte tocando.
//
// NAO toca o player, o overlay nem a fonte que esta tocando: so le e julga. Quem chama (fio proprio, fora do
// the start gate, issue #130) decide o que fazer com o veredito.
#ifndef NV_FONTESINC_H
#define NV_FONTESINC_H
#include "legenda.h"
#include "legref.h"
#include <stdint.h>

// Verdict of one source against one subtitle. NAO = checked and does not fit, or unreadable.
enum { FSINC_DESCONHECIDA = 0, FSINC_CONFIRMADA = 1, FSINC_NAO = 2, FSINC_PROVAVEL = 3 };

typedef struct FonteSincLeitor FonteSincLeitor;
// `ler` NULL = HTTP Range (rede.c). Cria o fio da legref; nao faz rede.
FonteSincLeitor *fontesinc_leitor_criar(LegRefLer ler, void *u);
void fontesinc_leitor_destruir(FonteSincLeitor *l);

// Compara `doc` com a referencia ja lida (fontesinc_faixa == 1), sem tocar no leitor: varias ao mesmo tempo, em fios.
// `sessao` de fontesinc_faixa tem de ser a mesma de `doc` (LegendaDocumentoInfo.sessao). Devolve FSINC_CONFIRMADA
// (aceita; *offsetMs = o aceito), FSINC_NAO (recusada) ou FSINC_DESCONHECIDA (cancelado). *motivo = texto estatico.
int fontesinc_comparar(const FonteSincLeitor *l, const LegendaDocumento *doc, int (*cancelado)(void *), void *u,
                       int *offsetMs, const char **motivo);
// A FAIXA EMBUTIDA da fonte, a referencia de fontesinc_comparar (lida uma vez por url): uma faixa de dialogo
// no idioma da pessoa DENTRO da fonte foi multiplexada com o video e nao tem como estar dessincronizada.
// Devolve 1 = veio (*idioma = o da faixa lida, a mais proxima de `idiomaRef`; *dialogo = 1 se nao e forcada nem so
// letreiros), 0 = a fonte nao deu referencia, -1 = cancelado.
// OS IDIOMAS DE AUDIO DO ARQUIVO da fonte ("it,en"), lidos so da cabeca (o mesmo Range da referencia, sem Cues nem blocos).
// 1 = leu (`audio` pode vir vazio: MP4, ou sem faixa de audio), 0 = nao deu, -1 = cancelado.
int fontesinc_audio(FonteSincLeitor *l, const char *url, uint64_t sessao, int (*cancelado)(void *), void *u,
                    char *audio, unsigned tam);
int fontesinc_faixa(FonteSincLeitor *l, const char *url, uint64_t sessao, const char *idiomaRef,
                    int (*cancelado)(void *), void *u, char *idioma, unsigned tam, int *dialogo);
// Duracao do arquivo em ms lida na cabeca (0 = nao se sabe), da ultima referencia pedida.
long fontesinc_duracao_ms(const FonteSincLeitor *l);

#endif
