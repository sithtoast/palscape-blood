// How long since anyone touched the keyboard or mouse, in any program, so that idle means away from the
// computer and not just from our windows. Below 0 when the system won't say.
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

#else
#include <dlfcn.h>
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Each desktop has its own way, so these are asked in turn, as Palscape's own Linux app does (idle.rs):
// - GNOME: Mutter, over D-Bus.
// - Other Wayland desktops (KDE Plasma, Sway, Hyprland, COSMIC): the ext-idle-notify protocol, which says when
//   input stops for a while and when it starts again.
// - X11: its screen saver extension.
// - The org.freedesktop.ScreenSaver service, for whatever else has one. It's last because KDE on Wayland
//   answers 0 or an error.
// The answers can take a while, so a thread waits for them. The libraries are only looked for: not every
// system has them.

/// When there was input last, by `now`. Below 0 is unknown, and 0 is that there's some right now.
static _Atomic int64_t last = -1;

static int64_t now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

struct Need { void *to; const char *name; };

static int find(void *lib, const struct Need *all, size_t n) {
    for (size_t i = 0; lib && i < n; i++) {
        void *f = dlsym(lib, all[i].name);
        if (!f) return 0;
        memcpy(all[i].to, &f, sizeof f);
    }
    return lib != NULL;
}
#define FIND(lib, all) find(dlopen(lib, RTLD_NOW), all, sizeof all / sizeof all[0])

// ── D-Bus ──────────────────────────────────────────────────────────────────────────────────────

static struct {
    void (*threads)(void);
    void *(*get)(int, void *);
    void (*stay)(void *, uint32_t), (*end)(void *), (*let)(void *);
    uint32_t (*alive)(void *);
    void *(*call)(const char *, const char *, const char *, const char *);
    void (*no_start)(void *, uint32_t);
    void *(*ask)(void *, void *, int, void *);
    uint32_t (*args)(void *, void *, int, ...);
    void (*drop)(void *);
} bus;

static int find_bus(void) {
    const struct Need all[] = {
        { &bus.threads, "dbus_threads_init_default" }, { &bus.get, "dbus_bus_get_private" },
        { &bus.stay, "dbus_connection_set_exit_on_disconnect" }, { &bus.end, "dbus_connection_close" },
        { &bus.let, "dbus_connection_unref" }, { &bus.alive, "dbus_connection_get_is_connected" },
        { &bus.call, "dbus_message_new_method_call" }, { &bus.no_start, "dbus_message_set_auto_start" },
        { &bus.ask, "dbus_connection_send_with_reply_and_block" }, { &bus.args, "dbus_message_get_args" },
        { &bus.drop, "dbus_message_unref" },
    };
    if (!FIND("libdbus-1.so.3", all)) return 0;
    bus.threads();
    return 1;
}

/// What a call without arguments answers, when that's milliseconds of `type` ('t' or 'u'), or -1.
static int64_t ask(const char *name, const char *path, const char *iface, const char *method, int type) {
    static int found = -1;
    static void *c;
    if (found < 0) found = find_bus();
    if (!found) return -1;
    if (c && !bus.alive(c)) { bus.end(c); bus.let(c); c = NULL; }
    if (!c) {
        if (!(c = bus.get(0, NULL))) return -1;
        bus.stay(c, 0);
    }
    void *m = bus.call(name, path, iface, method);
    if (!m) return -1;
    bus.no_start(m, 0);
    void *r = bus.ask(c, m, 1000, NULL);
    bus.drop(m);
    if (!r) return -1;
    uint64_t wide = 0;
    uint32_t narrow = 0;
    uint32_t ok = bus.args(r, NULL, type, type == 't' ? (void *)&wide : (void *)&narrow, 0);
    bus.drop(r);
    if (!ok || wide > INT64_MAX) return -1;
    return type == 't' ? (int64_t)wide : (int64_t)narrow;
}

static int64_t mutter(void) {
    return ask("org.gnome.Mutter.IdleMonitor", "/org/gnome/Mutter/IdleMonitor/Core", "org.gnome.Mutter.IdleMonitor", "GetIdletime", 't');
}

static int64_t saver(void) {
    return ask("org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver", "org.freedesktop.ScreenSaver", "GetSessionIdleTime", 'u');
}

// ── Wayland ────────────────────────────────────────────────────────────────────────────────────

// libwayland's types, as it has them, and the protocol ext-idle-notify-v1.
struct Iface;
struct Msg { const char *name, *signature; const struct Iface **types; };
struct Iface { const char *name; int version, method_count; const struct Msg *methods; int event_count; const struct Msg *events; };

static struct {
    void *(*open)(const char *);
    void (*close)(void *);
    int (*fd)(void *), (*trip)(void *), (*ready)(void *), (*read)(void *), (*pending)(void *), (*flush)(void *);
    void (*cancel)(void *);
    void *(*send)(void *, uint32_t, const struct Iface *, uint32_t, uint32_t, ...);
    int (*listen)(void *, void (**)(void), void *);
    const struct Iface *registry, *seat;
} way;

/// How long without input before we're told, in milliseconds. Until then it looks as if there's some.
#define QUIET 5000

static const struct Iface *takes_seat[] = { NULL, NULL, NULL };
static const struct Msg told[] = { { "idled", "", NULL }, { "resumed", "", NULL } };
static const struct Msg gone[] = { { "destroy", "", NULL } };
static const struct Iface notification = { "ext_idle_notification_v1", 2, 1, gone, 2, told };
static const struct Msg asks[] = {
    { "destroy", "", NULL }, { "get_idle_notification", "nuo", takes_seat }, { "get_input_idle_notification", "2nuo", takes_seat },
};
static const struct Iface notifier = { "ext_idle_notifier_v1", 2, 3, asks, 0, NULL };

struct Globals { uint32_t seat, notifier, version; };

static void on_global(void *data, void *registry, uint32_t name, const char *iface, uint32_t version) {
    struct Globals *g = data;
    (void)registry;
    if (!g->seat && !strcmp(iface, "wl_seat")) g->seat = name;
    if (!strcmp(iface, notifier.name)) { g->notifier = name; g->version = version < 2 ? version : 2; }
}
static void on_gone(void *data, void *registry, uint32_t name) { (void)data; (void)registry; (void)name; }
static void on_idled(void *data, void *n) { (void)data; (void)n; atomic_store(&last, now() - QUIET); }
static void on_resumed(void *data, void *n) { (void)data; (void)n; atomic_store(&last, 0); }

/// Follows the desktop on a connection of our own for as long as that lasts. 0 when it hasn't got the protocol.
static int follow_wayland(void) {
    static int found = -1;
    if (found < 0) {
        const struct Need all[] = {
            { &way.open, "wl_display_connect" }, { &way.close, "wl_display_disconnect" }, { &way.fd, "wl_display_get_fd" },
            { &way.trip, "wl_display_roundtrip" }, { &way.ready, "wl_display_prepare_read" }, { &way.read, "wl_display_read_events" },
            { &way.pending, "wl_display_dispatch_pending" }, { &way.flush, "wl_display_flush" }, { &way.cancel, "wl_display_cancel_read" },
            { &way.send, "wl_proxy_marshal_flags" }, { &way.listen, "wl_proxy_add_listener" },
            { &way.registry, "wl_registry_interface" }, { &way.seat, "wl_seat_interface" },
        };
        found = FIND("libwayland-client.so.0", all);
        takes_seat[0] = &notification;
        takes_seat[2] = way.seat;
    }
    void *d = found ? way.open(NULL) : NULL;
    if (!d) return 0;
    static void (*on_registry[])(void) = { (void (*)(void))on_global, (void (*)(void))on_gone };
    static void (*on_notification[])(void) = { (void (*)(void))on_idled, (void (*)(void))on_resumed };
    struct Globals g = { 0, 0, 0 };
    void *registry = way.send(d, 1 /* get_registry */, way.registry, 1, 0, NULL), *seat = NULL, *from = NULL, *n = NULL;
    if (registry && way.listen(registry, on_registry, &g) == 0 && way.trip(d) >= 0 && g.seat && g.notifier) {
        seat = way.send(registry, 0 /* bind */, way.seat, 1, 0, g.seat, "wl_seat", 1, NULL);
        from = way.send(registry, 0, &notifier, g.version, 0, g.notifier, notifier.name, g.version, NULL);
    }
    // Version 2 can go by input alone. Version 1 also waits while a program keeps the screen on, as for a film.
    if (seat && from) n = way.send(from, g.version, &notification, g.version, 0, NULL, QUIET, seat);
    int on = n && way.listen(n, on_notification, NULL) == 0;
    if (on) atomic_store(&last, 0);
    if (on && way.trip(d) < 0) on = 0;
    for (int ok = on; ok;) {
        while (way.ready(d) != 0) if (way.pending(d) < 0) { ok = 0; break; }
        if (!ok) break;
        way.flush(d);
        struct pollfd p = { way.fd(d), POLLIN, 0 };
        if (poll(&p, 1, -1) > 0) ok = way.read(d) == 0; else way.cancel(d);
        if (way.pending(d) < 0) ok = 0;
    }
    atomic_store(&last, -1);
    // The connection takes everything made on it along.
    way.close(d);
    return on;
}

// ── X11 ────────────────────────────────────────────────────────────────────────────────────────

typedef struct {
    unsigned long window;
    int state, kind;
    unsigned long til_or_since, idle, event_mask;
} SaverInfo;

static int64_t x11(void) {
    static int tried;
    static void *display;
    static unsigned long root;
    static SaverInfo *info;
    static int (*query)(void *, unsigned long, SaverInfo *);
    if (!tried) {
        tried = 1;
        void *(*open)(const char *);
        unsigned long (*root_of)(void *);
        int (*has)(void *, int *, int *), a, b;
        SaverInfo *(*make)(void);
        const struct Need x[] = { { &open, "XOpenDisplay" }, { &root_of, "XDefaultRootWindow" } };
        const struct Need xss[] = { { &has, "XScreenSaverQueryExtension" }, { &make, "XScreenSaverAllocInfo" }, { &query, "XScreenSaverQueryInfo" } };
        if (!FIND("libX11.so.6", x) || !FIND("libXss.so.1", xss) || !(display = open(NULL))) return -1;
        if (has(display, &a, &b)) { root = root_of(display); info = make(); }
    }
    return info && query(display, root, info) ? (int64_t)info->idle : -1;
}

// ───────────────────────────────────────────────────────────────────────────────────────────────

static void *watch(void *arg) {
    (void)arg;
    const char *display = getenv("WAYLAND_DISPLAY");
    int wayland = display && *display;
    int64_t looked = -1;
    int missed = 0;
    for (;; nanosleep(&(struct timespec){ 1, 0 }, NULL)) {
        int64_t ms = mutter();
        // Wayland's X11 stand-in only sees input that goes to X11 windows, so it isn't asked there.
        if (ms < 0 && wayland) {
            // Not every second where there's no answer to be had.
            if (looked < 0 || now() - looked >= 30000) {
                looked = now();
                if (follow_wayland()) { looked = -1; continue; }
            }
        } else if (ms < 0) ms = x11();
        if (ms < 0) ms = saver();
        // A desktop that's busy for a moment doesn't make you idle: what it said last still holds.
        if (ms < 0) { if (++missed >= 10) atomic_store(&last, -1); continue; }
        missed = 0;
        // Never 0, which means something else.
        int64_t at = now() - ms;
        atomic_store(&last, at > 0 ? at : 1);
    }
    return NULL;
}

int64_t palscape_quiet_ms(void) {
    static int started;
    if (!started) {
        started = 1;
        pthread_t t;
        if (pthread_create(&t, NULL, watch, NULL) == 0) pthread_detach(t);
    }
    int64_t at = atomic_load(&last);
    return at <= 0 ? at : now() - at;
}
#endif
