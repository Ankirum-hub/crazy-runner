/* Windows layer: Win32 window, OpenGL 1.1, keyboard and XInput pad. No external library.
 *
 *   CrazyRunner.exe                      play
 *   CrazyRunner.exe --shot N seed file   let the bot drive N steps, save a BMP, quit (tests);
 *                                        a negative N shows the title screen; two more
 *                                        arguments, events and M, run on until an event + M steps */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../core/view.h"

static HWND win;
static HDC dc;
static HGLRC rc;
static int win_w = 1280, win_h = 720;
static bool quit, fullscreen, focused = true;
static bool down[256], hit[256];
static WINDOWPLACEMENT placement = { .length = sizeof(WINDOWPLACEMENT) };

static Vtx *mesh_v[M_COUNT];
static Vtx dyn[MAX_DYN];
static RenderList rl;
static Game game;

/* ---- pad (loaded at run time: the game still starts without XInput) ---- */
typedef struct { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; } PadState;
typedef DWORD(WINAPI *PadFn)(DWORD, PadState *);
static PadFn pad_get;
static void pad_init(void) {
    HMODULE m = LoadLibraryA("xinput1_4.dll");
    if (!m) m = LoadLibraryA("xinput9_1_0.dll");
    if (m) pad_get = (PadFn)(void *)GetProcAddress(m, "XInputGetState");
}

/* ---- best score ---- */
static void save_path(char *p, size_t n) {
    const char *base = getenv("APPDATA");
    snprintf(p, n, "%s\\CrazyRunner", base ? base : ".");
    CreateDirectoryA(p, NULL);
    snprintf(p, n, "%s\\CrazyRunner\\best.txt", base ? base : ".");
}
static int load_best(void) {
    char p[MAX_PATH];
    int v = 0;
    save_path(p, sizeof p);
    FILE *f = fopen(p, "r");
    if (f) { if (fscanf(f, "%d", &v) != 1) v = 0; fclose(f); }
    return v;
}
static void save_best(int v) {
    char p[MAX_PATH];
    save_path(p, sizeof p);
    FILE *f = fopen(p, "w");
    if (f) { fprintf(f, "%d\n", v); fclose(f); }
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
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_DESTROY: case WM_CLOSE: quit = true; return 0;
    case WM_SIZE: win_w = LOWORD(l) ? LOWORD(l) : 1; win_h = HIWORD(l) ? HIWORD(l) : 1; return 0;
    case WM_SETFOCUS: focused = true; return 0;
    case WM_KILLFOCUS: focused = false; memset(down, 0, sizeof down); return 0;
    case WM_SYSKEYDOWN: if (w == VK_RETURN) { toggle_fullscreen(); return 0; } break;
    case WM_KEYDOWN:
        if (w < 256) { if (!(l & (1 << 30))) hit[w] = true; down[w] = true; }
        return 0;
    case WM_KEYUP: if (w < 256) down[w] = false; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
typedef BOOL(WINAPI *ChooseFn)(HDC, const int *, const FLOAT *, UINT, int *, UINT *);
typedef BOOL(WINAPI *SwapFn)(int);
static bool open_window(HINSTANCE inst, bool hidden) {
    WNDCLASSA wc = { 0 };
    wc.style = CS_OWNDC; wc.lpfnWndProc = DefWindowProcA; wc.hInstance = inst; wc.lpszClassName = "CRProbe";
    RegisterClassA(&wc);
    wc.lpfnWndProc = proc; wc.lpszClassName = "CrazyRunner"; wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);
    PIXELFORMATDESCRIPTOR pfd = { .nSize = sizeof pfd, .nVersion = 1, .iPixelType = PFD_TYPE_RGBA, .cColorBits = 32, .cDepthBits = 24,
                                  .dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER };
    /* a throw-away context is needed to ask for antialiasing */
    HWND probe = CreateWindowA("CRProbe", "", WS_OVERLAPPEDWINDOW, 0, 0, 8, 8, NULL, NULL, inst, NULL);
    HDC pdc = GetDC(probe);
    SetPixelFormat(pdc, ChoosePixelFormat(pdc, &pfd), &pfd);
    HGLRC prc = wglCreateContext(pdc);
    wglMakeCurrent(pdc, prc);
    ChooseFn choose = (ChooseFn)(void *)wglGetProcAddress("wglChoosePixelFormatARB");
    RECT r = { 0, 0, win_w, win_h };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    win = CreateWindowA("CrazyRunner", "Crazy Runner", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                        r.right - r.left, r.bottom - r.top, NULL, NULL, inst, NULL);
    dc = GetDC(win);
    int fmt = 0;
    UINT n = 0;
    /* window, GL, double buffer, RGBA, 32 colour, 24 depth, 8 samples */
    const int attr[] = { 0x2001, 1, 0x2010, 1, 0x2011, 1, 0x2013, 0x202B, 0x2014, 32, 0x2022, 24, 0x2041, 1, 0x2042, 8, 0 };
    if (!choose || !choose(dc, attr, NULL, 1, &fmt, &n) || !n) fmt = ChoosePixelFormat(dc, &pfd);
    if (!SetPixelFormat(dc, fmt, &pfd)) return false;
    rc = wglCreateContext(dc);
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(prc); ReleaseDC(probe, pdc); DestroyWindow(probe);
    if (!rc || !wglMakeCurrent(dc, rc)) return false;
    SwapFn swap = (SwapFn)(void *)wglGetProcAddress("wglSwapIntervalEXT");
    if (swap) swap(hidden ? 0 : 1);
    ShowWindow(win, hidden ? SW_SHOWNOACTIVATE : SW_SHOW);
    return true;
}

/* ---- drawing ---- */
static void mul_mat(const Mat34 *a) {
    float m[16] = { a->m[0][0], a->m[1][0], a->m[2][0], 0, a->m[0][1], a->m[1][1], a->m[2][1], 0,
                    a->m[0][2], a->m[1][2], a->m[2][2], 0, a->m[0][3], a->m[1][3], a->m[2][3], 1 };
    glMultMatrixf(m);
}
static void rects(const Rect *r, int n, float ox, float oy, float k) {
    glBegin(GL_QUADS);
    for (int i = 0; i < n; i++, r++) {
        float x0 = ox + r->x * k, y0 = oy + r->y * k, x1 = x0 + r->w * k, y1 = y0 + r->h * k;
        glColor4ub(r->r, r->g, r->b, r->a);
        glVertex2f(x0, y0); glVertex2f(x1, y0); glVertex2f(x1, y1); glVertex2f(x0, y1);
    }
    glEnd();
}
static void pointers(const Vtx *v) {
    glVertexPointer(3, GL_FLOAT, sizeof(Vtx), &v->x);
    glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(Vtx), &v->r);
}
static void draw(void) {
    float f = 1 / tanf(FOV_Y / 2), asp = (float)win_w / (float)win_h;
    float proj[16] = { f / asp, 0, 0, 0, 0, f, 0, 0, 0, 0, (FAR_Z + NEAR_Z) / (FAR_Z - NEAR_Z), 1,
                       0, 0, -2 * FAR_Z * NEAR_Z / (FAR_Z - NEAR_Z), 0 };
    GLfloat fog[4] = { rl.fog.r / 255.0f, rl.fog.g / 255.0f, rl.fog.b / 255.0f, 1 };
    glViewport(0, 0, win_w, win_h);
    glClearColor(fog[0], fog[1], fog[2], 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDisable(GL_BLEND);
    glMatrixMode(GL_PROJECTION); glLoadMatrixf(proj);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity(); mul_mat(&rl.view);
    glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_COLOR_ARRAY);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, rl.fog_near); glFogf(GL_FOG_END, rl.fog_far); glFogfv(GL_FOG_COLOR, fog);
    pointers(rl.dyn);
    glDisable(GL_CULL_FACE); glDisable(GL_FOG);
    glDrawArrays(GL_TRIANGLES, 0, rl.n_sky);
    glEnable(GL_FOG);
    glDrawArrays(GL_TRIANGLES, rl.n_sky, rl.n_dyn - rl.n_sky);
    glEnable(GL_CULL_FACE); glFrontFace(GL_CCW); glCullFace(GL_BACK);
    for (int i = 0; i < rl.n_item; i++) {
        const Mesh *m = view_mesh(rl.item[i].mesh);
        glPushMatrix();
        mul_mat(&rl.item[i].m);
        pointers(mesh_v[rl.item[i].mesh]);
        glDrawElements(GL_TRIANGLES, m->ni, GL_UNSIGNED_SHORT, m->i);
        glPopMatrix();
    }
    glDisable(GL_CULL_FACE); glDisable(GL_FOG); glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, win_w, win_h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float k = fminf((float)win_w / TOP_W, (float)win_h / TOP_H);
    rects(rl.top, rl.n_top, ((float)win_w - TOP_W * k) / 2, ((float)win_h - TOP_H * k) / 2, k);
    if (game.state != ST_TITLE) { /* the 3DS lower screen becomes a small dashboard */
        float q = (float)win_h * 0.27f / BOT_H, pad = (float)win_h * 0.02f;
        rects(rl.bottom, rl.n_bottom, pad, (float)win_h - BOT_H * q - pad, q);
    }
}
static void write_bmp(const char *path) {
    int stride = (win_w * 3 + 3) & ~3;
    DWORD size = (DWORD)(stride * win_h);
    u8 *px = malloc(size);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, win_w, win_h, 0x80E0 /* BGR */, GL_UNSIGNED_BYTE, px);
    BITMAPFILEHEADER fh = { .bfType = 0x4D42, .bfSize = 54 + size, .bfOffBits = 54 };
    BITMAPINFOHEADER ih = { .biSize = 40, .biWidth = win_w, .biHeight = win_h, .biPlanes = 1, .biBitCount = 24 };
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(&fh, 14, 1, f); fwrite(&ih, 40, 1, f); fwrite(px, size, 1, f); fclose(f); }
    free(px);
}

static void read_input(Input *in) {
    static WORD last;
    memset(in, 0, sizeof *in);
    float x = (down[VK_RIGHT] || down['D'] ? 1.0f : 0) - (down[VK_LEFT] || down['A'] || down['Q'] ? 1.0f : 0);
    in->jump = hit[VK_SPACE] || hit[VK_UP] || hit['W'] || hit['Z'];
    in->duck = down[VK_DOWN] || down['S'] || down[VK_CONTROL];
    in->start = hit[VK_RETURN] || hit[VK_ESCAPE] || hit['P'];
    PadState p;
    if (pad_get && pad_get(0, &p) == 0) {
        WORD now = (WORD)(p.buttons & ~last);
        if (p.buttons & 0x0004) x -= 1;
        if (p.buttons & 0x0008) x += 1;
        if (abs(p.lx) > 6500) x += (float)p.lx / 32767.0f;
        in->jump |= (now & 0x1000) != 0;                                    /* A */
        in->duck |= (p.buttons & (0x2000 | 0x0002)) != 0 || p.ly < -20000;  /* B, down */
        in->start |= (now & 0x0010) != 0;
        last = p.buttons;
    }
    in->steer = x < -1 ? -1 : x > 1 ? 1 : x;
    memset(hit, 0, sizeof hit);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show) {
    (void)prev; (void)cmd; (void)show;
    SetProcessDPIAware();
    bool shot = __argc >= 5 && !strcmp(__argv[1], "--shot");
    if (!open_window(inst, shot)) { MessageBoxA(NULL, "OpenGL is not available.", "Crazy Runner", MB_ICONERROR); return 1; }
    pad_init();
    for (int i = 0; i < M_COUNT; i++) {
        mesh_v[i] = malloc(sizeof(Vtx) * (size_t)view_mesh(i)->nv);
        view_mesh_vertices(i, mesh_v[i]);
    }
    rl.dyn = dyn;
    MSG m;
    if (shot) {
        int steps = atoi(__argv[2]);
        u32 seed = (u32)atoi(__argv[3]);
        game_init(&game, seed, 12345);
        if (steps >= 0) game_start(&game, seed, false);
        for (int i = 0; i < abs(steps); i++) { Input in; bot_drive(&game, &in); if (steps < 0) in.jump = false; game_step(&game, &in); }
        if (__argc >= 7 && atoi(__argv[5])) { /* then run on until one of these events, plus some steps */
            u32 mask = (u32)atoi(__argv[5]);
            Input in;
            for (int i = 0; i < 36000 && !(game.events & mask); i++) { bot_drive(&game, &in); game_step(&game, &in); }
            for (int i = 0; i < atoi(__argv[6]); i++) { bot_drive(&game, &in); game_step(&game, &in); }
        }
        while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageA(&m);
        view_build(&game, &rl, "ENTER");
        draw(); glFinish();
        write_bmp(__argv[4]);
        FILE *f = fopen("build/shot.log", "a");
        if (f) {
            fprintf(f, "%s: state %d t %.1f km/h %.0f items %d dyn %d top %d bottom %d glerr %u\n", __argv[4], game.state,
                    game.time, game.speed * 3.6f, rl.n_item, rl.n_dyn, rl.n_top, rl.n_bottom, (unsigned)glGetError());
            fclose(f);
        }
        return 0;
    }
    int saved = load_best();
    game_init(&game, GetTickCount(), saved);
    LARGE_INTEGER freq, last, now;
    QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    double acc = 0;
    Input in = { 0 };
    while (!quit) {
        while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        if (hit[VK_F11]) toggle_fullscreen();
        QueryPerformanceCounter(&now);
        acc += (double)(now.QuadPart - last.QuadPart) / (double)freq.QuadPart;
        last = now;
        if (acc > 0.1) acc = 0.1;
        bool jump = in.jump, start = in.start; /* keep presses that no step has used yet */
        read_input(&in);
        in.jump |= jump; in.start |= start;
        if (!focused && game.state == ST_PLAY) in.start = true;
        while (acc >= STEP) {
            game_step(&game, &in);
            in.jump = in.start = false;
            acc -= STEP;
        }
        if (game.best != saved) save_best(saved = game.best);
        view_build(&game, &rl, "ENTER");
        draw();
        SwapBuffers(dc);
        if (IsIconic(win)) Sleep(30);
    }
    return 0;
}
