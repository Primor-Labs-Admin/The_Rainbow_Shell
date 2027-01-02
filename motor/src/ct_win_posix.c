/* ct_win_posix.c -- implementações das chamadas POSIX de ct_win_posix.h sobre a API Win32 (MinGW-w64).
 * Code written for this project. Só compila no Windows; o sentido de cada uma está no cabeçalho. */
#if defined(_WIN32) && defined(__MINGW32__)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
/* As macros do cabeçalho não podem trocar as chamadas daqui: este arquivo usa o CRT e a API direto. */
#undef open
#undef lstat
#undef rename
#undef fsync
#undef kill
#undef mkstemp
#undef setenv
#undef unsetenv
#undef readlink
#undef symlink
#undef flock
int ct_win_flock(int fd, int op);
#include "ct_win_posix.h"
#undef open
#undef lstat
#undef rename
#undef fsync
#undef kill
#undef mkstemp
#undef setenv
#undef unsetenv
#undef readlink
#undef symlink

static volatile LONG g_pastaMudou;
static int errnoDe(DWORD e) {
  switch (e) {
    case ERROR_FILE_NOT_FOUND: case ERROR_PATH_NOT_FOUND: case ERROR_INVALID_DRIVE: case ERROR_BAD_NETPATH:
    case ERROR_BAD_NET_NAME: case ERROR_INVALID_NAME: return ENOENT;
    case ERROR_FILE_EXISTS: case ERROR_ALREADY_EXISTS: return EEXIST;
    case ERROR_SHARING_VIOLATION: case ERROR_LOCK_VIOLATION: case ERROR_ACCESS_DENIED: return EACCES;
    case ERROR_DIRECTORY: return ENOTDIR;
    case ERROR_DISK_FULL: case ERROR_HANDLE_DISK_FULL: return ENOSPC;
    case ERROR_NOT_ENOUGH_MEMORY: case ERROR_OUTOFMEMORY: return ENOMEM;
    case ERROR_FILENAME_EXCED_RANGE: return ENAMETOOLONG;
    default: return EIO;
  }
}

/* Inspect the current OS handle, not an old descriptor number (the CRT reuses fds). */
static int ehPastaFd(int fd) {
  intptr_t raw=_get_osfhandle(fd);
  if(raw==-1)return 0;
  BY_HANDLE_FILE_INFORMATION info;
  return GetFileInformationByHandle((HANDLE)raw,&info) &&
         (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
}

int ct_win_open(const char* path, int flags, ...) {
  int mode = 0600;
  if (flags & _O_CREAT) { va_list ap; va_start(ap, flags); mode = va_arg(ap, int); va_end(ap); }
  (void)mode;
  if (!path || !*path) { errno = ENOENT; return -1; }
  int nofollow = !!(flags & O_NOFOLLOW), dir = !!(flags & O_DIRECTORY), cloexec = !!(flags & O_CLOEXEC), passagem = !!(flags & O_CT_PASSAGEM);
  flags &= ~(O_NOFOLLOW | O_DIRECTORY | O_CLOEXEC | O_NONBLOCK | O_CT_PASSAGEM);
  DWORD attrs = GetFileAttributesA(path);
  if (attrs != INVALID_FILE_ATTRIBUTES) {
    if (nofollow && (attrs & FILE_ATTRIBUTE_REPARSE_POINT)) { errno = ELOOP; return -1; }
    if (dir && !(attrs & FILE_ATTRIBUTE_DIRECTORY)) { errno = ENOTDIR; return -1; }
    if (!dir && (attrs & FILE_ATTRIBUTE_DIRECTORY)) { errno = EISDIR; return -1; }
  } else if (dir) { errno = errnoDe(GetLastError()); return -1; }
  int acc = flags & (_O_RDONLY | _O_WRONLY | _O_RDWR);
  DWORD access = acc == _O_WRONLY ? GENERIC_WRITE : acc == _O_RDWR ? GENERIC_READ | GENERIC_WRITE : GENERIC_READ;
  if (flags & _O_APPEND) access |= FILE_APPEND_DATA;
  DWORD disp;
  if ((flags & _O_CREAT) && (flags & _O_EXCL)) disp = CREATE_NEW;
  else if ((flags & _O_CREAT) && (flags & _O_TRUNC)) disp = CREATE_ALWAYS;
  else if (flags & _O_CREAT) disp = OPEN_ALWAYS;
  else if (flags & _O_TRUNC) disp = TRUNCATE_EXISTING;
  else disp = OPEN_EXISTING;
  DWORD fl = (passagem ? FILE_ATTRIBUTE_TEMPORARY : FILE_ATTRIBUTE_NORMAL) | (dir ? FILE_FLAG_BACKUP_SEMANTICS : 0) | (nofollow ? FILE_FLAG_OPEN_REPARSE_POINT : 0);
  SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, cloexec ? FALSE : TRUE};
  HANDLE h = CreateFileA(path, dir ? GENERIC_READ : access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         &sa, dir ? OPEN_EXISTING : disp, fl, NULL);
  if (h == INVALID_HANDLE_VALUE) { errno = errnoDe(GetLastError()); return -1; }
  if (flags & _O_CREAT) InterlockedIncrement(&g_pastaMudou);
  if (nofollow) {   /* criado entre a consulta e a abertura: confere de novo pelo próprio handle */
    BY_HANDLE_FILE_INFORMATION info;
    if (GetFileInformationByHandle(h, &info) && (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
      CloseHandle(h); errno = ELOOP; return -1;
    }
  }
  int cflags = _O_BINARY | (acc == _O_WRONLY ? _O_WRONLY : acc == _O_RDWR ? _O_RDWR : _O_RDONLY) |
               (flags & _O_APPEND ? _O_APPEND : 0) | (cloexec ? _O_NOINHERIT : 0);
  int fd = _open_osfhandle((intptr_t)h, cflags);
  if (fd < 0) { CloseHandle(h); errno = EMFILE; return -1; }
  return fd;
}

/* ---- a pasta da sessão, listada uma vez por quadro (ct_win_pasta_tem) ---- */
#define PASTA_MAX 96
static volatile LONG g_pastaMudou;          /* este processo criou ou renomeou algo: as listagens feitas antes não valem */
typedef struct { char pasta[1024]; LONG mudou; LONGLONG quando; int n, incompleta, ok; struct { char nome[32]; uint64_t hora; } a[PASTA_MAX]; } Listagem;
static uint64_t ft64(FILETIME t) { return ((uint64_t)t.dwHighDateTime << 32) | t.dwLowDateTime; }
int ct_win_pasta_tem(const char* pasta, const char* nome, int vale, uint64_t* marca) {
  static _Thread_local Listagem l; static LONGLONG porMs; LARGE_INTEGER agora;
  if (marca) *marca = 0;
  if (!pasta || !nome || strlen(pasta) >= sizeof l.pasta) return -1;
  if (!porMs) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); porMs = f.QuadPart / 1000; }
  QueryPerformanceCounter(&agora);
  if (!l.ok || l.mudou != g_pastaMudou || agora.QuadPart - l.quando > vale * porMs || strcmp(l.pasta, pasta)) {
    char busca[1032]; WIN32_FIND_DATAA d;
    l.ok = 0; l.n = l.incompleta = 0; l.mudou = g_pastaMudou; l.quando = agora.QuadPart; strcpy(l.pasta, pasta);
    snprintf(busca, sizeof busca, "%s/*", pasta);
    HANDLE h = FindFirstFileExA(busca, FindExInfoBasic, &d, FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE) return -1;
    do {
      if (l.n >= PASTA_MAX || strlen(d.cFileName) >= sizeof l.a[0].nome) { l.incompleta = 1; continue; }
      strcpy(l.a[l.n].nome, d.cFileName); l.a[l.n++].hora = ft64(d.ftLastWriteTime);
    } while (FindNextFileA(h, &d));
    if (GetLastError() != ERROR_NO_MORE_FILES) l.incompleta = 1;
    FindClose(h); l.ok = 1;
  }
  for (int i = 0; i < l.n; i++) if (!_stricmp(l.a[i].nome, nome)) {
    FILETIME t; GetSystemTimeAsFileTime(&t);
    if (marca && ft64(t) > l.a[i].hora + 2000000u) *marca = l.a[i].hora;      /* (assentada há mais de 0,2 s) */
    return 1;
  }
  return l.incompleta ? -1 : 0;
}

void* ct_win_mapeia(int fd, int64_t n) {
  const intptr_t raw = _get_osfhandle(fd);
  if (raw == -1 || n <= 0) return NULL;
  HANDLE m = CreateFileMappingA((HANDLE)raw, NULL, PAGE_READWRITE, (DWORD)((uint64_t)n >> 32), (DWORD)n, NULL);   /* (cresce o arquivo já: sem espaço, falha aqui) */
  if (!m) return NULL;
  void* v = MapViewOfFile(m, FILE_MAP_WRITE, 0, 0, (SIZE_T)n);
  CloseHandle(m);                            /* (a vista segura o mapeamento) */
  return v;
}
void ct_win_solta(void* memoria) { if (memoria) UnmapViewOfFile(memoria); }

static int64_t tempoUnix(FILETIME ft) {
  uint64_t t = ((uint64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
  return (int64_t)(t / 10000000ULL) - 11644473600LL;
}

int ct_win_lstat(const char* path, struct stat* st) {
  WIN32_FILE_ATTRIBUTE_DATA d;
  if (!path || !st) { errno = EINVAL; return -1; }
  if (!GetFileAttributesExA(path, GetFileExInfoStandard, &d)) { errno = errnoDe(GetLastError()); return -1; }
  memset(st, 0, sizeof *st);
  if (d.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) st->st_mode = S_IFLNK | 0777;
  else if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) st->st_mode = S_IFDIR | 0700;
  else st->st_mode = S_IFREG | 0600;
  st->st_size = (off_t)(((uint64_t)d.nFileSizeHigh << 32) | d.nFileSizeLow);
  st->st_mtime = (time_t)tempoUnix(d.ftLastWriteTime);
  st->st_atime = (time_t)tempoUnix(d.ftLastAccessTime);
  st->st_ctime = (time_t)tempoUnix(d.ftCreationTime);
  st->st_nlink = 1;
  return 0;
}

double ct_win_espera_ms;
static double relogioMs(void) { LARGE_INTEGER t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f); return (double)t.QuadPart * 1e3 / (double)f.QuadPart; }
static int trocaNome(const char* from, const char* to, DWORD modo) {
  double desde = 0;
  if (!from || !to) { errno = EINVAL; return -1; }
  /* O Abalone pode estar lendo o destino (Godot abre sem permitir exclusão): espera até ~50 ms. */
  for (int i = 0; i < 50; i++) {
    if (MoveFileExA(from, to, modo)) { if (i) ct_win_espera_ms += relogioMs() - desde; return 0; }
    DWORD e = GetLastError();
    if (e != ERROR_ACCESS_DENIED && e != ERROR_SHARING_VIOLATION && e != ERROR_LOCK_VIOLATION) {
      errno = errnoDe(e); return -1;
    }
    if (!i) desde = relogioMs();
    Sleep(i < 4 ? 0 : 1);   /* (quase sempre o leitor larga o arquivo em microssegundos) */
  }
  ct_win_espera_ms += relogioMs() - desde;
  errno = EACCES;
  return -1;
}
/* Saves: só volta com a troca registrada no disco. */
static int trocou(int r) { if (!r) InterlockedIncrement(&g_pastaMudou); return r; }
int ct_win_rename(const char* from, const char* to) {
  return trocou(trocaNome(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH));
}
/* Quadros e avisos da sessão, várias trocas por quadro: sem a espera do disco, que travava a imagem. */
int ct_win_rename_passagem(const char* from, const char* to) { return trocou(trocaNome(from, to, MOVEFILE_REPLACE_EXISTING)); }

int ct_win_fsync(int fd) {
  if (fd<0 || _get_osfhandle(fd)==-1){errno=EBADF;return -1;}
  if (ehPastaFd(fd)) return 0;
  return _commit(fd) == 0 ? 0 : -1;
}

int ct_win_kill(long pid, int sig) {
  if (pid <= 0) { errno = EINVAL; return -1; }
  if (sig != 0) {
    HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, (DWORD)pid);
    if (!h) { errno = ESRCH; return -1; }
    int ok = TerminateProcess(h, 1);
    CloseHandle(h);
    if (!ok) { errno = EPERM; return -1; }
    return 0;
  }
  HANDLE h = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)pid);
  if (!h) { errno = GetLastError() == ERROR_ACCESS_DENIED ? EPERM : ESRCH; return -1; }
  DWORD w = WaitForSingleObject(h, 0);
  CloseHandle(h);
  if (w == WAIT_TIMEOUT) return 0;
  errno = ESRCH;
  return -1;
}

int ct_win_mkstemp(char* tmpl) {
  size_t n = tmpl ? strlen(tmpl) : 0;
  if (n < 6 || strcmp(tmpl + n - 6, "XXXXXX")) { errno = EINVAL; return -1; }
  static const char abc[] = "abcdefghijklmnopqrstuvwxyz0123456789";
  static uint64_t semente;
  if (!semente) {
    LARGE_INTEGER c; QueryPerformanceCounter(&c);
    semente = (uint64_t)c.QuadPart ^ ((uint64_t)GetCurrentProcessId() << 32) ^ (uint64_t)GetTickCount();
  }
  for (int tentativa = 0; tentativa < 100; tentativa++) {
    for (int i = 0; i < 6; i++) {
      semente = semente * 6364136223846793005ULL + 1442695040888963407ULL;
      tmpl[n - 6 + i] = abc[(semente >> 33) % 36];
    }
    int fd = ct_win_open(tmpl, _O_RDWR | _O_CREAT | _O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd >= 0 || errno != EEXIST) return fd;
  }
  errno = EEXIST;
  return -1;
}

int ct_win_setenv(const char* name, const char* value, int overwrite) {
  if (!name || !*name || strchr(name, '=') || !value) { errno = EINVAL; return -1; }
  if (!overwrite && getenv(name)) return 0;
  return _putenv_s(name, value) == 0 ? 0 : -1;
}

int ct_win_unsetenv(const char* name) {
  if (!name || !*name || strchr(name, '=')) { errno = EINVAL; return -1; }
  return _putenv_s(name, "") == 0 ? 0 : -1;
}

long ct_win_readlink(const char* path, char* buf, size_t n) {
  (void)path; (void)buf; (void)n;
  errno = EINVAL;
  return -1;
}

int ct_win_symlink(const char* target, const char* link) {
  (void)target; (void)link;
  errno = EPERM;
  return -1;
}

int ct_win_flock(int fd, int op) {
  HANDLE h = (HANDLE)_get_osfhandle(fd);
  if (h == INVALID_HANDLE_VALUE) { errno = EBADF; return -1; }
  OVERLAPPED ov; memset(&ov, 0, sizeof ov);
  if (op & 8) {   /* LOCK_UN */
    if (UnlockFileEx(h, 0, MAXDWORD, MAXDWORD, &ov)) return 0;
    errno = EINVAL; return -1;
  }
  DWORD fl = ((op & 2) ? LOCKFILE_EXCLUSIVE_LOCK : 0) | ((op & 4) ? LOCKFILE_FAIL_IMMEDIATELY : 0);
  if (LockFileEx(h, fl, 0, MAXDWORD, MAXDWORD, &ov)) return 0;
  errno = (GetLastError() == ERROR_LOCK_VIOLATION || GetLastError() == ERROR_IO_PENDING) ? EWOULDBLOCK : EIO;
  return -1;
}
#endif
