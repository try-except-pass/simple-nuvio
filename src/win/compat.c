// POSIX gaps of the Windows build (compat.h and src/win/posix/).
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <errno.h>
#include <stdarg.h>
#include <ctype.h>
#include <dlfcn.h>
#include <ifaddrs.h>
#include <sys/resource.h>
#include <sys/statvfs.h>
#include <sys/socket.h>
#undef rename
#undef open
#undef close
#undef read
#undef write
#undef recv
#undef send
#undef setsockopt

static void ignoreBadParameter(const wchar_t *e, const wchar_t *f, const wchar_t *file,
                               unsigned line, uintptr_t reserved) {
  (void)e; (void)f; (void)file; (void)line; (void)reserved;
}

__attribute__((constructor)) static void setup(void) {
  WSADATA w;
  // The shared code opens files with "r"/"w" and expects bytes, not CRLF.
  _set_fmode(_O_BINARY);
  // POSIX returns an error for a bad fd or format; the UCRT would abort.
  _set_invalid_parameter_handler(ignoreBadParameter);
  WSAStartup(MAKEWORD(2, 2), &w);
}

int nv_rename(const char *from, const char *to) {
  DWORD err = 0;
  // A reader or antivirus may hold the target for a moment: retry for ~500 ms.
  // On failure the old file stays as it was.
  for (int i = 0; i < 50; i++) {
    if (MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return 0;
    err = GetLastError();
    if (err != ERROR_ACCESS_DENIED && err != ERROR_SHARING_VIOLATION) break;
    Sleep(10);
  }
  errno = err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND ? ENOENT : EACCES;
  return -1;
}

int nv_open(const char *path, int flags, ...) {
  int mode = 0;
  if (flags & O_CREAT) { va_list a; va_start(a, flags); mode = va_arg(a, int); va_end(a); }
  // A directory handle cannot be flushed; MOVEFILE_WRITE_THROUGH covers it.
  if (flags & O_DIRECTORY) return _open("NUL", _O_WRONLY);
  if (!strcmp(path, "/dev/urandom")) {
    // A pipe holding 256 random bytes: read() and close() work unchanged.
    unsigned int r[64];
    int p[2];
    for (int i = 0; i < 64; i++) if (rand_s(&r[i])) return -1;
    if (_pipe(p, sizeof r, _O_BINARY)) return -1;
    int ok = _write(p[1], r, sizeof r) == (int)sizeof r;
    _close(p[1]);
    if (!ok) { _close(p[0]); return -1; }
    return p[0];
  }
  return _open(path, flags | _O_BINARY, mode ? _S_IREAD | _S_IWRITE : 0);
}

int nv_fsync(int fd) {
  HANDLE h = (HANDLE)_get_osfhandle(fd);
  if (h != INVALID_HANDLE_VALUE && GetFileType(h) == FILE_TYPE_CHAR) return 0;
  return _commit(fd);
}

int flock(int fd, int operation) {
  OVERLAPPED o = { 0 };
  HANDLE h = (HANDLE)_get_osfhandle(fd);
  if (operation == LOCK_UN) return UnlockFileEx(h, 0, 1, 0, &o) ? 0 : -1;
  return LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &o) ? 0 : -1;
}

int setenv(const char *name, const char *value, int overwrite) {
  if (!overwrite && getenv(name)) return 0;
  return _putenv_s(name, value) ? -1 : 0;
}

char *strndup(const char *s, size_t n) {
  size_t k = strnlen(s, n);
  char *d = malloc(k + 1);
  if (d) { memcpy(d, s, k); d[k] = 0; }
  return d;
}

char *strcasestr(const char *s, const char *needle) {
  size_t n = strlen(needle);
  for (; ; s++) {
    if (!_strnicmp(s, needle, n)) return (char *)s;
    if (!*s) return NULL;
  }
}

time_t timegm(struct tm *tm) { return _mkgmtime(tm); }

void nv_win_slashes(char *p) { for (; p && *p; p++) if (*p == '\\') *p = '/'; }

char *realpath(const char *path, char *out) {
  char *r = _fullpath(out, path, out ? 4096 : 0);
  nv_win_slashes(r);
  return r;
}

// Only jpegrapido.c uses it, and only with a libjpeg.so that Windows never loads.
FILE *fmemopen(void *buf, size_t size, const char *mode) {
  (void)buf; (void)size; (void)mode;
  return NULL;
}

static double seconds(FILETIME t) {
  return ((unsigned long long)t.dwHighDateTime << 32 | t.dwLowDateTime) / 1e7;
}

int getrusage(int who, struct rusage *u) {
  FILETIME a, b, k, us;
  (void)who;
  memset(u, 0, sizeof *u);
  if (!GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &us)) return -1;
  u->ru_utime.tv_sec = (long)seconds(us);
  u->ru_utime.tv_usec = (long)((seconds(us) - u->ru_utime.tv_sec) * 1e6);
  u->ru_stime.tv_sec = (long)seconds(k);
  u->ru_stime.tv_usec = (long)((seconds(k) - u->ru_stime.tv_sec) * 1e6);
  return 0;
}

int statvfs(const char *path, struct statvfs *s) {
  ULARGE_INTEGER avail, total, freeb;
  if (!GetDiskFreeSpaceExA(path, &avail, &total, &freeb)) { errno = ENOENT; return -1; }
  memset(s, 0, sizeof *s);
  s->f_bsize = s->f_frsize = 4096;
  s->f_blocks = total.QuadPart / 4096;
  s->f_bfree = freeb.QuadPart / 4096;
  s->f_bavail = avail.QuadPart / 4096;
  return 0;
}

// The shared code asks for Linux library names; map the ones the app ships.
void *dlopen(const char *name, int flags) {
  static const struct { const char *prefix, *dll; } map[] = {
    { "libcurl.", "libcurl-4.dll" }, { "libwebp.", "libwebp-7.dll" },
    { "libEGL.", "libEGL.dll" },
  };
  (void)flags;
  if (!name) return GetModuleHandleA(NULL);
  for (size_t i = 0; i < sizeof map / sizeof *map; i++)
    if (!strncmp(name, map[i].prefix, strlen(map[i].prefix))) return LoadLibraryA(map[i].dll);
  return NULL;
}
void *dlsym(void *h, const char *name) { return (void *)GetProcAddress(h, name); }
int dlclose(void *h) { return FreeLibrary(h) ? 0 : -1; }
char *dlerror(void) {
  static char msg[64];
  snprintf(msg, sizeof msg, "Windows error %lu", GetLastError());
  return msg;
}

// Only a fallback for the LAN address (the default-route probe comes first).
int getifaddrs(struct ifaddrs **list) { *list = NULL; return -1; }
void freeifaddrs(struct ifaddrs *list) { (void)list; }

// --- sockets: int descriptors that read/write/close accept, as on POSIX -------
// shortcut: a CRT fd and a socket handle share the int space (CRT fds stay far
// below the first handle values here); wrap sockets in a table if that changes.
static int isSocket(int fd) {
  int type, len = sizeof type;
  return fd >= 0 && getsockopt((SOCKET)fd, SOL_SOCKET, SO_TYPE, (char *)&type, &len) == 0;
}
int nv_close(int fd) {
  if (isSocket(fd)) return closesocket((SOCKET)fd);
  return fd < 0 ? -1 : _close(fd);
}
int nv_read(int fd, void *b, size_t n) {
  return isSocket(fd) ? recv((SOCKET)fd, b, (int)n, 0) : _read(fd, b, (unsigned)n);
}
int nv_write(int fd, const void *b, size_t n) {
  return isSocket(fd) ? send((SOCKET)fd, b, (int)n, 0) : _write(fd, b, (unsigned)n);
}
int nv_recv(int fd, void *b, size_t n, int flags) { return recv((SOCKET)fd, b, (int)n, flags); }
int nv_send(int fd, const void *b, size_t n, int flags) { return send((SOCKET)fd, b, (int)n, flags); }

int nv_setsockopt(int fd, int level, int opt, const void *v, int len) {
  if (level == SOL_SOCKET && (opt == SO_RCVTIMEO || opt == SO_SNDTIMEO)) {
    // Winsock takes milliseconds, not a struct timeval.
    const struct timeval *t = v;
    DWORD ms = (DWORD)(t->tv_sec * 1000 + t->tv_usec / 1000);
    return setsockopt((SOCKET)fd, level, opt, (const char *)&ms, sizeof ms);
  }
  // On Windows SO_REUSEADDR lets another process steal a live port.
  if (level == SOL_SOCKET && opt == SO_REUSEADDR) return 0;
  return setsockopt((SOCKET)fd, level, opt, v, len);
}

// A connected loopback pair: unlike a CRT pipe, WSAPoll can wait on it.
int pipe(int fd[2]) {
  struct sockaddr_in a = { .sin_family = AF_INET };
  int len = sizeof a;
  SOCKET l = socket(AF_INET, SOCK_STREAM, 0), w = INVALID_SOCKET, r = INVALID_SOCKET;
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (l != INVALID_SOCKET && !bind(l, (struct sockaddr *)&a, sizeof a) && !listen(l, 1) &&
      !getsockname(l, (struct sockaddr *)&a, &len)) {
    w = socket(AF_INET, SOCK_STREAM, 0);
    if (w != INVALID_SOCKET && !connect(w, (struct sockaddr *)&a, sizeof a)) r = accept(l, NULL, NULL);
  }
  if (l != INVALID_SOCKET) closesocket(l);
  if (r == INVALID_SOCKET) { if (w != INVALID_SOCKET) closesocket(w); return -1; }
  fd[0] = (int)r; fd[1] = (int)w;
  return 0;
}

// --- process defaults ---------------------------------------------------------
// One copy per data folder: two would overwrite each other's settings, progress and log.
// The mutex is named after the folder, so copies on other folders (tests, preview) still run.
int nv_win_instance_lock(int quiet) {
  const char *dir = getenv("NUVIO_DADOS");
  char name[64];
  unsigned long long h = 1469598103934665603ull;   // FNV-1a over the folder, ignoring case and slash style
  for (const char *c = dir ? dir : ""; *c; c++) h = (h ^ (unsigned char)(*c == '\\' ? '/' : tolower((unsigned char)*c))) * 1099511628211ull;
  snprintf(name, sizeof name, "Local\\Nuvio-%016llx", h);
  HANDLE m = CreateMutexA(NULL, FALSE, name);   // lives until the process ends
  if (m && GetLastError() != ERROR_ALREADY_EXISTS) return 1;
  if (!m) return 1;   // cannot tell: do not block the app
  if (!quiet)
    MessageBoxW(NULL, L"Nuvio is already running.", L"Nuvio", MB_OK | MB_ICONINFORMATION);
  return 0;
}

void nv_win_paths(void) {
  char path[512];
  const char *data = getenv("NUVIO_DADOS");
  if (!data || !*data) {
    const char *base = getenv("LOCALAPPDATA");
    const char *preview = getenv("NUVIO_UI_PREVIEW");
    snprintf(path, sizeof path, "%s/Nuvio%s", base ? base : ".",
             preview && !strcmp(preview, "1") ? "-preview" : "");
  } else snprintf(path, sizeof path, "%s", data);
  nv_win_slashes(path);
  _mkdir(path);
  setenv("NUVIO_DADOS", path, 1);
  if (!getenv("NUVIO_LOG")) {
    char log[600];
    snprintf(log, sizeof log, "%s/nuvio.log", path);
    setenv("NUVIO_LOG", log, 1);
  }
  // Automatic interface language reads the POSIX locale variables.
  if (!getenv("LANG")) {
    wchar_t w[LOCALE_NAME_MAX_LENGTH];
    char name[LOCALE_NAME_MAX_LENGTH];
    if (GetUserDefaultLocaleName(w, LOCALE_NAME_MAX_LENGTH) &&
        WideCharToMultiByte(CP_UTF8, 0, w, -1, name, sizeof name, NULL, NULL))
      setenv("LANG", name, 1);
  }
  // dados_aparelho_id() reads a MAC address on the TV; here the machine GUID.
  if (!getenv("NUVIO_DEVICE_ID")) {
    char guid[64];
    DWORD n = sizeof guid;
    if (!RegGetValueA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Cryptography", "MachineGuid",
                      RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, NULL, guid, &n))
      setenv("NUVIO_DEVICE_ID", guid, 1);
  }
}
