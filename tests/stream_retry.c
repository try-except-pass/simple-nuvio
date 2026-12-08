// Regressao do fallback automatico: uma fonte que travou nao pode ser
// escolhida de novo enquanto ainda ha candidatas melhores na mesma lista.
#include "streams.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void fonte(Stream *s, const char *url, int altura, int mp4) {
  memset(s, 0, sizeof *s);
  snprintf(s->url, sizeof s->url, "%s", url);
  snprintf(s->rotulo, sizeof s->rotulo, "Fonte %d", altura);
  s->altura = altura;
  s->mp4 = mp4;
}

int main(void) {
  Stream lista[3];
  fonte(&lista[0], "https://fonte.invalid/4k.mp4", 2160, 1);
  fonte(&lista[1], "https://fonte.invalid/1080.mp4", 1080, 1);
  fonte(&lista[2], "https://fonte.invalid/720.mp4", 720, 1);
  stream_definir_lista(lista, 3);
  assert(stream_automatico() == 0);
  assert(stream_automatico_excluir(0) == 1);
  assert(stream_automatico() == 1);
  assert(stream_automatico_excluir(1) == 1);
  assert(stream_automatico() == 2);
  assert(stream_automatico_excluir(2) == 1);
  assert(stream_automatico() == -1);
  stream_definir_lista(lista, 3);
  assert(stream_automatico() == 0);
  puts("stream_retry: fonte falha e a proxima candidata assume");

  // FORA DE CACHE NO DEBRID (o "⏳" do AIOStreams, registro 1163): o
  // automatico prefere a cacheada, mesmo de resolucao menor, e a fora de cache
  // continua na fila como ultima opcao.
  fonte(&lista[0], "https://aio.invalid/p/4k", 2160, 1);
  lista[0].foraCache = 1;
  fonte(&lista[1], "https://aio.invalid/p/1080", 1080, 1);
  fonte(&lista[2], "https://aio.invalid/p/720", 720, 1);
  lista[2].foraCache = 1;
  stream_definir_lista(lista, 3);
  assert(stream_automatico() == 1);
  assert(stream_automatico_excluir(1) == 1);
  // #402: fora de cache nunca e escolha automatica (abrir so manda baixar no
  // debrid e nao toca). Continua na folha para a escolha manual.
  assert(stream_automatico() < 0);
  puts("stream_retry: automatico prefere a cacheada; fora de cache nunca e automatica");


  // IRMAS (logs 10384/10414 do .tpk 1.6.0): tres links "4KHDHub 4K" do mesmo
  // addon e um de outro. Falhou o primeiro: as irmas saem juntas e a proxima
  // tentativa vai ao outro addon, nao a um link que falha igual.
  { Stream l[4];
    fonte(&l[0], "https://a.invalid/1", 2160, 1);
    fonte(&l[1], "https://b.invalid/2", 2160, 1);
    fonte(&l[2], "https://c.invalid/3", 2160, 1);
    fonte(&l[3], "https://d.invalid/4", 1080, 1);
    for (int i = 0; i < 3; i++) {
      snprintf(l[i].rotulo, sizeof l[i].rotulo, "4KHDHub 4K");
      snprintf(l[i].provedor, sizeof l[i].provedor, "Nuvio Streams");
    }
    snprintf(l[3].provedor, sizeof l[3].provedor, "Outro");
    stream_definir_lista(l, 4);
    assert(stream_automatico_excluir(0) == 1);
    assert(stream_automatico_excluir_irmas(0) == 2);
    assert(stream_automatico() == 3);
    // Addon so, todos com o mesmo nome: as irmas FICAM, uma de cada vez.
    snprintf(l[3].provedor, sizeof l[3].provedor, "Nuvio Streams");
    snprintf(l[3].rotulo, sizeof l[3].rotulo, "4KHDHub 4K");
    stream_definir_lista(l, 4);
    assert(stream_automatico_excluir(0) == 1);
    assert(stream_automatico_excluir_irmas(0) == 0);
    assert(stream_automatico() >= 1);
  }
  puts("stream_retry: player nao conectou num link, as irmas do mesmo addon saem junto");

  // Only ready links are offered: no torrent engine and no in-app debrid.
  { Stream l[4];
    fonte(&l[0], "https://addon.invalid/resolve/realdebrid/a.mkv", 1080, 0);
    fonte(&l[1], "", 2160, 0);
    snprintf(l[1].infoHash, sizeof l[1].infoHash, "dd8255ecdc7ca55fb0bbf81323d87062db1f6d1c");
    fonte(&l[2], "https://addon.invalid/b.mkv", 720, 0);
    l[2].notWebReady = 1;
    fonte(&l[3], "http://127.0.0.1:11470/hash/0", 720, 0);
    l[3].notWebReady = 1;
    stream_definir_lista(l, 4);
    assert(stream_n() == 2);
    for (int i = 0; i < stream_n(); i++)
      assert(!strncmp(stream_item(i)->url, "https://addon.invalid/", 22));
  }
  puts("stream_retry: infoHash-only and local-engine streams are skipped; add-on links stay");
  return 0;
}
