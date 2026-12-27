// The three selectors: source, audio, subtitle. They only decide. No network,
// file, player or clock: everything comes in as arguments. Rules R1-R26 are in
// tests/README.md.
#ifndef NV_SELECT_H
#define NV_SELECT_H
#include "audioescolha.h"

// ------------------------------------------------------------ inputs

// BROKEN: the player found it dead. NO_ANSWER: the background probe got nothing
// in its few seconds, which a slow debrid link also does.
enum { SEL_LINK_UNKNOWN = 0, SEL_LINK_OK, SEL_LINK_BROKEN, SEL_LINK_NO_ANSWER };
enum { SEL_SUB_UNTESTED = 0, SEL_SUB_SYNCED, SEL_SUB_NOFIT, SEL_SUB_FAILED, SEL_SUB_DAMAGED };
// NOFIT = compared and did not fit. FAILED = download or sync run failed.
// DAMAGED = it loads but the text is broken (R18).

typedef struct {
  const char *id;       // same add-on subtitle = same id on every stream
  const char *lang;     // tag as the add-on or the file gives it
  const char *name;     // add-on file name; "" for built-in tracks
  int embedded, forced, signsOnly;
  int sdh;              // for the hearing impaired: only when there is no plain one as good
  int check;            // SEL_SUB_*, against the stream that holds this entry
} SelSub;

typedef struct {
  // from the add-on list
  int notice, uncached, torrentOnly, filtered;   // R1
  const char *addonAudio;   // "en,pt-BR"; "" = the add-on does not say
  const char *filename;     // release file name, "" unknown
  // from the checks so far
  int link;                 // SEL_LINK_*
  int played, retried;      // R3
  long durationMs;          // 0 unknown
  const char *fileAudio;    // NULL = file not read yet; "" = read, no tags
  int checked;              // subtitle checks on this stream are finished
  // R25, R26: only used when nothing else is left
  int left;                 // the person held OK to leave it, for this title
  int otherTitle;           // its file name says another film or episode
  const SelSub *subs;       // add-on order; embedded ones flagged
  int nSubs;
} SelStream;

typedef struct {
  const SelStream *streams; // add-on order, unfiltered
  int n;
  const char *originalLang; // "" unknown
  const char *sub1, *sub2;  // settings; "" or "none" = not set
} SelContext;

// ------------------------------------------------------------ levels (R10)

enum {
  SEL_L_MAIN_SYNCED = 1, SEL_L_SECOND_SYNCED, SEL_L_MAIN_PROBABLY, SEL_L_SECOND_PROBABLY,
  SEL_L_MAIN_UNTESTED, SEL_L_SECOND_UNTESTED, SEL_L_NONE
};

// Best level stream i can deliver. *exact (may be NULL) = its tag is exact (R21).
int sel_stream_level(const SelContext *c, int i, int *exact);
// 1 = original-language audio, 0 = other languages only, -1 = not known yet.
int sel_stream_audio(const SelContext *c, int i);
// Original language equals the main subtitle language: forced subtitles only (R20).
int sel_forced_only(const SelContext *c);

// ------------------------------------------------------------ source

#define SEL_LIMIT_MS 90000L   // R15
#define SEL_BROKEN_MAX 6       // R4
#define SEL_CHECK_MAX 4        // the playing stream and the next 3 (R13)

typedef struct {
  SelContext c;
  int current;        // playing stream, -1 = nothing yet
  int picked;         // stream picked by hand, -1 = none (R5): never switched away from while it works
  int subPicked;      // a subtitle was picked by hand: the playing stream is kept, nothing is checked (R5)
  int preferred;      // next episode: same add-on and release group, -1 (R24)
  int remembered;     // last stream used for this title, -1 (R23)
  int runtimeSec;     // 0 unknown
  long elapsedMs;     // since playback was asked for
  long limitMs;       // 0 = SEL_LIMIT_MS
  long deadlineMs;    // 0 on the first call, then the last out.deadlineMs
  int switched;       // the one switch was used (R14)
  int chosenLevel;    // level the current stream was chosen for, 0 = none (R19)
  int askedNext;      // the person asked for another stream than `current` (R25)
} SelSourceIn;

enum { SEL_KEEP = 0, SEL_PLAY, SEL_RETRY, SEL_SWITCH, SEL_GIVE_UP, SEL_NO_ORIGINAL };

typedef struct {
  int action;               // SEL_*
  int index;                // PLAY, RETRY, SWITCH: which stream
  int level;                // level of that stream; SEL_KEEP: of the current one
  int check[SEL_CHECK_MAX]; // streams to check now
  int nCheck;
  int searching;            // still looking for something better
  int regain;               // SWITCH made under R19: does not use up the one switch
  int originalUnknown;      // R8: say so
  long deadlineMs;
} SelSourceOut;

void sel_source(const SelSourceIn *in, SelSourceOut *out);

// ------------------------------------------------------------ subtitle

#define SEL_SEARCH_MAX 6   // R18

typedef struct {
  SelContext c;
  int current;                // playing stream
  const char *rememberedId;   // "" or NULL = none (R23)
  int rememberedDelayMs;
  int searches;               // searches done so far that found nothing
  int searching;              // sel_source is still looking
} SelSubIn;

typedef struct {
  int index;          // into streams[current].subs; -1 = none
  int level;          // SEL_L_*
  int delayMs;
  int unconfirmed;    // R16: show the notice
  int searchAgain;    // R18: nothing found, ask the add-ons again
  int allFailed;      // R18: every subtitle failed the sync test: play without and say so
} SelSubOut;

void sel_subtitle(const SelSubIn *in, SelSubOut *out);

// ------------------------------------------------------------ audio

typedef struct {
  AudioCand t;        // language, codec, label, channels, playable, dts, number
  const char *name;   // track name from the file, may be NULL
  int commentary;     // the file flags it as a commentary; name and label are read too
} SelTrack;

typedef struct {
  const SelTrack *tracks;
  int n;
  const char *originalLang;          // "" unknown
  const AudioLembrada *remembered;   // hand-picked track for this series, or NULL (R23)
  const char *binge;                 // bingeGroup of the playing stream
  int dolbyVision;                   // the video is Dolby Vision
  int dvDropsTrueHd;                 // this device loses Dolby Vision on TrueHD (R7)
} SelAudioIn;

enum { SEL_AUDIO_DEFAULT = 0, SEL_AUDIO_REMEMBERED, SEL_AUDIO_ORIGINAL, SEL_AUDIO_UNKNOWN, SEL_AUDIO_MISSING };

typedef struct {
  int index;    // track to select, -1 = leave the file's default
  int why;      // SEL_AUDIO_*; UNKNOWN = original language not known (say so), MISSING = no original track
} SelAudioOut;

void sel_audio(const SelAudioIn *in, SelAudioOut *out);

#endif
