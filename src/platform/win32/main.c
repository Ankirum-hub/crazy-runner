/* Windows layer: one window, OpenGL with 8 samples per pixel, keyboard and pads (pad.c), sound (sound.c). The pictures and
 * the songs are inside the program. The save, in %APPDATA%\CrazyRunner, is made of the same files as on the console.
 *
 *   CrazyRunner.exe                      play
 *   CrazyRunner.exe --shot N seed file   let the bot drive N steps, save a BMP, quit (tests);
 *                                        a negative N shows the title screen; two more
 *                                        arguments, events and M, run on until an event + M steps
 *   CrazyRunner.exe --model id angle height file    picture of one model (tests)
 *   CrazyRunner.exe --sound seconds file.wav        what a run sounds like (tests)
 * CR_SIZE=2560x1440 chooses the size of the pictures; no window is shown for them. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mmsystem.h>
#include "../../core/view.h"
#include "pad.h"
#include "keys.h"
#include "sound.h"
#include "../../core/voice.h"

static HWND win;
static HDC dc;
static HGLRC rc;
static int win_w = 1280, win_h = 720;
static bool quit, fullscreen, focused = true;
static bool down[256], hit[256];
static int mouse_x = -1, mouse_y;   /* in the window, -1 = elsewhere */
static bool clicked;
static float mouse_rest = 99;       /* seconds since it moved: a still pointer is hidden */
static WINDOWPLACEMENT placement = { .length = sizeof(WINDOWPLACEMENT) };

static Vtx *mesh_v[M_COUNT];
static GLuint mesh_buf[M_COUNT][2]; /* vertices, indices */
static Vtx dyn[MAX_DYN];
static RenderList rl;
static const RenderList *scene; /* the one being drawn */
static Game game;

static void repaint(int id);

/* ---- best score ---- */
/* the program works in the folder of the save, see WinMain */
static int load_best(void) {
    int v = 0, paint = 0;
    FILE *f = fopen("best.txt", "r");
    if (f) {
        int n = fscanf(f, "%d %d", &v, &paint); /* the paint: from versions without a garage */
        if (n < 1) v = 0;
        if (n < 2) paint = 0;
        fclose(f);
    }
    garage_load(".", paint);
    return v;
}
static void save_best(int v) {
    FILE *f = fopen("best.txt", "w");
    if (f) { fprintf(f, "%d %d\n", v, garage.paint[0]); fclose(f); }
}

/* ---- buttons: the keyboard speaks the language of the pad, so the menus know only one ---- */
static void garage_done(int todo) {
    if (todo & GR_REPAINT) repaint(M_CAR + (game.state == ST_GARAGE ? garage.shown : garage.car));
    if (todo & GR_SAVE) garage_save(".");
}
#define DIRS (PB_UP | PB_DOWN | PB_LEFT | PB_RIGHT)
#define PB_MORE 4096 /* PK_MORE, which no button of a pad stands for: the challenge of the day on the title screen, COMPARE in the garage */
static Pad pad;
static u32 pressed(float dt) { /* what was pressed since the last picture, for the menus */
    bool garage_page = game.state == ST_GARAGE, title = game.state == ST_TITLE && !menu_page(&game) && !view_quit, menus = menu_page(&game) || view_quit || garage_page;
    u32 b = pad.hit, dir = pad.held & DIRS;
    if (hit[VK_RETURN]) b |= menus ? PB_A : PB_START;
    if (hit[VK_SPACE]) b |= menus ? PB_A : title ? PB_START : 0;
    if (hit[VK_ESCAPE]) b |= title ? PB_SELECT : game.state == ST_PLAY ? PB_START : PB_B;
    if (hit[VK_BACK]) b |= title ? 0 : PB_B;
    if (keys_any(hit, PK_PAUSE) && (game.state == ST_PLAY || game.state == ST_PAUSE)) b |= PB_START;
    if (hit['O'] && title) b |= PB_B;
    if (keys_any(hit, PK_GARAGE)) b |= PB_X;
    if (keys_any(hit, PK_LIVERY) && (title || garage_page)) b |= PB_Y;
    if (keys_any(hit, PK_REPAIR) && game.state == ST_DEAD) b |= PB_Y;
    if (keys_any(hit, PK_MORE) && (title || garage_page || menu_page(&game) == MP_DAILY)) b |= PB_MORE;
    if (hit['D'] && garage_page) b |= PB_START;
    if (keys_any(hit, PK_RADIO_PREV)) b |= PB_L;
    if (keys_any(hit, PK_RADIO_NEXT)) b |= PB_R;
    /* directions: also the stick, and again while held */
    static u32 was;
    static float wait;
    if (down[VK_UP]) dir |= PB_UP;
    if (down[VK_DOWN]) dir |= PB_DOWN;
    if (down[VK_LEFT]) dir |= PB_LEFT;
    if (down[VK_RIGHT]) dir |= PB_RIGHT;
    if (fabsf(pad.x) > 0.6f && fabsf(pad.x) > fabsf(pad.y)) dir |= pad.x > 0 ? PB_RIGHT : PB_LEFT;
    else if (fabsf(pad.y) > 0.6f) dir |= pad.y > 0 ? PB_UP : PB_DOWN;
    b &= ~(u32)DIRS;
    if (hit[VK_UP]) b |= PB_UP;
    if (hit[VK_DOWN]) b |= PB_DOWN;
    if (hit[VK_LEFT]) b |= PB_LEFT;
    if (hit[VK_RIGHT]) b |= PB_RIGHT;
    b |= (pad.hit & DIRS) | (dir & ~was);
    wait = dir && dir == was ? wait - dt : 0.42f;
    if (wait <= 0) { b |= dir; wait = 0.12f; }
    was = dir;
    return b;
}
/* ---- the options that only this version has: see view_pc_api.h ---- */
static void rumble(float low, float high, int ms) { if (pc_page.rumble && view_keys == PAD_XBOX) pad_rumble(low, high, ms); }
static void feel(void) { /* after each step of the game */
    const u32 e = game.events;
    if (game.demo || (game.state != ST_PLAY && game.state != ST_DEAD)) return;
    if (e & EV_CRASH) rumble(1, 0.7f, 450);
    else if (e & EV_BUSTED) rumble(0.7f, 0.7f, 500);
    else if (e & EV_SMASH) rumble(0.7f, 0.4f, 180);
    else if (e & EV_SCRAPE) rumble(0.5f, 0.4f, 220);
    else if (e & (EV_LAND | EV_STOMP)) rumble(0.35f, 0.15f, 110);
}
static void save_keys(void) { keys_save("controls.txt"); }
static bool option_back; /* LEFT was pressed */
static void graphics_save(void);
static void option_ok(void) { /* the row under the cursor, one of ours */
    game.ui_events |= EV_FLAT;
    pc_page.note = PN_NONE;
    if (menu.row == OPT_CONTROLS) { pc_page.controls = true; pc_page.row = pc_page.slot = 0; }
    else if (menu.row == OPT_RUMBLE) { pc_page.rumble = !pc_page.rumble; save_keys(); rumble(0.6f, 0.4f, 250); }
    else if (menu.row == OPT_RES) { pc_page.resolution = (u8)((pc_page.resolution + (option_back ? RES_COUNT - 1 : 1)) % RES_COUNT); graphics_save(); }
    else if (menu.row == OPT_GFX) { pc_page.graphics = pc_page.graphics == GFX_HIGH ? GFX_FAST : GFX_HIGH; graphics_save(); }
    else if (menu.row == OPT_MUSIC && !sound_open_folder()) { pc_page.note = PN_FOLDER; pc_page.note_left = 3; }
}
/* Before the menus of the console: true if the press was for one of our pages. */
static bool options_input(u32 b) {
    if (view_quit || menu_page(&game) != MP_OPTIONS) { pc_page.controls = pc_page.wait = false; return false; }
    if (pc_page.controls) {
        if (pc_page.wait) { if (b & PB_B) pc_page.wait = false; return true; } /* B of a pad: keys come by keys_page_key */
        int a = b & PB_UP ? KA_UP : b & PB_DOWN ? KA_DOWN : b & PB_LEFT ? KA_LEFT : b & PB_RIGHT ? KA_RIGHT : b & PB_A ? KA_OK : b & (PB_B | PB_START) ? KA_BACK : hit[VK_DELETE] ? KA_REMOVE : KA_NONE;
        if (a) game.ui_events |= EV_FLAT;
        if (keys_page(a)) save_keys();
        return true;
    }
    if (b & (PB_UP | PB_DOWN)) {
        int at = 0;
        while (at < OPT_ROWS - 1 && OPT_ORDER[at] != menu.row) at++;
        menu.row = OPT_ORDER[(at + (b & PB_UP ? OPT_ROWS - 1 : 1)) % OPT_ROWS];
        game.ui_events |= EV_FLAT;
        return true;
    }
    if (menu.row < OPT_CONTROLS || !(b & (PB_A | PB_LEFT | PB_RIGHT))) return false;
    option_back = b & PB_LEFT;
    if (b & PB_A || menu.row == OPT_RUMBLE || menu.row == OPT_RES || menu.row == OPT_GFX) option_ok();
    option_back = false;
    return true;
}

/* ---- the mouse, in the menus: what can be clicked was noted by the last picture ---- */
static const Zone *under_mouse(float *x, float *y) {
    float k = (float)win_w / (float)view_w;
    *x = (float)mouse_x / k; *y = ((float)mouse_y - ((float)win_h - VIEW_H * k) / 2) / k;
    return mouse_x < 0 ? NULL : view_zone_at(*x, *y);
}
static u32 mouse_input(bool moved) { /* returns the buttons it stands for */
    static const u16 CAP[9] = { 0, PB_A, PB_B, PB_X, PB_Y, PB_L, PB_R, PB_START, PB_SELECT };
    float x, y;
    const Zone *z = under_mouse(&x, &y);
    bool click = clicked, used;
    clicked = false;
    if (click && pc_page.wait) { pc_page.wait = false; return 0; }
    if (!z || (!click && !moved)) return 0;
    int v = z->value;
    if (z->kind == Z_PAGE) { /* a page of the console */
        v = menu_touch(&game, (int)x - z->x, (int)y - z->y);
        if (!click) { if (v >= MA_ROW && v < MA_LEVEL && menu.row != v - MA_ROW) { menu.row = v - MA_ROW; menu.sure = false; } return 0; }
        if (v) garage_done(menu_act(&game, v, &used));
        return 0;
    }
    if (z->kind == Z_ROW || (z->kind == Z_MENU && v >= MA_LEVEL)) menu.row = z->kind == Z_ROW ? v : (v - MA_LEVEL) / 10;
    if (!click) return 0;
    switch (z->kind) {
    case Z_CAP: return CAP[v];
    case Z_MENU: garage_done(menu_act(&game, v, &used)); return 0;
    case Z_GARAGE: garage_done(garage_act(&game, v)); return 0;
    case Z_TAB:
        if (v == 0 && garage.compare) garage_done(garage_act(&game, GA_BACK));
        for (int n = (v - (garage.wardrobe ? 1 : garage.tools ? 2 : 0) + 3) % 3; n > 0; n--) garage_done(garage_act(&game, GA_SWAP));
        return 0;
    case Z_ROW:
        if (v >= OPT_CONTROLS) option_ok(); else if (v == OR_CREDITS) garage_done(menu_act(&game, MA_OK, &used));
        return 0;
    case Z_KEY: pc_page.row = v / 10; pc_page.slot = v % 10; keys_page(KA_OK); return 0;
    case Z_PRESET: pc_page.row = PK_COUNT; pc_page.slot = v; if (keys_page(KA_OK)) save_keys(); game.ui_events |= EV_FLAT; return 0;
    case Z_REMOVE: if (keys_page(KA_REMOVE)) save_keys(); return 0;
    default: return 0;
    }
}
static void show_pointer(void) { /* hidden after a while, and at once when a run begins on the full screen */
    static HCURSOR arrow, hand;
    float x, y;
    if (!arrow) { arrow = LoadCursor(NULL, IDC_ARROW); hand = LoadCursor(NULL, IDC_HAND); }
    const Zone *z = under_mouse(&x, &y);
    SetCursor(mouse_rest > 2.5f || (fullscreen && game.state == ST_PLAY) ? NULL : z && z->kind != Z_PAGE ? hand : arrow);
}

/* True if the press was for a menu and not for the game. */
static bool menu_input(u32 b) {
    if (view_quit) {
        if (b & PB_A) quit = true;
        if (b & (PB_B | PB_SELECT)) view_quit = false;
        return true;
    }
    if (options_input(b)) return true;
    bool used;
    int m = b & PB_UP ? MA_UP : b & PB_DOWN ? MA_DOWN : b & PB_LEFT ? MA_LEFT : b & PB_RIGHT ? MA_RIGHT : b & PB_A ? MA_OK : b & PB_B ? MA_BACK : b & PB_START ? MA_START : b & PB_MORE ? MA_DAILY : MA_NONE;
    garage_done(menu_act(&game, m, &used));
    if (used) return true;
    if (game.state == ST_TITLE) {
        if (b & PB_SELECT) { view_quit = true; return true; }
        int a = b & PB_LEFT ? GA_LEFT : b & PB_RIGHT ? GA_RIGHT : b & PB_UP ? GA_PAINT_PREV : b & PB_DOWN ? GA_PAINT_NEXT : b & PB_Y ? GA_LIVERY : b & PB_X ? GA_OPEN : GA_NONE;
        garage_done(garage_act(&game, a));
        return a != GA_NONE;
    }
    if (game.state == ST_DEAD && (b & PB_Y)) {
        if (garage_repair(&game)) garage_done(GR_SAVE);
        return true;
    }
    if (game.state != ST_GARAGE) {
        if (!(b & PB_X) || !garage_open(&game)) return false;
        garage_done(GR_SAVE);
        return true;
    }
    bool list = garage.wardrobe; /* one column of clothes */
    int a = b & PB_LEFT ? GA_LEFT : b & PB_RIGHT ? GA_RIGHT : b & PB_UP ? list ? GA_LEFT : GA_PAINT_PREV : b & PB_DOWN ? list ? GA_RIGHT : GA_PAINT_NEXT :
            b & PB_A ? GA_OK : b & PB_B ? GA_BACK : b & PB_X ? GA_SWAP : b & PB_START ? GA_DRIVE : b & PB_Y ? GA_LIVERY : b & (PB_SELECT | PB_MORE) ? GA_COMPARE : GA_NONE;
    garage_done(garage_act(&game, a));
    return true;
}

/* ---- window ---- */
static void toggle_fullscreen(void) {
    DWORD style = (DWORD)GetWindowLongPtrA(win, GWL_STYLE);
    fullscreen = !fullscreen;
    if (fullscreen) {
        MONITORINFO mi = { .cbSize = sizeof mi };
        GetWindowPlacement(win, &placement);
        GetMonitorInfoA(MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST), &mi);
        SetWindowLongPtrA(win, GWL_STYLE, (LONG_PTR)(style & ~(DWORD)WS_OVERLAPPEDWINDOW));
        SetWindowPos(win, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        SetWindowLongPtrA(win, GWL_STYLE, (LONG_PTR)(style | WS_OVERLAPPEDWINDOW));
        SetWindowPlacement(win, &placement);
        SetWindowPos(win, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
}
static void save_all(void);
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_DESTROY: case WM_CLOSE: quit = true; return 0;
    case WM_ENDSESSION: if (w) save_all(); return 0; /* Windows is shutting down: nothing runs after this */
    case WM_MOUSEMOVE:
        if ((short)LOWORD(l) == mouse_x && (short)HIWORD(l) == mouse_y) return 0; /* Windows repeats itself */
        if (mouse_x < 0) { TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 }; TrackMouseEvent(&t); }
        mouse_x = (short)LOWORD(l); mouse_y = (short)HIWORD(l); mouse_rest = 0;
        return 0;
    case WM_MOUSELEAVE: mouse_x = -1; return 0;
    case WM_LBUTTONDOWN: mouse_x = (short)LOWORD(l); mouse_y = (short)HIWORD(l); mouse_rest = 0; clicked = true; return 0;
    case WM_MOUSEACTIVATE: if (LOWORD(l) == HTCLIENT) return MA_ACTIVATEANDEAT; break; /* the click that brings the window back does nothing else */
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { show_pointer(); return TRUE; } break;
    case WM_SIZE: win_w = LOWORD(l) ? LOWORD(l) : 1; win_h = HIWORD(l) ? HIWORD(l) : 1; return 0;
    case WM_SETFOCUS: focused = true; return 0;
    case WM_KILLFOCUS: focused = false; memset(down, 0, sizeof down); clicked = false; pad_rumble(0, 0, 0); return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { if (!(l & (1 << 30))) toggle_fullscreen(); return 0; } break;
    case WM_SYSCOMMAND: if ((w & 0xFFF0) == SC_KEYMENU || (w & 0xFFF0) == SC_SCREENSAVE || (w & 0xFFF0) == SC_MONITORPOWER) return 0; break;
    case WM_KEYDOWN:
        if (w < 256) { if (!(l & (1 << 30))) hit[w] = true; down[w] = true; }
        return 0;
    case WM_KEYUP: if (w < 256) down[w] = false; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
typedef BOOL(WINAPI *SwapFn)(int);
static bool open_window(HINSTANCE inst, bool hidden) {
    WNDCLASSA wc = { .style = CS_OWNDC, .lpfnWndProc = proc, .hInstance = inst, .lpszClassName = "CrazyRunner", .hCursor = LoadCursor(NULL, IDC_ARROW), .hIcon = LoadIconA(inst, "GAME"),
                     .hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH) };
    RegisterClassA(&wc);
    /* the picture is drawn, with its samples, in a buffer of our own: see frame_size */
    PIXELFORMATDESCRIPTOR pfd = { .nSize = sizeof pfd, .nVersion = 1, .iPixelType = PFD_TYPE_RGBA, .cColorBits = 32, .dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER };
    RECT r = { 0, 0, win_w, win_h };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    win = CreateWindowA("CrazyRunner", "Crazy Runner", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, inst, NULL);
    dc = GetDC(win);
    if (!SetPixelFormat(dc, ChoosePixelFormat(dc, &pfd), &pfd)) return false;
    rc = wglCreateContext(dc);
    if (!rc || !wglMakeCurrent(dc, rc)) return false;
    SwapFn swap = (SwapFn)(void *)wglGetProcAddress("wglSwapIntervalEXT");
    if (swap) swap(hidden ? 0 : 1);
    return true;
}

/* ---- pictures: PNG files placed in the program, read by Windows itself (GDI+) ---- */
#define EMBED(name, file) __asm__(".section .rdata,\"dr\"\n.balign 16\n.globl " #name "\n" #name ":\n.incbin \"" file "\"\n.globl " \
                                  #name "_end\n" #name "_end:\n.byte 0\n.text\n"); extern const u8 name[], name##_end[]
EMBED(png_atlas, "src/hd/atlas.png"); EMBED(png_road, "src/hd/road.png"); EMBED(png_matcap, "src/hd/matcap.png"); EMBED(png_cars, "src/hd/cars.png"); EMBED(png_cars2, "src/hd/cars2.png"); EMBED(png_ui, "src/hd/ui.png");
EMBED(png_kurumi, "src/hd/livery_kurumi.png"); EMBED(png_koharu, "src/hd/livery_koharu.png"); EMBED(png_shiori, "src/hd/livery_shiori.png");
#define PLACE_PNG(X) X(country) X(fuji) X(town) X(hokkaido) X(osaka) X(sea) X(ito) X(kyoto)
#define E(n) EMBED(png_place_##n, "src/hd/place_" #n ".png"); EMBED(png_sky_##n, "src/hd/sky_" #n ".png");
EMBED(png_sky_tokyo, "src/hd/sky_tokyo.png"); PLACE_PNG(E)
#undef E
EMBED(png_logo, "art/logo.png");
EMBED(png_lune, "src/hd/livery_lune.png"); EMBED(png_momoka, "src/hd/livery_momoka.png");
EMBED(png_karusamui, "src/hd/livery_karusamui.png"); EMBED(png_ramenboro, "src/hd/livery_ramenboro.png");
typedef struct { UINT version; void *callback; BOOL a, b; } GpStart;
typedef struct { UINT w, h; INT stride, format; void *px; UINT_PTR reserved; } GpData;
__declspec(dllimport) int WINAPI GdiplusStartup(ULONG_PTR *, const GpStart *, void *);
__declspec(dllimport) int WINAPI GdipCreateBitmapFromStream(void *, void **);
__declspec(dllimport) int WINAPI GdipBitmapLockBits(void *, const INT *, UINT, INT, GpData *);
__declspec(dllimport) int WINAPI GdipBitmapUnlockBits(void *, GpData *);
__declspec(dllimport) int WINAPI GdipDisposeImage(void *);
__declspec(dllimport) int WINAPI GdipGetImageWidth(void *, UINT *);
__declspec(dllimport) int WINAPI GdipGetImageHeight(void *, UINT *);
__declspec(dllimport) void *WINAPI SHCreateMemStream(const BYTE *, UINT);
#define TEX_LOGO TEX_COUNT
static GLuint tex[TEX_COUNT + 1];

/* reading a PNG takes time and may be done by any thread; only the main one speaks to OpenGL */
typedef struct { int id; const u8 *data, *end; bool repeat; int mips; void *bmp; GpData px; UINT w, h; bool ok; } Picture;
static void decode_picture(Picture *p) {
    void *stream = SHCreateMemStream(p->data, (UINT)(p->end - p->data));
    if (!stream || GdipCreateBitmapFromStream(stream, &p->bmp)) return;
    GdipGetImageWidth(p->bmp, &p->w); GdipGetImageHeight(p->bmp, &p->h);
    const INT r[4] = { 0, 0, (INT)p->w, (INT)p->h };
    if (GdipBitmapLockBits(p->bmp, r, 1, 0x26200A /* 32 bit ARGB */, &p->px)) return;
    if (p->id == TEX_UI) for (UINT i = 0; i < p->w * p->h; i++) ((u32 *)p->px.px)[i] |= 0xFFFFFF; /* white up to the edge of the letters */
    p->ok = true;
}
static bool send_picture(Picture *p) {
    if (p->ok) {
        glBindTexture(GL_TEXTURE_2D, tex[p->id]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, p->mips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, p->repeat ? GL_REPEAT : 0x812F /* clamp to edge */);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, p->id == TEX_ROAD ? GL_REPEAT : 0x812F);
        glTexParameteri(GL_TEXTURE_2D, 0x813D /* MAX_LEVEL */, p->mips);
        if (p->mips) {
            glTexParameteri(GL_TEXTURE_2D, 0x8191 /* GENERATE_MIPMAP */, 1);
            if (p->id != TEX_UI) glTexParameterf(GL_TEXTURE_2D, 0x84FE /* MAX_ANISOTROPY */, 16);
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)p->w, (GLsizei)p->h, 0, 0x80E1 /* BGRA */, GL_UNSIGNED_BYTE, p->px.px);
        while (glGetError()) {} /* a driver without anisotropic filtering just ignores it */
        GdipBitmapUnlockBits(p->bmp, &p->px);
    }
    if (p->bmp) GdipDisposeImage(p->bmp);
    return p->ok;
}
static Picture *todo;
static volatile LONG todo_n, todo_at;
static DWORD WINAPI decode_main(void *unused) {
    (void)unused;
    for (LONG i; (i = InterlockedIncrement(&todo_at) - 1) < todo_n;) decode_picture(&todo[i]);
    return 0;
}
static bool load_pictures(Picture *p, int n) {
    HANDLE t[6];
    bool ok = true;
    todo = p; todo_n = n; todo_at = 0;
    for (int i = 0; i < 6; i++) t[i] = CreateThread(NULL, 0, decode_main, NULL, 0, NULL);
    decode_main(NULL);
    for (int i = 0; i < 6; i++) if (t[i]) { WaitForSingleObject(t[i], INFINITE); CloseHandle(t[i]); }
    for (int i = 0; i < n; i++) ok = send_picture(&p[i]) && ok;
    return ok;
}

static void load_livery(void) { /* see view_livery */
    int want = view_livery(&game);
    static int failed;
    if (!want || want == view_livery_loaded || want == failed) return;
    static const struct { const u8 *a, *b; } P[LIVERY_COUNT] = { { 0, 0 }, { png_kurumi, png_kurumi_end }, { png_koharu, png_koharu_end },
        { png_shiori, png_shiori_end }, { png_lune, png_lune_end }, { png_momoka, png_momoka_end },
        { png_karusamui, png_karusamui_end }, { png_ramenboro, png_ramenboro_end } };
    Picture p = { .id = TEX_LIVERY, .data = P[want].a, .end = P[want].b, .mips = 5 };
    decode_picture(&p);
    if (send_picture(&p)) view_livery_loaded = want;
    else { view_livery_loaded = 0; failed = want; }
}

/* ---- shader: same sums as the .v.pica files and the texture stages of the 3DS layer ---- */
typedef char GLchar_;
#define GLF(ret, name, ...) typedef ret(APIENTRY *PFN_##name)(__VA_ARGS__); static PFN_##name name
GLF(GLuint, glCreateShader, GLenum); GLF(void, glShaderSource, GLuint, GLsizei, const GLchar_ *const *, const GLint *);
GLF(void, glCompileShader, GLuint); GLF(void, glGetShaderiv, GLuint, GLenum, GLint *);
GLF(void, glGetShaderInfoLog, GLuint, GLsizei, GLsizei *, GLchar_ *);
GLF(GLuint, glCreateProgram, void); GLF(void, glAttachShader, GLuint, GLuint); GLF(void, glLinkProgram, GLuint);
GLF(void, glUseProgram, GLuint); GLF(GLint, glGetUniformLocation, GLuint, const GLchar_ *);
GLF(void, glBindAttribLocation, GLuint, GLuint, const GLchar_ *);
GLF(void, glUniform1i, GLint, GLint); GLF(void, glUniform4f, GLint, GLfloat, GLfloat, GLfloat, GLfloat);
GLF(void, glUniformMatrix4fv, GLint, GLsizei, GLboolean, const GLfloat *);
GLF(void, glVertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
GLF(void, glEnableVertexAttribArray, GLuint); GLF(void, glActiveTexture, GLenum);
GLF(void, glGenBuffers, GLsizei, GLuint *); GLF(void, glBindBuffer, GLenum, GLuint); GLF(void, glBufferData, GLenum, ptrdiff_t, const void *, GLenum);
GLF(void, glGenFramebuffers, GLsizei, GLuint *); GLF(void, glBindFramebuffer, GLenum, GLuint); GLF(void, glGenRenderbuffers, GLsizei, GLuint *);
GLF(void, glBindRenderbuffer, GLenum, GLuint); GLF(void, glRenderbufferStorageMultisample, GLenum, GLsizei, GLenum, GLsizei, GLsizei);
GLF(void, glFramebufferRenderbuffer, GLenum, GLenum, GLenum, GLuint); GLF(GLenum, glCheckFramebufferStatus, GLenum);
GLF(void, glFramebufferTexture2D, GLenum, GLenum, GLenum, GLuint, GLint); GLF(void, glDisableVertexAttribArray, GLuint);
GLF(void, glBlendFuncSeparate, GLenum, GLenum, GLenum, GLenum); 
GLF(void, glBlitFramebuffer, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum);
static const char *const VS =
    "#version 120\n"
    "attribute vec3 pos; attribute vec4 nrm; attribute vec4 clr; attribute vec2 uv;\n"
    "uniform mat4 pv, model, sun; uniform vec4 nx, ny, light, fogp, cap, shade;\n" /* sun, shade: see effects.h */
    "varying vec4 c; varying vec2 t, m; varying vec4 sh;\n"
    "void main() {\n"
    "  vec4 at = model * vec4(pos + nrm.xyz * nrm.w * fogp.w, 1.0);\n"
    "  gl_Position = pv * at;\n"
    "  float unlit = step(2.5, nrm.w);\n"
    "  c.rgb = clr.rgb * mix(light.rgb, vec3(1.0), unlit);\n"
    "  c.a = clamp(fogp.x + fogp.y * gl_Position.w, 0.0, fogp.z) + clr.a * light.w;\n"
    "  t = uv / 2048.0;\n"
    "  sh = vec4((sun * vec4(at.xyz + (model * vec4(nrm.xyz, 0.0)).xyz * (0.05 / 127.0), 1.0)).xyz, shade.x * mix(1.0, 1.0 - unlit, shade.y));\n"
    "  m = vec2(dot(nx.xyz, nrm.xyz) + nrm.w * cap.x + cap.y, 0.5 - dot(ny.xyz, nrm.xyz));\n"
    "}\n";
static const char *const FS =
    "#version 120\n"
    "uniform sampler2D atlas, matcap; uniform sampler2DShadow moon; uniform vec4 fogc, shade; varying vec4 c; varying vec2 t, m; varying vec4 sh;\n"
    "float dice(vec2 p) { p = mod(p, 16.0); return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }\n"
    "float cloud(vec2 p) { vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f);\n"
    "  return mix(mix(dice(i), dice(i + vec2(1.0, 0.0)), f.x), mix(dice(i + vec2(0.0, 1.0)), dice(i + 1.0), f.x), f.y); }\n"
    "float lit(vec3 p) { return shadow2D(moon, p).r; }\n"
    "void main() {\n"
    "  vec4 a = texture2D(atlas, t);\n"
    "  if (fogc.w > 0.5) {\n"
    "    float cut = clamp((a.a - 0.5) / max(fwidth(a.a), 0.001) + 0.5, 0.0, 1.0);\n" /* smooth edges on trees and rails: see ALPHA_TO_COVERAGE */
    "    if (cut <= 0.0) discard;\n"
    "    vec4 s = texture2D(matcap, m);\n"
    "    vec3 k = min(a.rgb * c.rgb * s.rgb * 2.0 + s.a, 1.0);\n"
    "    if (sh.w > 0.0 && abs(sh.x - 0.5) < 0.499 && abs(sh.y - 0.5) < 0.499) {\n"
    "      const float e = 0.9 / 4096.0;\n"
    "      float l = (lit(sh.xyz) * 2.0 + lit(sh.xyz + vec3(e, e * 0.4, 0.0)) + lit(sh.xyz + vec3(-e, -e * 0.4, 0.0)) + lit(sh.xyz + vec3(-e * 0.4, e, 0.0)) + lit(sh.xyz + vec3(e * 0.4, -e, 0.0))) / 6.0;\n"
    "      vec2 far = abs(sh.xy - 0.5); l = mix(l, 1.0, smoothstep(0.42, 0.499, max(far.x, far.y)));\n"
    "      k *= mix(vec3(1.0), mix(vec3(0.24, 0.20, 0.42), vec3(1.0), l), sh.w);\n" /* violet, as the ink */
    "    }\n"
    "    if (shade.z > 0.0) {\n" /* the road: how much it mirrors goes into alpha */
    "      vec2 q = t * vec2(8.0, 16.0); float pool = cloud(q) * 0.65 + cloud(q * 2.0 + 5.0) * 0.35;\n"
    "      cut = 1.0 - (shade.z + shade.w * smoothstep(0.42, 0.62, pool)) * (1.0 - c.a);\n"
    "    }\n"
    "    gl_FragColor = vec4(mix(k, fogc.rgb, c.a), cut);\n"
    "  } else gl_FragColor = a * c;\n"
    "}\n";
static GLuint program;
static GLint u_sun, u_shade, u_pv, u_model, u_nx, u_ny, u_light, u_fogp, u_cap, u_fogc;

static GLuint shader(GLenum kind, const char *src) {
    GLuint s = glCreateShader(kind);
    GLint ok = 0;
    glShaderSource(s, 1, &src, NULL); glCompileShader(s); glGetShaderiv(s, 0x8B81, &ok);
    if (!ok) {
        char log[1024] = "";
        glGetShaderInfoLog(s, sizeof log, NULL, log);
        fprintf(stderr, "%s\n", log);
        if (__argc < 2) MessageBoxA(NULL, log, "Crazy Runner", MB_ICONERROR); /* tests do not wait for a click */
        exit(1);
    }
    return s;
}
static bool graphics_init(void) {
#define GET(name) if (!(name = (PFN_##name)(void *)wglGetProcAddress(#name))) return false
    GET(glCreateShader); GET(glShaderSource); GET(glCompileShader); GET(glGetShaderiv); GET(glGetShaderInfoLog); GET(glCreateProgram);
    GET(glAttachShader); GET(glLinkProgram); GET(glUseProgram); GET(glGetUniformLocation); GET(glBindAttribLocation); GET(glUniform1i);
    GET(glUniform4f); GET(glUniformMatrix4fv); GET(glVertexAttribPointer); GET(glEnableVertexAttribArray); GET(glActiveTexture);
    GET(glGenBuffers); GET(glBindBuffer); GET(glBufferData); GET(glGenFramebuffers); GET(glBindFramebuffer); GET(glGenRenderbuffers); GET(glBindRenderbuffer);
    GET(glRenderbufferStorageMultisample); GET(glFramebufferRenderbuffer); GET(glCheckFramebufferStatus); GET(glBlitFramebuffer); GET(glFramebufferTexture2D); GET(glDisableVertexAttribArray); GET(glBlendFuncSeparate);
    GLuint p = program = glCreateProgram();
    glAttachShader(p, shader(0x8B31, VS)); glAttachShader(p, shader(0x8B30, FS));
    glBindAttribLocation(p, 0, "pos"); glBindAttribLocation(p, 1, "nrm"); glBindAttribLocation(p, 2, "clr"); glBindAttribLocation(p, 3, "uv");
    glLinkProgram(p); glUseProgram(p);
    u_pv = glGetUniformLocation(p, "pv"); u_model = glGetUniformLocation(p, "model"); u_nx = glGetUniformLocation(p, "nx");
    u_ny = glGetUniformLocation(p, "ny"); u_light = glGetUniformLocation(p, "light"); u_fogp = glGetUniformLocation(p, "fogp");
    u_cap = glGetUniformLocation(p, "cap"); u_fogc = glGetUniformLocation(p, "fogc");
    u_sun = glGetUniformLocation(p, "sun"); u_shade = glGetUniformLocation(p, "shade"); glUniform1i(glGetUniformLocation(p, "moon"), 2);
    glUniform1i(glGetUniformLocation(p, "atlas"), 0); glUniform1i(glGetUniformLocation(p, "matcap"), 1);
    for (GLuint k = 0; k < 4; k++) glEnableVertexAttribArray(k);
    ULONG_PTR token;
    const GpStart start = { .version = 1 };
    if (GdiplusStartup(&token, &start, NULL)) return false;
    glGenTextures(TEX_COUNT + 1, tex);
#define PIC(n, name, rep, levels) { .id = n, .data = png_##name, .end = png_##name##_end, .repeat = rep, .mips = levels }
    /* levels: a picture made smaller must not take colour from its neighbours */
    enum { COUNTRY = 1, FUJI, TOWN, HOKKAIDO, OSAKA, SEA, ITO, KYOTO }; /* order of PlaceId */
#define country_id COUNTRY
#define fuji_id FUJI
#define town_id TOWN
#define hokkaido_id HOKKAIDO
#define osaka_id OSAKA
#define sea_id SEA
#define ito_id ITO
#define kyoto_id KYOTO
#define E(n) PIC(TEX_PLACE + n##_id, place_##n, false, 4), PIC(TEX_SKY + n##_id, sky_##n, true, 1),
    static Picture all[] = { PLACE_PNG(E) PIC(TEX_ATLAS, atlas, false, 4), PIC(TEX_SKY, sky_tokyo, true, 1), PIC(TEX_ROAD, road, true, 10), PIC(TEX_MATCAP, matcap, false, 0),
        PIC(TEX_CARS, cars, false, 4), PIC(TEX_CARS2, cars2, false, 4), PIC(TEX_UI, ui, false, 2), PIC(TEX_LOGO, logo, false, 3) };
#undef E
    bool ok = load_pictures(all, sizeof all / sizeof *all);
    glActiveTexture(0x84C1); glBindTexture(GL_TEXTURE_2D, tex[TEX_MATCAP]); glActiveTexture(0x84C0);
    return ok;
}

/* ---- drawing ---- */
static GLuint frame[2], frame_part[3]; /* 0: the scene, with samples; 1: the finished picture. Colour and depth of the first, colour of the second */
static bool mirroring; /* the road leaves how much it mirrors in alpha */
static float tall[M_COUNT]; /* height of each model: towers and mountains throw none, or all the road would lie in the dark */
static bool casting; /* drawing the map of the shadows */
static float cast_now; /* how dark they are in the picture being drawn */
static void repaint(int id) { /* copies the vertices of a model again, with its paint */
    view_mesh_vertices(id, mesh_v[id]);
    glBindBuffer(0x8892, mesh_buf[id][0]);
    glBufferData(0x8892, (ptrdiff_t)sizeof(Vtx) * view_mesh(id)->nv, mesh_v[id], 0x88E4);
    glBindBuffer(0x8892, 0);
}
static void upload(void) {
    for (int i = 0; i < M_COUNT; i++) {
        const Mesh *m = view_mesh(i);
        mesh_v[i] = malloc(sizeof(Vtx) * (size_t)m->nv);
        glGenBuffers(2, mesh_buf[i]);
        repaint(i);
        for (int k = 0; k < m->nv; k++) if (m->v[k].y > tall[i]) tall[i] = m->v[k].y;
        glBindBuffer(0x8893, mesh_buf[i][1]);
        glBufferData(0x8893, (ptrdiff_t)sizeof(u16) * (m->ni + m->no), m->i, 0x88E4);
    }
    glBindBuffer(0x8893, 0);
}
static void set_model(const Mat34 *a) {
    const float m[16] = { a->m[0][0], a->m[1][0], a->m[2][0], 0, a->m[0][1], a->m[1][1], a->m[2][1], 0,
                          a->m[0][2], a->m[1][2], a->m[2][2], 0, a->m[0][3], a->m[1][3], a->m[2][3], 1 };
    glUniformMatrix4fv(u_model, 1, 0, m);
}
static const Mat34 IDENTITY = { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 } } };
static void pointers(const Vtx *v) {
    glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vtx), &v->x);
    glVertexAttribPointer(1, 4, GL_BYTE, 0, sizeof(Vtx), &v->nx);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vtx), &v->r);
    glVertexAttribPointer(3, 2, GL_SHORT, 0, sizeof(Vtx), &v->u);
}
/* solid: shaded, cut-outs, fog; otherwise see-through with the vertex alpha */
static void set_mode(bool solid, bool fog, bool add) {
    float k = 1.0f / (scene->fog_far - scene->fog_near);
    glUniform4f(u_fogc, scene->fog.r / 255.0f, scene->fog.g / 255.0f, scene->fog.b / 255.0f, solid ? 1 : 0);
    glUniform4f(u_fogp, -scene->fog_near * k, k, fog ? 1 : 0, 0);
    glUniform4f(u_light, 1, 1, 1, solid ? 0 : 1);
    glUniform4f(u_cap, 0.25f, 0.125f, 0, 0);
    if (solid) { glDisable(GL_BLEND); glEnable(0x809E /* SAMPLE_ALPHA_TO_COVERAGE */); glEnable(0x809F /* and alpha becomes 1 */); } else { glEnable(GL_BLEND); glDisable(0x809E); glDisable(0x809F); }
    glBlendFuncSeparate(GL_SRC_ALPHA, add ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    glDepthMask(solid);
}
static void draw_layer(int l) {
    if (!scene->n[l]) return;
    set_mode(l <= L_WORLD, l >= L_ROAD && l <= L_WORLD, l == L_BEAM || l == L_GLOW);
    bool road = l == L_ROAD && mirroring;
    glUniform4f(u_shade, l >= L_ROAD && l <= L_WORLD ? cast_now : 0, 0, road ? scene->pc_wet ? 0.42f : 0.20f : 0, road ? scene->pc_wet ? 0.48f : 0.10f : 0);
    if (road) { glDisable(0x809E); glDisable(0x809F); } /* its alpha is a measure, not an edge */
    glBindTexture(GL_TEXTURE_2D, tex[l == L_SKY ? TEX_SKY + scene->place : l == L_ROAD ? TEX_ROAD : l == L_PLACE ? TEX_PLACE + scene->place : TEX_ATLAS]);
    pointers(scene->dyn);
    glDrawArrays(GL_TRIANGLES, LAYER_AT[l], scene->n[l]);
}
static void draw_items(void) {
    const float N = 0.47f / 4 / 127, V = 0.47f / 127, k = 1.0f / (scene->fog_far - scene->fog_near);
    set_mode(true, true, false);
    glUniform4f(u_shade, cast_now, 1, 0, 0);
    if (!casting) glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW); glCullFace(GL_BACK);
    for (int i = 0; i < scene->n_item; i++) {
        const Item *it = &scene->item[i];
        const Mesh *m = view_mesh(it->mesh);
        bool art = it->mesh >= M_ART && it->mesh <= M_ART_LAST;
        if (casting && (art || tall[it->mesh] > 12)) continue;
        set_model(&it->m);
        glBindBuffer(0x8892, mesh_buf[it->mesh][0]); glBindBuffer(0x8893, mesh_buf[it->mesh][1]);
        pointers(NULL);
        glBindTexture(GL_TEXTURE_2D, tex[art ? TEX_LIVERY : view_page(m)]);
        glUniform4f(u_nx, it->nx[0] * N, it->nx[1] * N, it->nx[2] * N, 0);
        glUniform4f(u_ny, it->ny[0] * V, it->ny[1] * V, it->ny[2] * V, 0);
        glUniform4f(u_light, it->light[0], it->light[1], it->light[2], 0);
        glDrawElements(GL_TRIANGLES, m->ni, GL_UNSIGNED_SHORT, NULL);
        if (it->outline <= 0 || casting) continue;
        glUniform4f(u_fogp, -scene->fog_near * k, k, 1, it->outline / (127 * 62));
        glUniform4f(u_cap, 0, 0.875f, 0, 0);
        glUniform4f(u_nx, 0, 0, 0, 0); glUniform4f(u_ny, 0, 0, 0, 0);
        glDrawElements(GL_TRIANGLES, m->no, GL_UNSIGNED_SHORT, (const u16 *)NULL + m->ni);
        glUniform4f(u_fogp, -scene->fog_near * k, k, 1, 0);
        glUniform4f(u_cap, 0.25f, 0.125f, 0, 0);
    }
    glBindBuffer(0x8892, 0); glBindBuffer(0x8893, 0);
    glDisable(GL_CULL_FACE);
    set_model(&IDENTITY);
    glUniform4f(u_nx, 0, 0, 0, 0); glUniform4f(u_ny, 0, 0, 0, 0);
}
static void rects(const Rect *r, int n, float ox, float oy, float k) {
    static Vtx v[MAX_RECT * 6];
    for (int i = 0; i < n; i++, r++) {
        float x0 = ox + r->x * k, y0 = oy + r->y * k, x1 = x0 + r->w * k, y1 = y0 + r->h * k;
        Vtx a = { x0, y0, 0, 0, 0, 0, 0, r->r, r->g, r->b, r->a, r->u0, r->v0 }, b = a, c = a, d = a;
        b.u = c.u = r->u1; c.v = d.v = r->v1;
        b.x = x1; c.x = x1; c.y = y1; d.y = y1;
        v[i * 6] = v[i * 6 + 3] = a; v[i * 6 + 1] = b; v[i * 6 + 2] = v[i * 6 + 4] = c; v[i * 6 + 5] = d;
    }
    pointers(v);
    glDrawArrays(GL_TRIANGLES, 0, n * 6);
}
#include "effects.h"
static bool frame_size(void) { /* buffers as large as the scene and the window */
    static int w, h, sw, sh, had;
    float tall_scene = pc_page.resolution ? (float)RES_H[pc_page.resolution] : (float)win_h * auto_scale;
    if (tall_scene > (float)win_h * 2) tall_scene = (float)win_h * 2; /* more than four points for one pixel is lost work */
    scene_h = (int)(tall_scene + 0.5f); scene_w = (int)((float)win_w * tall_scene / (float)win_h + 0.5f);
    GLint most = 1, wide = 4096;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &wide);
    if (scene_w > wide) { scene_h = (int)((float)scene_h * (float)wide / (float)scene_w); scene_w = wide; }
    if (scene_h < 1) scene_h = 1;
    if (scene_w < 1) scene_w = 1;
    if (w == win_w && h == win_h && sw == scene_w && sh == scene_h && had) return true;
    w = win_w; h = win_h; sw = scene_w; sh = scene_h; had = 1;
    glGetIntegerv(0x8D57 /* MAX_SAMPLES */, &most);
    int want = scene_h > 1200 ? 4 : 8; /* finer points need fewer samples, and 8 of them in 2160p take half a gigabyte */
    if (!frame[0]) { glGenFramebuffers(2, frame); glGenRenderbuffers(3, frame_part); }
    static const GLenum KIND[3] = { 0x8058 /* RGBA8 */, 0x81A6 /* DEPTH24 */, 0x8058 }, PART[3] = { 0x8CE0 /* COLOR0 */, 0x8D00 /* DEPTH */, 0x8CE0 };
    bool ok = true;
    for (int i = 0; i < 3; i++) {
        glBindFramebuffer(0x8D40, frame[i / 2]);
        glBindRenderbuffer(0x8D41, frame_part[i]);
        glRenderbufferStorageMultisample(0x8D41, i < 2 ? most < want ? most : want : 0, KIND[i], i < 2 ? scene_w : win_w, i < 2 ? scene_h : win_h);
        glFramebufferRenderbuffer(0x8D40, PART[i], 0x8D41, frame_part[i]);
        if (i) ok = ok && glCheckFramebufferStatus(0x8D40) == 0x8CD5;
    }
    return effects_size() && ok;
}
static void draw_scene(const RenderList *what, int w, int h) {
    scene = what;
    float f = 1 / tanf(FOV_Y / 2), asp = (float)w / (float)h;
    const float P[4] = { f / asp, f, (FAR_Z + NEAR_Z) / (FAR_Z - NEAR_Z), -2 * FAR_Z * NEAR_Z / (FAR_Z - NEAR_Z) };
    float pv[16];
    for (int c = 0; c < 4; c++) {
        const Mat34 *v = &scene->view;
        pv[c * 4] = v->m[0][c] * P[0] + v->m[2][c] * view_shift; pv[c * 4 + 1] = v->m[1][c] * P[1];
        pv[c * 4 + 2] = v->m[2][c] * P[2] + (c == 3 ? P[3] : 0); pv[c * 4 + 3] = v->m[2][c];
    }
    lens[0] = 1 / P[0]; lens[1] = 1 / P[1]; lens[2] = P[2]; lens[3] = P[3];
    mirroring = effects_on(); cast_now = cast_force = 0;
    if (mirroring) cast_shadows();
    cast_now = cast_force;
    glUniformMatrix4fv(u_sun, 1, 0, cast_mat);
    glBindFramebuffer(0x8D40, frame[0]);
    glViewport(0, 0, w, h);
    glDepthMask(1);
    glClearColor(scene->clear.r / 255.0f, scene->clear.g / 255.0f, scene->clear.b / 255.0f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
    glUniformMatrix4fv(u_pv, 1, 0, pv);
    set_model(&IDENTITY);
    for (int l = L_SKY; l <= L_BEAM; l++) draw_layer(l);
    draw_items();
    draw_layer(L_SMOKE); draw_layer(L_GLOW);
}
static void draw(void) { /* leaves the finished picture in frame[1] */
    glEnable(0x809D /* MULTISAMPLE */);
    draw_scene(&rl, scene_w, scene_h);
    glBindFramebuffer(0x8CA8, frame[0]); glBindFramebuffer(0x8CA9, plain.fbo);
    glBlitFramebuffer(0, 0, scene_w, scene_h, 0, 0, scene_w, scene_h, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    finish(frame[1]);
    glUniform4f(u_shade, 0, 0, 0, 0);
    glDisable(GL_DEPTH_TEST);
    set_mode(false, false, false);
    const float ortho[16] = { 2.0f / (float)win_w, 0, 0, 0, 0, -2.0f / (float)win_h, 0, 0, 0, 0, 1, 0, -1, 1, 0, 1 };
    glUniformMatrix4fv(u_pv, 1, 0, ortho);
    float k = (float)win_w / (float)view_w, y = ((float)win_h - VIEW_H * k) / 2;
    if (view_logo.a) { glBindTexture(GL_TEXTURE_2D, tex[TEX_LOGO]); rects(&view_logo, 1, 0, y, k); }
    glBindTexture(GL_TEXTURE_2D, tex[TEX_UI]);
    rects(rl.top, rl.n_top, 0, y, k / RECT_UNIT);
}
static void present(void) {
    glBindFramebuffer(0x8CA8, frame[1]); glBindFramebuffer(0x8CA9, 0);
    glBlitFramebuffer(0, 0, win_w, win_h, 0, 0, win_w, win_h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    SwapBuffers(dc);
}
static bool canvas(void) { /* the 2D canvas follows the shape of the window */
    view_w = (int)((float)VIEW_H * (float)win_w / (float)win_h + 0.5f);
    if (view_w < 500) view_w = 500;
    return frame_size();
}
static void write_bmp(const char *path) {
    int stride = (win_w * 3 + 3) & ~3;
    DWORD size = (DWORD)(stride * win_h);
    u8 *px = malloc(size);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glBindFramebuffer(0x8CA8, frame[1]);
    glReadPixels(0, 0, win_w, win_h, 0x80E0 /* BGR */, GL_UNSIGNED_BYTE, px);
    BITMAPFILEHEADER fh = { .bfType = 0x4D42, .bfSize = 54 + size, .bfOffBits = 54 };
    BITMAPINFOHEADER ih = { .biSize = 40, .biWidth = win_w, .biHeight = win_h, .biPlanes = 1, .biBitCount = 24 };
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(&fh, 14, 1, f); fwrite(&ih, 40, 1, f); fwrite(px, size, 1, f); fclose(f); }
    free(px);
}

static Taps taps; /* emptied by each step of the game */
static void read_input(Input *in) {
    keys_tap(&taps, hit);
    bool left = keys_any(down, PK_LEFT), right = keys_any(down, PK_RIGHT);
    float x = (float)right - (float)left + pad.x + (left || right ? 0 : taps.steer);
    if (pad.held & PB_LEFT) x -= 1;
    if (pad.held & PB_RIGHT) x += 1;
    taps.jump |= (pad.hit & (PB_A | PB_UP)) != 0;
    taps.flat |= (pad.hit & (PB_B | PB_DOWN)) != 0;
    taps.start |= (pad.hit & PB_START) != 0;
    in->jump = taps.jump;
    in->duck = taps.flat || keys_any(down, PK_FLAT) || (pad.held & (PB_B | PB_DOWN)) || pad.y < -0.75f;
    in->start = taps.start;
    in->steer = x < -1 ? -1 : x > 1 ? 1 : x;
}

/* The game counts 60 steps per second, a screen may show 240 pictures: what is drawn lies between the last two steps. */
static const Game *between(const Game *a, const Game *b, float k) {
    static Game g;
    if (a->state != b->state || b->time < a->time || fabsf(b->dist - a->dist) > 5 || fabsf(b->t - a->t) > 5) return b;
    g = *b;
#define MID(f) g.f = a->f + (b->f - a->f) * k
    MID(time); MID(state_time); MID(dist); MID(t); MID(heading); MID(x); MID(y); MID(slip); MID(flat); MID(yaw); MID(roll); MID(pitch); MID(high); MID(crowd);
    MID(boost); MID(police_near); MID(shake);
    if (fabsf(b->spin - a->spin) < 1) MID(spin);
    for (int i = 0; i < MAX_SPARK; i++) if (b->spark[i].life < a->spark[i].life) { MID(spark[i].x); MID(spark[i].y); MID(spark[i].z); }
#undef MID
    return &g;
}
static void sound_test(int frame) {
    Input in;
    bot_drive(&game, &in);
    if (frame == 60 * 12) voice_say("car_horizon31");
    game_step(&game, &in);
    sound_step(&game);
}

static int saved;       /* the best score in the file */
static bool playing;    /* the save folder is open */
static void save_all(void) {
    if (!playing) return;
    if (game.state == ST_PLAY || game.state == ST_PAUSE) game_record(&game); /* closed in the middle of a run: its score counts too */
    if (game.best != saved) save_best(saved = game.best);
    FILE *f = fopen("screen.txt", "w");
    if (f) { fprintf(f, "%d\n", fullscreen); fclose(f); }
    garage_bank(&game); garage_done(GR_SAVE);
}
static int key_letter(int vk) { return (int)MapVirtualKeyA((UINT)vk, MAPVK_VK_TO_CHAR) & 0xFFFF; }
static void keyboard(void) {
    enum { SCAN_W = 0x11, SCAN_A = 0x1E, SCAN_S = 0x1F, SCAN_D = 0x20 }; /* places on the keyboard, whatever is written there */
    keys_init((int)MapVirtualKeyA(SCAN_W, MAPVK_VSC_TO_VK), (int)MapVirtualKeyA(SCAN_A, MAPVK_VSC_TO_VK), (int)MapVirtualKeyA(SCAN_S, MAPVK_VSC_TO_VK), (int)MapVirtualKeyA(SCAN_D, MAPVK_VSC_TO_VK), key_letter);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show) {
    (void)prev; (void)cmd; (void)show;
    bool test = __argc >= 2 && !strncmp(__argv[1], "--", 2), shot = __argc >= 5 && !strcmp(__argv[1], "--shot");
    if (__argc >= 4 && !strcmp(__argv[1], "--sound")) {
        garage_load("build/none", 0);
        game_init(&game, 5, 0);
        game_start(&game, 5, false);
        return sound_record(__argv[3], atoi(__argv[2]), sound_test) ? 0 : 1;
    }
    if (getenv("CR_SIZE")) sscanf(getenv("CR_SIZE"), "%dx%d", &win_w, &win_h);
    const int size[2] = { win_w, win_h };
    if (!open_window(inst, test)) { MessageBoxA(NULL, "OpenGL is not available.", "Crazy Runner", MB_ICONERROR); return 1; }
    if (test) { win_w = size[0]; win_h = size[1]; } /* larger than the screen if need be */
    pc_page.graphics = getenv("CR_GFX") ? (u8)atoi(getenv("CR_GFX")) : GFX_HIGH; /* tests */
    if (getenv("CR_RES")) pc_page.resolution = (u8)atoi(getenv("CR_RES"));
    if (!graphics_init() || (effects_init(), glUseProgram(program), !canvas())) { MessageBoxA(NULL, "This graphics card is too old: OpenGL 3 is needed.", "Crazy Runner", MB_ICONERROR); return 1; }
    if (getenv("CR_KEYS")) view_keys = atoi(getenv("CR_KEYS")) & 3; /* tests: whose buttons */
    if (getenv("CR_RADIO")) { snprintf(view_radio.station, sizeof view_radio.station, "HORIZON FM 88.1"); snprintf(view_radio.line, sizeof view_radio.line, "SUNLIT TURNPIKE - FREEVIBEVAULT"); view_radio.popup = (float)atoi(getenv("CR_RADIO")); }
    view_quit = getenv("CR_QUIT") != NULL;
    keyboard();
    if (getenv("CR_CONTROLS")) { int letters = 0; pc_page.controls = true; sscanf(getenv("CR_CONTROLS"), "%d %d %d", &pc_page.row, &pc_page.slot, &letters); keys_preset(letters & 1); pc_page.wait = letters & 2; } /* tests: with CR_MENU="2 0 0" */
    view_detail = 3; /* large screen */
    garage_load("build/none", 0); /* factory paints; the player's own garage comes with load_best */
    upload();
    rl.dyn = dyn;
    MSG m;
    if (getenv("CR_OUTFIT")) garage.outfit = garage.tried = atoi(getenv("CR_OUTFIT")) % OUTFIT_COUNT; /* tests: what the driver wears */
    if (__argc >= 6 && !strcmp(__argv[1], "--model")) {
        if (__argc >= 7) {
            int id = atoi(__argv[2]);
            if (id >= M_CAR && id <= M_CAR_LAST) garage.paint[id - M_CAR] = (u8)(atoi(__argv[6]) % PAINT_COUNT);
            if (__argc >= 8 && id < CAR_COUNT) garage.livery[id] = (u8)(atoi(__argv[7]) % LIVERY_COUNT);
            repaint(id);
        }
        game_init(&game, 1, 0);
        game.car = atoi(__argv[2]) % CAR_COUNT;
        load_livery();
        view_model(&rl, atoi(__argv[2]), (float)atof(__argv[3]), (float)atof(__argv[4]));
        draw(); glFinish();
        write_bmp(__argv[5]);
        return 0;
    }
    if (shot) {
        int steps = atoi(__argv[2]);
        u32 seed = (u32)atoi(__argv[3]);
        if (getenv("CR_LIVERY")) memset(garage.livery, atoi(getenv("CR_LIVERY")) % LIVERY_COUNT, sizeof garage.livery); /* tests */
        for (int i = 0; i < CAR_COUNT; i++) repaint(M_CAR + i);
        game_init(&game, seed, 12345);
        if (steps >= 0) game_start(&game, seed, false);
        if (getenv("CR_CAR")) game.car = atoi(getenv("CR_CAR")) % CAR_COUNT; /* tests: which car drives */
        for (int i = 0; i < abs(steps); i++) { Input in; bot_drive(&game, &in); if (steps < 0) in.jump = false; game_step(&game, &in); }
        if (__argc >= 7 && atoi(__argv[5])) { /* then run on until one of these events, plus some steps */
            u32 mask = (u32)atoi(__argv[5]);
            Input in;
            for (int i = 0; i < 36000 && !(game.events & mask); i++) { bot_drive(&game, &in); game_step(&game, &in); }
            for (int i = 0; i < atoi(__argv[6]); i++) { bot_drive(&game, &in); game_step(&game, &in); }
        }
        if (getenv("CR_PLACE")) sscanf(getenv("CR_PLACE"), "%d%*[ ,]%d", &route_place, &route_time); /* tests: "place hour" */
        if (getenv("CR_REPAIR")) { /* tests: "wrenches letters coins", then a crash if the letters are negative */
            int w = 0, l = 0;
            sscanf(getenv("CR_REPAIR"), "%d %d %d", &w, &l, &garage.coins);
            garage.wrenches = w; game.letters = abs(l);
            if (l < 0) { game.state = ST_DEAD; game.end = END_CRASH; game.state_time = 1.1f; garage_bank(&game); game.buy_sure = getenv("CR_SURE") != NULL; }
            else { for (int i = 0; i < MAX_POWER; i++) game.power[i].type = PW_NONE; game.power[0] = (Power){ PW_LETTER, game.t + 14, 0, 1.1f }; game.popup = 1.2f; game.popup_type = PW_LETTER; }
        }
        const char *cars = getenv("CR_GARAGE"); /* tests: "coins car steps" shows the garage */
        int coins, car, wait;
        if (cars && sscanf(cars, "%d%*[ ,]%d%*[ ,]%d", &coins, &car, &wait) == 3) {
            garage.coins = coins;
            game.state = ST_TITLE;
            garage_open(&game);
            garage.shown = car % CAR_COUNT;
            if (getenv("CR_COMPARE")) { garage.car = atoi(getenv("CR_COMPARE")) % CAR_COUNT; garage_act(&game, GA_COMPARE); } /* tests: next to that car */
            Input none = { 0 };
            for (int i = 0; i < wait; i++) { if (i == wait - 30) garage_act(&game, GA_OK); game_step(&game, &none); }
        }
        const char *wear = getenv("CR_WARDROBE"); /* tests: "outfit steps", after CR_GARAGE */
        int outfit, more;
        if (wear && sscanf(wear, "%d %d", &outfit, &more) == 2) {
            garage_act(&game, GA_SWAP);
            garage_act(&game, GA_OUTFIT + outfit);
            Input none = { 0 };
            for (int i = 0; i < more; i++) game_step(&game, &none);
        }
        while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageA(&m);
        if (getenv("CR_HOME")) { /* tests: "car steps" shows the title screen */
            int at = 0, run = 60;
            sscanf(getenv("CR_HOME"), "%d %d", &at, &run);
            garage.car = at % CAR_COUNT;
            game_init(&game, seed, 12345);
            game.car = garage.car;
            Input none = { 0 };
            for (int i = 0; i < run; i++) { game_step(&game, &none); view_build_low(&game, &rl); }
        }
        const char *pages = getenv("CR_MENU"); /* tests: "page row sure" over the title or the paused run, see menu.h */
        int page, row, sure;
        if (pages && sscanf(pages, "%d %d %d", &page, &row, &sure) == 3) {
            if (game.state == ST_PLAY) game.state = ST_PAUSE;
            menu = (Menu){ (MenuPage)page, row, sure != 0 };
        }
        if (getenv("CR_DAILY")) { /* tests: "day done [page]", the same as in tests/shot_soft.c; page 1: its own page, 2: just reached */
            int day = 0, n = 0, p = 0;
            sscanf(getenv("CR_DAILY"), "%d %d %d", &day, &n, &p);
            daily_reset(); daily.day = day; daily.kept = n;
            if (p == 1) menu.page = MP_DAILY;
            daily.given = n >= daily_challenge(day).goal && p != 2; daily.reached = p == 2; daily.reached_at = game.time;
        }
        load_livery();
        view_build(&game, &rl, getenv("CR_LABEL") ? getenv("CR_LABEL") : "ENTER"); /* tests: START shows the texts of the console */
        if (getenv("CR_BENCH")) { /* tests: milliseconds per picture over ten seconds of driving, all work done */
            LARGE_INTEGER hz, t0, t1;
            QueryPerformanceFrequency(&hz);
            double sum = 0, most = 0;
            for (int i = 0; i < 600; i++) {
                Input in;
                bot_drive(&game, &in);
                game_step(&game, &in);
                QueryPerformanceCounter(&t0);
                view_build(&game, &rl, "ENTER");
                draw(); glFinish();
                QueryPerformanceCounter(&t1);
                double ms = (double)(t1.QuadPart - t0.QuadPart) * 1000 / (double)hz.QuadPart;
                if (i > 5) { sum += ms; if (ms > most) most = ms; }
            }
            FILE *b = fopen("build/bench.log", "a");
            if (b) { fprintf(b, "%d x %d: %.2f ms on average, %.2f at worst\n", win_w, win_h, sum / 594, most); fclose(b); }
        }
        draw(); glFinish();
        write_bmp(__argv[4]);
        int tris = 0;
        for (int i = 0; i < L_COUNT; i++) tris += rl.n[i] / 3;
        for (int i = 0; i < rl.n_item; i++) tris += (view_mesh(rl.item[i].mesh)->ni + (rl.item[i].outline > 0 ? view_mesh(rl.item[i].mesh)->no : 0)) / 3;
        FILE *f = fopen("build/shot.log", "a");
        if (f) {
            fprintf(f, "%s: state %d t %.1f km/h %.0f items %d dyn %d %d %d %d %d %d %d tris %d top %d bottom %d glerr %u\n", __argv[4], game.state,
                    game.time, game.speed * 3.6f, rl.n_item, rl.n[0], rl.n[1], rl.n[2], rl.n[3], rl.n[4], rl.n[5], rl.n[6], tris, rl.n_top, rl.n_bottom, (unsigned)glGetError());
            fclose(f);
        }
        return 0;
    }
    /* the save, the radio station and the choice of screen are files of this folder */
    WCHAR home[MAX_PATH] = L"";
    if (!GetEnvironmentVariableW(L"APPDATA", home, MAX_PATH - 20)) home[0] = 0;
    wcscat(home, home[0] ? L"\\CrazyRunner" : L"CrazyRunner");
    CreateDirectoryW(home, NULL);
    if (!SetCurrentDirectoryW(home)) MessageBoxA(NULL, "The save folder cannot be opened: nothing will be kept.", "Crazy Runner", MB_ICONWARNING);
    int full = 1;
    saved = load_best();
    keys_load("controls.txt");
    graphics_load();
    FILE *f = fopen("screen.txt", "r");
    if (f) { if (fscanf(f, "%d", &full) != 1) full = 1; fclose(f); }
    for (int i = 0; i < CAR_COUNT; i++) repaint(M_CAR + i);
    game_init(&game, GetTickCount(), saved);
    game.car = garage.car; game.letters = garage.letters;
    playing = true;
    timeBeginPeriod(1);
    pad_init();
    sound_init();
    if (full) toggle_fullscreen();
    ShowWindow(win, SW_SHOW);
    SetForegroundWindow(win);
    static Game past;
    past = game;
    LARGE_INTEGER freq, last, now;
    QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    double acc = 0;
    Input in = { 0 };
    int had_pad = 0;
    float fps = 60;
    bool stats = false;
    while (!quit) {
        while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        QueryPerformanceCounter(&now);
        double dt = (double)(now.QuadPart - last.QuadPart) / (double)freq.QuadPart;
        last = now;
        if (hit[VK_F11]) toggle_fullscreen();
        if (hit[VK_F3]) stats = !stats;
        pad_read(&pad);
        if (!focused) { int kind = pad.kind; memset(&pad, 0, sizeof pad); pad.kind = kind; }
        if (pc_page.wait) /* the page CONTROLS wants a key: nothing else hears it */
            for (int i = 1; i < 256; i++) if (hit[i]) { if (keys_page_key(i)) save_keys(); game.ui_events |= EV_FLAT; memset(hit, 0, sizeof hit); pad.hit = 0; break; }
        for (int i = 0; i < 256; i++) if (hit[i]) view_keys = PAD_NONE;
        if (pad.hit || fabsf(pad.x) > 0.5f || fabsf(pad.y) > 0.5f) view_keys = pad.kind;
        if (!pad.kind) view_keys = PAD_NONE;
        static int seen_x, seen_y;
        bool moved = mouse_x != seen_x || mouse_y != seen_y;
        seen_x = mouse_x; seen_y = mouse_y; mouse_rest += (float)dt;
        pad.hit |= mouse_input(moved);
        u32 b = pressed((float)dt);
        if (pc_page.wait) b &= PB_B;
        if (b & PB_L) sound_tune(-1);
        if (b & PB_R) sound_tune(1);
        if (menu_input(b)) { memset(&in, 0, sizeof in); memset(&taps, 0, sizeof taps); past = game; }
        else read_input(&in); /* with the presses that no step has used yet */
        if (pc_page.note_left > 0 && (pc_page.note_left -= (float)dt) <= 0) pc_page.note = PN_NONE;
        memset(hit, 0, sizeof hit);
        if ((!focused || (had_pad && !pad.kind)) && game.state == ST_PLAY) taps.start = in.start = true; /* also when the pad runs out of battery */
        had_pad = pad.kind;
        if (game.state != ST_PLAY && game.state != ST_PAUSE && game.state != ST_DEAD) garage_daily(&game);
        for (acc += dt > 0.1 ? 0.1 : dt; acc >= STEP; acc -= STEP) {
            past = game;
            game_step(&game, &in);
            daily_step(&game);
            sound_step(&game);
            feel();
            in.jump = in.start = false;
            if (taps.flat || taps.steer != 0) { memset(&taps, 0, sizeof taps); memset(hit, 0, sizeof hit); read_input(&in); in.jump = in.start = false; } /* a tap lasts one step, a key held goes on */
            memset(&taps, 0, sizeof taps);
        }
        if (game.state == ST_PAUSE) pad_rumble(0, 0, 0);
        static bool pointer;
        bool on = mouse_rest <= 2.5f && !(fullscreen && game.state == ST_PLAY);
        if (on != pointer && mouse_x >= 0) show_pointer(); /* Windows only asks when it moves */
        pointer = on;
        if (game.best != saved) save_best(saved = game.best);
        if (game.state == ST_DEAD) { if (garage_bank(&game)) garage_done(GR_SAVE); garage_daily(&game); }
        if (IsIconic(win)) { Sleep(30); continue; }
        sound_hud(&view_radio, (float)dt);
        load_livery();
        fps += ((float)(1 / (dt > 1e-4 ? dt : 1e-4)) - fps) * 0.05f;
        view_debug[0] = 0;
        if (stats) snprintf(view_debug, sizeof view_debug, "FPS %.0f   %d X %d%s", fps, scene_w, scene_h, effects_on() ? " +" : "");
        auto_pace(game.state == ST_PLAY || game.state == ST_TITLE ? dt : 1);
        pc_page.scene_w = scene_w; pc_page.scene_h = scene_h;
        canvas();
        float zx, zy;
        under_mouse(&zx, &zy);
        view_mouse_x = mouse_rest > 2.5f || mouse_x < 0 ? -1 : zx; view_mouse_y = zy;
        view_build(between(&past, &game, (float)(acc / STEP)), &rl, "START");
        draw();
        present();
    }
    save_all();
    pad_exit();
    sound_exit();
    return 0;
}
