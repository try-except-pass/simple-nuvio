// ONE DOOR FOR EVERY ADD-ON SUBTITLE DOWNLOAD.
//
// The player, the second subtitle and the check that looks for one in sync each downloaded on their own, the same files
// more than once and several at a time. OpenSubtitles answered 429 (too many requests), or 200 with a "subtitle" of one
// line saying "error getting sub ... sub id N", which was shown as the real one: every other line was missing.
// Here: one request at a time to each server with a pause between them, what already came is not asked for again, and a refusal or an
// error notice waits and tries again.
#ifndef NV_SUBFETCH_H
#define NV_SUBFETCH_H
// Blocks (never call it from the drawing thread). A copy of the body, ended by a zero and freed by the caller, or NULL.
// SUB_URGENT: what the person is waiting for goes before the background check, which gives its place up even half way.
// SUB_SECURE: a server whose certificate is not valid is refused (without it, a second try accepts it). `stop` may be NULL; it is asked while waiting and
// during the download, without any lock of this file held.
enum { SUB_URGENT = 1, SUB_SECURE = 2 };
char *sub_fetch(const char *url, int seconds, int flags, int (*stop)(void *), void *user, long *size);
// 1 = the body is a server's error notice made to look like a subtitle.
int sub_is_notice(const char *body, long size);
#endif
