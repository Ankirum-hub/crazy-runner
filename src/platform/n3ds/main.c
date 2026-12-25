/* Nintendo 3DS layer: citro3d, stereoscopic top screen, dashboard on the bottom screen.
 * Controls: circle pad or d-pad, A jump, B or down flatten, START or touch pause.
 * L and R change the radio station.
 * SELECT shows frame rate and CPU/GPU load; on the title screen L+R quits. */
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "../../core/view.h"
#include "scene_shbin.h"
#include "sound.h"

#define TRANSFER (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) | \
    GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | \
    GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
#define SAVE_DIR "sdmc:/3ds/CrazyRunner"
#define SAVE_FILE SAVE_DIR "/best.txt"

static int u_mvp, u_fogc, u_fogp;
static struct { Vtx *v; u16 *i; int ni; } gpu_mesh[SRC_COUNT + M_COUNT];
static RenderList rl;
static Game game;

static void use_buffer(const Vtx *v) {
    C3D_BufInfo *b = C3D_GetBufInfo();
    BufInfo_Init(b);
    BufInfo_Add(b, v, sizeof(Vtx), 2, 0x10);
}
static void set_fog(bool on) {
    float k = 1.0f / (rl.fog_far - rl.fog_near);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, u_fogp, -rl.fog_near * k, k, on ? 1.0f : 0.0f, 0);
}
static C3D_Mtx to_mtx(const Mat34 *a) {
    C3D_Mtx m;
    for (int r = 0; r < 3; r++) m.r[r] = FVec4_New(a->m[r][0], a->m[r][1], a->m[r][2], a->m[r][3]);
    m.r[3] = FVec4_New(0, 0, 0, 1);
    return m;
}

static bool upload(void) {
    for (int i = 0; i < M_COUNT; i++) {
        const Mesh *m = view_mesh(i);
        gpu_mesh[i].v = linearAlloc(sizeof(Vtx) * m->nv);
        gpu_mesh[i].i = linearAlloc(sizeof(u16) * m->ni);
        if (!gpu_mesh[i].v || !gpu_mesh[i].i) return false;
        gpu_mesh[i].ni = m->ni;
        view_mesh_vertices(i, gpu_mesh[i].v);
        memcpy(gpu_mesh[i].i, m->i, sizeof(u16) * m->ni);
    }
    return true;
}

static void draw_world(C3D_RenderTarget *t, float iod) {
    C3D_Mtx proj, view = to_mtx(&rl.view), pv, mvp;
    Mtx_PerspStereoTilt(&proj, FOV_Y, C3D_AspectRatioTop, NEAR_Z, FAR_Z, iod, 8.0f, true);
    Mtx_Multiply(&pv, &proj, &view);
    C3D_RenderTargetClear(t, C3D_CLEAR_ALL, (u32)rl.fog.r << 24 | (u32)rl.fog.g << 16 | (u32)rl.fog.b << 8 | 0xFF, 0);
    C3D_FrameDrawOn(t);
    C3D_DepthTest(true, GPU_GEQUAL, GPU_WRITE_ALL);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, u_fogc, rl.fog.r / 255.0f, rl.fog.g / 255.0f, rl.fog.b / 255.0f, 1);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_mvp, &pv);
    C3D_CullFace(GPU_CULL_NONE);
    use_buffer(rl.dyn);
    set_fog(false);
    C3D_DrawArrays(GPU_TRIANGLES, 0, rl.n_sky);
    set_fog(true);
    C3D_DrawArrays(GPU_TRIANGLES, rl.n_sky, rl.n_dyn - rl.n_sky);
    C3D_CullFace(GPU_CULL_BACK_CCW);
    int bound = -1;
    for (int i = 0; i < rl.n_item; i++) {
        const Item *it = &rl.item[i];
        const float *f = rl.view.m[2], *r = rl.view.m[0];
        float x = it->m.m[0][3], y = it->m.m[1][3], z = it->m.m[2][3];
        float depth = f[0] * x + f[1] * y + f[2] * z + f[3], side = r[0] * x + r[1] * y + r[2] * z + r[3];
        if (depth < -9 || fabsf(side) > depth * 0.95f + 24) continue; /* out of sight */
        C3D_Mtx m = to_mtx(&it->m);
        Mtx_Multiply(&mvp, &pv, &m);
        C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_mvp, &mvp);
        if (bound != it->mesh) use_buffer(gpu_mesh[bound = it->mesh].v);
        C3D_DrawElements(GPU_TRIANGLES, gpu_mesh[it->mesh].ni, C3D_UNSIGNED_SHORT, gpu_mesh[it->mesh].i);
    }
}

/* rectangles become triangles once per frame, then both eyes reuse them */
static int rect_vertices(const Rect *r, int n, Vtx *o) {
    Vtx *s = o;
    for (int i = 0; i < n; i++, r++) {
        float x0 = r->x, y0 = r->y, x1 = x0 + r->w, y1 = y0 + r->h;
        Vtx a = { x0, y0, 0.5f, r->r, r->g, r->b, r->a }, b = a, c = a, d = a;
        b.x = x1; c.x = x1; c.y = y1; d.y = y1;
        *o++ = a; *o++ = b; *o++ = c; *o++ = a; *o++ = c; *o++ = d;
    }
    return (int)(o - s);
}
static void draw_panel(const Vtx *v, int n, float w, float h) {
    C3D_Mtx m;
    Mtx_OrthoTilt(&m, 0, w, h, 0, 0, 1, true);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_mvp, &m);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    C3D_CullFace(GPU_CULL_NONE);
    set_fog(false);
    use_buffer(v);
    C3D_DrawArrays(GPU_TRIANGLES, 0, n);
}

static int load_best(void) {
    int v = 0;
    FILE *f = fopen(SAVE_FILE, "r");
    if (f) { if (fscanf(f, "%d", &v) != 1) v = 0; fclose(f); }
    return v;
}
static void save_best(int v) {
    mkdir("sdmc:/3ds", 0777);
    mkdir(SAVE_DIR, 0777);
    FILE *f = fopen(SAVE_FILE, "w");
    if (f) { fprintf(f, "%d\n", v); fclose(f); }
}

#ifdef CR_SELFTEST
/* Test build: the bot drives in 3D, then the three screens and the timings go to the SD card. */
static void dump(const char *path, gfxScreen_t s, gfx3dSide_t side, int w) {
    u8 *fb = gfxGetFramebuffer(s, side, NULL, NULL);
    GSPGPU_InvalidateDataCache(fb, (u32)(240 * w * 3));
    FILE *f = fopen(path, "wb");
    /* row by row through the stack: large writes straight from linear memory arrive scrambled in Azahar */
    u8 row[720];
    for (int x = 0; f && x < w; x++) { memcpy(row, fb + x * 720, 720); fwrite(row, 1, 720, f); }
    if (f) fclose(f);
}
#endif

int main(void) {
    osSetSpeedupEnable(true); /* New 3DS: 804 MHz and L2 cache */
    gfxInitDefault();
    gfxSet3D(true);
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 2);
    C3D_RenderTarget *eye[2], *low;
    for (int i = 0; i < 2; i++) {
        eye[i] = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
        C3D_RenderTargetSetOutput(eye[i], GFX_TOP, i ? GFX_RIGHT : GFX_LEFT, TRANSFER);
    }
    low = C3D_RenderTargetCreate(240, 320, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    C3D_RenderTargetSetOutput(low, GFX_BOTTOM, GFX_LEFT, TRANSFER);

    DVLB_s *dvlb = DVLB_ParseFile((u32 *)scene_shbin, scene_shbin_size);
    shaderProgram_s prog;
    shaderProgramInit(&prog);
    shaderProgramSetVsh(&prog, &dvlb->DVLE[0]);
    C3D_BindProgram(&prog);
    u_mvp = shaderInstanceGetUniformLocation(prog.vertexShader, "mvp");
    u_fogc = shaderInstanceGetUniformLocation(prog.vertexShader, "fogc");
    u_fogp = shaderInstanceGetUniformLocation(prog.vertexShader, "fogp");
    C3D_AttrInfo *attr = C3D_GetAttrInfo();
    AttrInfo_Init(attr);
    AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);
    AttrInfo_AddLoader(attr, 1, GPU_UNSIGNED_BYTE, 4);
    C3D_TexEnv *env = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR, 0, 0);
    C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA, GPU_ONE, GPU_ZERO);

    /* two sets: the GPU reads one while the CPU fills the other */
    Vtx *dyn[2], *top[2], *bottom[2];
    bool ok = upload();
    for (int i = 0; i < 2; i++) {
        dyn[i] = linearAlloc(sizeof(Vtx) * MAX_DYN);
        top[i] = linearAlloc(sizeof(Vtx) * MAX_RECT * 6);
        bottom[i] = linearAlloc(sizeof(Vtx) * MAX_RECT * 6);
        ok = ok && dyn[i] && top[i] && bottom[i];
    }
    int saved = load_best(), flip = 0;
    bool stats = false;
    float fps = 60;
    game_init(&game, (u32)svcGetSystemTick(), saved);
    sound_init(SAVE_DIR);
    u32 frame = C3D_FrameCounter(0);
    u64 tick = svcGetSystemTick();
    while (ok && aptMainLoop()) {
        hidScanInput();
        u32 kd = hidKeysDown(), kh = hidKeysHeld();
        circlePosition c;
        hidCircleRead(&c);
        if (game.state == ST_TITLE && (kh & KEY_L) && (kh & KEY_R)) break;
        if (kd & KEY_SELECT) stats = !stats;
        sound_keys(kd, kh);
        Input in = { 0 };
        in.steer = c.dx > 20 || c.dx < -20 ? c.dx / 140.0f : 0;
        if (kh & KEY_DLEFT) in.steer -= 1;
        if (kh & KEY_DRIGHT) in.steer += 1;
        in.steer = in.steer < -1 ? -1 : in.steer > 1 ? 1 : in.steer;
        in.jump = (kd & (KEY_A | KEY_DUP)) != 0;
        in.duck = (kh & (KEY_B | KEY_DDOWN)) != 0 || c.dy < -110;
        in.start = (kd & (KEY_START | KEY_TOUCH)) != 0;

#ifdef CR_SELFTEST
        static int frames;
        if (frames == 0) game_start(&game, 5, false);
        bot_drive(&game, &in);
        if (++frames > 900 && game.state == ST_PLAY) {
            mkdir("sdmc:/3ds", 0777);
            mkdir(SAVE_DIR, 0777);
            gspWaitForVBlank();
            dump(SAVE_DIR "/left.raw", GFX_TOP, GFX_LEFT, 400);
            dump(SAVE_DIR "/right.raw", GFX_TOP, GFX_RIGHT, 400);
            dump(SAVE_DIR "/bottom.raw", GFX_BOTTOM, GFX_LEFT, 320);
            FILE *f = fopen(SAVE_DIR "/stats.txt", "w");
            if (f) {
                fprintf(f, "fps %.1f cpu %.2f ms gpu %.2f ms t %.1f items %d dyn %d linear free %lu\n", fps, C3D_GetProcessingTime(),
                        C3D_GetDrawingTime(), game.time, rl.n_item, rl.n_dyn, (unsigned long)linearSpaceFree());
                sound_report(f, SAVE_DIR "/sound.raw");
                fclose(f);
            }
            break;
        }
#endif
        /* game speed follows the screen refresh, even if a frame is dropped */
        u32 now = C3D_FrameCounter(0);
        int steps = (int)(now - frame);
        frame = now;
        steps = steps < 1 ? 1 : steps > 4 ? 4 : steps;
        for (int i = 0; i < steps; i++) { game_step(&game, &in); sound_step(&game); in.jump = in.start = false; }
        if (game.best != saved) save_best(saved = game.best);

        flip ^= 1;
        rl.dyn = dyn[flip];
        u64 t = svcGetSystemTick();
        fps += ((float)SYSCLOCK_ARM11 / (float)(t - tick) - fps) * 0.05f;
        tick = t;
        view_debug[0] = 0;
        if (stats) snprintf(view_debug, sizeof view_debug, "FPS %.1f  CPU %.0f%%  GPU %.0f%%  SND %.0f%%", fps,
                            C3D_GetProcessingTime() * 6.0f, C3D_GetDrawingTime() * 6.0f, sound_load() * 100);
        sound_hud(&view_radio, (float)steps * STEP);
        view_build(&game, &rl, "START");
        int nt = rect_vertices(rl.top, rl.n_top, top[flip]), nb = rect_vertices(rl.bottom, rl.n_bottom, bottom[flip]);

        float slider = osGet3DSliderState(), iod = slider * 0.55f;
#ifdef CR_SELFTEST
        slider = 1; iod = 0.55f;
#endif
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        draw_world(eye[0], -iod);
        draw_panel(top[flip], nt, TOP_W, TOP_H);
        if (slider > 0) {
            draw_world(eye[1], iod);
            draw_panel(top[flip], nt, TOP_W, TOP_H);
        }
        C3D_RenderTargetClear(low, C3D_CLEAR_ALL, 0x241C3AFF, 0);
        C3D_FrameDrawOn(low);
        draw_panel(bottom[flip], nb, BOT_W, BOT_H);
        C3D_FrameEnd(0);
    }
    sound_exit();
    shaderProgramFree(&prog);
    DVLB_Free(dvlb);
    C3D_Fini();
    gfxExit();
    return 0;
}
