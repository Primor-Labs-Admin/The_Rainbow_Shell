/* JOGAR.exe — The Rainbow Shell (Capivara Elétrica), pacote para Windows.
 *
 * O mesmo papel do iniciar.sh + abalone/abrir.sh do Linux, num executável de duplo clique:
 *   1. registro em %LOCALAPPDATA%\the-rainbow-shell\inicializacao.log (refeito a cada abertura);
 *   2. uma janela por vez (duas cópias disputariam os mesmos saves);
 *   3. recusa pasta dentro do OneDrive ou de um atalho/junção (o jogo não segue atalhos; os mods seriam recusados);
 *   4. confere os SHA256SUMS do Godot, do Abalone, do motor, do kit da primeira abertura, do Python e do oráculo;
 *   5. abre runtime\godot.exe --path abalone\project com TRS_MOTOR, TRS_EXTRATOR, TRS_PYTHON, TRS_ORACULO e
 *      TRS_MOTOR_LOG apontando para este pacote, e espera o jogo fechar.
 *
 * Opções (para testes): --so-conferir (confere e sai sem abrir o jogo). TRS_SEM_DIALOGO=1: sem janelas de aviso,
 * só o registro. Os demais argumentos vão para o Godot.
 *
 * Compilar (MinGW-w64): x86_64-w64-mingw32-gcc -O2 -s -municode -mwindows -o JOGAR.exe tools/te_jogar_win.c \
 *                       jogar.res -lbcrypt
 */
#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#define TITULO L"The Rainbow Shell"
#define CAMINHO 32768

static wchar_t g_raiz[CAMINHO];
static wchar_t g_estado[CAMINHO];
static HANDLE g_log = INVALID_HANDLE_VALUE;
static int g_sem_dialogo;

/* ---- registro ------------------------------------------------------------------------------------------------ */

static void log_utf8(const char* s) {
  if (g_log == INVALID_HANDLE_VALUE) return;
  DWORD n;
  WriteFile(g_log, s, (DWORD)strlen(s), &n, NULL);
}

static void log_w(const wchar_t* fmt, ...) {
  wchar_t buf[4096];
  va_list ap;
  va_start(ap, fmt);
  _vsnwprintf(buf, 4095, fmt, ap);
  va_end(ap);
  buf[4095] = 0;
  char u[16384];
  int n = WideCharToMultiByte(CP_UTF8, 0, buf, -1, u, sizeof u - 3, NULL, NULL);
  if (n <= 0) return;
  u[n - 1] = '\r'; u[n] = '\n'; u[n + 1] = 0;
  log_utf8(u);
}

static void aviso(const wchar_t* msg) {
  log_w(L"%ls", msg);
  if (!g_sem_dialogo) MessageBoxW(NULL, msg, TITULO, MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
}

static int falha(const wchar_t* fmt, ...) {
  wchar_t buf[4096], msg[6000];
  va_list ap;
  va_start(ap, fmt);
  _vsnwprintf(buf, 4095, fmt, ap);
  va_end(ap);
  buf[4095] = 0;
  _snwprintf(msg, 5999, L"%ls\n\nDetalhes no registro:\n%ls\\inicializacao.log", buf, g_estado);
  msg[5999] = 0;
  aviso(msg);
  return 1;
}

/* ---- caminhos ------------------------------------------------------------------------------------------------ */

static void junta(wchar_t* out, const wchar_t* a, const wchar_t* b) {
  _snwprintf(out, CAMINHO - 1, L"%ls\\%ls", a, b);
  out[CAMINHO - 1] = 0;
  for (wchar_t* p = out; *p; p++) if (*p == L'/') *p = L'\\';
}

static int existe_arquivo(const wchar_t* p) {
  DWORD a = GetFileAttributesW(p);
  return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

/* Algum componente da pasta do pacote é atalho, junção ou pasta do OneDrive (ponto de nova análise)? */
static int pasta_com_atalho(const wchar_t* pasta, wchar_t* qual) {
  wchar_t p[CAMINHO];
  wcsncpy(p, pasta, CAMINHO - 1);
  p[CAMINHO - 1] = 0;
  size_t n = wcslen(p);
  size_t inicio = 3;                          /* "C:\" */
  if (n >= 2 && p[0] == L'\\' && p[1] == L'\\') {  /* \\servidor\pasta\ : pula as duas primeiras partes */
    int barras = 0;
    for (inicio = 2; inicio < n && barras < 2; inicio++) if (p[inicio] == L'\\') barras++;
  }
  for (size_t i = inicio; i <= n; i++) {
    if (i == n || p[i] == L'\\') {
      wchar_t c = p[i];
      p[i] = 0;
      DWORD a = GetFileAttributesW(p);
      if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT)) {
        wcsncpy(qual, p, CAMINHO - 1);
        qual[CAMINHO - 1] = 0;
        return 1;
      }
      p[i] = c;
    }
  }
  return 0;
}

/* ---- SHA-256 (CNG do próprio Windows) -------------------------------------------------------------------------- */

static int sha256_arquivo(const wchar_t* caminho, char hex[65]) {
  HANDLE f = CreateFileW(caminho, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
  if (f == INVALID_HANDLE_VALUE) return 0;
  BCRYPT_ALG_HANDLE alg = NULL;
  BCRYPT_HASH_HANDLE h = NULL;
  int ok = 0;
  static unsigned char buf[1 << 20];
  unsigned char dig[32];
  if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) != 0) goto fim;
  if (BCryptCreateHash(alg, &h, NULL, 0, NULL, 0, 0) != 0) goto fim;
  for (;;) {
    DWORD lidos = 0;
    if (!ReadFile(f, buf, sizeof buf, &lidos, NULL)) goto fim;
    if (lidos == 0) break;
    if (BCryptHashData(h, buf, lidos, 0) != 0) goto fim;
  }
  if (BCryptFinishHash(h, dig, 32, 0) != 0) goto fim;
  for (int i = 0; i < 32; i++) sprintf(hex + 2 * i, "%02x", dig[i]);
  hex[64] = 0;
  ok = 1;
fim:
  if (h) BCryptDestroyHash(h);
  if (alg) BCryptCloseAlgorithmProvider(alg, 0);
  CloseHandle(f);
  return ok;
}

/* Confere PASTA\SHA256SUMS (formato do sha256sum: "hash  caminho/relativo", UTF-8). Devolve quantos conferiram, ou -1. */
static int confere_pasta(const wchar_t* rel) {
  wchar_t pasta[CAMINHO], somas[CAMINHO];
  junta(pasta, g_raiz, rel);
  junta(somas, pasta, L"SHA256SUMS");
  HANDLE f = CreateFileW(somas, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
  if (f == INVALID_HANDLE_VALUE) { log_w(L"faltando: %ls", somas); return -1; }
  LARGE_INTEGER tam;
  if (!GetFileSizeEx(f, &tam) || tam.QuadPart <= 0 || tam.QuadPart > (64 << 20)) { CloseHandle(f); return -1; }
  char* txt = (char*)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)tam.QuadPart + 1);
  DWORD lidos = 0;
  if (!txt || !ReadFile(f, txt, (DWORD)tam.QuadPart, &lidos, NULL) || lidos != (DWORD)tam.QuadPart) {
    CloseHandle(f);
    return -1;
  }
  CloseHandle(f);
  txt[lidos] = 0;
  int n = 0;
  for (char* linha = txt; linha && *linha;) {
    char* fim = strchr(linha, '\n');
    if (fim) *fim = 0;
    size_t l = strlen(linha);
    if (l && linha[l - 1] == '\r') linha[--l] = 0;
    if (l > 0) {
      if (l < 67 || linha[64] != ' ' || (linha[65] != ' ' && linha[65] != '*')) {
        log_w(L"linha inválida em %ls", somas);
        HeapFree(GetProcessHeap(), 0, txt);
        return -1;
      }
      const char* nome = linha + 66;
      if (nome[0] == '.' && nome[1] == '/') nome += 2;
      wchar_t wnome[CAMINHO], arq[CAMINHO];
      if (strstr(nome, "..") || nome[0] == '/' || !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, nome, -1, wnome, CAMINHO)) {
        log_w(L"caminho recusado em %ls", somas);
        HeapFree(GetProcessHeap(), 0, txt);
        return -1;
      }
      junta(arq, pasta, wnome);
      char hex[65];
      if (!sha256_arquivo(arq, hex) || _strnicmp(hex, linha, 64) != 0) {
        log_w(L"diferente ou faltando: %ls", arq);
        HeapFree(GetProcessHeap(), 0, txt);
        return -1;
      }
      n++;
    }
    linha = fim ? fim + 1 : NULL;
  }
  HeapFree(GetProcessHeap(), 0, txt);
  return n;
}

/* ---- principal --------------------------------------------------------------------------------------------------- */

static void cabecalho(void) {
  SYSTEMTIME t;
  GetLocalTime(&t);
  log_w(L"== %04d-%02d-%02d %02d:%02d:%02d JOGAR em %ls", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, g_raiz);
  wchar_t versao[CAMINHO];
  junta(versao, g_raiz, L"VERSAO.txt");
  FILE* f = _wfopen(versao, L"rb");
  char linha[512] = "?";
  if (f) {
    if (!fgets(linha, sizeof linha, f)) strcpy(linha, "?");
    fclose(f);
  }
  linha[strcspn(linha, "\r\n")] = 0;
  log_utf8("Pacote: ");
  log_utf8(linha);
  log_utf8("\r\n");
  typedef LONG(WINAPI * RtlGetVersion_t)(OSVERSIONINFOW*);
  OSVERSIONINFOW v;
  ZeroMemory(&v, sizeof v);
  v.dwOSVersionInfoSize = sizeof v;
  RtlGetVersion_t rgv = (RtlGetVersion_t)(void*)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
  if (rgv && rgv(&v) == 0) log_w(L"Windows %lu.%lu.%lu", v.dwMajorVersion, v.dwMinorVersion, v.dwBuildNumber);
  if (GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version")) log_utf8("Executando sob o Wine\r\n");
}

int wmain(int argc, wchar_t** argv) {
  g_sem_dialogo = GetEnvironmentVariableW(L"TRS_SEM_DIALOGO", NULL, 0) > 0;
  int so_conferir = 0;

  /* pasta do pacote = pasta deste executável */
  DWORD n = GetModuleFileNameW(NULL, g_raiz, CAMINHO);
  if (n == 0 || n >= CAMINHO) return 127;
  wchar_t* barra = wcsrchr(g_raiz, L'\\');
  if (!barra) return 127;
  *barra = 0;
  SetCurrentDirectoryW(g_raiz);

  /* registro */
  DWORD k = GetEnvironmentVariableW(L"LOCALAPPDATA", g_estado, CAMINHO);
  if (k == 0 || k >= CAMINHO - 40) wcscpy(g_estado, g_raiz);
  wcscat(g_estado, L"\\the-rainbow-shell");
  CreateDirectoryW(g_estado, NULL);
  wchar_t log[CAMINHO];
  junta(log, g_estado, L"inicializacao.log");
  /* refeito a cada abertura; depois só acrescenta no fim (o Godot escreve no mesmo arquivo) */
  HANDLE novo = CreateFileW(log, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  if (novo != INVALID_HANDLE_VALUE) {
    DWORD w;
    WriteFile(novo, "\xEF\xBB\xBF", 3, &w, NULL);  /* BOM: o Bloco de Notas abre com acentos */
    CloseHandle(novo);
  }
  g_log = CreateFileW(log, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  cabecalho();

  /* uma janela por vez */
  HANDLE trava = CreateMutexW(NULL, TRUE, L"Local\\TheRainbowShell-JOGAR");
  if (trava && GetLastError() == ERROR_ALREADY_EXISTS) {
    aviso(L"The Rainbow Shell já está aberto. Use a janela que já está na tela.");
    return 0;
  }

  /* OneDrive, atalhos e junções */
  wchar_t qual[CAMINHO];
  if (pasta_com_atalho(g_raiz, qual))
    return falha(L"A pasta do jogo está dentro do OneDrive ou de um atalho:\n%ls\n\n"
                 L"Por segurança o jogo não segue atalhos, e assim os saves e mods não funcionariam.\n"
                 L"Mova a pasta TheRainbowShell para uma pasta comum, por exemplo C:\\Jogos, e abra o JOGAR de lá.",
                 qual);

  /* integridade dos componentes */
  static const wchar_t* partes[] = {L"runtime", L"abalone", L"motor", L"kit\\setup\\kit", L"kit\\setup\\python",
                                    L"kit\\setup\\oraculo"};
  for (size_t i = 0; i < sizeof partes / sizeof partes[0]; i++) {
    int c = confere_pasta(partes[i]);
    if (c <= 0)
      return falha(L"Arquivo alterado, corrompido ou faltando em %ls (SHA256SUMS).\n\n"
                   L"Extraia o pacote de novo, inteiro, numa pasta nova. Se o antivírus apagou algum arquivo, "
                   L"libere a pasta do jogo e extraia de novo.", partes[i]);
    log_w(L"conferido: %ls (%d arquivos)", partes[i], c);
  }

  wchar_t godot[CAMINHO], projeto[CAMINHO], motor[CAMINHO], extrator[CAMINHO], python[CAMINHO], oraculo[CAMINHO],
      motor_log[CAMINHO];
  junta(godot, g_raiz, L"runtime\\godot.exe");
  junta(projeto, g_raiz, L"abalone\\project");
  junta(motor, g_raiz, L"motor\\TheRainbowShell-motor.exe");
  junta(extrator, g_raiz, L"kit\\setup\\kit\\tools\\primeira_execucao.py");
  junta(python, g_raiz, L"kit\\setup\\python\\python.exe");
  junta(oraculo, g_raiz, L"kit\\setup\\oraculo\\ct.exe");
  junta(motor_log, g_estado, L"motor.log");
  const wchar_t* precisos[] = {godot, motor, extrator, python, oraculo};
  for (size_t i = 0; i < 5; i++)
    if (!existe_arquivo(precisos[i])) return falha(L"Componente faltando: %ls\n\nExtraia o pacote de novo.", precisos[i]);

  SetEnvironmentVariableW(L"TRS_MOTOR", motor);
  SetEnvironmentVariableW(L"TRS_EXTRATOR", extrator);
  SetEnvironmentVariableW(L"TRS_PYTHON", python);
  SetEnvironmentVariableW(L"TRS_ORACULO", oraculo);
  SetEnvironmentVariableW(L"TRS_MOTOR_LOG", motor_log);
  SetEnvironmentVariableW(L"PYTHONIOENCODING", L"utf-8");
  SetEnvironmentVariableW(L"TRS_PREPARADOR", NULL);
  SetEnvironmentVariableW(L"TRS_WIDE_EXTRACTOR", NULL);
  SetEnvironmentVariableW(L"TRS_CHECK_ONLY", NULL);
  { HANDLE m = CreateFileW(motor_log, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, 0, NULL);
    if (m != INVALID_HANDLE_VALUE) CloseHandle(m); }  /* registro do motor refeito a cada abertura */

  /* linha de comando do Godot: --path abalone\project + os argumentos que vieram para o JOGAR */
  static wchar_t cmd[CAMINHO];
  _snwprintf(cmd, CAMINHO - 1, L"\"%ls\" --path \"%ls\"", godot, projeto);
  for (int i = 1; i < argc; i++) {
    if (wcscmp(argv[i], L"--so-conferir") == 0) { so_conferir = 1; continue; }
    if (wcslen(cmd) + wcslen(argv[i]) + 4 >= CAMINHO || wcschr(argv[i], L'"')) continue;
    wcscat(cmd, L" \"");
    wcscat(cmd, argv[i]);
    wcscat(cmd, L"\"");
  }
  if (so_conferir) {
    log_w(L"Componentes conferidos; jogo não aberto (--so-conferir).");
    return 0;
  }
  log_w(L"Abrindo: %ls", cmd);

  /* saída do Godot no mesmo registro */
  SECURITY_ATTRIBUTES sa;
  sa.nLength = sizeof sa;
  sa.lpSecurityDescriptor = NULL;
  sa.bInheritHandle = TRUE;
  HANDLE saida = CreateFileW(log, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_ALWAYS, 0, NULL);
  STARTUPINFOW si;
  ZeroMemory(&si, sizeof si);
  si.cb = sizeof si;
  if (saida != INVALID_HANDLE_VALUE) {
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = NULL;
    si.hStdOutput = saida;
    si.hStdError = saida;
  }
  PROCESS_INFORMATION pi;
  DWORD t0 = GetTickCount();
  if (!CreateProcessW(godot, cmd, NULL, NULL, saida != INVALID_HANDLE_VALUE, 0, NULL, g_raiz, &si, &pi))
    return falha(L"Não foi possível abrir o Godot (erro %lu).", GetLastError());
  if (saida != INVALID_HANDLE_VALUE) CloseHandle(saida);
  CloseHandle(pi.hThread);
  WaitForSingleObject(pi.hProcess, INFINITE);
  DWORD cod = 1;
  GetExitCodeProcess(pi.hProcess, &cod);
  CloseHandle(pi.hProcess);
  log_w(L"Godot terminou com código %lu depois de %lu s", cod, (GetTickCount() - t0) / 1000);
  if (cod != 0) return falha(L"The Rainbow Shell fechou com erro (código %lu).", cod);
  if (trava) CloseHandle(trava);
  return 0;
}
