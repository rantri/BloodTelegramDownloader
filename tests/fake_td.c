// The CLI has one request in flight at a time. Fixtures come from integration.py.
// This library is compiled only in the temporary directory beside a copy of the CLI.
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char *pending;
static int looked_up;

void *td_json_client_create(void) { looked_up = 0; return &pending; }
void td_json_client_destroy(void *client) { (void)client; pending = NULL; }

const char *td_json_client_execute(void *client, const char *request) {
    (void)client;
    (void)request;
    return "{\"@type\":\"ok\"}";
}

static const char *auth_update(const char *state) {
    static char body[256];
    snprintf(body, sizeof(body), "{\"@type\":\"updateAuthorizationState\","
             "\"authorization_state\":{\"@type\":\"authorizationState%s\"}}", state);
    return body;
}

void td_json_client_send(void *client, const char *request) {
    (void)client;
    if (strstr(request, "\"setTdlibParameters\"")) {
        pending = auth_update(getenv("FAKE_LOGIN") ? "WaitPhoneNumber" : "Ready");
        return;
    }
    if (getenv("FAKE_LOGIN")) {
        if (strstr(request, "\"setAuthenticationPhoneNumber\"") && strstr(request, "\"+15550100000\""))
            pending = auth_update("WaitEmailAddress");
        else if (strstr(request, "\"setAuthenticationEmailAddress\"") && strstr(request, "example.invalid"))
            pending = auth_update("WaitEmailCode");
        else if (strstr(request, "\"checkAuthenticationEmailCode\"") && strstr(request, "\"654321\""))
            pending = auth_update("WaitCode");
        else if (strstr(request, "\"checkAuthenticationCode\"") && strstr(request, "\"123456\""))
            pending = auth_update("WaitPassword");
        else if (strstr(request, "\"checkAuthenticationPassword\"") && strstr(request, "fake\\\"pass"))
            pending = auth_update("Ready");
        else abort();
        return;
    }
    int lookup = strstr(request, "\"getMessageLinkInfo\"") != NULL;
    int chats = strstr(request, "\"getChats\"") != NULL;
    if (!lookup && !chats && !strstr(request, "\"downloadFile\"")) return;

    // Record only synthetic post, chat list and file requests, never account parameters.
    FILE *trace = fopen(getenv("FAKE_TRACE"), "a");
    if (!trace || fprintf(trace, "%s\n", request) < 0 || fclose(trace)) abort();

    if (lookup) {
        pending = getenv(looked_up ? "FAKE_RETRY" : "FAKE_MESSAGE");
        looked_up = 1;
    } else if (chats) {
        pending = getenv(strstr(request, "\"chatListArchive\"") ? "FAKE_ARCHIVE" : "FAKE_MAIN");
    } else if (getenv("FAKE_CANCEL")) {
        // Interrupt exactly when the client starts the transfer, without a timing race.
        raise(SIGINT);
        return;
    } else {
        pending = getenv("FAKE_FILE");
    }
    if (!pending) abort();
}

const char *td_json_client_receive(void *client, double timeout) {
    (void)client;
    const char *event = pending;
    pending = NULL;
    if (!event && timeout > 0) nanosleep(&(struct timespec){ .tv_nsec = 1000000 }, NULL);
    return event;
}
