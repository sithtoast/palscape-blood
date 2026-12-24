// What Blood's `ui` has no call for: how long nobody has touched the computer, and moving a window.
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

int64_t palscape_quiet_ms(void) {
    LASTINPUTINFO last = {sizeof last, 0};
    // Both wrap around after 49 days, and so does the difference.
    return GetLastInputInfo(&last) ? (int64_t)(DWORD)(GetTickCount() - last.dwTime) : -1;
}

struct Look { wchar_t title[256]; HWND found; };

static BOOL CALLBACK same_title(HWND w, LPARAM p) {
    struct Look *look = (struct Look *)p;
    wchar_t title[256];
    GetWindowTextW(w, title, 256);
    if (!IsWindowVisible(w) || wcscmp(title, look->title) != 0) return TRUE;
    look->found = w;
    return FALSE;
}

// Moves this program's window with that title sideways, from `was` to `to` points off its place. 0 when
// it can't, or when it fills the screen.
int32_t palscape_nudge(const uint8_t *title, size_t len, int32_t was, int32_t to) {
    struct Look look = {{0}, NULL};
    if (len == 0 || len > 1024) return 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)title, (int)len, look.title, 255);
    if (n <= 0) return 0;
    look.title[n] = 0;
    EnumThreadWindows(GetCurrentThreadId(), same_title, (LPARAM)&look);
    RECT r;
    if (!look.found || IsZoomed(look.found) || IsIconic(look.found) || !GetWindowRect(look.found, &r)) return 0;
    // Each place is rounded, not each step, so it ends up where it began.
    int dpi = (int)GetDpiForWindow(look.found), by = MulDiv(to, dpi, 96) - MulDiv(was, dpi, 96);
    return SetWindowPos(look.found, NULL, r.left + by, r.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE) != 0;
}

#else
#include <dlfcn.h>
#include <stdlib.h>

// X11's screen saver extension knows. Wayland tells no program, and its X11 stand-in only sees input
// that goes to X11 windows, so -1 there. The libraries are only looked for: not every system has them.
typedef struct {
    unsigned long window;
    int state, kind;
    unsigned long til_or_since, idle, event_mask;
} SaverInfo;

int64_t palscape_quiet_ms(void) {
    static int tried;
    static void *display;
    static unsigned long root;
    static SaverInfo *info;
    static int (*query)(void *, unsigned long, SaverInfo *);
    if (!tried) {
        tried = 1;
        const char *wayland = getenv("WAYLAND_DISPLAY");
        if (wayland && *wayland) return -1;
        void *x = dlopen("libX11.so.6", RTLD_NOW), *xss = dlopen("libXss.so.1", RTLD_NOW);
        if (!x || !xss) return -1;
        void *(*open)(const char *) = (void *(*)(const char *))dlsym(x, "XOpenDisplay");
        unsigned long (*root_of)(void *) = (unsigned long (*)(void *))dlsym(x, "XDefaultRootWindow");
        int (*has)(void *, int *, int *) = (int (*)(void *, int *, int *))dlsym(xss, "XScreenSaverQueryExtension");
        SaverInfo *(*make)(void) = (SaverInfo *(*)(void))dlsym(xss, "XScreenSaverAllocInfo");
        query = (int (*)(void *, unsigned long, SaverInfo *))dlsym(xss, "XScreenSaverQueryInfo");
        int a, b;
        if (!open || !root_of || !has || !make || !query || !(display = open(NULL))) return -1;
        if (has(display, &a, &b)) { root = root_of(display); info = make(); }
    }
    return info && query(display, root, info) ? (int64_t)info->idle : -1;
}

// Wayland doesn't let a program move its windows, so the window's contents shake instead.
int32_t palscape_nudge(const uint8_t *title, size_t len, int32_t was, int32_t to) { (void)title; (void)len; (void)was; (void)to; return 0; }
#endif
