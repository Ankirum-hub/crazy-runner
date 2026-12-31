#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <math.h>
#include <string.h>
#include "pad.h"
#include "../../core/view.h"

typedef struct { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; } XState;
typedef DWORD(WINAPI *XGet)(DWORD, XState *);
static XGet x_get;
typedef struct { WORD low, high; } XShake;
typedef DWORD(WINAPI *XSet)(DWORD, XShake *);
static XSet x_set;
static volatile LONG shake, shake_end, over; /* low motor in the upper half; end: GetTickCount */
typedef struct { volatile LONG kind, held, hit; volatile float x, y; } Slot;
static Slot slot[2]; /* 0: XInput, 1: the others */

static void put(Slot *s, int kind, u32 held, float x, float y) {
    InterlockedOr(&s->hit, (LONG)(held & ~(u32)s->held));
    s->held = (LONG)held; s->x = x; s->y = y;
    s->kind = kind;
}
static void gone(Slot *s) { s->kind = 0; s->held = 0; s->x = s->y = 0; }
static void dead_zone(float *x, float *y) {
    float r = sqrtf(*x * *x + *y * *y), k = r < 0.18f ? 0 : fminf(1, (r - 0.18f) / 0.76f) / r;
    *x *= k; *y *= k;
}

static DWORD WINAPI xbox_main(void *unused) {
    (void)unused;
    int at = -1, next = 0;
    LONG sent = 0;
    for (;;) {
        XState s;
        if (at < 0) { /* asking for an empty place is slow: one at a time */
            if (x_get((DWORD)next, &s) == 0) at = next;
            else { next = (next + 1) & 3; Sleep(250); continue; }
        }
        if (x_get((DWORD)at, &s)) { at = -1; sent = 0; gone(&slot[0]); continue; }
        static const struct { WORD x; u32 b; } MAP[] = { { 0x1000, PB_A }, { 0x2000, PB_B }, { 0x4000, PB_X }, { 0x8000, PB_Y }, { 0x100, PB_L }, { 0x200, PB_R }, { 0x10, PB_START },
            { 0x20, PB_SELECT }, { 1, PB_UP }, { 2, PB_DOWN }, { 4, PB_LEFT }, { 8, PB_RIGHT } };
        u32 held = 0;
        for (unsigned i = 0; i < sizeof MAP / sizeof *MAP; i++) if (s.buttons & MAP[i].x) held |= MAP[i].b;
        float x = s.lx / 32767.0f, y = s.ly / 32767.0f;
        dead_zone(&x, &y);
        put(&slot[0], PAD_XBOX, held, x, y);
        LONG want = over || (LONG)(GetTickCount() - (DWORD)shake_end) >= 0 ? 0 : shake;
        if (want != sent && x_set) {
            XShake v = { (WORD)((u32)want >> 16), (WORD)want };
            if (x_set((DWORD)at, &v) == 0) sent = want;
        }
        if (over) { over = 2; return 0; }
        Sleep(4);
    }
    return 0;
}

/* ---- Nintendo and Sony: their own reports over USB or Bluetooth ---- */
static u32 hat(int h) {
    static const u32 H[8] = { PB_UP, PB_UP | PB_RIGHT, PB_RIGHT, PB_RIGHT | PB_DOWN, PB_DOWN, PB_DOWN | PB_LEFT, PB_LEFT, PB_LEFT | PB_UP };
    return h < 8 ? H[h] : 0;
}
bool pad_parse(int vendor, int product, const u8 *r, int n, u32 *held, float *x, float *y) {
    u32 b = 0;
    if (vendor == 0x057E) {
        if (n >= 12 && r[0] == 0x30) { /* full report: right buttons, middle, left, then sticks of 12 bits */
            static const u32 R[8] = { PB_Y, PB_X, PB_B, PB_A, 0, 0, PB_R, PB_R }, M[8] = { PB_SELECT, PB_START }, L[8] = { PB_DOWN, PB_UP, PB_RIGHT, PB_LEFT, 0, 0, PB_L, PB_L };
            for (int i = 0; i < 8; i++) b |= (r[3] >> i & 1 ? R[i] : 0) | (r[4] >> i & 1 ? M[i] : 0) | (r[5] >> i & 1 ? L[i] : 0);
            *x = (float)((r[6] | (r[7] & 15) << 8) - 2048) / 1450; *y = (float)((r[7] >> 4 | r[8] << 4) - 2048) / 1450;
        } else if (n >= 8 && r[0] == 0x3F) { /* simple report of Bluetooth */
            static const u32 A[8] = { PB_B, PB_A, PB_Y, PB_X, PB_L, PB_R, PB_L, PB_R }, M[8] = { PB_SELECT, PB_START };
            for (int i = 0; i < 8; i++) b |= (r[1] >> i & 1 ? A[i] : 0) | (r[2] >> i & 1 ? M[i] : 0);
            b |= hat(r[3]);
            *x = (float)((r[4] | r[5] << 8) - 32768) / 24000; *y = -(float)((r[6] | r[7] << 8) - 32768) / 24000;
        } else return false;
    } else if (vendor == 0x054C) {
        bool ps5 = product == 0x0CE6 || product == 0x0DF2;
        const u8 *p = r + 1; /* after the number of the report */
        if (r[0] == 0x31 && ps5 && n > 12) p = r + 2;           /* Bluetooth, full */
        else if (r[0] == 0x11 && !ps5 && n > 12) p = r + 3;
        else if (r[0] != 0x01 || n < 8) return false;
        const u8 *k = ps5 && (r[0] == 0x31 || n >= 64) ? p + 7 : p + 4;
        b = hat(k[0] & 15);
        static const u32 F[4] = { PB_X, PB_A, PB_B, PB_Y }, S[8] = { PB_L, PB_R, PB_L, PB_R, PB_SELECT, PB_START }; /* square, cross, circle, triangle */
        for (int i = 0; i < 4; i++) if (k[0] >> (4 + i) & 1) b |= F[i];
        for (int i = 0; i < 8; i++) if (k[1] >> i & 1) b |= S[i];
        *x = ((float)p[0] - 127.5f) / 127.5f; *y = -((float)p[1] - 127.5f) / 127.5f;
    } else return false;
    dead_zone(x, y);
    *held = b;
    return true;
}
static HANDLE find(int *vendor, int *product, int *in, int *out_len) {
    GUID id;
    HidD_GetHidGuid(&id);
    HDEVINFO set = SetupDiGetClassDevsA(&id, NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (set == INVALID_HANDLE_VALUE) return NULL;
    SP_DEVICE_INTERFACE_DATA d = { .cbSize = sizeof d };
    HANDLE found = NULL;
    for (DWORD i = 0; !found && SetupDiEnumDeviceInterfaces(set, NULL, &id, i, &d); i++) {
        union { SP_DEVICE_INTERFACE_DETAIL_DATA_A d; char room[1024]; } path;
        path.d.cbSize = sizeof path.d;
        if (!SetupDiGetDeviceInterfaceDetailA(set, &d, &path.d, sizeof path, NULL, NULL)) continue;
        /* only pads are ever opened: the maker is in the name of the device */
        char *s = path.d.DevicePath;
        for (char *c = s; *c; c++) if (*c >= 'A' && *c <= 'Z') *c = (char)(*c + 32);
        if (!strstr(s, "057e") && !strstr(s, "054c")) continue;
        HANDLE h = CreateFileA(s, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
        if (h == INVALID_HANDLE_VALUE) continue;
        HIDD_ATTRIBUTES a = { .Size = sizeof a };
        PHIDP_PREPARSED_DATA pre = NULL;
        HIDP_CAPS caps = { 0 };
        bool ok = HidD_GetAttributes(h, &a) && HidD_GetPreparsedData(h, &pre);
        if (pre) { HidP_GetCaps(pre, &caps); HidD_FreePreparsedData(pre); }
        ok = ok && caps.UsagePage == 1 && (caps.Usage == 5 || caps.Usage == 4) && caps.InputReportByteLength <= 1024 && caps.OutputReportByteLength <= 1024 &&
             ((a.VendorID == 0x057E && a.ProductID == 0x2009) ||
              (a.VendorID == 0x054C && (a.ProductID == 0x0CE6 || a.ProductID == 0x0DF2 || a.ProductID == 0x05C4 || a.ProductID == 0x09CC)));
        if (!ok) { CloseHandle(h); continue; }
        *vendor = a.VendorID; *product = a.ProductID; *in = caps.InputReportByteLength; *out_len = caps.OutputReportByteLength;
        found = h;
    }
    SetupDiDestroyDeviceInfoList(set);
    return found;
}
static bool wait_io(HANDLE h, OVERLAPPED *o, BOOL now, DWORD *n, DWORD ms) {
    if (!now && GetLastError() != ERROR_IO_PENDING) return false;
    if (WaitForSingleObject(o->hEvent, ms) != WAIT_OBJECT_0) { CancelIo(h); GetOverlappedResult(h, o, n, TRUE); return false; }
    return GetOverlappedResult(h, o, n, FALSE);
}
static void tell(HANDLE h, HANDLE ev, int len, const u8 *what, int n) {
    u8 b[1024] = { 0 };
    DWORD done;
    OVERLAPPED o = { .hEvent = ev };
    if (len < n) return;
    memcpy(b, what, (size_t)n);
    ResetEvent(ev);
    wait_io(h, &o, WriteFile(h, b, (DWORD)len, NULL, &o), &done, 200);
    Sleep(30);
}
static DWORD WINAPI hid_main(void *unused) {
    (void)unused;
    HANDLE ev = CreateEventA(NULL, TRUE, FALSE, NULL);
    for (;; Sleep(1500)) {
        int vendor, product, in, out_len, silent = 0;
        HANDLE h = find(&vendor, &product, &in, &out_len);
        if (!h) continue;
        if (vendor == 0x057E) { /* over a cable the Switch pad says nothing until it is greeted; then ask for full reports */
            static const u8 HELLO[2] = { 0x80, 0x02 }, STAY[2] = { 0x80, 0x04 }, FULL[12] = { 0x01, 0, 0, 1, 0x40, 0x40, 0, 1, 0x40, 0x40, 0x03, 0x30 };
            tell(h, ev, out_len, HELLO, 2); tell(h, ev, out_len, STAY, 2); tell(h, ev, out_len, FULL, 12);
        }
        while (silent < 8) {
            u8 r[1024] = { 0 };
            DWORD n = 0;
            OVERLAPPED o = { .hEvent = ev };
            ResetEvent(ev);
            if (!wait_io(h, &o, ReadFile(h, r, (DWORD)in, NULL, &o), &n, 500)) {
                DWORD e = GetLastError();
                if (e == ERROR_DEVICE_NOT_CONNECTED || e == ERROR_INVALID_HANDLE || e == ERROR_GEN_FAILURE) break;
                silent++;
                continue;
            }
            u32 held; float x, y;
            if (!pad_parse(vendor, product, r, (int)n, &held, &x, &y)) continue;
            silent = 0;
            put(&slot[1], vendor == 0x057E ? PAD_NINTENDO : PAD_PLAYSTATION, held, x, y);
        }
        gone(&slot[1]);
        CloseHandle(h);
    }
    return 0;
}

void pad_init(void) {
    HMODULE m = LoadLibraryA("xinput1_4.dll");
    if (!m) m = LoadLibraryA("xinput9_1_0.dll");
    if (m) x_get = (XGet)(void *)GetProcAddress(m, "XInputGetState");
    if (m) x_set = (XSet)(void *)GetProcAddress(m, "XInputSetState");
    if (x_get) CreateThread(NULL, 0, xbox_main, NULL, 0, NULL);
    CreateThread(NULL, 0, hid_main, NULL, 0, NULL);
}
void pad_rumble(float low, float high, int ms) {
    LONG v = (LONG)((u32)(low * 65535) << 16 | (u32)(high * 65535));
    DWORD now = GetTickCount();
    bool busy = (LONG)(now - (DWORD)shake_end) < 0;
    if (ms && busy && (u32)shake >> 16 > (u32)v >> 16) return;
    shake = v;
    shake_end = (LONG)(now + (DWORD)ms);
}
void pad_exit(void) {
    if (!slot[0].kind) return;
    over = 1;
    for (int i = 0; i < 50 && over == 1; i++) Sleep(2);
}
void pad_read(Pad *p) {
    memset(p, 0, sizeof *p);
    for (int i = 0; i < 2; i++) {
        u32 hit = (u32)InterlockedExchange(&slot[i].hit, 0);
        if (!slot[i].kind) continue;
        if (!p->kind || hit) p->kind = slot[i].kind;
        p->held |= (u32)slot[i].held; p->hit |= hit;
        if (fabsf(slot[i].x) > fabsf(p->x)) p->x = slot[i].x;
        if (fabsf(slot[i].y) > fabsf(p->y)) p->y = slot[i].y;
    }
}
