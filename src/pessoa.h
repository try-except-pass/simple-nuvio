// Ficha de uma PESSOA do elenco e a filmografia dela.
//
// E o `openCastDetail` do app web (metaDetailsScreen.js:6165), que abre a tela
// castDetailScreen com /person/<id>?append_to_response=combined_credits do
// TMDB. O port mostrava o elenco e parava ali: clicar num rosto nao levava a
// lugar nenhum.
#ifndef NV_PESSOA_H
#define NV_PESSOA_H

// A busy actor has a few hundred credits in TMDB: all of them are kept (it was 24, the most popular only).
#define PES_MAX 600

// Pede a ficha de `tmdbId`. Nao bloqueia. Reuses a completed matching id.
// Com `tmdbId` 0, chame pessoa_contexto_titulo antes: resolve pelo TMDB
// (creditos deste titulo, depois /search/person pelo nome exato).
void pessoa_pedir(long tmdbId, const char *nomeConhecido, const char *foto);
void pessoa_contexto_titulo(const char *imdb, const char *tipo);

// 1 quando ja ha o que desenhar.
int  pessoa_pronta(void);
// Latest request failed; selecting the person again retries it.
int pessoa_falhou(void);
const char *pessoa_nome(void);
const char *pessoa_foto(void);
// "Atuacao", "Direcao"... o known_for_department do TMDB, traduzido.

// Filmografia, ja ordenada por popularidade (a mesma ordem do web).
int  pessoa_n_creditos(void);
const char *pessoa_credito_titulo(int i);
const char *pessoa_credito_ano(int i);
const char *pessoa_credito_poster(int i);
// IMDb id do titulo, quando o TMDB informa; vazio quando nao. Sem ele nao ha
// como abrir a pagina do titulo, entao o cartao fica so como informacao.
const char *pessoa_credito_imdb(int i);
// Id do titulo no TMDB e "movie"/"tv". O credito de combined_credits NAO traz
// imdb_id; e por estes dois que se chega ao id que o Cinemeta entende.
long pessoa_credito_tmdb(int i);
const char *pessoa_credito_tipo(int i);

// Reads `combined_credits.cast` from a /person/<id> body into the filmography: duplicates out, most
// popular first. Returns how many were kept. Public for the logic test and the guide sample.
int  pessoa_ler_creditos(const char *corpo);
// The removal guide's sample: a made-up actor with `n` credits, nothing from the network.
void pessoa_amostra(int n);

#endif
