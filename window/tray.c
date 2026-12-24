// The icon by the clock, which the buddy list can go away to: Windows' notification area, and on Linux
// a StatusNotifierItem with its menu, over D-Bus. Each has a thread of its own, so an open menu holds
// nothing up. What's picked waits until the program asks.
#ifndef _WIN32
#define _GNU_SOURCE
#endif
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { ST_ONLINE, ST_AWAY, ST_IDLE, ST_BUSY };
enum { PICK_NONE, PICK_OPEN, PICK_AVAILABLE, PICK_AWAY, PICK_SIGN_OFF, PICK_QUIT };
typedef struct { int pick; const char *label; } Item; // 0 is a line between the others.
static const Item MENU[] = {
    { PICK_OPEN, "Open Buddy List" }, { 0, "" }, { PICK_AVAILABLE, "Available" }, { PICK_AWAY, "Away…" }, { 0, "" },
    { PICK_SIGN_OFF, "Sign Off" }, { PICK_QUIT, "Quit Palscape Blood" },
};
enum { ITEMS = sizeof MENU / sizeof MENU[0] };

static atomic_int picked, up;

int32_t palscape_tray_pick(void) { return atomic_exchange(&picked, PICK_NONE); }
int32_t palscape_tray_up(void) { return atomic_load(&up); }

static int checked(int pick, int status) { return pick == PICK_AVAILABLE ? status != ST_AWAY : pick == PICK_AWAY && status == ST_AWAY; }

// Puts a dot with your status in the corner of an icon: green, amber, gray or red, with a white rim.
static void badge(uint32_t *argb, int side, int status) {
    static const uint32_t INK[] = { 0x2FB34Au, 0xF5A623u, 0x8E8E93u, 0xFF3B30u };
    float r = (float)side * 0.21f, rim = r + (float)side * 0.07f, at = (float)side - rim;
    for (int y = 0; y < side; y++) {
        for (int x = 0; x < side; x++) {
            // A quarter of a pixel at a time, so its edge is smooth.
            int in = 0, on = 0;
            for (int k = 0; k < 16; k++) {
                float dx = (float)x + ((float)(k % 4) + 0.5f) / 4.0f - at, dy = (float)y + ((float)(k / 4) + 0.5f) / 4.0f - at, d = dx * dx + dy * dy;
                on += d <= rim * rim;
                in += d <= r * r;
            }
            if (!on) continue;
            uint32_t was = argb[y * side + x], a = was >> 24, out = 0;
            for (int sh = 0; sh < 24; sh += 8) {
                uint32_t dot = ((INK[status & 3] >> sh & 255u) * (uint32_t)in + 255u * (uint32_t)(on - in)) / (uint32_t)on;
                // Over nothing there's only the dot's color.
                uint32_t under = a ? (was >> sh & 255u) : dot;
                out |= ((dot * (uint32_t)on + under * (uint32_t)(16 - on)) / 16u) << sh;
            }
            argb[y * side + x] = ((255u * (uint32_t)on + a * (uint32_t)(16 - on)) / 16u) << 24 | out;
        }
    }
}

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdlib.h>

enum { WM_ICON = WM_APP + 1, WM_CHANGED };
static SRWLOCK lock = SRWLOCK_INIT;
static struct { int status; wchar_t tip[128]; } want = { -1, { 0 } };
static HWND win;
static UINT restarted;

static HICON icon_for(int status) {
    int side = GetSystemMetrics(SM_CXSMICON);
    HICON plain = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, side, side, 0), out = NULL;
    BITMAPINFO bi = { .bmiHeader = { sizeof(BITMAPINFOHEADER), side, -side, 1, 32, BI_RGB, 0, 0, 0, 0, 0 } };
    void *px = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP color = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &px, NULL, 0), mask = CreateBitmap(side, side, 1, 1, NULL);
    if (plain && dc && color && mask) {
        HGDIOBJ was = SelectObject(dc, color);
        DrawIconEx(dc, 0, 0, plain, side, side, 0, NULL, DI_NORMAL);
        GdiFlush();
        SelectObject(dc, was);
        badge(px, side, status);
        ICONINFO ii = { TRUE, 0, 0, mask, color };
        out = CreateIconIndirect(&ii);
    }
    if (color) DeleteObject(color);
    if (mask) DeleteObject(mask);
    if (dc) DeleteDC(dc);
    if (out && plain) DestroyIcon(plain);
    return out ? out : plain;
}

static void show_icon(void) {
    NOTIFYICONDATAW d = { .cbSize = sizeof d, .hWnd = win, .uID = 1, .uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP, .uCallbackMessage = WM_ICON };
    AcquireSRWLockShared(&lock);
    int status = want.status;
    memcpy(d.szTip, want.tip, sizeof d.szTip);
    ReleaseSRWLockShared(&lock);
    if (status < 0) { Shell_NotifyIconW(NIM_DELETE, &d); atomic_store(&up, 0); return; }
    d.hIcon = icon_for(status);
    int ok = Shell_NotifyIconW(NIM_MODIFY, &d) || Shell_NotifyIconW(NIM_ADD, &d);
    if (d.hIcon) DestroyIcon(d.hIcon);
    // It may have been told to go meanwhile.
    AcquireSRWLockShared(&lock);
    if (want.status < 0) { Shell_NotifyIconW(NIM_DELETE, &d); ok = 0; }
    atomic_store(&up, ok);
    ReleaseSRWLockShared(&lock);
}

static void show_menu(void) {
    HMENU m = CreatePopupMenu();
    if (!m) return;
    AcquireSRWLockShared(&lock);
    int status = want.status;
    ReleaseSRWLockShared(&lock);
    for (int i = 0; i < ITEMS; i++) {
        wchar_t label[64];
        MultiByteToWideChar(CP_UTF8, 0, MENU[i].label, -1, label, 64);
        if (!MENU[i].pick) AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        else AppendMenuW(m, MF_STRING | (checked(MENU[i].pick, status) ? MF_CHECKED : 0), (UINT_PTR)MENU[i].pick, label);
    }
    SetMenuDefaultItem(m, PICK_OPEN, FALSE);
    POINT at;
    GetCursorPos(&at);
    // Otherwise it stays up when you click somewhere else.
    SetForegroundWindow(win);
    int pick = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | (GetSystemMetrics(SM_MENUDROPALIGNMENT) ? TPM_RIGHTALIGN : 0), at.x, at.y, 0, win, NULL);
    PostMessageW(win, WM_NULL, 0, 0);
    DestroyMenu(m);
    if (pick) atomic_store(&picked, pick);
}

static LRESULT CALLBACK heard(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_ICON && LOWORD(lp) == WM_LBUTTONUP) { atomic_store(&picked, PICK_OPEN); return 0; }
    if (msg == WM_ICON && LOWORD(lp) == WM_RBUTTONUP) { show_menu(); return 0; }
    // Windows is signing out, or an installer needs our files. The buddy list would only hide.
    if (msg == WM_ENDSESSION && wp) { atomic_store(&picked, PICK_QUIT); return 0; }
    // Explorer starting again, or a screen with another scale.
    if (msg == WM_CHANGED || msg == WM_DISPLAYCHANGE || (restarted && msg == restarted)) { show_icon(); return 0; }
    return DefWindowProcW(w, msg, wp, lp);
}

static DWORD WINAPI tend(LPVOID ready) {
    WNDCLASSW wc = { .lpfnWndProc = heard, .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"PalscapeBloodTray" };
    RegisterClassW(&wc);
    restarted = RegisterWindowMessageW(L"TaskbarCreated");
    win = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, NULL, NULL, wc.hInstance, NULL);
    HWND mine = win;
    SetEvent((HANDLE)ready);
    MSG m;
    while (mine && GetMessageW(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}

void palscape_tray(int32_t status, const uint8_t *tip, size_t len) {
    static int tried;
    AcquireSRWLockExclusive(&lock);
    want.status = status;
    int n = len && len < 512 ? MultiByteToWideChar(CP_UTF8, 0, (const char *)tip, (int)len, NULL, 0) : 0;
    wchar_t all[512];
    if (n > 0 && n < 512) {
        MultiByteToWideChar(CP_UTF8, 0, (const char *)tip, (int)len, all, 512);
        if (n > 127) n = 127;
        if (n && IS_HIGH_SURROGATE(all[n - 1])) n--;
        memcpy(want.tip, all, (size_t)n * sizeof(wchar_t));
        want.tip[n] = 0;
    }
    ReleaseSRWLockExclusive(&lock);
    if (status < 0) {
        // At once: the program may be about to end, and the icon would stay behind.
        if (win) { NOTIFYICONDATAW d = { .cbSize = sizeof d, .hWnd = win, .uID = 1 }; Shell_NotifyIconW(NIM_DELETE, &d); }
        atomic_store(&up, 0);
        return;
    }
    if (!tried) {
        tried = 1;
        HANDLE ready = CreateEventW(NULL, TRUE, FALSE, NULL), t = ready ? CreateThread(NULL, 0, tend, ready, 0, NULL) : NULL;
        if (t) { WaitForSingleObject(ready, 5000); CloseHandle(t); }
        if (ready) CloseHandle(ready);
    }
    if (win) PostMessageW(win, WM_CHANGED, 0, 0);
}

#else
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

// libdbus is only looked for: without it there's no tray. These are its types and calls, as it has them.
typedef struct Conn Conn;
typedef struct Message Message;
typedef struct { _Alignas(16) char room[128]; } Iter;
typedef uint32_t Bool;
static struct {
    void (*threads)(void);
    Conn *(*get)(int, void *);
    void (*stay)(Conn *, Bool);
    void (*end)(Conn *), (*let)(Conn *);
    const char *(*me)(Conn *);
    Bool (*wait)(Conn *, int);
    Message *(*pop)(Conn *);
    Bool (*send)(Conn *, Message *, uint32_t *);
    Message *(*ask)(Conn *, Message *, int, void *);
    void (*flush)(Conn *);
    Message *(*call)(const char *, const char *, const char *, const char *);
    Message *(*reply)(Message *);
    Message *(*error)(Message *, const char *, const char *);
    Message *(*signal)(const char *, const char *, const char *);
    void (*drop)(Message *);
    int (*kind)(Message *);
    Bool (*silent)(Message *);
    const char *(*path)(Message *), *(*iface)(Message *), *(*member)(Message *);
    Bool (*read)(Message *, Iter *);
    int (*type)(Iter *);
    void (*basic)(Iter *, void *);
    Bool (*next)(Iter *);
    void (*into)(Iter *, Iter *);
    void (*write)(Message *, Iter *);
    Bool (*put)(Iter *, int, const void *);
    Bool (*open)(Iter *, int, const char *, Iter *);
    Bool (*close)(Iter *, Iter *);
    Bool (*bytes)(Iter *, int, const void *, int);
} bus;

static int find_bus(void) {
    void *lib = dlopen("libdbus-1.so.3", RTLD_NOW);
    if (!lib) return 0;
    const struct { void *to; const char *name; } all[] = {
        { &bus.threads, "dbus_threads_init_default" }, { &bus.get, "dbus_bus_get_private" }, { &bus.stay, "dbus_connection_set_exit_on_disconnect" },
        { &bus.end, "dbus_connection_close" }, { &bus.let, "dbus_connection_unref" },
        { &bus.me, "dbus_bus_get_unique_name" }, { &bus.wait, "dbus_connection_read_write" }, { &bus.pop, "dbus_connection_pop_message" },
        { &bus.send, "dbus_connection_send" }, { &bus.ask, "dbus_connection_send_with_reply_and_block" }, { &bus.flush, "dbus_connection_flush" },
        { &bus.call, "dbus_message_new_method_call" }, { &bus.reply, "dbus_message_new_method_return" }, { &bus.error, "dbus_message_new_error" },
        { &bus.signal, "dbus_message_new_signal" }, { &bus.drop, "dbus_message_unref" }, { &bus.kind, "dbus_message_get_type" },
        { &bus.silent, "dbus_message_get_no_reply" }, { &bus.path, "dbus_message_get_path" }, { &bus.iface, "dbus_message_get_interface" },
        { &bus.member, "dbus_message_get_member" }, { &bus.read, "dbus_message_iter_init" }, { &bus.type, "dbus_message_iter_get_arg_type" },
        { &bus.basic, "dbus_message_iter_get_basic" }, { &bus.next, "dbus_message_iter_next" }, { &bus.into, "dbus_message_iter_recurse" },
        { &bus.write, "dbus_message_iter_init_append" }, { &bus.put, "dbus_message_iter_append_basic" }, { &bus.open, "dbus_message_iter_open_container" },
        { &bus.close, "dbus_message_iter_close_container" }, { &bus.bytes, "dbus_message_iter_append_fixed_array" },
    };
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) {
        void *f = dlsym(lib, all[i].name);
        if (!f) return 0;
        memcpy(all[i].to, &f, sizeof f);
    }
    return 1;
}

#define WATCHER "org.kde.StatusNotifierWatcher"
#define ITEM "org.kde.StatusNotifierItem"
#define DBUSMENU "com.canonical.dbusmenu"
#define PROPS "org.freedesktop.DBus.Properties"
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static struct { int status; char tip[512]; } want = { -1, "" };
static uint32_t *art; // The icon: its side twice, then its pixels, for each size.
static size_t art_len;

static void read_art(void) {
    char path[4096];
    ssize_t n = readlink("/proc/self/exe", path, sizeof path - 32);
    if (n <= 0) return;
    path[n] = 0;
    char *slash = strrchr(path, '/');
    if (!slash) return;
    strcpy(slash, "/lib/icon.argb");
    FILE *f = fopen(path, "rb");
    if (!f) return;
    art = malloc(60000 * sizeof *art);
    if (art) art_len = fread(art, sizeof *art, 60000, f);
    fclose(f);
}

static void put_str(Iter *to, const char *s) { bus.put(to, 's', &s); }
static void put_int(Iter *to, int32_t n) { bus.put(to, 'i', &n); }

// The pictures, in every size up to 48: a(iiay), with the bytes of a pixel from alpha to blue.
static void put_art(Iter *to, int status) {
    Iter list, one, bytes;
    bus.open(to, 'a', "(iiay)", &list);
    for (size_t at = 0; status >= 0 && at + 2 <= art_len;) {
        uint32_t side = art[at];
        at += 2;
        if (!side || side > 256 || (size_t)side * side > art_len - at) break;
        uint32_t *px = side <= 48 ? malloc((size_t)side * side * 4) : NULL;
        if (px) {
            memcpy(px, art + at, (size_t)side * side * 4);
            badge(px, (int)side, status);
            uint8_t *b = (uint8_t *)px;
            for (size_t i = 0; i < (size_t)side * side; i++) {
                uint32_t c = px[i];
                b[i * 4] = (uint8_t)(c >> 24); b[i * 4 + 1] = (uint8_t)(c >> 16); b[i * 4 + 2] = (uint8_t)(c >> 8); b[i * 4 + 3] = (uint8_t)c;
            }
            bus.open(&list, 'r', NULL, &one);
            put_int(&one, (int32_t)side);
            put_int(&one, (int32_t)side);
            bus.open(&one, 'a', "y", &bytes);
            bus.bytes(&bytes, 'y', &b, (int)(side * side * 4));
            bus.close(&one, &bytes);
            bus.close(&list, &one);
            free(px);
        }
        at += (size_t)side * side;
    }
    bus.close(to, &list);
}

// One property as a variant. 0 for one there isn't.
static int put_prop(Iter *to, const char *iface, const char *name, int status, const char *tip) {
    static const struct { const char *iface, *name, *is; } WORDS[] = {
        { ITEM, "Category", "Communications" }, { ITEM, "Id", "palscape-blood" }, { ITEM, "Title", "Palscape Blood" }, { ITEM, "Status", "Active" },
        { ITEM, "IconName", "" }, { ITEM, "IconThemePath", "" }, { ITEM, "OverlayIconName", "" }, { ITEM, "AttentionIconName", "" }, { ITEM, "AttentionMovieName", "" },
        { DBUSMENU, "TextDirection", "ltr" }, { DBUSMENU, "Status", "normal" },
    };
    Iter v, in;
    for (size_t i = 0; i < sizeof WORDS / sizeof WORDS[0]; i++) {
        if (strcmp(iface, WORDS[i].iface) || strcmp(name, WORDS[i].name)) continue;
        bus.open(to, 'v', "s", &v);
        put_str(&v, WORDS[i].is);
        bus.close(to, &v);
        return 1;
    }
    if (!strcmp(iface, DBUSMENU)) {
        if (!strcmp(name, "Version")) {
            uint32_t three = 3;
            bus.open(to, 'v', "u", &v);
            bus.put(&v, 'u', &three);
        } else if (!strcmp(name, "IconThemePath")) {
            bus.open(to, 'v', "as", &v);
            bus.open(&v, 'a', "s", &in);
            bus.close(&v, &in);
        } else return 0;
    } else if (!strcmp(name, "WindowId")) {
        bus.open(to, 'v', "i", &v);
        put_int(&v, 0);
    } else if (!strcmp(name, "ItemIsMenu")) {
        Bool no = 0;
        bus.open(to, 'v', "b", &v);
        bus.put(&v, 'b', &no);
    } else if (!strcmp(name, "Menu")) {
        const char *menu = "/MenuBar";
        bus.open(to, 'v', "o", &v);
        bus.put(&v, 'o', &menu);
    } else if (!strcmp(name, "IconPixmap") || !strcmp(name, "OverlayIconPixmap") || !strcmp(name, "AttentionIconPixmap")) {
        bus.open(to, 'v', "a(iiay)", &v);
        put_art(&v, !strcmp(name, "IconPixmap") ? status : -1);
    } else if (!strcmp(name, "ToolTip")) {
        bus.open(to, 'v', "(sa(iiay)ss)", &v);
        bus.open(&v, 'r', NULL, &in);
        put_str(&in, "");
        put_art(&in, -1);
        put_str(&in, tip);
        put_str(&in, "");
        bus.close(&v, &in);
    } else return 0;
    bus.close(to, &v);
    return 1;
}

static void put_props(Iter *to, const char *iface, int status, const char *tip) {
    static const char *const NAMES[] = { "Category", "Id", "Title", "Status", "WindowId", "IconThemePath", "IconName", "IconPixmap", "OverlayIconName", "OverlayIconPixmap",
        "AttentionIconName", "AttentionIconPixmap", "AttentionMovieName", "ToolTip", "ItemIsMenu", "Menu", "Version", "TextDirection" };
    Iter all, one;
    bus.open(to, 'a', "{sv}", &all);
    int menu = !strcmp(iface, DBUSMENU);
    for (size_t i = 0; i < sizeof NAMES / sizeof NAMES[0]; i++) {
        if (menu ? strcmp(NAMES[i], "Status") && strcmp(NAMES[i], "IconThemePath") && i < 16 : i >= 16) continue;
        bus.open(&all, 'e', NULL, &one);
        put_str(&one, NAMES[i]);
        put_prop(&one, iface, NAMES[i], status, tip);
        bus.close(&all, &one);
    }
    bus.close(to, &all);
}

static void put_pair(Iter *to, const char *key, int type, const void *value) {
    Iter one, v;
    char sign[2] = { (char)type, 0 };
    bus.open(to, 'e', NULL, &one);
    put_str(&one, key);
    bus.open(&one, 'v', sign, &v);
    bus.put(&v, type, value);
    bus.close(&one, &v);
    bus.close(to, &one);
}

// What a menu item is like. Number 0 is the menu itself, and the rest are MENU's, from 1.
static void put_item(Iter *to, int id, int status) {
    Iter all;
    bus.open(to, 'a', "{sv}", &all);
    if (id == 0) {
        const char *sub = "submenu";
        put_pair(&all, "children-display", 's', &sub);
    } else if (!MENU[id - 1].pick) {
        const char *line = "separator";
        put_pair(&all, "type", 's', &line);
    } else {
        const char *mark = "checkmark";
        int32_t on = checked(MENU[id - 1].pick, status);
        put_pair(&all, "label", 's', &MENU[id - 1].label);
        if (MENU[id - 1].pick == PICK_AVAILABLE || MENU[id - 1].pick == PICK_AWAY) {
            put_pair(&all, "toggle-type", 's', &mark);
            put_pair(&all, "toggle-state", 'i', &on);
        }
    }
    bus.close(to, &all);
}

static void put_layout(Iter *to, int id, int deep, int status) {
    Iter it, kids, v;
    bus.open(to, 'r', NULL, &it);
    put_int(&it, id);
    put_item(&it, id, status);
    bus.open(&it, 'a', "v", &kids);
    for (int i = 1; id == 0 && deep && i <= ITEMS; i++) {
        bus.open(&kids, 'v', "(ia{sv}av)", &v);
        put_layout(&v, i, 0, status);
        bus.close(&kids, &v);
    }
    bus.close(&it, &kids);
    bus.close(to, &it);
}

static int32_t next_int(Iter *from) {
    int32_t n = -1;
    if (bus.type(from) == 'i') bus.basic(from, &n);
    bus.next(from);
    return n;
}
static const char *next_str(Iter *from) {
    const char *s = "";
    if (bus.type(from) == 's') bus.basic(from, &s);
    bus.next(from);
    return s;
}

static void clicked(int id, const char *what) {
    if (id >= 1 && id <= ITEMS && MENU[id - 1].pick && !strcmp(what, "clicked")) atomic_store(&picked, MENU[id - 1].pick);
}

static const char ABOUT_ITEM[] = "<node><interface name=\"" ITEM "\">"
    "<property name=\"Category\" type=\"s\" access=\"read\"/><property name=\"Id\" type=\"s\" access=\"read\"/><property name=\"Title\" type=\"s\" access=\"read\"/>"
    "<property name=\"Status\" type=\"s\" access=\"read\"/><property name=\"WindowId\" type=\"i\" access=\"read\"/><property name=\"IconName\" type=\"s\" access=\"read\"/>"
    "<property name=\"IconPixmap\" type=\"a(iiay)\" access=\"read\"/><property name=\"ToolTip\" type=\"(sa(iiay)ss)\" access=\"read\"/>"
    "<property name=\"ItemIsMenu\" type=\"b\" access=\"read\"/><property name=\"Menu\" type=\"o\" access=\"read\"/>"
    "<method name=\"Activate\"><arg name=\"x\" type=\"i\" direction=\"in\"/><arg name=\"y\" type=\"i\" direction=\"in\"/></method>"
    "<method name=\"SecondaryActivate\"><arg name=\"x\" type=\"i\" direction=\"in\"/><arg name=\"y\" type=\"i\" direction=\"in\"/></method>"
    "<signal name=\"NewIcon\"/><signal name=\"NewToolTip\"/></interface></node>";

static Message *answer(Message *m, int status, const char *tip, uint32_t made) {
    const char *iface = bus.iface(m), *member = bus.member(m), *path = bus.path(m);
    if (!iface) iface = "";
    if (!member || !path) return NULL;
    Message *r = bus.reply(m);
    if (!r) return NULL;
    Iter in, out, list, one;
    int args = (int)bus.read(m, &in);
    bus.write(r, &out);
    if (!strcmp(iface, PROPS) && args) {
        const char *of = next_str(&in);
        if (!strcmp(member, "GetAll")) { put_props(&out, of, status, tip); return r; }
        if (!strcmp(member, "Get") && put_prop(&out, of, next_str(&in), status, tip)) return r;
    } else if (!strcmp(member, "Introspect") && !strcmp(path, "/StatusNotifierItem")) {
        put_str(&out, ABOUT_ITEM);
        return r;
    } else if (!strcmp(iface, ITEM)) {
        if (!strcmp(member, "Activate") || !strcmp(member, "SecondaryActivate")) atomic_store(&picked, PICK_OPEN);
        return r;
    } else if (!strcmp(iface, DBUSMENU) && args) {
        if (!strcmp(member, "GetLayout")) {
            int32_t id = next_int(&in), deep = next_int(&in);
            if (id >= 0 && id <= ITEMS) {
                bus.put(&out, 'u', &made);
                put_layout(&out, id, deep, status);
                return r;
            }
        } else if (!strcmp(member, "GetGroupProperties") && bus.type(&in) == 'a') {
            Iter ids;
            bus.into(&in, &ids);
            int some = bus.type(&ids) == 'i';
            bus.open(&out, 'a', "(ia{sv})", &list);
            for (int32_t id = some ? next_int(&ids) : 0, i = 0; some ? id >= 0 : i <= ITEMS; id = some ? next_int(&ids) : id, i++) {
                int32_t n = some ? id : i;
                if (n > ITEMS) continue;
                bus.open(&list, 'r', NULL, &one);
                put_int(&one, n);
                put_item(&one, n, status);
                bus.close(&list, &one);
            }
            bus.close(&out, &list);
            return r;
        } else if (!strcmp(member, "Event")) {
            int32_t id = next_int(&in);
            clicked(id, next_str(&in));
            return r;
        } else if (!strcmp(member, "EventGroup") && bus.type(&in) == 'a') {
            Iter all, e;
            for (bus.into(&in, &all); bus.type(&all) == 'r'; bus.next(&all)) {
                bus.into(&all, &e);
                int32_t id = next_int(&e);
                clicked(id, next_str(&e));
            }
            bus.open(&out, 'a', "i", &list);
            bus.close(&out, &list);
            return r;
        } else if (!strcmp(member, "AboutToShow")) {
            Bool no = 0;
            bus.put(&out, 'b', &no);
            return r;
        } else if (!strcmp(member, "AboutToShowGroup")) {
            for (int i = 0; i < 2; i++) { bus.open(&out, 'a', "i", &list); bus.close(&out, &list); }
            return r;
        }
    }
    bus.drop(r);
    return bus.error(m, "org.freedesktop.DBus.Error.UnknownMethod", "Not here");
}

// Asks and waits, but not for long. The answer, or NULL.
static Message *ask(Conn *c, Message *m) {
    Message *r = m ? bus.ask(c, m, 1000, NULL) : NULL;
    if (m) bus.drop(m);
    return r;
}

// Who draws the tray, and whether someone does: `who` gets the program's own name on the bus.
static int drawn(Conn *c, char *who, size_t cap) {
    Iter it, v;
    const char *name = WATCHER;
    *who = 0;
    Message *m = bus.call("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "GetNameOwner");
    if (!m) return 0;
    bus.write(m, &it);
    put_str(&it, name);
    Message *r = ask(c, m);
    if (!r) return 0;
    if (bus.kind(r) == 2 && bus.read(r, &it)) snprintf(who, cap, "%s", next_str(&it));
    bus.drop(r);
    if (!*who || !(m = bus.call(WATCHER, "/StatusNotifierWatcher", PROPS, "Get"))) return 0;
    bus.write(m, &it);
    put_str(&it, WATCHER);
    put_str(&it, "IsStatusNotifierHostRegistered");
    Bool yes = 0;
    if ((r = ask(c, m))) {
        if (bus.kind(r) == 2 && bus.read(r, &it) && bus.type(&it) == 'v') { bus.into(&it, &v); if (bus.type(&v) == 'b') bus.basic(&v, &yes); }
        bus.drop(r);
    }
    return yes != 0;
}

static int join(Conn *c) {
    Message *m = bus.call(WATCHER, "/StatusNotifierWatcher", WATCHER, "RegisterStatusNotifierItem");
    if (!m) return 0;
    Iter it;
    bus.write(m, &it);
    // Our own name on the bus, as Ubuntu's and KDE's both take.
    put_str(&it, bus.me(c));
    // Not waited for: some ask about the icon first.
    int ok = (int)bus.send(c, m, NULL);
    bus.drop(m);
    return ok;
}

static void tell(Conn *c, const char *path, const char *iface, const char *name, uint32_t made) {
    Message *m = bus.signal(path, iface, name);
    if (!m) return;
    if (made) {
        Iter it;
        bus.write(m, &it);
        bus.put(&it, 'u', &made);
        put_int(&it, 0);
    }
    bus.send(c, m, NULL);
    bus.drop(m);
}

static void *tend(void *arg) {
    (void)arg;
    if (!find_bus()) return NULL;
    bus.threads();
    read_art();
    Conn *c = NULL;
    char who[128] = "", now[128], tip[512] = "", had[512] = "";
    int status = -1, shown = -1;
    uint32_t made = 1;
    for (time_t looked = 0;;) {
        pthread_mutex_lock(&lock);
        status = want.status;
        memcpy(tip, want.tip, sizeof tip);
        pthread_mutex_unlock(&lock);
        // An icon goes away with its connection, which is the only way.
        if (!c || status < 0) {
            if (c) { bus.end(c); bus.let(c); c = NULL; }
            atomic_store(&up, 0);
            *who = 0;
            looked = 0;
            shown = -1;
            if (status < 0 || !(c = bus.get(0, NULL))) { nanosleep(&(struct timespec){ 0, 300000000 }, NULL); continue; }
            bus.stay(c, 0);
        }
        struct timespec t;
        clock_gettime(CLOCK_MONOTONIC, &t);
        // The desktop's panel may start after us, or again.
        if (!looked || t.tv_sec >= looked + 3) {
            looked = t.tv_sec;
            int yes = drawn(c, now, sizeof now);
            if (yes && strcmp(now, who)) yes = join(c);
            strcpy(who, yes ? now : "");
            atomic_store(&up, yes);
        }
        if (*who && shown >= 0 && (shown != status || strcmp(had, tip))) {
            if (shown != status) {
                tell(c, "/StatusNotifierItem", ITEM, "NewIcon", 0);
                tell(c, "/MenuBar", DBUSMENU, "LayoutUpdated", ++made);
            }
            tell(c, "/StatusNotifierItem", ITEM, "NewToolTip", 0);
        }
        shown = status;
        memcpy(had, tip, sizeof had);
        for (Message *m; (m = bus.pop(c));) {
            if (bus.kind(m) == 1) {
                Message *r = answer(m, status, tip, made);
                if (r) { if (!bus.silent(m)) bus.send(c, r, NULL); bus.drop(r); }
            }
            bus.drop(m);
        }
        bus.flush(c);
        if (!bus.wait(c, 300)) {
            // The bus is gone, and likely the desktop.
            nanosleep(&(struct timespec){ 1, 0 }, NULL);
            atomic_store(&up, 0);
            pthread_mutex_lock(&lock);
            want.status = -1;
            pthread_mutex_unlock(&lock);
            continue;
        }
    }
}

void palscape_tray(int32_t status, const uint8_t *tip, size_t len) {
    static int tried;
    pthread_mutex_lock(&lock);
    want.status = status;
    if (len < sizeof want.tip) { memcpy(want.tip, tip, len); want.tip[len] = 0; }
    pthread_mutex_unlock(&lock);
    if (status < 0) { atomic_store(&up, 0); return; }
    if (!tried) {
        tried = 1;
        pthread_t t;
        if (pthread_create(&t, NULL, tend, NULL) == 0) pthread_detach(t);
    }
}
#endif
