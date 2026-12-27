# Logic tests

    bash tests/run.sh             # everything, under 2 minutes after a small change
    bash tests/run.sh subtitle    # one area: source audio subtitle language redaction secrets
    bash tools/docker/run.sh 'bash tests/run.sh'    # the same on Linux

The app is compiled once per platform into `build/test/<os>/libapp.a`; each area
links one program from it and they run in parallel. No server keys are used.

The three selectors are in `src/select*.c` (interface: `src/select.h`). They only
decide, so these tests give them a made-up list of streams and check the answer.

## Rules and their tests

| Rule | In plain words | Tests |
|---|---|---|
| R1 | Take the add-on's list in order; skip filtered, notice, uncached and torrent entries | source: `R1_skips_...` |
| R2 | Play the first stream at once, check while it plays | source: `R2_plays_first_...` (2) |
| R3 | Broken or partial link: next at once; one that had played is retried once, unless it is under a third of the running time | source: `R3_...` (6) |
| R4 | Give up after 6 broken links | source: `R4_gives_up_...` |
| R5 | A hand-picked stream is kept while it works (only its subtitles are searched); a hand-picked subtitle keeps the stream too. A broken pick moves on from its place downwards | source: `R5_hand_pick_...`, `R5_hand_picked_subtitle_...` |
| R6 | Audio is the original language; the add-on's word beats the file's tracks | audio: `R6_...` (2); source: `R6_addon_audio_...`; language: `R6_same_spoken_language_...` |
| R7 | Best original track the device can play, never commentary, Dolby Vision before TrueHD | audio: `R7_...` (3) |
| R8 | Original language unknown: default audio and say so; subtitles still ranked | source: `R8_...`; audio: `R8_...`; language: `R8_tags_...`; audio: `R8_placeholder_original_...` |
| R9 | No stream from the start down has original audio: stop and say so | source: `R9_...` (3); audio: `R9_no_original_track_...`, `R9_only_dubs_...`, `R9_untagged_track_...` |
| R10 | Six levels: confirmed, probably, untested; main before second at each step | subtitle: `R10_...` (4) |
| R11 | A subtitle that did not fit is discarded | subtitle: `R11_...` |
| R12 | Best level wins, then the first in the list; signs-only is not full | source: `R12_...`; subtitle: `R12_...` (2) |
| R13 | Check the playing stream and the next 3, then 3 more while nothing is level 1-4 | source: `R13_...` (3) |
| R14 | One switch, only to a strictly better level 1-4, or to original audio; without original audio the first one confirmed in sync is enough once none before it is still being checked | source: `R14_...` (4) |
| R15 | 90 s limit; keeps going while no original audio is found | source: `R15_...` (3) |
| R16 | Nothing reaches 1-4: best subtitle with "unconfirmed" | subtitle: `R16_...` |
| R17 | Best guess shown at once, then corrected | subtitle: `R17_...` |
| R18 | Failed or damaged subtitles, search again 6 times, all fail sync | subtitle: `R18_...` (5) |
| R19 | Stream cannot deliver its level: rank and switch again | source: `R19_...` |
| R20 | Original = main language: forced only, streams in list order | source: `R20_...`; subtitle: `R20_...` |
| R21 | Languages come from settings; exact beats general at the same level | subtitle: `R21_...` (2); language: `R21_...` (3) |
| R22 | A hand-picked subtitle does not stop the checks | subtitle: `R22_...` |
| R23 | Remembered stream, subtitle, delay and hand-picked audio are reused | source: `R23_...` (2); subtitle: `R23_...`; audio: `R23_...` (2) |
| R24 | Next episode starts with the same add-on and release group | source: `R24_...` |
| R25 | OK held while playing: the best stream already checked, else the next in the list; the one left is a last resort for that title | source: `R25_...` (7) |
| R26 | A file whose year (film) or episode number (same season) is clearly another title's is a last resort; a different name is no evidence | source: `R26_...` (4), `R25_R26_...` |
| - | No secrets in logs or packages | redaction: 2; `tests/secrets.sh` |

## The long run (Windows)

    bash tests/long.sh                  # quick suite, build, real playback
    bash tests/long.sh film-english     # one case

`tests/long.py` starts the built app muted, with the signed-in account and live
add-ons, opens titles through the app's key door and reads its log. The stream and
subtitle memory files are put back after the run. Plays land
in the history. Each failure is retried once and labelled `provider`, `app` or
`?` (read the log). Logs, redacted: `build/longtest/`. It needs no setting
changed: `NUVIO_SUBS` (default `pt-PT,en`) stands in for the subtitle
languages. Not covered: a stream picked by hand (R5), sound and picture.

## What these tests cannot show

They check decisions, not the player. These need the long run or your eyes:

- R2: that checking while playing does not stutter or delay the picture.
- R3: that a real dead or cut link is detected, and how fast.
- R7: that the device really plays the chosen track (DTS and TrueHD on the TV
  are unproven).
- R10: that "probably" clues (same length, same file name) really mean in sync.
  Unproven.
- R15: how long ranking takes with real add-ons.
- R6: where the original language comes from (TMDB, then Wikidata and Cinemeta).
  That lookup is not part of a selector.
- Every on-screen notice (R8, R9, R16, R18): the selectors only say it is due.
