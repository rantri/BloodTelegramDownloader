// The CLI has one request in flight at a time. Fixtures come from integration.py.
// This library is compiled only in the temporary directory beside a copy of the CLI.
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const char *pending;

void *td_json_client_create(void) { return &pending; }
void td_json_client_destroy(void *client) { (void)client; pending = NULL; }

const char *td_json_client_execute(void *client, const char *request) {
    (void)client;
    (void)request;
    return "{\"@type\":\"ok\"}";
}

void td_json_client_send(void *client, const char *request) {
    (void)client;
    if (strstr(request, "\"setTdlibParameters\"")) {
        pending = "{\"@type\":\"updateAuthorizationState\","
                  "\"authorization_state\":{\"@type\":\"authorizationStateReady\"}}";
        return;
    }
    int lookup = strstr(request, "\"getMessageLinkInfo\"") != NULL;
    if (!lookup && !strstr(request, "\"downloadFile\"")) return;

    // Record only link and file requests, never account parameters.
    FILE *trace = fopen(getenv("FAKE_TRACE"), "a");
    if (!trace || fprintf(trace, "%s\n", request) < 0 || fclose(trace)) abort();

    // Interrupt exactly when the client starts the transfer, without a timing race.
    if (!lookup && getenv("FAKE_CANCEL")) {
        raise(SIGINT);
        return;
    }
    pending = getenv(lookup ? "FAKE_MESSAGE" : "FAKE_FILE");
}

const char *td_json_client_receive(void *client, double timeout) {
    (void)client;
    const char *event = pending;
    pending = NULL;
    if (!event && timeout > 0) nanosleep(&(struct timespec){ .tv_nsec = 1000000 }, NULL);
    return event;
}
