// Self-check of src/win/compat.c: bash tools/windows.sh --check
#include <assert.h>
#include <poll.h>
#include <sys/socket.h>

static void put(const char *name, const char *text) {
  FILE *f = fopen(name, "w");
  assert(f && fputs(text, f) >= 0 && !fclose(f));
}
static int is(const char *name, const char *text) {
  char b[32] = "";
  FILE *f = fopen(name, "rb");
  assert(f);
  size_t n = fread(b, 1, sizeof b - 1, f);
  fclose(f);
  return n == strlen(text) && !memcmp(b, text, n);
}

int main(void) {
  // "w" writes bytes: no CRLF in saved files.
  put("a.txt", "old\n");
  assert(is("a.txt", "old\n"));

  // rename replaces an existing file.
  put("a.tmp", "new\n");
  assert(!rename("a.tmp", "a.txt") && is("a.txt", "new\n"));
  // A failed replace leaves the target alone: missing source, or target held open.
  assert(rename("a.tmp", "a.txt") == -1 && errno == ENOENT && is("a.txt", "new\n"));
  put("a.tmp", "next\n");
  FILE *reader = fopen("a.txt", "rb");
  assert(reader && rename("a.tmp", "a.txt") == -1);
  fclose(reader);
  assert(is("a.txt", "new\n") && is("a.tmp", "next\n"));
  assert(!rename("a.tmp", "a.txt") && is("a.txt", "next\n"));
  remove("a.txt");

  // Directory fsync after a rename (dados.c) succeeds.
  int d = open(".", O_RDONLY | O_DIRECTORY);
  assert(d >= 0 && !fsync(d));
  close(d);

  // Tokens for the phone web server.
  unsigned char x[16], zero[16] = { 0 };
  int u = open("/dev/urandom", O_RDONLY);
  assert(u >= 0 && read(u, x, sizeof x) == sizeof x && memcmp(x, zero, sizeof x));
  close(u);

  // pipe() wakes poll(); read/write/close work on it as on POSIX.
  int p[2];
  char c = 0;
  assert(!pipe(p) && write(p[1], "k", 1) == 1);
  struct pollfd w = { p[0], POLLIN, 0 };
  assert(poll(&w, 1, 2000) == 1 && read(p[0], &c, 1) == 1 && c == 'k');
  close(p[0]); close(p[1]);
  // One copy per data folder (a second lock is refused only from another handle: same process works too).
  setenv("NUVIO_DADOS", "C:/x/Nuvio-test-lock", 1);
  assert(nv_win_instance_lock(1) == 1 && nv_win_instance_lock(1) == 0);
  setenv("NUVIO_DADOS", "C:/x/Nuvio-test-lock-other", 1);
  assert(nv_win_instance_lock(1) == 1);
  puts("windows_compat: ok");
  return 0;
}
