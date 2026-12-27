// Escolha da fonte de reproducao.
//
// Duas coisas moram aqui: a REGRA de qual stream tocar quando ninguem escolhe,
// e a FOLHA que lista as fontes quando o usuario quer escolher na mao.
//
// A regra vem do dono, e a ordem importa: MP4 em 4K com Dolby Vision primeiro;
// nao havendo, o primeiro da lista. "Automatico" nunca deve travar por falta do
// preferido — um app que abre a lista de fontes toda vez que o melhor formato
// falta transfere ao usuario um trabalho que e da maquina.
//
// Lista real dos addons. Resposta vazia permanece vazia, sem fontes de exemplo.
#ifndef NV_STREAMS_H
#define NV_STREAMS_H
#include <SDL2/SDL.h>
#include <stdint.h>
#include "streamfit.h"
#include "fontefalha.h"
#include "fontefiltro.h"

// A lista cresce conforme a resposta dos addons; a UI virtualiza as linhas.

typedef struct Stream {
  char rotulo[192];     // Nome curto da fonte
  char provedor[96];
  // Origem real da instancia do addon, sem URL/token nem inferencia pelo nome.
  char addonChave[FONTEFALHA_CHAVE];
  int addonOrdem;
  // 0 = URL do addon; servico nativo + 1 quando resolvida pelo failover.
  int debridServico;
  int urlP2P; // provenance da resolucao manual; nao e servico de debrid
  // 1024 e nao 512. MEDIDO: os links de reproducao do AIOStreams tem 525 a 547
  // caracteres (dois segmentos assinados), e com 512 TODOS eram cortados em
  // silencio. O servidor entao respondia com um MP4 de aviso de 120s que TOCA
  // NORMALMENTE — o app parecia funcionar e mostrava o cartao de erro. Nao ha
  // erro para detectar nesse caminho, so o tamanho do campo.
  char url[4096];
  int  altura;          // 2160, 1080, 720...
  int  dolbyVision;
  int  dolbyAtmos;
  // AV1: so consultado pela tabela de pontuacao da VIDAA (streams.c, pontos())
  // — a Hisense nao decodifica AV1 (nem hardware nem software no navegador
  // dela). Detectado direto no texto do stream em stream_parse.c, do MESMO
  // jeito que dolbyVision/mp4 logo abaixo (nao a partir de badges_detectar).
  int  av1;
  uint64_t badges;     // classificados uma vez, nunca regex no desenho
  int  mp4;             // 1 = MP4 progressivo; 0 = HLS ou outro
  long tamanhoMB;       // 0 quando desconhecido
  // Per-file bytes declared by behaviorHints.videoSize, without rounding or
  // text/season-pack heuristics. 0 = no trustworthy exact-size provenance.
  // https://github.com/Stremio/stremio-addon-sdk/blob/master/docs/api/responses/stream.md
  uint64_t tamanhoBytes;
  // Idiomas declarados pelo addon para ESTA fonte. CSV limitado, sem inferir
  // faixas pelo nome do arquivo nem sondar o video; vazio = nao informado.
  // Legendas anexadas pelo addon tambem contam, sem afirmar que sao embutidas.
  char audioIdiomas[512];
  char legendaIdiomas[512];
  // Metadados canonicos para as exclusoes compartilhadas. Independentes dos
  // badges importados e do tamanho exato exigido pelo StreamFit.
  FonteFiltroDados filtro;
  int filtroLido;       // 1 = classificado pelo parser; 0 = origem sintetica
  char descricao[2048];
  char arquivo[512];
  // O QUE O ADDON DECLARA COMO "a mesma fonte" entre episodios:
  // behaviorHints.bingeGroup, a convencao do Stremio. Quem manda o campo
  // resolve o casamento entre episodios SEM heuristica nenhuma — e o proprio
  // addon dizendo "este stream e o mesmo daquele". Vazio e o normal: muitos
  // addons nao mandam, e fontepref.c cai na assinatura de audio quando falta.
  //
  // 128 e folga sobre o que a convencao produz ("torrentio|1080p",
  // "mediafusion|<servico>|<qualidade>"): sao rotulos de agrupamento, nao
  // texto livre. Cortado dos dois lados igual continua casando, pelo mesmo
  // motivo de FONTEPREF_TRILHA.
  char bingeGroup[128];
  // behaviorHints.videoHash (hash do OpenSubtitles) quando o addon de fonte
  // manda; vai para a busca de legendas como extra do Stremio (#201).
  char videoHash[24];
  // Torrent hash of a stream that came with no url. Such a stream is dropped
  // before it reaches the list (see fonteOferecida in streams.c).
  char infoHash[48];
  int  fileIdx;         // -1 quando o addon nao disse
  // Quantos semeiam o torrent, lido do texto do addon ("👤 12" no Torrentio).
  // So vale com temSemeadores: zero lido e zero desconhecido sao coisas
  // diferentes, e "0 seeds" e justamente o aviso que importa.
  int  semeadores, temSemeadores;
  // "sources" do stream (Stremio): trackers e nos DHT do torrent, UMA entrada
  // por linha ("tracker:udp://...", "dht:<hash>"). So serve ao P2P
  // experimental (p2p.c), que os repassa ao servidor de streaming. 640 cobre
  // uma dezena de trackers; o excedente e cortado numa entrada inteira.
  char fontes[640];
  // CABECALHOS QUE O ADDON EXIGE, de behaviorHints.proxyHeaders.request, uma
  // linha "Nome: valor" por cabecalho (o mesmo formato que rede.h aceita).
  //
  // Nao e enfeite: medido em 17/09 contra o addon do relato #, o CDN responde
  // 403 sem Referer/Origin/User-Agent e 200 com eles. Ate aqui o parser entrava
  // em behaviorHints so para pegar o bingeGroup e jogava o resto fora, entao
  // TODO addon que depende de Referer estava quebrado nos dois alvos.
  //
  // 512 cobre os tres cabecalhos da convencao com folga; addon que peca mais
  // que isso perde o excedente em vez de estourar.
  char cabecalhos[512];
  // O ADDON DIZ QUE A FONTE NAO ESTA EM CACHE NO DEBRID (o "P2P" do TorBox):
  // "⏳" do AIOStreams, "[TB download]"/"[RD download]" do Torrentio, "⬇" ou
  // "uncached" no nome/descricao. Abrir o link manda o servico BAIXAR, e o que
  // toca antes de terminar e um clipe de aviso de ~8 s (registros 1136, 2191,
  // 2501). Tambem recebe a negativa da consulta de debrid ja feita. A folha
  // poe estas no fim e o automatico as exclui; a escolha manual avisa que esta
  // baixando. Nao exclui nada: escolhida a dedo, toca como na 1.3.5.
  int  foraCache;
  // Pronta no debrid: declaracao positiva do addon ou resolucao nativa que
  // ja confirmou a disponibilidade. Zero tambem pode ser DESCONHECIDO; nao
  // inferir cache de URL direta, nome do provedor ou ausencia de foraCache.
  // So serve ao indicador/filtro da folha, nao a politica de reproducao.
  int  emCache;
  // isCached:false tambem pode vir com URL direta ainda tocavel. A negativa
  // e visual: nao muda a elegibilidade operacional de foraCache. Uma consulta
  // nativa que confirme a disponibilidade limpa esta declaracao anterior.
  int  cacheNegado;
  // Uma resposta nativa pronta e mais recente que a negativa antiga do addon.
  // So atualiza a exibicao; nao limpa foraCache nem muda as tentativas.
  int  cacheNativo;
  // A SONDA VIU A URL RESPONDER PAGINA (HTML/JSON/texto) e nao video (2.0.2,
  // naovideo.h): linha de aviso do addon. A folha a mostra apagada ("Nao e
  // video") e o automatico a pula. Marcada na verificacao, nunca no parser.
  int  naoVideo;
  int  notWebReady;     // behaviorHints: sem URL direta, so oferecer com P2P ativo
  // PACOTE DE SELOS ATIVO (selospacote.h): os filtros que casaram com esta
  // fonte, calculados UMA vez (quando a lista chega, ou quando o pacote muda;
  // `selosPacoteVer` != selospacote_versao() manda recalcular), nunca no
  // desenho. 16 = SELOS_MAX_CASADOS.
  unsigned short selosPacote[16];
  unsigned char  nSelosPacote;
  unsigned       selosPacoteVer;
  // O HASH DO TORRENT de uma fonte que JA VEM COM url (AIOStreams/MediaFusion
  // com debrid): `infoHash` acima fica vazio nelas de proposito (ele e o que
  // manda resolver no debrid local). So a lista de arquivos da fonte
  // (partes.h) le este: e um dos tres jeitos de achar o item no TorBox.
  char hashTorrent[48];
} Stream;

// Parser sem rede: o chamador libera *saida. Retorna -1 se a alocacao falhar.
int stream_extrair(const char *json, const char *provedor, Stream **saida);
// Idiomas declarados para exibicao, sem rotulo. 0 = nenhum informado.
int stream_faixas_texto(const Stream *fonte, int legendas, char *saida, unsigned tam);
void stream_filtro_dados(const Stream *fonte, FonteFiltroDados *saida);
// Capture the requested resource type before publishing its sources. Filters
// apply only to movie/series; this scope survives resolution and failover.
void stream_filtro_tipo(const char *tipo);
int stream_filtro_permite(const Stream *fonte);
int stream_filtro_bloqueou(void);
int stream_tem_idiomas(void);   // some listed source states its audio or subtitle languages
void stream_amostra_sem_filtro(int on);   // guides only: sample sources skip the viewer's saved filters
void stream_definir_atual(int indice);
int stream_atual(void);
void stream_folha_contexto(const char *texto);
// O nome do conteudo da lista (titulo do filme ou da serie), para o titulo de
// cada linha no modo "Do Nuvio" ("Silo  Temporada 2 Episodio 5"). Chamar antes
// de stream_folha_abrir; vazio cai no nome do addon.
void stream_folha_nome(const char *nome);
// Indice no catalogo do conteudo da folha (-1: canal ou nenhum), para a logo
// do titulo no lugar do nome (Ajustes > Texto das fontes > Logo do titulo).
void stream_folha_item(int indice);
int stream_folha_recarregar(void);
// Abertura animada da folha (0..1): o player apaga o OSD por baixo dela.
float stream_folha_anim(void);

// Substitui a lista do titulo corrente. Chamar quando os addons responderem.
void stream_definir_lista(const Stream *lista, int n);
// Lista reaproveitada: conserva a idade da resposta original dos addons.
// O cache de metadados nao pode dar validade nova a um link assinado antigo.
void stream_definir_lista_idade(const Stream *lista, int n, Uint32 idade);
// ACRESCENTA as fontes de UM addon a lista corrente, sem substitui-la (#221):
// a busca publica cada addon que responde. Os indices de quem ja estava NAO
// mudam (a verificacao em curso, a fonte tocando, a preferida e as excluidas
// continuam valendo); a ORDEM DE EXIBICAO e por `ordemAddon` (o indice do
// addon na lista instalada) e, dentro dele, a ordem que o addon mandou — a
// mesma da lista inteira de antes. Com a folha aberta, o foco fica no mesmo
// cartao e a rolagem compensa as linhas que entraram acima dele.
void stream_lista_acrescentar(const Stream *lista, int n, int ordemAddon);
// O addon (ordemAddon) de cada fonte, como entrou; 0 na lista inteira.
int  stream_ordem_addon(int i);
// O link tocavel da candidata i, so se ja e um link direto pronto, sem cabecalhos, de lista ainda vigente.
int  stream_sinc_link(unsigned geracao, int i, char *url, size_t tam);

// DE QUEM E A LISTA QUE ESTA EM MEMORIA — issue #101.
//
// Ate a 1.3.12 a lista aqui era global E ANONIMA: um vetor de fontes sem
// nenhum registro do episodio para o qual foi pedida. Quem a usava (a escolha
// automatica em app.c e a folha de fontes) so podia confiar que quem trocou de
// episodio tambem mandou refazer a busca. Bastava UM caminho nao mandar para o
// E6 reproduzir a fonte do E5 — sem erro nenhum no log, porque nao ha erro: a
// lista estava la, valida, do episodio errado.
//
// O alvo e o mesmo id que vai aos addons ("tt1234567:temporada:episodio", ou o
// id do canal). stream_definir_alvo carimba o PROXIMO pedido; a lista que
// chegar herda o carimbo, porque quem publica (addons.c) nao conhece o alvo em
// que o app esta — ele conhece o dele, que pode ja estar obsoleto.
//
// stream_lista_do_alvo devolve 0 tambem quando a lista esta vazia ou sem
// carimbo: em duvida a resposta e "nao e sua", e o custo de errar para este
// lado e uma busca a mais.
void stream_definir_alvo(const char *id);
int  stream_lista_do_alvo(const char *id);
// Descarta a lista porque ela e de outro alvo. `porque` so entra no log.
void stream_invalidar(const char *porque);
struct AddonsConsulta;
// Availability means an offered video source, excluding known warning URLs.
int  stream_n(void);
const Stream *stream_item(int i);
// Fileira de selos do pacote ativo (ver selospacote.h) para fora da folha, como
// o cartao "Abrindo fonte" do player: padrao em cinza `tom`, colorido em pecas.
// `stream_selos_ha` diz se ha o que desenhar (a resolucao entra); 0 de largura
// = nada, e quem chama usa a mascara de badges.h.
int   stream_selos_ha(const Stream *s);
float stream_selos_fileira(const Stream *s, float x, float y, float maxW, float h, float tom, float a);
// A mesma fileira para o que esta TOCANDO (OSD do player): o pacote ativo casado
// com `texto`, os formatos medidos pelo pipeline ("4K Dolby Vision Dolby Atmos").
// `medir` = so a largura. 0 = o pacote nao casou nada.
float stream_selos_medidos(const char *texto, float x, float y, float maxW, float h, float tom,
                           float a, int medir);

// A candidata que o automatico usaria se `atual` falhar (e nao esta excluida)
// existe e NAO e pior que ela: mesma resolucao ou maior, Dolby Vision igual ou
// melhor. 0 = nao ha proxima, ou a proxima baixaria a qualidade (#202).
int  stream_proxima_sem_perda(int atual);
// Renova somente a rota ja escolhida, sem reservar outra tentativa na
// politica. O consumidor aceita e publica a URL depois de validar o alvo.
// Fresh, independent addon query for the same VOD file; never replaces the list.
struct AddonsConsulta;
int stream_vod_renovar(const struct AddonsConsulta *consulta, const char *id, const char *tipo,
                       int indice, unsigned lista, int (*cancelado)(void *), void *ctx,
                       Stream *saida);
int stream_vod_renovada_aplicar(int indice, unsigned lista, const Stream *fonte, uint64_t sessao);
void stream_falha_identidade(const Stream *fonte, char *dst, unsigned tam);
// Exclui uma candidata que ja foi entregue ao player e travou no pipeline.
// A exclusao vale so para a lista atual; uma resposta nova limpa a memoria.
// 1 = a fonte `indice` existe e ainda nao foi descartada pelo automatico nesta lista.
int  stream_automatico_disponivel(int indice);
// O player nao conseguiu abrir a fonte; so VOD, nao canais nem simples sonda.
void stream_vod_falhou(int indice);
void stream_vod_tocou(int indice);
long stream_vod_falhou_ha(int indice);
int  stream_automatico_excluir(int indice);

// A FONTE LEMBRADA DESTE TITULO, quando ela existe nesta lista. Quem decide
// qual e (provedor + trilha de audio) e fontepref.c; aqui ela e um indice que
// a folha marca na tela. -1 desliga.
//
// A lista nova zera isto (stream_definir_lista): indice da lista de ontem
// aponta para outra fonte hoje.
void stream_preferir(int indice);
int  stream_preferida(void);

// Ha quantos ms a lista chegou. Os links de reproducao dos servicos de debrid
// sao ASSINADOS E EXPIRAM: usar um link de minutos atras faz o servidor
// redirecionar para um video de aviso ("This playback link couldn't be
// verified", 120s, 720p) que TOCA NORMALMENTE — ou seja, falha parecendo
// sucesso. Renovar antes de reproduzir e o que evita isso.
Uint32 stream_idade_ms(void);

// Ate `max` URLs (256 bytes cada; so o host importa) das primeiras fontes que o
// automatico tentaria, para aquecer.c abrir a conexao antes. Nunca resolve nada.
int  stream_urls_para_aquecer(char dst[][256], int max);
// Conferencia de uma URL avulsa, sem lista (bloqueia; chamar de fio proprio).
int  stream_url_serve(const char *url, const char *cabecalhos);
// Ganchos do endereco final (cdnlink.h): quando a verificacao (ou
// stream_url_serve) resolve uma URL que serve, chama isto com a original e o
// endereco final, para o .tpk entregar o link do CDN ao player sem pedir de
// novo. NULL fora do .tpk (o tpk.c liga) e nos testes.
extern void (*stream_cdn_lembrar)(const char *orig, const char *final, const char *cabecalhos, uint64_t sessao);

// 1 quando o texto da fonte diz "fora de cache" (ver Stream.foraCache).
// Publica para o parser e o teste; a lista ja vem com o campo preenchido.
int  stream_texto_fora_de_cache(const char *texto);

// A fonte e MP4: s->mp4 (o addon disse), ".mp4" na URL ou ".mp4" no rotulo.
// UMA resposta para o cartao (MP4/MKV) e para o anuncio ao video
// (video_definir_mp4), que decide se a tela/sonda do Dolby Vision em MKV entra.
int  stream_e_mp4(const Stream *s);

unsigned stream_lista_geracao(void);

// --- folha de fontes (a lista que sobe por cima do player/detalhe) ---
void stream_folha_abrir(void);
// Root feeds an actual movie/episode metadata runtime or measured media
// duration for this exact target. Never supply PLR_DUR_PADRAO, a season's
// total runtime or a guessed "45 minutes". 0/unknown clears provenance.
// Thread-safe; a sheet already open keeps its frozen duration/speed data.
// SF_DUR_METADATA and SF_DUR_MEDIA are stored apart; 0 clears only the one
// named, SF_DUR_DESCONHECIDA clears both. Media beats metadata of the target.
void stream_fit_duracao(const char *alvo, double segundos, StreamfitDuracao origem);
// The metadata running time reported for this target, in seconds; 0 unknown.
double stream_fit_runtime(const char *alvo);
// Catalog runtime lookup used when the sheet opens and no pushed value
// exists for the target. Called on the UI thread with the exact target id;
// must answer 0 unless it can prove the runtime belongs to that id.
void stream_fit_fonte_metadados(double (*fonte)(const char *alvo));
// Frozen classification of an existing source while the sheet is open.
// Returns unknown without evidence. For UI, demand is an estimate, not a
// guarantee; the caller can display age, budget and diagnostic origin.
StreamfitClasse stream_fit_folha_estado(int indice, StreamfitResultado *saida);
// Medida de rede REAL do host de `s`, agora (cartao de "Abrindo fonte" expandido).
// 0 = sem medida: l1/l2 vazias.
int stream_fit_abrindo(const Stream *s, char *l1, size_t n1, char *l2, size_t n2);
int  stream_folha_aberta(void);
// DETALHES DA FONTE (#355): modal sobre a folha com o texto inteiro do addon.
// Abre com Info / AMARELA / I na linha em foco; enquanto aberta ela come o
// teclado (Voltar/OK fecham so ela).
int  stream_detalhe_aberto(void);
const char *stream_detalhe_texto(void);          // a descricao ja limpa (para testes)
int  stream_detalhe_tecla_abre(const SDL_Event *e);
// QUANTAS LINHAS A FOLHA MOSTRA AGORA — issue #132 ("so 1 fonte listada"). A
// folha lista a lista INTEIRA de stream_definir_lista; so os filtros que a
// pessoa liga NA PROPRIA FOLHA (provedor, "MP4") tiram linha. A verificacao do
// automatico, "Fonte automatica" (Melhor/Primeira da lista), as candidatas que
// falharam (stream_automatico_excluir) e a fonte fora de cache NAO escondem
// nada. tests/fontes_lista.sh prende isso; abrir a folha escreve a contagem no
// log ("[fonte] folha: N de M na lista"), para o proximo relato dizer onde caiu.
int  stream_folha_n(void);
void stream_folha_evento(const SDL_Event *e);
void stream_folha_atualizar(float dt, Uint32 agora);
void stream_folha_desenhar(Uint32 agora);
// Devolve 1 uma vez quando o usuario escolheu, com o indice em *escolhido.
int  stream_folha_escolheu(int *escolhido);


#endif
