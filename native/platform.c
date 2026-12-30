// OS boundary for the Blood application. Input paths are NUL-terminated UTF-8.
// Buffer returns are byte counts, never including a terminator. Account calls
// are serialized by the application, with a nonblocking lease across processes.
#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <aclapi.h>
#include <wincrypt.h>
#include <fcntl.h>
#include <io.h>
#include <process.h>
#else
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <pthread.h>
#include <stdatomic.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#endif
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DISK = 5, BUSY = 7, EXISTS = 8, CANCEL = 130 };
int btd_interrupted(void);

// A single background publisher keeps large local copies off the UI thread.
// Only the event loop starts and reaps workers. Cancellation is cooperative
// until the final rename, which commits the file and takes precedence.
#ifdef _WIN32
static HANDLE worker;
static volatile LONG cancelled;
static void set_cancel(int value) { InterlockedExchange(&cancelled, value); }
static int copy_cancelled(void) { return btd_interrupted() || InterlockedCompareExchange(&cancelled, 0, 0); }
#else
static pthread_t worker;
static atomic_int cancelled;
static void set_cancel(int value) { atomic_store(&cancelled, value); }
static int copy_cancelled(void) { return btd_interrupted() || atomic_load(&cancelled); }
#endif

// The source must contain exactly the advertised number of bytes. Close and
// flush the sibling before making it visible under its final name.
static int copy_exact(FILE *in, FILE *out, uint64_t size) {
    unsigned char buf[128 * 1024];
    int rc = DISK;
    while (size && !copy_cancelled()) {
        size_t n = size < sizeof buf ? (size_t)size : sizeof buf;
        if (fread(buf, 1, n, in) != n || fwrite(buf, 1, n, out) != n) goto done;
        size -= n;
    }
    if (!size && fgetc(in) == EOF && !ferror(in) && !fflush(out)) {
#ifdef _WIN32
        if (!_commit(_fileno(out))) rc = 0;
#else
        if (!fsync(fileno(out))) rc = 0;
#endif
    }
done:
    if (fclose(out) != 0) rc = DISK;
    return copy_cancelled() ? CANCEL : rc;
}

#ifdef _WIN32

static volatile LONG stopped;
static BOOL WINAPI on_control(DWORD code) {
    if (code != CTRL_C_EVENT && code != CTRL_BREAK_EVENT) return FALSE;
    InterlockedExchange(&stopped, 1);
    return TRUE;
}
void btd_signals(void) { SetConsoleCtrlHandler(on_control, TRUE); }
int btd_interrupted(void) { return (int)InterlockedCompareExchange(&stopped, 0, 0); }

enum { PATH_CAP = 32768 };
static HANDLE lease = INVALID_HANDLE_VALUE;
static wchar_t root[PATH_CAP];

static int utf8(const wchar_t *s, unsigned char *out, size_t cap) {
    if (!*s) return 0;
    if (!cap || cap > INT_MAX) return -1;
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s, (int)wcslen(s),
                                (char *)out, (int)cap, NULL, NULL);
    return n ? n : -1;
}

static int wide(const char *s, wchar_t *out) {
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, out, PATH_CAP);
}

int btd_read(const char *label, int masked, unsigned char *out, size_t cap) {
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD old, got;
    if (!GetConsoleMode(h, &old)) return -2;
    DWORD mode = old | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT;
    if (masked) mode &= ~ENABLE_ECHO_INPUT;
    if (!SetConsoleMode(h, mode)) return -1;
    fputs(label, stderr);
    fflush(stderr);
    wchar_t line[4096];
    int n = -1;
    if (ReadConsoleW(h, line, 4095, &got, NULL) && got && line[got - 1] == L'\n') {
        line[got] = 0;
        line[wcscspn(line, L"\r\n")] = 0;
        n = utf8(line, out, cap);
    } else {
        FlushConsoleInputBuffer(h);
    }
    SecureZeroMemory(line, sizeof line);
    SetConsoleMode(h, old);
    if (masked) fputc('\n', stderr);
    return btd_interrupted() ? -1 : n;
}

int btd_directory(const char *path, unsigned char *out, size_t cap) {
    wchar_t input[PATH_CAP], full[PATH_CAP];
    if (!*path || !wide(path, input)) return -1;
    DWORD n = GetFullPathNameW(input, PATH_CAP, full, NULL);
    if (!n || n >= PATH_CAP) return -1;
    DWORD attrs = GetFileAttributesW(full);
    if (attrs == INVALID_FILE_ATTRIBUTES || !(attrs & FILE_ATTRIBUTE_DIRECTORY)) return -1;
    return utf8(full, out, cap);
}

static int child(wchar_t *path, const wchar_t *leaf) {
    return swprintf(path, PATH_CAP, L"%ls\\%ls", root, leaf) > 0;
}

// Restrict the directory and newly created children to this Windows user.
// Open the directory itself so a junction cannot redirect the ACL change.
static int protect_root(void) {
    HANDLE token;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return 0;
    union { TOKEN_USER user; BYTE buf[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE]; } who;
    DWORD bytes;
    BOOL got = GetTokenInformation(token, TokenUser, &who, sizeof who, &bytes);
    CloseHandle(token);
    if (!got) return 0;
    HANDLE dir = CreateFileW(root, READ_CONTROL | WRITE_DAC | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (dir == INVALID_HANDLE_VALUE) return 0;
    BY_HANDLE_FILE_INFORMATION info;
    union { ACL acl; BYTE buf[sizeof(ACL) + sizeof(ACCESS_ALLOWED_ACE) + SECURITY_MAX_SID_SIZE]; } access;
    int ok = GetFileInformationByHandle(dir, &info)
        && (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        && !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
        && InitializeAcl(&access.acl, sizeof access, ACL_REVISION)
        && AddAccessAllowedAceEx(&access.acl, ACL_REVISION,
            CONTAINER_INHERIT_ACE | OBJECT_INHERIT_ACE, FILE_ALL_ACCESS, who.user.User.Sid)
        && SetSecurityInfo(dir, SE_FILE_OBJECT, DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
                           NULL, NULL, &access.acl, NULL) == ERROR_SUCCESS;
    CloseHandle(dir);
    return ok;
}

void btd_unlock(void) {
    if (lease != INVALID_HANDLE_VALUE) CloseHandle(lease);
    lease = INVALID_HANDLE_VALUE;
}

int btd_lock(void) {
    if (lease != INVALID_HANDLE_VALUE) return BUSY;
    wchar_t path[PATH_CAP];
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", path, PATH_CAP);
    if (!n || n >= PATH_CAP || swprintf(root, PATH_CAP, L"%ls\\BloodTelegramDownloader", path) <= 0)
        return DISK;
    if (!CreateDirectoryW(root, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return DISK;
    if (!protect_root() || !child(path, L"account.lock")) return DISK;
    lease = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_ALWAYS,
                        FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (lease == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_SHARING_VIOLATION ? BUSY : DISK;
    child(path, L"td");
    DWORD attrs = GetFileAttributesW(path);
    if (attrs == INVALID_FILE_ATTRIBUTES ? GetLastError() != ERROR_FILE_NOT_FOUND :
        (!(attrs & FILE_ATTRIBUTE_DIRECTORY) || (attrs & FILE_ATTRIBUTE_REPARSE_POINT))) {
        btd_unlock();
        return DISK;
    }
    return 0;
}

int btd_root(unsigned char *out, size_t cap) {
    return lease == INVALID_HANDLE_VALUE ? -1 : utf8(root, out, cap);
}

int btd_save(const char *json) {
    wchar_t tmp[PATH_CAP], dest[PATH_CAP];
    if (lease == INVALID_HANDLE_VALUE || !child(tmp, L"profile.pending") ||
        !child(dest, L"profile.dpapi") || strlen(json) > 65536) return DISK;
    DATA_BLOB input = { (DWORD)strlen(json), (BYTE *)json }, cipher = {0};
    if (!CryptProtectData(&input, NULL, NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &cipher)) return DISK;
    DeleteFileW(tmp);
    HANDLE h = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    int rc = DISK;
    if (h != INVALID_HANDLE_VALUE) {
        DWORD written;
        int ok = WriteFile(h, cipher.pbData, cipher.cbData, &written, NULL) &&
                 written == cipher.cbData && FlushFileBuffers(h);
        CloseHandle(h);
        if (ok && MoveFileExW(tmp, dest, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) rc = 0;
        else DeleteFileW(tmp);
    }
    LocalFree(cipher.pbData);
    return rc;
}

int btd_load(unsigned char *out, size_t cap) {
    wchar_t path[PATH_CAP];
    if (lease == INVALID_HANDLE_VALUE || !child(path, L"profile.dpapi")) return -1;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                           FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (h == INVALID_HANDLE_VALUE) return -1;
    BYTE bytes[131072];
    DATA_BLOB cipher = { 0, bytes }, plain = {0};
    int ok = ReadFile(h, bytes, sizeof bytes, &cipher.cbData, NULL);
    CloseHandle(h);
    if (!ok || cipher.cbData == sizeof bytes ||
        !CryptUnprotectData(&cipher, NULL, NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &plain)) return -1;
    int n = -1;
    if (plain.cbData <= cap && plain.cbData <= INT_MAX) {
        memcpy(out, plain.pbData, plain.cbData);
        n = (int)plain.cbData;
    }
    SecureZeroMemory(plain.pbData, plain.cbData);
    LocalFree(plain.pbData);
    return n;
}

// Only descend through directories held open against renames. Delete links
// themselves, including directory junctions, without enumerating their target.
static int erase(wchar_t *path, int tree, unsigned depth) {
    if (depth > 64) return 0;
    DWORD a = GetFileAttributesW(path);
    if (a == INVALID_FILE_ATTRIBUTES) return GetLastError() == ERROR_FILE_NOT_FOUND;
    if (!(a & FILE_ATTRIBUTE_DIRECTORY)) return DeleteFileW(path);
    if (a & FILE_ATTRIBUTE_REPARSE_POINT) return RemoveDirectoryW(path);
    if (!tree) return 0;
    HANDLE dir = CreateFileW(path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (dir == INVALID_HANDLE_VALUE) return 0;
    BY_HANDLE_FILE_INFORMATION info;
    size_t len = wcslen(path);
    int ok = GetFileInformationByHandle(dir, &info) && !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
          && len + 3 <= PATH_CAP;
    if (ok) {
        wcscpy(path + len, L"\\*");
        WIN32_FIND_DATAW file;
        HANDLE find = FindFirstFileW(path, &file);
        if (find == INVALID_HANDLE_VALUE) ok = GetLastError() == ERROR_FILE_NOT_FOUND;
        else {
            do {
                if (!wcscmp(file.cFileName, L".") || !wcscmp(file.cFileName, L"..")) continue;
                if (len + wcslen(file.cFileName) + 2 > PATH_CAP) { ok = 0; break; }
                wcscpy(path + len + 1, file.cFileName);
                if (!erase(path, 1, depth + 1)) { ok = 0; break; }
            } while (FindNextFileW(find, &file));
            if (GetLastError() != ERROR_NO_MORE_FILES) ok = 0;
            FindClose(find);
        }
        path[len] = 0;
    }
    CloseHandle(dir);
    return ok && RemoveDirectoryW(path);
}

int btd_forget(void) {
    wchar_t path[PATH_CAP];
    return lease != INVALID_HANDLE_VALUE && child(path, L"td") && erase(path, 1, 0) &&
        child(path, L"profile.pending") && erase(path, 0, 0) &&
        child(path, L"profile.dpapi") && erase(path, 0, 0) ? 0 : DISK;
}

static int publish(const char *source, const char *destination, uint64_t size, int overwrite) {
    wchar_t temp[PATH_CAP], dest[PATH_CAP];
    if (!size || !wide(source, temp) || !wide(destination, dest)) return DISK;
    if (!overwrite && GetFileAttributesW(dest) != INVALID_FILE_ATTRIBUTES) return EXISTS;
    FILE *in = _wfopen(temp, L"rb");
    if (!in) return DISK;
    int rc = DISK;
    for (int i = 0; i < 100; ++i) {
        if (swprintf(temp, PATH_CAP, L"%ls.%lu.%d.partial", dest, GetCurrentProcessId(), i) <= 0) break;
        HANDLE h = CreateFileW(temp, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE) {
            if (GetLastError() == ERROR_FILE_EXISTS) continue;
            break;
        }
        int fd = _open_osfhandle((intptr_t)h, _O_WRONLY | _O_BINARY);
        FILE *out = fd >= 0 ? _fdopen(fd, "wb") : NULL;
        if (!out) {
            if (fd >= 0) _close(fd);
            else CloseHandle(h);
        } else {
            rc = copy_exact(in, out, size);
            DWORD flags = MOVEFILE_WRITE_THROUGH | (overwrite ? MOVEFILE_REPLACE_EXISTING : 0);
            if (!rc && !MoveFileExW(temp, dest, flags)) {
                DWORD err = GetLastError();
                rc = (err == ERROR_ALREADY_EXISTS || err == ERROR_FILE_EXISTS) ? EXISTS : DISK;
            }
        }
        if (rc) DeleteFileW(temp);
        break;
    }
    fclose(in);
    return rc;
}

#else // Linux

static _Atomic sig_atomic_t stopped;
static void on_interrupt(int signal) { (void)signal; stopped = 1; }
void btd_signals(void) {
    struct sigaction action = { .sa_handler = on_interrupt };
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);
}
int btd_interrupted(void) { return stopped; }

static int put_path(const char *s, unsigned char *out, size_t cap) {
    size_t n = strlen(s);
    if (n > cap || n > INT_MAX) return -1;
    memcpy(out, s, n);
    return (int)n;
}

int btd_read(const char *label, int masked, unsigned char *out, size_t cap) {
    struct termios old;
    if (tcgetattr(STDIN_FILENO, &old)) return -2;
    if (masked) {
        struct termios hidden = old;
        hidden.c_lflag &= ~ECHO;
        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &hidden)) return -1;
    }
    fputs(label, stderr);
    fflush(stderr);
    size_t n = 0;
    int rc = -1;
    while (!stopped) {
        unsigned char ch;
        if (read(STDIN_FILENO, &ch, 1) != 1) break;
        if (ch == '\n') {
            if (n <= cap && n <= INT_MAX) rc = (int)n;
            break;
        }
        if (n < cap) out[n] = ch;
        n++;
    }
    if (masked) {
        while (tcsetattr(STDIN_FILENO, TCSANOW, &old) && errno == EINTR) {}
        fputc('\n', stderr);
    }
    return rc;
}

int btd_directory(const char *path, unsigned char *out, size_t cap) {
    char full[PATH_MAX];
    struct stat st;
    if (!realpath(path, full) || stat(full, &st) || !S_ISDIR(st.st_mode)) return -1;
    return put_path(full, out, cap);
}

static char root[PATH_MAX];
static int lease = -1;
void btd_unlock(void) {
    if (lease >= 0) close(lease);
    lease = -1;
}

int btd_lock(void) {
    if (lease >= 0) return BUSY;
    const char *base = getenv("XDG_DATA_HOME");
    int n;
    if (base && *base == '/') n = snprintf(root, sizeof root, "%s/BloodTelegramDownloader", base);
    else {
        const char *home = getenv("HOME");
        if (!home || *home != '/') return DISK;
        n = snprintf(root, sizeof root, "%s/.local/share/BloodTelegramDownloader", home);
    }
    if (n < 0 || (size_t)n >= sizeof root) return DISK;
    for (char *p = root + 1; ; p++) {
        if (*p && *p != '/') continue;
        char saved = *p;
        *p = 0;
        int ok = !mkdir(root, 0700) || errno == EEXIST;
        *p = saved;
        if (!ok) return DISK;
        if (!saved) break;
    }
    int dir = open(root, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dir < 0) return DISK;
    struct stat st;
    int rc = DISK;
    if (fstat(dir, &st) || st.st_uid != geteuid() || fchmod(dir, 0700)) goto fail;
    if (flock(dir, LOCK_EX | LOCK_NB)) {
        if (errno == EWOULDBLOCK) rc = BUSY;
        goto fail;
    }
    if (fstatat(dir, "td", &st, AT_SYMLINK_NOFOLLOW) ? errno != ENOENT : !S_ISDIR(st.st_mode)) goto fail;
    lease = dir;
    return 0;
fail:
    close(dir);
    return rc;
}

int btd_root(unsigned char *out, size_t cap) {
    return lease < 0 ? -1 : put_path(root, out, cap);
}

int btd_save(const char *json) {
    if (lease < 0) return DISK;
    const char *tmp = "profile.pending";
    unlinkat(lease, tmp, 0);
    int fd = openat(lease, tmp, O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
    if (fd < 0) return DISK;
    size_t n = strlen(json);
    int ok = write(fd, json, n) == (ssize_t)n && !fsync(fd);
    if (close(fd) || !ok || renameat(lease, tmp, lease, "profile.json")) {
        unlinkat(lease, tmp, 0);
        return DISK;
    }
    return 0;
}

int btd_load(unsigned char *out, size_t cap) {
    if (lease < 0) return -1;
    int fd = openat(lease, "profile.json", O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) return -1;
    struct stat st;
    int n = -1;
    if (!fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_uid == geteuid() && !(st.st_mode & 077) &&
        st.st_size > 0 && st.st_size <= INT_MAX && (size_t)st.st_size <= cap &&
        read(fd, out, (size_t)st.st_size) == st.st_size) n = (int)st.st_size;
    close(fd);
    return n;
}

// All operations stay relative to an open parent. O_NOFOLLOW and unlinkat
// ensure a symbolic link can only be unlinked, never recursively followed.
static int erase(int parent, const char *name, unsigned depth) {
    if (depth > 64) return 0;
    int fd = openat(parent, name, O_DIRECTORY | O_NOFOLLOW | O_RDONLY | O_CLOEXEC);
    if (fd < 0) return errno == ENOENT || !unlinkat(parent, name, 0);
    DIR *dir = fdopendir(fd);
    if (!dir) { close(fd); return 0; }
    int ok = 1;
    while (ok) {
        errno = 0;
        struct dirent *e = readdir(dir);
        if (!e) { ok = !errno; break; }
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        ok = erase(fd, e->d_name, depth + 1);
    }
    closedir(dir);
    return ok && !unlinkat(parent, name, AT_REMOVEDIR);
}

int btd_forget(void) {
    if (lease < 0 || !erase(lease, "td", 0)) return DISK;
    if (unlinkat(lease, "profile.pending", 0) && errno != ENOENT) return DISK;
    if (unlinkat(lease, "profile.json", 0) && errno != ENOENT) return DISK;
    return 0;
}

static int publish(const char *source, const char *destination, uint64_t size, int overwrite) {
    char temp[PATH_MAX];
    int n = snprintf(temp, sizeof temp, "%s.XXXXXX.partial", destination);
    if (!size || n < 0 || (size_t)n >= sizeof temp) return DISK;
    struct stat st;
    if (!overwrite && !lstat(destination, &st)) return EXISTS;
    int fd = open(source, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return DISK;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size < 0 || (uint64_t)st.st_size != size) {
        close(fd);
        return DISK;
    }
    FILE *in = fdopen(fd, "rb");
    if (!in) { close(fd); return DISK; }
    int rc = DISK;
    int tmp = mkstemps(temp, 8);
    if (tmp >= 0) {
        FILE *out = fdopen(tmp, "wb");
        if (!out) close(tmp);
        else {
            rc = copy_exact(in, out, size);
            if (!rc && renameat2(AT_FDCWD, temp, AT_FDCWD, destination, overwrite ? 0 : RENAME_NOREPLACE))
                rc = errno == EEXIST ? EXISTS : DISK;
        }
        if (rc) unlink(temp);
    }
    fclose(in);
    return rc;
}
#endif

static struct {
    char *source;
    char *destination;
    uint64_t size;
    int overwrite;
    int result;
} job;

#ifdef _WIN32
static unsigned __stdcall publish_worker(void *unused) {
#else
static void *publish_worker(void *unused) {
#endif
    (void)unused;
    job.result = copy_cancelled() ? CANCEL :
        publish(job.source, job.destination, job.size, job.overwrite);
    return 0;
}

static void release_job(void) {
    free(job.source);
    free(job.destination);
    job.source = job.destination = NULL;
}

int btd_begin_copy(const char *source, const char *destination, uint64_t size, int overwrite) {
    if (job.source) return DISK;
    job.size = size;
    job.overwrite = overwrite;
    set_cancel(0);
#ifdef _WIN32
    job.source = _strdup(source);
    job.destination = _strdup(destination);
    if (job.source && job.destination) {
        worker = (HANDLE)_beginthreadex(NULL, 0, publish_worker, NULL, 0, NULL);
        if (worker) return 0;
    }
#else
    job.source = strdup(source);
    job.destination = strdup(destination);
    if (job.source && job.destination && !pthread_create(&worker, NULL, publish_worker, NULL)) return 0;
#endif
    release_job();
    return DISK;
}

void btd_cancel_copy(void) { set_cancel(1); }

int btd_copy_result(void) {
    if (!job.source) return DISK;
#ifdef _WIN32
    if (WaitForSingleObject(worker, 0) != WAIT_OBJECT_0) return -1;
    CloseHandle(worker);
#else
    if (pthread_tryjoin_np(worker, NULL)) return -1;
#endif
    release_job();
    return job.result;
}
