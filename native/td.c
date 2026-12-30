// The library is loaded from beside the executable only. No lookup in the
// caller's working directory or via PATH. TDLib owns the receive buffer.
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#include <dlfcn.h>
#include <unistd.h>
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <string.h>

static void *client;
static void *(*create_client)(void);
static void (*destroy_client)(void *);
static void (*send_request)(void *, const char *);
static const char *(*receive_event)(void *, double);
static const char *(*execute)(void *, const char *);

#ifdef _WIN32
static HMODULE library;
static HMODULE load_library(void) {
    wchar_t path[32768];
    DWORD n = GetModuleFileNameW(NULL, path, 32768);
    if (!n || n >= 32768) return NULL;
    wchar_t *name = wcsrchr(path, L'\\');
    if (!name || (name - path) + 12 >= 32768) return NULL;
    wcscpy(name + 1, L"tdjson.dll");
    return LoadLibraryExW(path, NULL, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
}
#define symbol(name) GetProcAddress(library, name)
#else
static void *library;
static void *load_library(void) {
    char path[4096];
    ssize_t n = readlink("/proc/self/exe", path, sizeof(path));
    if (n <= 0 || (size_t)n >= sizeof(path)) return NULL;
    path[n] = 0;
    char *name = strrchr(path, '/');
    if (!name || (name - path) + 1 + sizeof("libtdjson.so") > sizeof(path)) return NULL;
    strcpy(name + 1, "libtdjson.so");
    return dlopen(path, RTLD_NOW | RTLD_LOCAL);
}
#define symbol(name) dlsym(library, name)
#endif

int btd_open(void) {
    if (client) return 0;
    if (!library) library = load_library();
    if (!library) return 0;
    create_client = (void *(*)(void))symbol("td_json_client_create");
    destroy_client = (void (*)(void *))symbol("td_json_client_destroy");
    send_request = (void (*)(void *, const char *))symbol("td_json_client_send");
    receive_event = (const char *(*)(void *, double))symbol("td_json_client_receive");
    execute = (const char *(*)(void *, const char *))symbol("td_json_client_execute");
    if (!create_client || !destroy_client || !send_request || !receive_event || !execute) return 0;
    // Disable TDLib's process-wide diagnostics before it sees account material.
    execute(NULL, "{\"@type\":\"setLogStream\",\"log_stream\":{\"@type\":\"logStreamEmpty\"}}");
    client = create_client();
    return client != NULL;
}

void btd_close(void) {
    if (client) destroy_client(client);
    client = NULL;
}
void btd_send(const char *json) { send_request(client, json); }
const char *btd_receive(double timeout) { return receive_event(client, timeout); }
