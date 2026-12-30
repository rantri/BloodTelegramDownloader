// Win32 adapter smoke test. Use a separate process and synthetic rows only.
#undef NDEBUG
#include "../native/window.c"
#include <assert.h>

int main(void) {
    assert(btd_window());
    assert(btd_poll(0) == 0);
    assert(IsWindowEnabled(control(SETUP)));
    assert(!IsWindowEnabled(control(RETRY)));
    assert(!IsWindowEnabled(control(CANCEL_JOB)));

    const char *url = "https://t.me/example/42";
    SetWindowTextW(control(LINK), L"https://t.me/example/42");
    SetWindowTextW(control(FOLDER), L"C:\\Videos");
    SendMessageW(control(ADD), BM_CLICK, 0, 0);
    assert(btd_poll(0) == 1);
    unsigned char buf[256] = {0};
    assert(btd_input(0, buf, sizeof(buf)) == (int)strlen(url));
    assert(!strcmp((char *)buf, url));
    assert(btd_input(1, buf, 2) < 0);
    assert(btd_replace() == 0);

    btd_busy(1);
    assert(!IsWindowEnabled(control(SETUP)));
    assert(IsWindowEnabled(control(ADD)));
    btd_row(1, url, "C:\\Videos", "Queued", "");
    assert(btd_selected() == 1);
    assert(GetWindowTextLengthW(control(LINK)) == 0);
    assert(GetWindowTextLengthW(control(FOLDER)) == 9);
    btd_row(1, url, "C:\\Videos\\clip.mp4", "Downloading", "50%");
    assert(IsWindowEnabled(control(CANCEL_JOB)));
    SendMessageW(control(CANCEL_JOB), BM_CLICK, 0, 0);
    assert(btd_poll(1) == 2);
    btd_row(1, url, "C:\\Videos\\clip.mp4", "Cancelled", "50%");
    assert(!IsWindowEnabled(control(CANCEL_JOB)));
    assert(IsWindowEnabled(control(RETRY)));
    SendMessageW(control(RETRY), BM_CLICK, 0, 0);
    assert(btd_poll(1) == 3);
    btd_row(2, url, "C:\\Videos\\clip.mp4", "Complete", "100%");
    assert(btd_selected() == 2 && ListView_GetItemCount(list) == 2);
    assert(!IsWindowEnabled(control(RETRY)));
    assert(!IsWindowEnabled(control(CANCEL_JOB)));
    btd_busy(2);
    assert(!IsWindowEnabled(control(ADD)));
    btd_busy(0);
    assert(IsWindowEnabled(control(LOGIN)));
    SendMessageW(window, WM_CLOSE, 0, 0);
    assert(btd_poll(0) == 7);
    btd_finish();
    puts("Windows queue controls passed");
    return 0;
}
