// The two things Blood's standard library doesn't have: local wall-clock time, and the macOS
// power assertions that `caffeinate` itself uses.
#include <stdint.h>
#include <time.h>
#include <sys/time.h>

// Seconds since 1970.
uint64_t big_clock_epoch(void) {
    return (uint64_t)time(NULL);
}

// Local time packed into one number, low bits first:
// second 6, minute 6, hour 5, weekday 3 (0 = Sunday), day 5, month 4 (0 = January), millisecond 10.
uint64_t big_clock_local(void) {
    struct timeval tv;
    struct tm t;
    gettimeofday(&tv, NULL);
    time_t secs = tv.tv_sec;
    localtime_r(&secs, &t);
    uint64_t sec = t.tm_sec > 59 ? 59 : (uint64_t)t.tm_sec;
    return sec | (uint64_t)t.tm_min << 6 | (uint64_t)t.tm_hour << 12 | (uint64_t)t.tm_wday << 17 |
           (uint64_t)t.tm_mday << 20 | (uint64_t)t.tm_mon << 25 | (uint64_t)(tv.tv_usec / 1000) << 29;
}

#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/pwr_mgt/IOPMLib.h>

static IOPMAssertionID held = kIOPMNullAssertionID;

// 0: let the Mac sleep. 1: keep the Mac awake (`caffeinate -i`). 2: keep the screen on too
// (`caffeinate -d`). Returns 1 on success. macOS drops the assertion itself if the app dies.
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
// Only macOS can be kept awake; elsewhere the app shows that it couldn't.
uint32_t big_clock_awake(uint32_t mode) {
    return mode == 0;
}
#endif
