// What Blood's `ui` has no call for: how long nobody has touched the computer, moving a window, playing a
// sound and opening a web page.
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <stdlib.h>
#include <string.h>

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

static HWND ours(const uint8_t *title, size_t len) {
    struct Look look = {{0}, NULL};
    int n = len && len <= 1024 ? MultiByteToWideChar(CP_UTF8, 0, (const char *)title, (int)len, look.title, 255) : 0;
    if (n <= 0) return NULL;
    look.title[n] = 0;
    EnumThreadWindows(GetCurrentThreadId(), same_title, (LPARAM)&look);
    return look.found;
}

// Moves this program's window with that title sideways, from `was` to `to` points off its place. 0 when
// it can't, or when it fills the screen.
int32_t palscape_nudge(const uint8_t *title, size_t len, int32_t was, int32_t to) {
    HWND w = ours(title, len);
    RECT r;
    if (!w || IsZoomed(w) || IsIconic(w) || !GetWindowRect(w, &r)) return 0;
    // Each place is rounded, not each step, so it ends up where it began.
    int dpi = (int)GetDpiForWindow(w), by = MulDiv(to, dpi, 96) - MulDiv(was, dpi, 96);
    return SetWindowPos(w, NULL, r.left + by, r.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE) != 0;
}

int32_t palscape_minimized(const uint8_t *title, size_t len) {
    HWND w = ours(title, len);
    return w && IsIconic(w);
}

int32_t palscape_raise(const uint8_t *title, size_t len) {
    HWND w = ours(title, len);
    if (!w) return 0;
    if (IsIconic(w)) ShowWindow(w, SW_RESTORE);
    return SetForegroundWindow(w) != 0;
}

// Windows ends a program itself, or says so (tray.c).
int32_t palscape_lost(uint64_t window) { (void)window; return 0; }

// Windows plays it from here, so it stays until the next one. That stops this one.
int32_t palscape_play(const uint8_t *wav, size_t len) {
    static uint8_t *playing;
    uint8_t *next = malloc(len);
    if (!next) return 0;
    memcpy(next, wav, len);
    PlaySoundW(NULL, NULL, 0);
    free(playing);
    playing = next;
    return PlaySoundW((LPCWSTR)playing, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT) != 0;
}

int32_t palscape_browse(const uint8_t *link, size_t len) {
    // Only web pages: Windows would run a program just as well.
    if (len > 8192 || (len < 8) || (_strnicmp((const char *)link, "http://", 7) != 0 && _strnicmp((const char *)link, "https://", 8) != 0)) return 0;
    wchar_t *wide = calloc(len + 1, sizeof *wide);
    if (!wide) return 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)link, (int)len, wide, (int)len);
    int ok = n > 0 && (INT_PTR)ShellExecuteW(NULL, L"open", wide, NULL, NULL, SW_SHOWNORMAL) > 32;
    free(wide);
    return ok;
}

#else
#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/wait.h>
#include <unistd.h>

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

// From tools/ui-lost.patch. Tests have no windows.
extern uint64_t blood_linux_is_lost(uint64_t) __attribute__((weak));
int32_t palscape_lost(uint64_t window) { return blood_linux_is_lost && blood_linux_is_lost(window); }

// Nor does it tell one that a window is minimized. A window that's shown again comes up in front by itself.
int32_t palscape_minimized(const uint8_t *title, size_t len) { (void)title; (void)len; return 0; }
int32_t palscape_raise(const uint8_t *title, size_t len) { (void)title; (void)len; return 0; }

// PulseAudio, or what stands in for it: PipeWire on most systems, and WSL's own. Without it there's no sound.
typedef struct { int format; uint32_t rate; uint8_t channels; } SampleSpec;
static struct {
    void *(*open)(const char *, const char *, int, const char *, const char *, const SampleSpec *, const void *, const void *, int *);
    int (*write)(void *, const void *, size_t, int *);
    int (*drain)(void *, int *);
    void (*close)(void *);
} pulse;
static atomic_int sounding;

typedef struct { size_t len; uint8_t samples[]; } Sound;

// The calls wait for the sound, so they have a thread.
static void *play(void *arg) {
    Sound *s = arg;
    SampleSpec spec = {3 /* 16 bits, low byte first */, 22050, 1};
    void *out = pulse.open(NULL, "Palscape Blood", 1 /* playback */, NULL, "Sounds", &spec, NULL, NULL, NULL);
    if (out) {
        if (pulse.write(out, s->samples, s->len, NULL) == 0) pulse.drain(out, NULL);
        pulse.close(out);
    }
    free(s);
    atomic_fetch_sub(&sounding, 1);
    return NULL;
}

int32_t palscape_play(const uint8_t *wav, size_t len) {
    static int tried;
    if (!tried) {
        tried = 1;
        void *lib = dlopen("libpulse-simple.so.0", RTLD_NOW);
        if (lib) {
            *(void **)&pulse.open = dlsym(lib, "pa_simple_new");
            *(void **)&pulse.write = dlsym(lib, "pa_simple_write");
            *(void **)&pulse.drain = dlsym(lib, "pa_simple_drain");
            *(void **)&pulse.close = dlsym(lib, "pa_simple_free");
        }
    }
    if (!pulse.open || !pulse.write || !pulse.drain || !pulse.close || len <= 44) return 0;
    if (atomic_fetch_add(&sounding, 1) >= 3) { atomic_fetch_sub(&sounding, 1); return 0; }
    // The samples come after the file's 44 bytes of heading.
    Sound *s = malloc(sizeof *s + len - 44);
    pthread_t thread;
    if (s) { s->len = len - 44; memcpy(s->samples, wav + 44, len - 44); }
    if (!s || pthread_create(&thread, NULL, play, s) != 0) { free(s); atomic_fetch_sub(&sounding, 1); return 0; }
    pthread_detach(thread);
    return 1;
}

int32_t palscape_browse(const uint8_t *link, size_t len) {
    if (len > 8192 || (strncasecmp((const char *)link, "http://", len < 7 ? len : 7) != 0 && strncasecmp((const char *)link, "https://", len < 8 ? len : 8) != 0)) return 0;
    char *to = strndup((const char *)link, len);
    if (!to) return 0;
    pid_t child = fork();
    if (child == 0) {
        // Its own child does it, so nobody has to wait for that one. The last two are WSL's.
        if (fork() != 0) _exit(0);
        setsid();
        int nowhere = open("/dev/null", O_RDWR);
        for (int fd = 0; fd < 3; fd++) dup2(nowhere, fd);
        execl("/bin/sh", "sh", "-c", "for with in xdg-open wslview explorer.exe; do command -v $with && exec $with \"$1\"; done", "sh", to, (char *)NULL);
        _exit(127);
    }
    free(to);
    if (child < 0) return 0;
    waitpid(child, NULL, 0);
    return 1;
}
#endif
