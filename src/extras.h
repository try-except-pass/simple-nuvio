// O que as ABAS da tela de titulo mostram alem do elenco: notas, ficha,
// trailers e titulos relacionados.
#ifndef NV_EXTRAS_H
#define NV_EXTRAS_H
// Clear published detail/trailer data and invalidate its in-flight requests.
void extras_abrir_sessao(void);

#define EX_REL_MAX   12

// Pede tudo de um titulo. Nao bloqueia: dispara um fio. Repetir com o mesmo
// `imdb` nao refaz o pedido. `serie` decide entre filme e serie.
// `tmdbId` e o id do titulo no TMDB (0 quando nao se sabe). Serve so a COLECAO,
// que o TMDB expoe apenas por id proprio — nao ha caminho por IMDb.
void extras_pedir(const char *imdb, int serie, long tmdbId);


// FONTES DE NOTA, na ordem em que o web as lista (renderExternalRatingsRow,
// metaDetailsScreen.js:3410). Todas menos IMDb e Trakt vem do mdbList, que
// precisa da chave do dono em art/mdblist.txt; sem o arquivo elas ficam em 0 e
// a fileira mostra so as duas que temos por conta propria.
//
// As quatro ultimas (usuarios do Metacritic, MyAnimeList, Roger Ebert e a nota
// agregada do MDBList) so sao pedidas quando a pessoa as liga na linha do
// titulo (ajustes_nota_titulo): cada fonte e um POST a mais, e ninguem paga
// quatro viagens por algo que nao vai ver. No FIM do enum de proposito — o
// indice e o do vetor de notas e o das marcas.
typedef enum {
  EX_TRAKT, EX_IMDB, EX_TMDB, EX_TOMATOES, EX_AUDIENCE, EX_METACRITIC,
  EX_LETTERBOXD, EX_METAUSER, EX_MAL, EX_EBERT, EX_MDBSCORE, EX_NFONTES
} ExFonte;

// Le art/mdblist.txt. Sem ele o modulo funciona com IMDb apenas.
void extras_carregar(const char *dirArte);

// 1 quando existe chave do mdbList (conta ou art/mdblist.txt). A tela de
// Ajustes mostra so o estado — os caracteres nunca saem deste modulo.
int  extras_mdblist_tem_chave(void);

// Chave do mdblist vinda da CONTA. Mesmo motivo do TMDB: enquanto sair de
// art/mdblist.txt (que esta ate com modo 0600), o pacote distribui a chave de
// quem o montou.
void extras_definir_chave(const char *chave);

// Nota da fonte, CRUA multiplicada por 10 (o imdb vem com uma casa decimal e
// precisa caber em inteiro). 0 = nao ha. Divida por 10 e use
// extras_fonte_percentual() para saber se o resultado e "6.2" ou "66%".
int  extras_nota(int fonte);
int  extras_fonte_percentual(int fonte);
const char *extras_fonte_marca(int fonte);
// Caminho ABSOLUTO do arquivo de marca. Ver a nota em extras.c: relativo nao
// funciona porque o diretorio de trabalho do app nao e a pasta da arte.
const char *extras_caminho_marca(int fonte);
// Marca por NOME de arquivo, para as que nao sao fonte de nota.
const char *extras_caminho_marca_nome(const char *nome);

// 1 enquanto a busca de extras esta no ar.
// esqueleto em vez de secao vazia.
int  extras_carregando(void);

// NOTAS POR EPISODIO, para o painel que o web mostra em SERIE no lugar dos
// cartoes (renderSeriesRatingsPanel, metaDetailsScreen.js:3843): uma fileira de
// temporadas e uma grade de pastilhas "E<n> / nota", coloridas por faixa.
//
// Vem do TMDB, um pedido por temporada.
// 64 e nao 12: em par com CAT_TEMP_MAX (#79) — a aba de notas cortava South
// Park na T12 tambem.
#define EX_TEMP_MAX 64
#define EX_EP_MAX   30
int  extras_n_temporadas(void);
int  extras_temporada_numero(int t);
int  extras_n_eps(int t);
int  extras_ep_numero(int t, int i);
// Nota do episodio em DECIMOS (72 = 7.2); 0 = sem nota.
int  extras_ep_nota(int t, int i);

// COLECAO (franquia) do filme, para a aba que o web chama pelo nome dela.
// Vem de /movie/<id> -> belongs_to_collection -> /collection/<id>. As partes
// trazem so o id do TMDB, entao abrir uma delas passa pelo mesmo caminho do
// credito de um ator (desc_pedir_titulo_tmdb).
#define EX_COL_MAX 12
const char *extras_colecao_nome(void);
int  extras_n_colecao(void);
const char *extras_colecao_titulo(int i);
const char *extras_colecao_ano(int i);
long extras_colecao_tmdb(int i);
// Arte e texto da colecao, para o mini card da pagina e a lista da saga. As
// partes ja vem na ORDEM DA SAGA (data de lancamento; sem data no fim). URLs
// absolutas do image.tmdb.org (poster w342, fundo w780), "" quando nao ha.
// Nota da parte em DECIMOS (71 = 7.1), 0 = sem nota.
const char *extras_colecao_capa(void);
const char *extras_colecao_fundo(void);
const char *extras_colecao_sinopse(void);
const char *extras_colecao_poster(int i);
const char *extras_colecao_sinopse_parte(int i);
int  extras_colecao_nota(int i);

// PRODUTORAS E REDES, para a fileira de logos da pagina de detalhe — no web e
// o renderCompanySections ("Production"/"Network"). Vem do corpo principal
// do /movie|tv/<id>: nenhuma viagem a mais. `rede` distingue NETWORK (so
// serie) de COMPANY, que e o tipo da fonte TMDB que o OK abre no vertudo.
// logo e URL absoluta (image.tmdb.org w185) e fica "" quando o logo e .svg —
// o pacote nao decoda svg; quem desenha cai no nome.
int         extras_n_estudios(void);
// IDIOMA ORIGINAL do titulo ("it", "ja", "en"...), ou "" quando nao se sabe.
// Sai do `original_language` do TMDB, no mesmo corpo que a ficha ja baixa.
// Serve ao ajuste "Áudio: Original" — ver linguas.h.
const char *extras_idioma_original(void);
// O idioma original de QUALQUER titulo (nao so o da ficha): ver extras.c. "" = ainda nao se sabe;
// a primeira chamada poe a consulta na fila e uma seguinte ja devolve a resposta.
const char *extras_idioma_original_de(const char *imdb, int serie);
// Bloqueia (fio proprio) ate a busca do idioma terminar, `prazoMs` ou `seguir(u)` == 0; depois, o mesmo que _de.
const char *extras_idioma_original_esperar(const char *imdb, int serie, int prazoMs, int (*seguir)(void *), void *u);
// 1 = a ficha carregada (ou pedida) e do titulo `imdb` (sufixo de episodio ignorado).
int extras_e_do_titulo(const char *imdb);

const char *extras_estudio_nome(int i);
const char *extras_estudio_logo(int i);
long        extras_estudio_tmdb(int i);
int         extras_estudio_rede(int i);

// EPISODIOS JA ASSISTIDOS, do mapa local (vistoep.h).
int  extras_ep_visto(int temporada, int episodio);

// FICHA TECNICA do filme, para a secao "Detalhes do Filme".
//
// Tudo isto sai da MESMA chamada /movie/<id> que a colecao ja fazia — o corpo
// trazia status, runtime, release_date e os paises desde sempre, e o parse lia
// so belongs_to_collection e jogava o resto fora. Com
// `append_to_response=release_dates,videos` a mesma viagem passa a trazer
// tambem a classificacao etaria e os trailers. Nenhum pedido de rede novo.
//
// Vazio ("" ou 0) quando ainda nao chegou ou o TMDB nao tem o campo. Quem
// desenha deve OMITIR a linha nesse caso, nunca escrever um valor de reserva:
// ver a nota sobre a classificacao cravada em descoberta.c.
const char *extras_ficha_status(void);          // "Released", "Post Production"
int         extras_ficha_duracao(void);         // minutos; 0 = nao ha
const char *extras_ficha_paises(void);          // "United States of America, Canada"
const char *extras_ficha_classificacao(void);   // "R", "PG-13", "14"
const char *extras_ficha_digital(void);         // earliest announced digital release, ISO or empty
const char *extras_ficha_lancamento(void);      // "2026-01-15"

// TRAILERS. O id do YouTube, nome e miniatura saem do /movie/<id> ou /tv/<id>
// do TMDB (append_to_response=videos, include_video_language=<ui>,en,null);
// serie sem video na obra recua para a temporada mais recente. O card e focavel e OK abre o video no app
// nativo da plataforma: navegador do webOS (luna-send), aba do Tizen
// (window.open) ou browser do desktop (open).
#define EX_TRAILER_MAX 6
int         extras_n_trailers(void);
const char *extras_trailer_yt(int i);        // id do video ("dQw4w9WgXcQ")
void extras_trailer_audio_iso(char *dst);  // ISO de 2 letras do audio pedido ao trailer; "" no Original (so o TMDB sabe)
int extras_trailer_idioma_preferido(int i);  // 1 in the chosen non-English audio, -1 TMDB pending
const char *extras_trailer_nome(int i);      // "Official Trailer"
// URL da miniatura. Previsivel a partir do id, sem chamada de API — e o mesmo
// caminho que o web usa (metaDetailsScreen.js:5728). Passe direto a tex_obter:
// o cache de texturas baixa e guarda qualquer URL sozinho.
const char *extras_trailer_miniatura(int i);
// Abre o trailer no app nativo (browser/YouTube). Sem retorno.
void        extras_trailer_abrir(int i);

// Busca somente `videos` do TMDB para o trailer do hero. Esta fila e separada
// dos extras da pagina de detalhe: trocar o destaque nao limpa creditos,
// ficha ou trailers que outra tela ainda esta desenhando. O pedido e
// single-flight por IMDb e tem geracao, portanto uma resposta de um destaque
// antigo nunca e publicada no titulo novo.
void        extras_hero_trailer_pedir(const char *imdb, int serie, long tmdbId);
// Copia um id valido para `dst` somente quando a resposta completa pertence
// ao IMDb pedido. O snapshot sob trava evita que home combine n e ponteiro de
// duas geracoes durante uma troca A -> B -> A.
int         extras_hero_trailer_obter(const char *imdb, char *dst, unsigned cap);
int         extras_hero_trailer_idioma_preferido(const char *imdb);  // same, for the hero
#ifdef NUVIO_TRAILER_TEST
int         extras_hero_trailer_parse(const char *json, char *dst, unsigned cap);
#endif

// AGENDA DA SERIE — quando sai o proximo episodio, e a situacao da serie.
//
// Sai do MESMO corpo /tv/<id> que ja trazia redes, "mais como este" e a lista
// de temporadas: `status`, `next_episode_to_air` e `last_episode_to_air`
// sempre estiveram la e eram descartados. NENHUM PEDIDO DE REDE NOVO na
// pagina de titulo — a mesma conta da ficha tecnica do filme, acima.
//
// Vazio quando nao chegou ou quando o TMDB nao tem o campo, e ai quem desenha
// OMITE a linha. Serie encerrada devolve `status` com data vazia: e o caso em
// que a interface diz "Série encerrada" em vez de uma data inventada.
//
// Estes campos tambem sao entregues a agenda.c, que os guarda por perfil — os
// acessores aqui existem para o teste e para quem quiser o dado cru da visita
// em curso.
const char *extras_agenda_status(void);       // "Returning Series", "Ended"
const char *extras_agenda_data(void);         // "2026-09-18"; "" = nao ha
const char *extras_agenda_data_ultimo(void);  // ultimo episodio que foi ao ar
const char *extras_agenda_nome_ep(void);
int         extras_agenda_temporada(void);
int         extras_agenda_episodio(void);

// Titulos relacionados, para a aba "Mais como este".
int  extras_n_relacionados(void);
const char *extras_relacionado_titulo(int i);
const char *extras_relacionado_ano(int i);
const char *extras_relacionado_imdb(int i);
// Poster do relacionado (URL).
const char *extras_relacionado_poster(int i);
#ifdef NV_SHOT_HOOKS
void extras_shot_relacionados(const char *const *titulo, const char *const *ano,
                              const char *const *poster, int n);
void extras_shot_relacionados_ids(const char *const *titulo, const char *const *ano,
                                  const char *const *poster, const char *const *imdb,
                                  int n);
#endif


// RESUMO DE UM TITULO QUALQUER, para a extensao de informacoes do menu do
// cartaz (ctxinfo.c). NAO toca no estado da pagina de titulo (o menu abre
// tambem por cima dela): fio e cache proprios, por IMDb, o ultimo pedido
// vence. Ver a nota em extras.c. `semSinopse` = o titulo nao trouxe sinopse e
// vale a viagem ao TMDB pela do idioma da interface.
typedef struct {
  int  cru[EX_NFONTES];   // como extras_nota (cru x 10); 0 = nao ha
  int  duracao;           // minutos (filme) / do episodio (serie); 0 = nao ha
  char cert[12];          // classificacao do Trakt ("PG-13", "TV-MA")
  char status[32];        // situacao da serie no Trakt ("returning series")
  char sinopse[700];      // TMDB, no idioma da interface
  char sinopseEn[700];    // Trakt, em ingles (so quando a interface e ingles)
  int  pronto, carregando;
} ExResumo;
void extras_resumo_pedir(const char *imdb, int serie, int semSinopse);
// 1 quando ha alguma coisa (parcial ou completa) no cache para o titulo.
int  extras_resumo_obter(const char *imdb, ExResumo *saida);
// Escreve no cache sem rede (testes e capturas).
void extras_resumo_definir(const char *imdb, const ExResumo *r);

#endif
