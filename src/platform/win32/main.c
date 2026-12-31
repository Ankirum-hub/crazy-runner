/* Windows layer: Win32 window, OpenGL 2.0, keyboard and XInput pad. No external library.
 *
 *   CrazyRunner.exe                      play
 *   CrazyRunner.exe --shot N seed file   let the bot drive N steps, save a BMP, quit (tests);
 *                                        a negative N shows the title screen; two more
 *                                        arguments, events and M, run on until an event + M steps
 *   CrazyRunner.exe --model id angle height file    picture of one model (tests) */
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
static RenderList rl, home; /* the picture; the car in the corner while the title shows */
static const RenderList *scene; /* the one being drawn */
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
static void save_dir(char *p, size_t n) {
    const char *base = getenv("APPDATA");
    snprintf(p, n, "%s\\CrazyRunner", base ? base : ".");
    CreateDirectoryA(p, NULL);
}
static void save_path(char *p, size_t n) {
    save_dir(p, n - 9);
    strcat(p, "\\best.txt");
}
static int load_best(void) {
    char p[MAX_PATH];
    int v = 0, paint = 0;
    save_path(p, sizeof p);
    FILE *f = fopen(p, "r");
    if (f) { 
        int n = fscanf(f, "%d %d", &v, &paint); /* the paint: from versions without a garage */
        if (n < 1) v = 0;
        if (n < 2) paint = 0;
        fclose(f);
    }
    save_dir(p, sizeof p);
    garage_load(p, paint);
    return v;
}
static void save_best(int v) {
    char p[MAX_PATH];
    save_path(p, sizeof p);
    FILE *f = fopen(p, "w");
    if (f) { fprintf(f, "%d %d\n", v, garage.paint[0]); fclose(f); }
}

/* same as in the 3DS layer; G opens the garage */
static void garage_done(int todo) {
    char p[MAX_PATH];
    int car = game.state == ST_GARAGE ? garage.shown : garage.car;
    if (todo & GR_REPAINT) view_mesh_vertices(M_CAR + car, mesh_v[M_CAR + car]);
    if (todo & GR_SAVE) { save_dir(p, sizeof p); garage_save(p); }
}
static bool garage_input(void) {
    bool used;
    int m = hit[VK_UP] ? MA_UP : hit[VK_DOWN] ? MA_DOWN : hit[VK_LEFT] ? MA_LEFT : hit[VK_RIGHT] ? MA_RIGHT : hit[VK_SPACE] ? MA_OK :
            hit['B'] || hit[VK_BACK] ? MA_BACK : hit['C'] ? MA_DAILY : MA_NONE;
    if (menu_page(&game)) m = hit[VK_RETURN] ? MA_OK : hit[VK_ESCAPE] ? MA_BACK : hit['P'] ? MA_START : m;
    garage_done(menu_act(&game, m, &used));
    if (used) return true;
    if (game.state == ST_TITLE) {
        int a = hit[VK_LEFT] ? GA_LEFT : hit[VK_RIGHT] ? GA_RIGHT : hit[VK_UP] ? GA_PAINT_PREV : hit[VK_DOWN] ? GA_PAINT_NEXT :
                hit['Y'] ? GA_LIVERY : hit['X'] || hit['G'] ? GA_OPEN : GA_NONE;
        garage_done(garage_act(&game, a));
        return a != GA_NONE;
    }
    if (game.state == ST_DEAD && hit['R']) {
        if (garage_repair(&game)) garage_done(GR_SAVE);
        return true;
    }
    if (game.state != ST_GARAGE) {
        if (!hit['G'] || !garage_open(&game)) return false;
        garage_done(GR_SAVE);
        return true;
    }
    int a = hit[VK_LEFT] ? GA_LEFT : hit[VK_RIGHT] ? GA_RIGHT : hit[VK_UP] ? GA_PAINT_PREV : hit[VK_DOWN] ? GA_PAINT_NEXT : hit[VK_SPACE] || hit['A'] ? GA_OK :
            hit[VK_ESCAPE] || hit[VK_BACK] || hit['B'] ? GA_BACK : hit['X'] || hit['G'] ? GA_SWAP : hit[VK_RETURN] ? GA_DRIVE : hit['Y'] ? GA_LIVERY : GA_NONE;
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

/* ---- pictures: PNG files placed in the program, read by Windows itself (GDI+) ---- */
#define EMBED(name, file) __asm__(".section .rdata,\"dr\"\n.balign 16\n.globl " #name "\n" #name ":\n.incbin \"src/gen/" file "\"\n.globl " \
                                  #name "_end\n" #name "_end:\n.byte 0\n.text\n"); extern const u8 name[], name##_end[]
EMBED(png_atlas, "atlas.png"); EMBED(png_road, "road.png"); EMBED(png_matcap, "matcap.png"); EMBED(png_cars, "cars.png"); EMBED(png_cars2, "cars2.png"); EMBED(png_ui, "ui.png");
EMBED(png_kurumi, "livery_kurumi.png"); EMBED(png_koharu, "livery_koharu.png"); EMBED(png_shiori, "livery_shiori.png");
#define PLACE_PNG(X) X(country) X(fuji) X(town) X(hokkaido) X(osaka) X(sea) X(ito) X(kyoto)
#define E(n) EMBED(png_place_##n, "place_" #n ".png"); EMBED(png_sky_##n, "sky_" #n ".png");
EMBED(png_sky_tokyo, "sky_tokyo.png"); PLACE_PNG(E)
#undef E
EMBED(png_lune, "livery_lune.png"); EMBED(png_momoka, "livery_momoka.png");
EMBED(png_karusamui, "livery_karusamui.png"); EMBED(png_ramenboro, "livery_ramenboro.png");
typedef struct { UINT version; void *callback; BOOL a, b; } GpStart;
typedef struct { UINT w, h; INT stride, format; void *px; UINT_PTR reserved; } GpData;
__declspec(dllimport) int WINAPI GdiplusStartup(ULONG_PTR *, const GpStart *, void *);
__declspec(dllimport) int WINAPI GdipCreateBitmapFromStream(void *, void **);
__declspec(dllimport) int WINAPI GdipBitmapLockBits(void *, const INT *, UINT, INT, GpData *);
__declspec(dllimport) int WINAPI GdipGetImageWidth(void *, UINT *);
__declspec(dllimport) int WINAPI GdipGetImageHeight(void *, UINT *);
__declspec(dllimport) void *WINAPI SHCreateMemStream(const BYTE *, UINT);
static GLuint tex[TEX_COUNT];

static bool load_picture(int id, const u8 *data, const u8 *end, bool repeat, bool mips) {
    void *bmp = NULL;
    UINT w = 0, h = 0;
    void *stream = SHCreateMemStream(data, (UINT)(end - data));
    if (!stream || GdipCreateBitmapFromStream(stream, &bmp)) return false;
    GdipGetImageWidth(bmp, &w); GdipGetImageHeight(bmp, &h);
    const INT r[4] = { 0, 0, (INT)w, (INT)h };
    GpData d = { 0 };
    if (GdipBitmapLockBits(bmp, r, 1, 0x26200A /* 32 bit ARGB */, &d)) return false;
    glBindTexture(GL_TEXTURE_2D, tex[id]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : 0x812F /* clamp to edge */);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, id == TEX_ROAD ? GL_REPEAT : 0x812F);
    if (mips) {
        glTexParameteri(GL_TEXTURE_2D, 0x8191 /* GENERATE_MIPMAP */, 1);
        glTexParameteri(GL_TEXTURE_2D, 0x813D /* MAX_LEVEL */, id != TEX_ROAD ? 3 : 8);
        glTexParameterf(GL_TEXTURE_2D, 0x84FE /* MAX_ANISOTROPY */, 8);
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)w, (GLsizei)h, 0, 0x80E1 /* BGRA */, GL_UNSIGNED_BYTE, d.px);
    while (glGetError()) {} /* a driver without anisotropic filtering just ignores it */
    return true;
}

static void load_livery(void) { /* see view_livery */
    int want = view_livery(&game);
    static int failed;
    if (!want || want == view_livery_loaded || want == failed) return;
    static const struct { const u8 *a, *b; } P[LIVERY_COUNT] = { { 0, 0 }, { png_kurumi, png_kurumi_end }, { png_koharu, png_koharu_end },
        { png_shiori, png_shiori_end }, { png_lune, png_lune_end }, { png_momoka, png_momoka_end },
        { png_karusamui, png_karusamui_end }, { png_ramenboro, png_ramenboro_end } };
    if (load_picture(TEX_LIVERY, P[want].a, P[want].b, false, true)) view_livery_loaded = want;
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
static const char *const VS =
    "#version 120\n"
    "attribute vec3 pos; attribute vec4 nrm; attribute vec4 clr; attribute vec2 uv;\n"
    "uniform mat4 pv, model; uniform vec4 nx, ny, light, fogp, cap;\n"
    "varying vec4 c; varying vec2 t, m;\n"
    "void main() {\n"
    "  gl_Position = pv * (model * vec4(pos + nrm.xyz * nrm.w * fogp.w, 1.0));\n"
    "  float unlit = step(2.5, nrm.w);\n"
    "  c.rgb = clr.rgb * mix(light.rgb, vec3(1.0), unlit);\n"
    "  c.a = clamp(fogp.x + fogp.y * gl_Position.w, 0.0, fogp.z) + clr.a * light.w;\n"
    "  t = uv / 2048.0;\n"
    "  m = vec2(dot(nx.xyz, nrm.xyz) + nrm.w * cap.x + cap.y, 0.5 - dot(ny.xyz, nrm.xyz));\n"
    "}\n";
static const char *const FS =
    "#version 120\n"
    "uniform sampler2D atlas, matcap; uniform vec4 fogc; varying vec4 c; varying vec2 t, m;\n"
    "void main() {\n"
    "  vec4 a = texture2D(atlas, t);\n"
    "  if (fogc.w > 0.5) {\n"
    "    if (a.a < 0.5) discard;\n"
    "    vec4 s = texture2D(matcap, m);\n"
    "    vec3 k = min(a.rgb * c.rgb * s.rgb * 2.0 + s.a, 1.0);\n"
    "    gl_FragColor = vec4(mix(k, fogc.rgb, c.a), 1.0);\n"
    "  } else gl_FragColor = a * c;\n"
    "}\n";
static GLint u_pv, u_model, u_nx, u_ny, u_light, u_fogp, u_cap, u_fogc;

static GLuint shader(GLenum kind, const char *src) {
    GLuint s = glCreateShader(kind);
    GLint ok = 0;
    glShaderSource(s, 1, &src, NULL); glCompileShader(s); glGetShaderiv(s, 0x8B81, &ok);
    if (!ok) {
        char log[1024] = "";
        glGetShaderInfoLog(s, sizeof log, NULL, log);
        MessageBoxA(NULL, log, "Crazy Runner", MB_ICONERROR);
        exit(1);
    }
    return s;
}
static bool graphics_init(void) {
#define GET(name) if (!(name = (PFN_##name)(void *)wglGetProcAddress(#name))) return false
    GET(glCreateShader); GET(glShaderSource); GET(glCompileShader); GET(glGetShaderiv); GET(glGetShaderInfoLog); GET(glCreateProgram);
    GET(glAttachShader); GET(glLinkProgram); GET(glUseProgram); GET(glGetUniformLocation); GET(glBindAttribLocation); GET(glUniform1i);
    GET(glUniform4f); GET(glUniformMatrix4fv); GET(glVertexAttribPointer); GET(glEnableVertexAttribArray); GET(glActiveTexture);
    GLuint p = glCreateProgram();
    glAttachShader(p, shader(0x8B31, VS)); glAttachShader(p, shader(0x8B30, FS));
    glBindAttribLocation(p, 0, "pos"); glBindAttribLocation(p, 1, "nrm"); glBindAttribLocation(p, 2, "clr"); glBindAttribLocation(p, 3, "uv");
    glLinkProgram(p); glUseProgram(p);
    u_pv = glGetUniformLocation(p, "pv"); u_model = glGetUniformLocation(p, "model"); u_nx = glGetUniformLocation(p, "nx");
    u_ny = glGetUniformLocation(p, "ny"); u_light = glGetUniformLocation(p, "light"); u_fogp = glGetUniformLocation(p, "fogp");
    u_cap = glGetUniformLocation(p, "cap"); u_fogc = glGetUniformLocation(p, "fogc");
    glUniform1i(glGetUniformLocation(p, "atlas"), 0); glUniform1i(glGetUniformLocation(p, "matcap"), 1);
    for (GLuint k = 0; k < 4; k++) glEnableVertexAttribArray(k);
    ULONG_PTR token;
    const GpStart start = { .version = 1 };
    if (GdiplusStartup(&token, &start, NULL)) return false;
    glGenTextures(TEX_COUNT, tex);
    bool ok = load_picture(TEX_ATLAS, png_atlas, png_atlas_end, false, true) && load_picture(TEX_SKY, png_sky_tokyo, png_sky_tokyo_end, true, false) &&
              load_picture(TEX_ROAD, png_road, png_road_end, true, true) && load_picture(TEX_MATCAP, png_matcap, png_matcap_end, false, false) &&
              load_picture(TEX_CARS, png_cars, png_cars_end, false, true) && load_picture(TEX_CARS2, png_cars2, png_cars2_end, false, true) &&
              load_picture(TEX_UI, png_ui, png_ui_end, false, false);
    int place = 0;
#define E(n) place++; ok = ok && load_picture(TEX_PLACE + place, png_place_##n, png_place_##n##_end, false, true) && load_picture(TEX_SKY + place, png_sky_##n, png_sky_##n##_end, true, false);
    PLACE_PNG(E)
#undef E
    glActiveTexture(0x84C1); glBindTexture(GL_TEXTURE_2D, tex[TEX_MATCAP]); glActiveTexture(0x84C0);
    return ok;
}

/* ---- drawing ---- */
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
    if (solid) glDisable(GL_BLEND); else glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, add ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(solid);
}
static void draw_layer(int l) {
    if (!scene->n[l]) return;
    set_mode(l <= L_WORLD, l >= L_ROAD && l <= L_WORLD, l == L_BEAM || l == L_GLOW);
    glBindTexture(GL_TEXTURE_2D, tex[l == L_SKY ? TEX_SKY + scene->place : l == L_ROAD ? TEX_ROAD : l == L_PLACE ? TEX_PLACE + scene->place : TEX_ATLAS]);
    pointers(scene->dyn);
    glDrawArrays(GL_TRIANGLES, LAYER_AT[l], scene->n[l]);
}
static void draw_items(void) {
    const float N = 0.47f / 4 / 127, V = 0.47f / 127, k = 1.0f / (scene->fog_far - scene->fog_near);
    set_mode(true, true, false);
    glEnable(GL_CULL_FACE); glFrontFace(GL_CCW); glCullFace(GL_BACK);
    for (int i = 0; i < scene->n_item; i++) {
        const Item *it = &scene->item[i];
        const Mesh *m = view_mesh(it->mesh);
        bool art = it->mesh >= M_ART && it->mesh <= M_ART_LAST;
        set_model(&it->m);
        pointers(mesh_v[it->mesh]);
        glBindTexture(GL_TEXTURE_2D, tex[art ? TEX_LIVERY : view_page(m)]);
        glUniform4f(u_nx, it->nx[0] * N, it->nx[1] * N, it->nx[2] * N, 0);
        glUniform4f(u_ny, it->ny[0] * V, it->ny[1] * V, it->ny[2] * V, 0);
        glUniform4f(u_light, it->light[0], it->light[1], it->light[2], 0);
        glDrawElements(GL_TRIANGLES, m->ni, GL_UNSIGNED_SHORT, m->i);
        if (it->outline <= 0) continue;
        glUniform4f(u_fogp, -scene->fog_near * k, k, 1, it->outline / (127 * 62));
        glUniform4f(u_cap, 0, 0.875f, 0, 0);
        glUniform4f(u_nx, 0, 0, 0, 0); glUniform4f(u_ny, 0, 0, 0, 0);
        glDrawElements(GL_TRIANGLES, m->no, GL_UNSIGNED_SHORT, m->i + m->ni);
        glUniform4f(u_fogp, -scene->fog_near * k, k, 1, 0);
        glUniform4f(u_cap, 0.25f, 0.125f, 0, 0);
    }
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
static void draw_scene(const RenderList *what, int x, int y, int w, int h) { /* y from the foot of the window */
    scene = what;
    float f = 1 / tanf(FOV_Y / 2), asp = (float)w / (float)h;
    const float P[4] = { f / asp, f, (FAR_Z + NEAR_Z) / (FAR_Z - NEAR_Z), -2 * FAR_Z * NEAR_Z / (FAR_Z - NEAR_Z) };
    float pv[16];
    for (int c = 0; c < 4; c++) {
        const Mat34 *v = &scene->view;
        pv[c * 4] = v->m[0][c] * P[0]; pv[c * 4 + 1] = v->m[1][c] * P[1];
        pv[c * 4 + 2] = v->m[2][c] * P[2] + (c == 3 ? P[3] : 0); pv[c * 4 + 3] = v->m[2][c];
    }
    glViewport(x, y, w, h);
    glScissor(x, y, w, h);
    glEnable(GL_SCISSOR_TEST);
    glDepthMask(1);
    glClearColor(scene->clear.r / 255.0f, scene->clear.g / 255.0f, scene->clear.b / 255.0f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
    glUniformMatrix4fv(u_pv, 1, 0, pv);
    set_model(&IDENTITY);
    for (int l = L_SKY; l <= L_BEAM; l++) draw_layer(l);
    draw_items();
    draw_layer(L_SMOKE); draw_layer(L_GLOW);
    glDisable(GL_SCISSOR_TEST);
}
static void draw(void) {
    float q = (float)win_h * 0.27f / BOT_H, pad = (float)win_h * 0.02f; /* the 3DS lower screen becomes a small dashboard */
    if (getenv("CR_LOW")) { q = (float)win_h / BOT_H; pad = 0; } /* tests: the lower screen as large as the window allows */
    draw_scene(&rl, 0, 0, win_w, win_h);
    if (home.n_item) draw_scene(&home, (int)pad, (int)pad, (int)(BOT_W * q), (int)(BOT_H * q));
    glViewport(0, 0, win_w, win_h);
    glDisable(GL_DEPTH_TEST);
    set_mode(false, false, false);
    const float ortho[16] = { 2.0f / (float)win_w, 0, 0, 0, 0, -2.0f / (float)win_h, 0, 0, 0, 0, 1, 0, -1, 1, 0, 1 };
    glUniformMatrix4fv(u_pv, 1, 0, ortho);
    glBindTexture(GL_TEXTURE_2D, tex[TEX_UI]);
    float k = fminf((float)win_w / TOP_W, (float)win_h / TOP_H);
    if (!getenv("CR_LOW")) rects(rl.top, rl.n_top, ((float)win_w - TOP_W * k) / 2, ((float)win_h - TOP_H * k) / 2, k);
    rects(rl.bottom, rl.n_bottom, pad, (float)win_h - BOT_H * q - pad, q);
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
    if (!graphics_init()) { MessageBoxA(NULL, "OpenGL 2.0 is not available.", "Crazy Runner", MB_ICONERROR); return 1; }
    pad_init();
    view_detail = 3; /* large screen */
    garage_load("build/none", 0); /* factory paints; the player's own garage comes with load_best */
    for (int i = 0; i < M_COUNT; i++) {
        mesh_v[i] = malloc(sizeof(Vtx) * (size_t)view_mesh(i)->nv);
        view_mesh_vertices(i, mesh_v[i]);
    }
    rl.dyn = dyn;
    static Vtx home_dyn[MAX_DYN];
    home.dyn = home_dyn;
    MSG m;
    if (getenv("CR_OUTFIT")) garage.outfit = garage.tried = atoi(getenv("CR_OUTFIT")) % OUTFIT_COUNT; /* tests: what the driver wears */
    if (__argc >= 6 && !strcmp(__argv[1], "--model")) {
        if (__argc >= 7) {
            int id = atoi(__argv[2]);
            if (id >= M_CAR && id <= M_CAR_LAST) garage.paint[id - M_CAR] = (u8)(atoi(__argv[6]) % PAINT_COUNT);
            if (__argc >= 8 && id < CAR_COUNT) garage.livery[id] = (u8)(atoi(__argv[7]) % LIVERY_COUNT);
            view_mesh_vertices(id, mesh_v[id]);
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
        for (int i = 0; i < CAR_COUNT; i++) view_mesh_vertices(M_CAR + i, mesh_v[M_CAR + i]);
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
        if (getenv("CR_PLACE")) sscanf(getenv("CR_PLACE"), "%d %d", &route_place, &route_time); /* tests: "place hour" */
        if (getenv("CR_REPAIR")) { /* tests: "wrenches letters", then a crash if the letters are negative */
            int w = 0, l = 0;
            sscanf(getenv("CR_REPAIR"), "%d %d", &w, &l);
            garage.wrenches = w; game.letters = abs(l);
            if (l < 0) { game.state = ST_DEAD; game.end = END_CRASH; game.state_time = 1.1f; garage_bank(&game); }
            else { for (int i = 0; i < MAX_POWER; i++) game.power[i].type = PW_NONE; game.power[0] = (Power){ PW_LETTER, game.t + 14, 0, 1.1f }; game.popup = 1.2f; game.popup_type = PW_LETTER; }
        }
        const char *cars = getenv("CR_GARAGE"); /* tests: "coins car steps" shows the garage */
        int coins, car, wait;
        if (cars && sscanf(cars, "%d %d %d", &coins, &car, &wait) == 3) {
            garage.coins = coins;
            game.state = ST_TITLE;
            garage_open(&game);
            garage.shown = car % CAR_COUNT;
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
            for (int i = 0; i < run; i++) { game_step(&game, &none); view_build_low(&game, &home); }
        }
        const char *pages = getenv("CR_MENU"); /* tests: "page row sure" over the title or the paused run, see menu.h */
        int page, row, sure;
        if (pages && sscanf(pages, "%d %d %d", &page, &row, &sure) == 3) {
            if (game.state == ST_PLAY) game.state = ST_PAUSE;
            menu = (Menu){ (MenuPage)page, row, sure != 0 };
        }
        load_livery();
        view_build(&game, &rl, getenv("CR_LABEL") ? getenv("CR_LABEL") : "ENTER"); /* tests: START shows the texts of the console */
        view_build_low(&game, &home);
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
    int saved = load_best();
    for (int i = 0; i < CAR_COUNT; i++) view_mesh_vertices(M_CAR + i, mesh_v[M_CAR + i]);
    game_init(&game, GetTickCount(), saved);
    game.car = garage.car; game.letters = garage.letters;
    LARGE_INTEGER freq, last, now;
    QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    double acc = 0;
    Input in = { 0 };
    while (!quit) {
        while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); }
        if (hit[VK_F11]) toggle_fullscreen();
        if (garage_input()) { memset(hit, 0, sizeof hit); in.jump = in.start = false; }
        QueryPerformanceCounter(&now);
        acc += (double)(now.QuadPart - last.QuadPart) / (double)freq.QuadPart;
        last = now;
        if (acc > 0.1) acc = 0.1;
        bool jump = in.jump, start = in.start; /* keep presses that no step has used yet */
        read_input(&in);
        in.jump |= jump; in.start |= start;
        if (!focused && game.state == ST_PLAY) in.start = true;
        if (game.state != ST_PLAY && game.state != ST_PAUSE && game.state != ST_DEAD) garage_daily(&game);
        while (acc >= STEP) {
            game_step(&game, &in);
            daily_step(&game);
            in.jump = in.start = false;
            acc -= STEP;
        }
        if (game.best != saved) save_best(saved = game.best);
        if (game.state == ST_DEAD) { if (garage_bank(&game)) garage_done(GR_SAVE); garage_daily(&game); }
        view_build(&game, &rl, "ENTER");
        view_build_low(&game, &home);
        draw();
        SwapBuffers(dc);
        if (IsIconic(win)) Sleep(30);
    }
    game_record(&game); /* the score and the coins of a run that is left count too */
    if (game.best != saved) save_best(game.best);
    garage_bank(&game); garage_done(GR_SAVE);
    return 0;
}
