// Linux integration tests, independent of Telegram. Run from the project root:
// clang -std=c11 -pthread tests/platform_test.c native/platform.c -o platform_test && ./platform_test
#define _GNU_SOURCE
#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

int btd_lock(void);
void btd_unlock(void);
int btd_root(unsigned char *, size_t);
int btd_save(const char *);
int btd_load(unsigned char *, size_t);
int btd_forget(void);
int btd_directory(const char *, unsigned char *, size_t);
int btd_begin_copy(const char *, const char *, uint64_t, int);
int btd_copy_result(void);
void btd_cancel_copy(void);
void btd_signals(void);
int btd_interrupted(void);

static void write_file(const char *name, const char *content) {
    FILE *f = fopen(name, "wx");
    assert(f && fputs(content, f) >= 0 && !fclose(f));
}

static void check_file(const char *name, const char *expected) {
    FILE *f = fopen(name, "r");
    char buf[100] = {0};
    assert(f && fread(buf, 1, sizeof buf, f) == strlen(expected));
    assert(!strcmp(buf, expected) && !fclose(f));
}

static int await_result(void) {
    for (int i = 0; i < 5000; i++) {
        int rc = btd_copy_result();
        if (rc >= 0) return rc;
        usleep(1000);
    }
    abort();
}

static void check_account(const char *dir) {
    unsigned char buf[PATH_MAX] = {0};
    assert(btd_save("{}") == 5 && btd_forget() == 5);
    assert(btd_lock() == 0 && btd_lock() == 7);
    pid_t child = fork();
    assert(child >= 0);
    if (!child) {
        btd_unlock();
        _exit(btd_lock() == 7 ? 0 : 1);
    }
    int status;
    assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);

    char expected[PATH_MAX];
    int n = snprintf(expected, sizeof expected, "%s/BloodTelegramDownloader", dir);
    assert(btd_root(buf, sizeof buf) == n && !strcmp((char *)buf, expected));
    struct stat st;
    assert(!stat(expected, &st) && (st.st_mode & 0777) == 0700);
    assert(btd_load(buf, sizeof buf) == -1);
    assert(!btd_save("{}") && !btd_save("{\"sample\":1}"));
    assert(!stat("BloodTelegramDownloader/profile.json", &st) && (st.st_mode & 0777) == 0600);
    assert(btd_load(buf, 2) == -1);
    assert(btd_load(buf, sizeof buf) == 12 && !memcmp(buf, "{\"sample\":1}", 12));
    assert(!mkdir("BloodTelegramDownloader/td", 0700));
    write_file("BloodTelegramDownloader/td/session", "local");
    write_file("BloodTelegramDownloader/unrelated", "keep");
    assert(!symlink("../..", "BloodTelegramDownloader/td/back"));
    assert(btd_forget() == 0 && btd_forget() == 0);
    assert(access("BloodTelegramDownloader/td", F_OK) && btd_load(buf, sizeof buf) < 0);
    check_file("BloodTelegramDownloader/unrelated", "keep");
    btd_unlock();
    assert(!symlink("..", "BloodTelegramDownloader/td"));
    assert(btd_lock() == 5);
    assert(!unlink("BloodTelegramDownloader/td"));
    assert(!unlink("BloodTelegramDownloader/unrelated"));
    assert(!rmdir("BloodTelegramDownloader"));
}

static void check_copies(const char *dir) {
    unsigned char buf[PATH_MAX] = {0};
    const char *name = "show 你好.mp4";
    write_file("cache", "video");
    assert(btd_directory("cache", buf, sizeof buf) == -1);
    assert(btd_directory(".", buf, sizeof buf) == (int)strlen(dir) && !strcmp((char *)buf, dir));

    assert(!btd_begin_copy("cache", name, 5, 0));
    assert(btd_begin_copy("cache", "other", 5, 0) == 5);
    assert(await_result() == 0);
    check_file(name, "video");
    write_file("new", "replacement");
    assert(!btd_begin_copy("new", name, 11, 0) && await_result() == 8);
    assert(!btd_begin_copy("new", name, 12, 1) && await_result() == 5);
    assert(!btd_begin_copy("new", name, 10, 1) && await_result() == 5);
    check_file(name, "video");
    assert(!btd_begin_copy("new", name, 11, 1) && await_result() == 0);
    check_file(name, "replacement");

    // A requested cancellation while copying must leave the original intact.
    assert(!truncate("cache", 256 * 1024 * 1024));
    assert(!btd_begin_copy("cache", name, 256 * 1024 * 1024, 1));
    btd_cancel_copy();
    assert(await_result() == 130);
    check_file(name, "replacement");
    assert(!btd_begin_copy("new", "done", 11, 0) && await_result() == 0);
    btd_signals();
    raise(SIGINT);
    assert(btd_interrupted() && !btd_begin_copy("new", "stop", 11, 0) && await_result() == 130);
    assert(!unlink("cache") && !unlink("new") && !unlink("done") && !unlink(name));
}

int main(void) {
    char temp[] = "/tmp/btd-test-XXXXXX";
    assert(mkdtemp(temp) && !setenv("XDG_DATA_HOME", temp, 1) && !chdir(temp));
    check_account(temp);
    check_copies(temp);
    assert(!chdir("/") && !rmdir(temp)); // also checks no discarded partial files remain
    puts("platform tests passed");
}
