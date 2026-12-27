// The things Blood's standard library doesn't have: local wall-clock time, and asking the system
// not to sleep. Each system has its own section, and each lets go by itself if the app dies.
#include <stdint.h>
#include <time.h>

// Seconds since 1970.
uint64_t big_clock_epoch(void) {
    return (uint64_t)time(NULL);
}

// Local time packed into one number, low bits first:
// second 6, minute 6, hour 5, weekday 3 (0 = Sunday), day 5, month 4 (0 = January), millisecond 10.
static uint64_t pack(int sec, int min, int hour, int weekday, int day, int month, int ms) {
    return (uint64_t)(sec > 59 ? 59 : sec) | (uint64_t)min << 6 | (uint64_t)hour << 12 | (uint64_t)weekday << 17 |
           (uint64_t)day << 20 | (uint64_t)month << 25 | (uint64_t)ms << 29;
}

// big_clock_awake(mode) is the same everywhere. 0: allow sleep. 1: keep the computer awake.
// 2: keep the screen on too. Returns 1 on success; on failure nothing changes.

#ifdef _WIN32
// ---------------------------------------------------------------- Windows
#include <windows.h>

uint64_t big_clock_local(void) {
    SYSTEMTIME t;
    GetLocalTime(&t);
    return pack(t.wSecond, t.wMinute, t.wHour, t.wDayOfWeek, t.wDay, t.wMonth - 1, t.wMilliseconds);
}

static HANDLE held = NULL;

uint32_t big_clock_awake(uint32_t mode) {
    HANDLE next = NULL;
    if (mode != 0) {
        REASON_CONTEXT why = {0};
        why.Version = POWER_REQUEST_CONTEXT_VERSION;
        why.Flags = POWER_REQUEST_CONTEXT_SIMPLE_STRING;
        why.Reason.SimpleReasonString = (LPWSTR)L"Big Clock is keeping this PC awake";
        next = PowerCreateRequest(&why);
        if (next == INVALID_HANDLE_VALUE || next == NULL) return 0;
        if (!PowerSetRequest(next, PowerRequestSystemRequired) ||
            (mode == 2 && !PowerSetRequest(next, PowerRequestDisplayRequired))) {
            CloseHandle(next);
            return 0;
        }
    }
    if (held != NULL) CloseHandle(held); // Closing a request ends it.
    held = next;
    return 1;
}

#else
#include <sys/time.h>

uint64_t big_clock_local(void) {
    struct timeval tv;
    struct tm t;
    gettimeofday(&tv, NULL);
    time_t secs = tv.tv_sec;
    localtime_r(&secs, &t);
    return pack(t.tm_sec, t.tm_min, t.tm_hour, t.tm_wday, t.tm_mday, t.tm_mon, (int)(tv.tv_usec / 1000));
}

#ifdef __APPLE__
// ---------------------------------------------------------------- macOS
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/pwr_mgt/IOPMLib.h>

static IOPMAssertionID held = kIOPMNullAssertionID;

// Mode 1 is `caffeinate -i` and mode 2 is `caffeinate -d`.
uint32_t big_clock_awake(uint32_t mode) {
    IOPMAssertionID next = kIOPMNullAssertionID;
    if (mode != 0) {
        CFStringRef type = mode == 2 ? kIOPMAssertionTypePreventUserIdleDisplaySleep
                                     : kIOPMAssertionTypePreventUserIdleSystemSleep;
        if (IOPMAssertionCreateWithName(type, kIOPMAssertionLevelOn, CFSTR("Big Clock is keeping this Mac awake"),
                                        &next) != kIOReturnSuccess)
            return 0;
    }
    if (held != kIOPMNullAssertionID) IOPMAssertionRelease(held);
    held = next;
    return 1;
}

#else
// ---------------------------------------------------------------- Linux
// Sleep is held off through systemd-logind (or elogind), and the screen through the desktop's
// org.freedesktop.ScreenSaver. Both are D-Bus calls. libdbus is loaded when first needed, so the
// app builds without its headers and still opens as a plain clock where it's missing.
#include <dlfcn.h>
#include <stddef.h>
#include <unistd.h>

typedef struct DBusConnection DBusConnection;
typedef struct DBusMessage DBusMessage;
enum { BUS_SESSION = 0, BUS_SYSTEM = 1, TYPE_END = 0, TYPE_STRING = 's', TYPE_UINT32 = 'u', TYPE_FD = 'h' };
enum { REPLY_MS = 2000 };

static struct {
    DBusConnection *(*bus_get_private)(int, void *);
    void (*set_exit_on_disconnect)(DBusConnection *, uint32_t);
    void (*close)(DBusConnection *);
    void (*conn_unref)(DBusConnection *);
    DBusMessage *(*new_call)(const char *, const char *, const char *, const char *);
    uint32_t (*append)(DBusMessage *, int, ...);
    DBusMessage *(*send)(DBusConnection *, DBusMessage *, int, void *);
    uint32_t (*get)(DBusMessage *, void *, int, ...);
    void (*msg_unref)(DBusMessage *);
} dbus;

static int load_dbus(void) {
    static int state = 0; // 0: not tried, 1: ready, -1: missing
    if (state != 0) return state == 1;
    state = -1;
    void *lib = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL);
    if (lib == NULL) return 0;
#define LOAD(field, name) if ((*(void **)&dbus.field = dlsym(lib, name)) == NULL) return 0
    LOAD(bus_get_private, "dbus_bus_get_private");
    LOAD(set_exit_on_disconnect, "dbus_connection_set_exit_on_disconnect");
    LOAD(close, "dbus_connection_close");
    LOAD(conn_unref, "dbus_connection_unref");
    LOAD(new_call, "dbus_message_new_method_call");
    LOAD(append, "dbus_message_append_args");
    LOAD(send, "dbus_connection_send_with_reply_and_block");
    LOAD(get, "dbus_message_get_args");
    LOAD(msg_unref, "dbus_message_unref");
#undef LOAD
    state = 1;
    return 1;
}

static DBusConnection *open_bus(int which) {
    DBusConnection *bus = dbus.bus_get_private(which, NULL);
    // libdbus otherwise ends the whole app if the bus goes away.
    if (bus != NULL) dbus.set_exit_on_disconnect(bus, 0);
    return bus;
}

static void close_bus(DBusConnection *bus) {
    if (bus == NULL) return;
    dbus.close(bus);
    dbus.conn_unref(bus);
}

static const char *const WHO = "Big Clock", *const WHY = "Big Clock is keeping this computer awake";

// Returns a file descriptor that holds off sleep until it's closed, or -1.
static int hold_sleep(const char *what) {
    const char *block = "block";
    int fd = -1;
    DBusConnection *bus = open_bus(BUS_SYSTEM);
    if (bus == NULL) return -1;
    DBusMessage *ask = dbus.new_call("org.freedesktop.login1", "/org/freedesktop/login1",
                                     "org.freedesktop.login1.Manager", "Inhibit");
    if (ask != NULL) {
        DBusMessage *reply = NULL;
        if (dbus.append(ask, TYPE_STRING, &what, TYPE_STRING, &WHO, TYPE_STRING, &WHY, TYPE_STRING, &block, TYPE_END))
            reply = dbus.send(bus, ask, REPLY_MS, NULL);
        if (reply != NULL) {
            if (!dbus.get(reply, NULL, TYPE_FD, &fd, TYPE_END)) fd = -1;
            dbus.msg_unref(reply);
        }
        dbus.msg_unref(ask);
    }
    close_bus(bus);
    return fd;
}

// Returns a connection that keeps the screen on until it's closed, or NULL.
static DBusConnection *hold_screen(void) {
    uint32_t cookie = 0, ok = 0;
    DBusConnection *bus = open_bus(BUS_SESSION);
    if (bus == NULL) return NULL;
    DBusMessage *ask = dbus.new_call("org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver",
                                     "org.freedesktop.ScreenSaver", "Inhibit");
    if (ask != NULL) {
        DBusMessage *reply = NULL;
        if (dbus.append(ask, TYPE_STRING, &WHO, TYPE_STRING, &WHY, TYPE_END))
            reply = dbus.send(bus, ask, REPLY_MS, NULL);
        if (reply != NULL) {
            ok = dbus.get(reply, NULL, TYPE_UINT32, &cookie, TYPE_END);
            dbus.msg_unref(reply);
        }
        dbus.msg_unref(ask);
    }
    if (ok) return bus;
    close_bus(bus);
    return NULL;
}

static int held_sleep = -1;
static DBusConnection *held_screen = NULL;

uint32_t big_clock_awake(uint32_t mode) {
    int sleep_fd = -1;
    DBusConnection *screen = NULL;
    if (mode != 0) {
        if (!load_dbus()) return 0;
        sleep_fd = hold_sleep(mode == 2 ? "sleep:idle" : "sleep");
        if (sleep_fd < 0) return 0;
        if (mode == 2 && (screen = hold_screen()) == NULL) {
            close(sleep_fd);
            return 0;
        }
    }
    if (held_sleep >= 0) close(held_sleep);
    close_bus(held_screen);
    held_sleep = sleep_fd;
    held_screen = screen;
    return 1;
}
#endif
#endif
