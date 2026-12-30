// Linux supports the command line only. The same binary entry point and
// event loop compile on both platforms.
#include <stddef.h>
int btd_window(void) { return 0; }
int btd_poll(int busy) { return 7; }
void btd_busy(int busy) {}
int btd_selected(void) { return 0; }
int btd_replace(void) { return 0; }
int btd_input(int field, unsigned char *out, size_t cap) { return -1; }
void btd_row(int id, const char *link, const char *path, const char *status, const char *progress) {}
void btd_notice(const char *message) {}
int btd_prompt(const char *label, int masked, unsigned char *out, size_t cap) { return -1; }
void btd_finish(void) {}
