/* Nintendo 3DS layer: citro3d, stereoscopic top screen, dashboard on the bottom screen.
 * Controls: circle pad or d-pad, A jump, B or down flatten, START or touch pause.
 * L and R change the radio station. The pause is a menu, and left and right choose the paint there: see menu.h.
 * B opens the options from the title screen and goes back to it after a run.
 * On the title screen the bottom screen shows the car: left and right change it, up and down its paint, Y its livery.
 * X opens the garage from the title screen or after a run; see garage_input.
 * SELECT shows frame rate and CPU/GPU load; on the title screen L+R quits. */
#include <3ds.h>
#include <citro3d.h>
#include <tex3ds.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "../../core/view.h"
#include "words.h"
#include "model_shbin.h"
#include "loose_shbin.h"
#include "ink_shbin.h"
#include "atlas_t3x.h"
#define PLACES(X) X(country) X(fuji) X(town) X(hokkaido) X(osaka) X(sea) X(ito) X(kyoto) \
    X(himeji) X(nagoya) X(morioka) X(hakodate) X(aomori) X(shirakawa) X(haruna) X(shikoku) \
    X(fukuoka) X(nagasaki) X(kagoshima) X(okinawa) X(yokohama) X(wangan) X(hamamatsu) /* order of PlaceId */
#include "sky_tokyo_t3x.h"
#include "place_country_t3x.h"
#include "sky_country_t3x.h"
#include "place_fuji_t3x.h"
#include "sky_fuji_t3x.h"
#include "place_town_t3x.h"
#include "sky_town_t3x.h"
#include "place_hokkaido_t3x.h"
#include "sky_hokkaido_t3x.h"
#include "place_osaka_t3x.h"
#include "sky_osaka_t3x.h"
#include "place_sea_t3x.h"
#include "sky_sea_t3x.h"
#include "place_ito_t3x.h"
#include "sky_ito_t3x.h"
#include "place_kyoto_t3x.h"
#include "sky_kyoto_t3x.h"
#include "place_himeji_t3x.h"
#include "sky_himeji_t3x.h"
#include "place_nagoya_t3x.h"
#include "sky_nagoya_t3x.h"
#include "place_morioka_t3x.h"
#include "sky_morioka_t3x.h"
#include "place_hakodate_t3x.h"
#include "sky_hakodate_t3x.h"
#include "place_aomori_t3x.h"
#include "sky_aomori_t3x.h"
#include "place_shirakawa_t3x.h"
#include "sky_shirakawa_t3x.h"
#include "place_haruna_t3x.h"
#include "sky_haruna_t3x.h"
#include "place_shikoku_t3x.h"
#include "sky_shikoku_t3x.h"
#include "place_fukuoka_t3x.h"
#include "sky_fukuoka_t3x.h"
#include "place_nagasaki_t3x.h"
#include "sky_nagasaki_t3x.h"
#include "place_kagoshima_t3x.h"
#include "sky_kagoshima_t3x.h"
#include "place_okinawa_t3x.h"
#include "sky_okinawa_t3x.h"
#include "place_yokohama_t3x.h"
#include "sky_yokohama_t3x.h"
#include "place_wangan_t3x.h"
#include "sky_wangan_t3x.h"
#include "place_hamamatsu_t3x.h"
#include "sky_hamamatsu_t3x.h"
#include "road_t3x.h"
#include "matcap_t3x.h"
#include "cars_t3x.h"
#include "cars2_t3x.h"
#include "ui_t3x.h"
#include "livery_kurumi_t3x.h"
#include "livery_koharu_t3x.h"
#include "livery_shiori_t3x.h"
#include "livery_lune_t3x.h"
#include "livery_momoka_t3x.h"
#include "livery_karusamui_t3x.h"
#include "livery_ramenboro_t3x.h"
#include "sound.h"
#include "../../gen/cards.h"
#include "cards_t3x.h"
#include "intro_fx_t3x.h"
#include "intro_wide_t3x.h"
#include "intro_wide_top_t3x.h"
#include "intro_near_t3x.h"
#include "intro_near_top_t3x.h"
#include "card_school_t3x.h"
#include "card_office_t3x.h"
#include "card_racer_t3x.h"
#include "card_maid_t3x.h"
#include "card_hakama_t3x.h"
#include "card_idol_t3x.h"
#include "card_designer_t3x.h"
#include "card_princess_t3x.h"
#include "card_kimono_t3x.h"
#include "card_rabbit_t3x.h"
#include "card_secret_t3x.h"
#include "card_back_t3x.h"
#include "card_mystery_t3x.h"
#include "front_school_t3x.h"
#include "front_office_t3x.h"
#include "front_racer_t3x.h"
#include "front_maid_t3x.h"
#include "front_hakama_t3x.h"
#include "front_idol_t3x.h"
#include "front_designer_t3x.h"
#include "front_princess_t3x.h"
#include "front_kimono_t3x.h"
#include "front_rabbit_t3x.h"
#include "front_secret_t3x.h"
#include "front_back_t3x.h"
#include "front_mystery_t3x.h"
#include "record_face_t3x.h"

#define TRANSFER (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) | \
    GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | \
    GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
#ifdef CR_DEV /* the version for testing, installed beside the game: never the same files */
#define SAVE_DIR "sdmc:/3ds/CrazyRunnerDev"
#define PHOTO_DIR "sdmc:/DCIM/301CRDEV"
#else
#define SAVE_DIR "sdmc:/3ds/CrazyRunner"
#define PHOTO_DIR "sdmc:/DCIM/300CRAZY"
#endif
#define SAVE_FILE SAVE_DIR "/best.txt"

typedef enum { P_MODEL, P_LOOSE, P_INK, P_COUNT } Program;
static shaderProgram_s program[P_COUNT];
static DVLB_s *program_file[P_COUNT];
static int u_mvp, u_fogrow, u_light, u_nx, u_ny, u_inkp;
#define TEX_WORDS (TEX_COUNT + 3) /* the name of the song, see view_words */
static C3D_Tex tex[TEX_COUNT + 5]; /* more: a new livery, card or name loads while the GPU may still read the old one */
static struct { Vtx *v; u16 *i; int ni, no, tex; } gpu_mesh[M_COUNT];
static RenderList rl, home; /* the top screen; the car on the bottom screen while the title shows */
static const RenderList *scene; /* the one being drawn */
static Game game;

static void use_buffer(const Vtx *v) {
    C3D_BufInfo *b = C3D_GetBufInfo();
    BufInfo_Init(b);
    BufInfo_Add(b, v, sizeof(Vtx), 4, 0x3210);
}
static void uniform(int u, float x, float y, float z, float w) { C3D_FVUnifSet(GPU_VERTEX_SHADER, u, x, y, z, w); }

static bool load_picture(int id, const void *data, size_t size, bool repeat, bool repeat_v) {
    /* video memory is faster; ordinary memory if it is full. The places stay out of it, to leave room for a livery */
    bool place = (id > TEX_PLACE && id != TEX_SKY && id < TEX_COUNT) || id == TEX_CARD || id == TEX_FRONT || id > TEX_COUNT || (id >= TEX_SMALL && id <= TEX_INTRO_NEAR_TOP);
    Tex3DS_Texture t = place ? NULL : Tex3DS_TextureImport(data, size, &tex[id], NULL, true);
    if (!t) t = Tex3DS_TextureImport(data, size, &tex[id], NULL, false);
    if (!t) return false;
    Tex3DS_TextureFree(t);
    C3D_TexSetFilter(&tex[id], GPU_LINEAR, GPU_LINEAR);
    if (tex[id].maxLevel) { C3D_TexSetFilterMipmap(&tex[id], GPU_LINEAR); C3D_TexSetLodBias(&tex[id], -0.6f); }
    C3D_TexSetWrap(&tex[id], repeat ? GPU_REPEAT : GPU_CLAMP_TO_EDGE, repeat_v ? GPU_REPEAT : GPU_CLAMP_TO_EDGE);
    return true;
}

/* Only the chosen livery is in video memory. Call outside a frame; if it cannot load, the car keeps its plain paint. */
static int livery_at = TEX_LIVERY;
static void load_livery(void) {
    const struct { const void *data; size_t size; } P[LIVERY_COUNT] = { { NULL, 0 }, { livery_kurumi_t3x, livery_kurumi_t3x_size },
        { livery_koharu_t3x, livery_koharu_t3x_size }, { livery_shiori_t3x, livery_shiori_t3x_size }, { livery_lune_t3x, livery_lune_t3x_size },
        { livery_momoka_t3x, livery_momoka_t3x_size }, { livery_karusamui_t3x, livery_karusamui_t3x_size },
        { livery_ramenboro_t3x, livery_ramenboro_t3x_size } };
    int want = view_livery(&game);
    static int failed;
    if (!want || want == view_livery_loaded || want == failed) return;
    int next = livery_at == TEX_LIVERY ? TEX_COUNT : TEX_LIVERY;
    if (tex[next].data) { C3D_TexDelete(&tex[next]); memset(&tex[next], 0, sizeof tex[next]); }
    if (load_picture(next, P[want].data, P[want].size, false, false)) { livery_at = next; view_livery_loaded = want; }
    else { memset(&tex[next], 0, sizeof tex[next]); view_livery_loaded = 0; failed = want; }
}

/* The card of the album, in the same way. */
static int card_at = TEX_CARD;
static void load_card(void) {
#define CARD(n) { card_##n##_t3x, card_##n##_t3x_size, front_##n##_t3x, front_##n##_t3x_size },
    const struct { const void *data; size_t size; const void *front; size_t front_size; } P[] = { { NULL, 0, NULL, 0 }, CARD_FILES(CARD) { record_face_t3x, record_face_t3x_size, NULL, 0 } };
#undef CARD
    _Static_assert(sizeof P / sizeof *P == CARD_COUNT + 4, "run tools/paint_cards.py");
    int want = view_card(&game);
    static int failed;
    if (!want || want == view_card_loaded || want == failed) return;
    const int next = card_at == TEX_CARD ? TEX_COUNT + 1 : TEX_CARD, front = next == TEX_CARD ? TEX_FRONT : TEX_COUNT + 2;
    for (int k = next;; k = front) {
        if (tex[k].data) C3D_TexDelete(&tex[k]);
        memset(&tex[k], 0, sizeof tex[k]);
        if (k == front) break;
    }
    if (load_picture(next, P[want].data, P[want].size, false, false) && (!P[want].front || load_picture(front, P[want].front, P[want].front_size, false, false))) { card_at = next; view_card_loaded = want; failed = 0; }
    else { view_card_loaded = 0; failed = want; }
}

/* The name of a song in letters that only the font of the console has. Call outside a frame. */
static int words_at = TEX_WORDS;
static void load_words(void) {
    static char seen[TITLE_MAX];
    if (!strcmp(seen, view_radio.title)) return;
    snprintf(seen, sizeof seen, "%s", view_radio.title);
    view_words = 0;
    if (!seen[0]) return;
    const int next = words_at == TEX_WORDS ? TEX_WORDS + 1 : TEX_WORDS;
    if (!tex[next].data) {
        if (!C3D_TexInit(&tex[next], WORDS_W, WORDS_H, GPU_LA4)) { memset(&tex[next], 0, sizeof tex[next]); return; }
        C3D_TexSetFilter(&tex[next], GPU_LINEAR, GPU_LINEAR);
    }
    if (R_FAILED(fontEnsureMapped())) return;
    view_words = words_paint(fontGetSystemFont(), seen, tex[next].data);
    C3D_TexFlush(&tex[next]);
    words_at = next;
}

/* amount of fog = fogrow . position, with the row of the matrix that gives the distance ahead */
static void set_fog(const C3D_Mtx *m) {
    float k = 1.0f / (scene->fog_far - scene->fog_near);
    if (m) uniform(u_fogrow, m->r[3].x * k, m->r[3].y * k, m->r[3].z * k, (m->r[3].w - scene->fog_near) * k);
    else uniform(u_fogrow, 0, 0, 0, 0);
}
/* What the graphics chip does for a pixel; only what is needed, because each picture read costs time.
 * bodies: picture x colour, x shading picture (rgb doubled, alpha added), fog; loose solid: picture x colour, fog;
 * outlines: one colour, fog; see-through: picture x colour with the vertex alpha */
typedef enum { D_BODY, D_SOLID, D_INK, D_CLEAR, D_LIGHT } Draw;
static void set_mode(Draw d) {
    bool solid = d <= D_INK;
    int n = 0;
    C3D_TexEnv *e;
    C3D_BindProgram(&program[d == D_BODY ? P_MODEL : d == D_INK ? P_INK : P_LOOSE]);
    if (d != D_BODY) uniform(u_light, 1 / 255.0f, 1 / 255.0f, 1 / 255.0f, solid ? 0 : 1 / 255.0f);
    e = C3D_GetTexEnv(n++);
    C3D_TexEnvInit(e);
    if (d == D_INK) {
        C3D_TexEnvColor(e, 0xFF1E0C0Eu); /* INK: 14, 12, 30 */
        C3D_TexEnvSrc(e, C3D_Both, GPU_CONSTANT, 0, 0);
        C3D_TexEnvFunc(e, C3D_Both, GPU_REPLACE);
    } else {
        C3D_TexEnvSrc(e, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR, 0);
        C3D_TexEnvFunc(e, C3D_RGB, GPU_MODULATE);
        C3D_TexEnvFunc(e, C3D_Alpha, solid ? GPU_REPLACE : GPU_MODULATE);
    }
    if (d == D_BODY) {
        e = C3D_GetTexEnv(n++);
        C3D_TexEnvInit(e);
        C3D_TexEnvSrc(e, C3D_RGB, GPU_PREVIOUS, GPU_TEXTURE1, 0);
        C3D_TexEnvFunc(e, C3D_RGB, GPU_MODULATE);
        C3D_TexEnvScale(e, C3D_RGB, GPU_TEVSCALE_2);
        e = C3D_GetTexEnv(n++);
        C3D_TexEnvInit(e);
        C3D_TexEnvSrc(e, C3D_RGB, GPU_PREVIOUS, GPU_TEXTURE1, 0);
        C3D_TexEnvOpRgb(e, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA, 0);
        C3D_TexEnvFunc(e, C3D_RGB, GPU_ADD);
    }
    if (solid) {
        e = C3D_GetTexEnv(n++);
        C3D_TexEnvInit(e);
        C3D_TexEnvColor(e, (u32)scene->fog.b << 16 | (u32)scene->fog.g << 8 | scene->fog.r | 0xFF000000u);
        C3D_TexEnvSrc(e, C3D_RGB, GPU_CONSTANT, GPU_PREVIOUS, GPU_PRIMARY_COLOR);
        C3D_TexEnvOpRgb(e, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA);
        C3D_TexEnvFunc(e, C3D_RGB, GPU_INTERPOLATE);
    }
    while (n < 4) C3D_TexEnvInit(C3D_GetTexEnv(n++));
    C3D_AlphaTest(solid && d != D_INK, GPU_GREATER, 127);
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, solid ? GPU_ONE : GPU_SRC_ALPHA, solid ? GPU_ZERO : d == D_LIGHT ? GPU_ONE : GPU_ONE_MINUS_SRC_ALPHA,
                   GPU_ONE, GPU_ZERO);
}
static C3D_Mtx to_mtx(const Mat34 *a) {
    C3D_Mtx m;
    for (int r = 0; r < 3; r++) m.r[r] = FVec4_New(a->m[r][0], a->m[r][1], a->m[r][2], a->m[r][3]);
    m.r[3] = FVec4_New(0, 0, 0, 1);
    return m;
}

/* view_mesh_vertices, then small changes that save work in model.v.pica */
static void adapt_mesh(int id) {
    const Mesh *m = view_mesh(id);
    Vtx *v = gpu_mesh[id].v;
    view_mesh_vertices(id, v);
    for (int k = 0; k < m->nv; k++) { v[k].a = v[k].nw == 3 ? 0 : 255; v[k].v = (s16)(2048 - v[k].v); }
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
static C3D_RenderTarget *eye[2], *low;
static Vtx *dyn[2], *top[2], *bottom[2]; /* two sets: the GPU reads one while the CPU fills the other */
static void draw_top(const Vtx *panel, int n);
static int rect_vertices(const Rect *r, int n, Vtx *o);
/* The opening while the rest loads: once for each piece, outside a frame. It never waits for the chip: if the last picture is not
 * finished, loading goes on. */
#define LOAD_STEPS ((M_COUNT + 31) / 32 + 7 + (PL_COUNT - 1) * 2)
static void loading(void) {
    static u64 last;
    static int step, flip;
    const u64 now = svcGetSystemTick();
    if (!intro.on) return;
    intro.load = (float)step++ / LOAD_STEPS;
    if (intro.load > 1) intro.load = 1;
    if (last && now - last < SYSCLOCK_ARM11 / 32) return;
    if (!C3D_FrameBegin(C3D_FRAME_NONBLOCK)) return;
    if (last) intro.clock += fminf((float)(now - last) / SYSCLOCK_ARM11, 0.1f); /* a long piece does not make the mist jump */
    last = now;
    flip ^= 1;
    rl.dyn = dyn[flip];
    view_build_loading(&rl);
    draw_top(top[flip], rect_vertices(rl.top, rl.n_top, top[flip]));
    C3D_RenderTargetClear(low, C3D_CLEAR_ALL, 0x000000FF, 0);
    C3D_FrameDrawOn(low);
    C3D_FrameEnd(0);
#if CR_SELFTEST == 12
    static bool seen;
    if (!seen && intro.load > 0.5f) { seen = true; gspWaitForVBlank(); gspWaitForVBlank(); dump(SAVE_DIR "/intro0.raw", GFX_TOP, GFX_LEFT, 400); }
#endif
}
/* What the opening needs comes first. Without room for its pictures the game does without it. */
static void forget(int id) { if (tex[id].data) C3D_TexDelete(&tex[id]); memset(&tex[id], 0, sizeof tex[id]); }
static bool open_intro(void) {
    bool ok = load_picture(TEX_UI, ui_t3x, ui_t3x_size, false, false) && load_picture(TEX_MATCAP, matcap_t3x, matcap_t3x_size, false, false);
    if (!ok) return false;
    /* Both units stay in use for good. Never call C3D_TexBind(1, NULL) to save a read: it looks inside the texture first,
     * which stops the real console at once; the emulator only logs it. */
    C3D_TexBind(0, &tex[TEX_UI]);
    C3D_TexBind(1, &tex[TEX_MATCAP]);
    intro.on = intro.wide = load_picture(TEX_INTRO, intro_fx_t3x, intro_fx_t3x_size, true, false) &&
        load_picture(TEX_INTRO_WIDE, intro_wide_t3x, intro_wide_t3x_size, false, false) &&
        load_picture(TEX_INTRO_WIDE_TOP, intro_wide_top_t3x, intro_wide_top_t3x_size, false, false);
    loading();
    if (intro.on && !(load_picture(TEX_INTRO_NEAR, intro_near_t3x, intro_near_t3x_size, false, false) &&
                      load_picture(TEX_INTRO_NEAR_TOP, intro_near_top_t3x, intro_near_top_t3x_size, false, false))) intro.on = false;
    return true;
}
static void intro_forget_wide(void) { /* a few pictures after its last use; call outside a frame */
    static int after;
    if (!intro.wide || intro.t < INTRO_LOGO || ++after < 5) return;
    intro.wide = false;
    forget(TEX_INTRO_WIDE); forget(TEX_INTRO_WIDE_TOP);
}
static bool upload(void) {
    for (int i = 0; i < M_COUNT; i++) {
        if (i % 32 == 0) loading();
        const Mesh *m = view_mesh(i);
        if (i >= M_FAR && m == view_mesh(i - M_FAR)) { gpu_mesh[i] = gpu_mesh[i - M_FAR]; continue; }
        gpu_mesh[i].v = linearAlloc(sizeof(Vtx) * m->nv);
        gpu_mesh[i].i = linearAlloc(sizeof(u16) * (m->ni + m->no));
        if (!gpu_mesh[i].v || !gpu_mesh[i].i) return false;
        gpu_mesh[i].ni = m->ni; gpu_mesh[i].no = m->no; gpu_mesh[i].tex = view_page(m);
        adapt_mesh(i);
        memcpy(gpu_mesh[i].i, m->i, sizeof(u16) * (m->ni + m->no));
    }
    int place = 0;
    bool ok = true;
#define FIRST(id, n, repeat, repeat_v) loading(); ok = ok && load_picture(id, n##_t3x, n##_t3x_size, repeat, repeat_v);
    FIRST(TEX_ATLAS, atlas, false, false) FIRST(TEX_SKY, sky_tokyo, true, false) FIRST(TEX_ROAD, road, true, true)
    FIRST(TEX_CARS, cars, false, false) FIRST(TEX_CARS2, cars2, false, false) FIRST(TEX_SMALL, cards, false, false)
#undef FIRST
#define LOAD(n) place++; loading(); ok = ok && load_picture(TEX_PLACE + place, place_##n##_t3x, place_##n##_t3x_size, false, false); \
                 loading(); ok = ok && load_picture(TEX_SKY + place, sky_##n##_t3x, sky_##n##_t3x_size, true, false);
    PLACES(LOAD) /* all at the start, so that nothing stops the game on the road */
#undef LOAD
    loading();
    return ok;
}

static void draw_card(void) { /* the album, see CARD_ORDER in view.h */
    set_fog(NULL);
    for (int k = 0; k < CARD_LAYERS; k++) {
        const int l = CARD_ORDER[k];
        if (!scene->n[l]) continue;
        const bool solid = l <= L_WORLD;
        set_mode(solid ? D_SOLID : l == L_BEAM || l == L_GLOW ? D_LIGHT : D_CLEAR);
        C3D_DepthTest(true, GPU_GEQUAL, l == L_SKY ? GPU_WRITE_DEPTH : solid ? GPU_WRITE_ALL : GPU_WRITE_COLOR);
        C3D_TexBind(0, &tex[l == L_PLACE ? card_at : l == L_SMOKE ? card_at == TEX_CARD ? TEX_FRONT : TEX_COUNT + 2 : TEX_ATLAS]);
        C3D_DrawArrays(GPU_TRIANGLES, LAYER_AT[l], scene->n[l]);
    }
}
static void draw_layer(int l, const C3D_Mtx *pv) {
    if (!scene->n[l]) return;
    bool solid = l <= L_WORLD;
    set_mode(solid ? D_SOLID : l == L_BEAM || l == L_GLOW ? D_LIGHT : D_CLEAR);
    set_fog(l >= L_ROAD && l <= L_WORLD ? pv : NULL);
    C3D_DepthTest(true, GPU_GEQUAL, solid ? GPU_WRITE_ALL : GPU_WRITE_COLOR);
    C3D_TexBind(0, &tex[l == L_SKY ? TEX_SKY + scene->place : l == L_ROAD ? TEX_ROAD : l == L_PLACE ? TEX_PLACE + scene->place : TEX_ATLAS]);
    C3D_DrawArrays(GPU_TRIANGLES, LAYER_AT[l], scene->n[l]);
}
static void draw_shots(const C3D_Mtx *proj) { /* see intro_view.h */
    if (!scene->n_shot) return;
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_mvp, proj);
    set_fog(NULL);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    for (int i = 0; i < scene->n_shot; i++) {
        const struct Shot *s = &scene->shot[i];
        set_mode(s->add ? D_LIGHT : D_CLEAR);
        C3D_TexBind(0, &tex[s->tex]);
        C3D_DrawArrays(GPU_TRIANGLES, s->from, s->n);
    }
}
static C3D_Mtx item_mvp[MAX_ITEM];
static void set_matrix(const C3D_Mtx *m) {
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_mvp, m);
    set_fog(m);
}
/* all bodies, then all outlines: changing what the chip does costs time too */
static void draw_items(const C3D_Mtx *pv) {
    const float N = 0.47f / 4 / 127, V = 0.47f / 127;
    int bound = -1, picture = -1;
    C3D_DepthTest(true, GPU_GEQUAL, GPU_WRITE_ALL);
    C3D_CullFace(GPU_CULL_BACK_CCW);
    set_mode(D_BODY);
    for (int i = 0; i < scene->n_item; i++) {
        const Item *it = &scene->item[i];
        C3D_Mtx m = to_mtx(&it->m);
        Mtx_Multiply(&item_mvp[i], pv, &m);
        set_matrix(&item_mvp[i]);
        uniform(u_nx, it->nx[0] * N, it->nx[1] * N, it->nx[2] * N, 0.25f);
        uniform(u_ny, it->ny[0] * V, it->ny[1] * V, it->ny[2] * V, 0);
        uniform(u_light, it->light[0] - 1, it->light[1] - 1, it->light[2] - 1, 0);
        if (bound != it->mesh) use_buffer(gpu_mesh[bound = it->mesh].v);
        int now = bound >= M_ART && bound <= M_ART_LAST ? livery_at : gpu_mesh[bound].tex;
        if (picture != now) C3D_TexBind(0, &tex[picture = now]);
        C3D_DrawElements(GPU_TRIANGLES, gpu_mesh[bound].ni, C3D_UNSIGNED_SHORT, gpu_mesh[bound].i);
    }
    set_mode(D_INK);
    for (int i = 0; i < scene->n_item; i++) {
        const Item *it = &scene->item[i];
        if (it->outline <= 0 || !gpu_mesh[it->mesh].no) continue; /* never ask the GPU to draw nothing */
        set_matrix(&item_mvp[i]);
        uniform(u_inkp, it->outline / (127 * 62), 0, 0, 0);
        if (bound != it->mesh) use_buffer(gpu_mesh[bound = it->mesh].v);
        C3D_DrawElements(GPU_TRIANGLES, gpu_mesh[bound].no, C3D_UNSIGNED_SHORT, gpu_mesh[bound].i + gpu_mesh[bound].ni);
    }
    C3D_CullFace(GPU_CULL_NONE);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_mvp, pv);
}
static void draw_world(const RenderList *what, C3D_RenderTarget *t, float aspect, float iod) {
    scene = what;
    C3D_Mtx proj, view = to_mtx(&scene->view), pv;
    Mtx_PerspStereoTilt(&proj, FOV_Y, aspect, NEAR_Z, FAR_Z, iod * scene->deep * scene->focus / FOCUS, scene->focus, true); /* so the far end keeps the same depth */
    Mtx_Multiply(&pv, &proj, &view);
    C3D_RenderTargetClear(t, C3D_CLEAR_ALL, (u32)scene->clear.r << 24 | (u32)scene->clear.g << 16 | (u32)scene->clear.b << 8 | 0xFF, 0);
    C3D_FrameDrawOn(t);
    /* both screens are mounted on their side: the rows from the foot up are the x of the chip. FrameDrawOn ends a scissor. */
    if (scene->hidden) C3D_SetScissor(GPU_SCISSOR_NORMAL, (u32)scene->hidden, 0, t->frameBuf.width, t->frameBuf.height);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_mvp, &pv);
    C3D_CullFace(GPU_CULL_NONE);
    use_buffer(scene->dyn);
    if (scene->card) { draw_card(); return; }
    if (scene->painted) { draw_shots(&proj); return; }
    /* solid things from front to back, so that hidden pixels are not written; see-through things after them */
    draw_items(&pv);
    use_buffer(scene->dyn);
    draw_layer(L_WORLD, &pv);
    draw_layer(L_PLACE, &pv);
    draw_layer(L_ROAD, &pv);
    draw_layer(L_SKY, &pv);
    draw_layer(L_SHADOW, &pv);
    draw_layer(L_BEAM, &pv);
    draw_layer(L_SMOKE, &pv);
    draw_layer(L_GLOW, &pv);
    draw_shots(&proj);
    if (scene->hidden) C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, 0, 0);
}

/* rectangles become triangles once per frame, then both eyes reuse them */
static int rect_vertices(const Rect *r, int n, Vtx *o) {
    Vtx *s = o;
    for (int i = 0; i < n; i++, r++) {
        float x0 = r->x, y0 = r->y, x1 = x0 + r->w, y1 = y0 + r->h;
        Vtx a = { x0, y0, 0.5f, 0, 0, 0, 0, r->r, r->g, r->b, r->a, r->u0, r->v0 }, b = a, c = a, d = a;
        b.x = x1; c.x = x1; c.y = y1; d.y = y1;
        b.u = c.u = r->u1; c.v = d.v = r->v1;
        *o++ = a; *o++ = b; *o++ = c; *o++ = a; *o++ = c; *o++ = d;
    }
    return (int)(o - s);
}
static void draw_panel(const Vtx *v, int n, float w, float h, int picture) {
    if (!n) return;
    C3D_Mtx m;
    Mtx_OrthoTilt(&m, 0, w, h, 0, 0, 1, true);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_mvp, &m);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    C3D_CullFace(GPU_CULL_NONE);
    set_mode(D_CLEAR);
    set_fog(NULL);
    C3D_TexBind(0, &tex[picture]);
    use_buffer(v);
    C3D_DrawArrays(GPU_TRIANGLES, 0, n);
}

/* the top screen, for one eye or for both */
static void draw_top(const Vtx *panel, int n) {
    float slider = osGet3DSliderState();
#ifdef CR_SELFTEST
    slider = 1;
#endif
    const float iod = slider * 0.55f;
    draw_world(&rl, eye[0], C3D_AspectRatioTop, -iod);
    const int words = rl.words_top.a ? 6 : 0; /* after the panel, see where nt is counted */
    draw_panel(panel, n, TOP_W, TOP_H, TEX_UI);
    draw_panel(panel + n, words, TOP_W, TOP_H, words_at);
    if (slider <= 0) return;
    draw_world(&rl, eye[1], C3D_AspectRatioTop, iod);
    draw_panel(panel, n, TOP_W, TOP_H, TEX_UI);
    draw_panel(panel + n, words, TOP_W, TOP_H, words_at);
}

static int load_best(void) {
    int v = 0, paint = 0;
#ifdef CR_DEV
    for (int i = 0; i < 10; i++) { hidScanInput(); if (hidKeysHeld() & KEY_Y) { garage_forget(SAVE_DIR); break; } gspWaitForVBlank(); } /* Y held while it starts: everything from the beginning */
#endif
    FILE *f = fopen(SAVE_FILE, "r");
    if (f) { 
        int n = fscanf(f, "%d %d", &v, &paint); /* the paint: from versions without a garage */
        if (n < 1) v = 0;
        if (n < 2) paint = 0;
        fclose(f);
    }
    garage_load(SAVE_DIR, paint);
    garage_has_pictures = true;
    return v;
}
static void save_best(int v) {
    mkdir("sdmc:/3ds", 0777);
    mkdir(SAVE_DIR, 0777);
    FILE *f = fopen(SAVE_FILE, "w");
    if (f) { fprintf(f, "%d %d\n", v, garage.paint[0]); fclose(f); }
}

/* The card looked at, as files for the player: a picture for a telephone or a computer, and one in 3D with a name and a folder
 * that cameras may look for. The folder is our own, so that no photo of the player can be written over. */
static bool copy_file(const char *from, const char *to) {
    static u8 part[16384];
    FILE *a = fopen(from, "rb"), *b = a ? fopen(to, "wb") : NULL;
    bool ok = a && b;
    for (size_t n; ok && (n = fread(part, 1, sizeof part, a)) > 0;) ok = fwrite(part, 1, n, b) == n;
    if (a) { ok = ok && !ferror(a); fclose(a); }
    if (b) { ok = fclose(b) == 0 && ok; if (!ok) remove(to); } /* the SD card is full */
    return ok;
}
static void save_card(void) {
#define CARD(n) #n,
    static const char *const NAME[] = { CARD_FILES(CARD) };
#undef CARD
    char from[64], to[96];
    const int i = garage.card;
    mkdir("sdmc:/3ds", 0777); mkdir(SAVE_DIR, 0777); mkdir(SAVE_DIR "/cards", 0777);
    snprintf(from, sizeof from, "romfs:/cards/%s.jpg", NAME[i]);
    snprintf(to, sizeof to, SAVE_DIR "/cards/hinata-%02d-%s.jpg", i + 1, NAME[i]);
    int done = copy_file(from, to);
    mkdir("sdmc:/DCIM", 0777); mkdir(PHOTO_DIR, 0777);
    snprintf(from, sizeof from, "romfs:/cards/%s.mpo", NAME[i]);
    snprintf(to, sizeof to, PHOTO_DIR "/HINA%04d.MPO", i + 1);
    if (done && copy_file(from, to)) done = 2;
    garage_card_saved(&game, done);
}

/* what the garage asks for: a new coat of paint, a save */
static void garage_done(int todo) {
    if (todo & GR_REPAINT) adapt_mesh(M_CAR + (game.state == ST_GARAGE ? garage.shown : garage.car));
    if (todo & GR_SAVE) garage_save(SAVE_DIR);
    if (todo & GR_CARD) save_card();
}
/* Buttons of the garage, and the one that opens it. True if the press was for the garage and not for the game. */
static bool garage_input(u32 kd) {
    touchPosition t = { 0 };
    if (kd & KEY_TOUCH) hidTouchRead(&t);
    bool used;
    int m = kd & KEY_UP ? MA_UP : kd & KEY_DOWN ? MA_DOWN : kd & KEY_LEFT ? MA_LEFT : kd & KEY_RIGHT ? MA_RIGHT : kd & KEY_A ? MA_OK :
            kd & KEY_B ? MA_BACK : kd & KEY_START ? MA_START : kd & KEY_TOUCH ? menu_touch(&game, t.px, t.py) : MA_NONE;
    garage_done(menu_act(&game, m, &used)); /* the pause, the options, back to the title screen */
    if (used) return true;
    if (game.state == ST_TITLE) { /* START and A are for the game */
        int a = kd & KEY_LEFT ? GA_LEFT : kd & KEY_RIGHT ? GA_RIGHT : kd & KEY_UP ? GA_PAINT_PREV : kd & KEY_DOWN ? GA_PAINT_NEXT :
                kd & KEY_Y ? GA_LIVERY : kd & KEY_X ? GA_OPEN : kd & KEY_TOUCH ? garage_touch_title(t.px, t.py) : GA_NONE;
        garage_done(garage_act(&game, a));
        return a != GA_NONE || (kd & KEY_TOUCH);
    }
    if (game.state == ST_DEAD && ((kd & KEY_Y) || ((kd & KEY_TOUCH) && garage_touch_repair(&game, t.px, t.py)))) {
        if (garage_repair(&game)) garage_done(GR_SAVE);
        return true;
    }
    if (game.state != ST_GARAGE) {
        if (!(kd & KEY_X) && !((kd & KEY_TOUCH) && garage_touch_open(&game, t.px, t.py))) return false;
        if (!garage_open(&game)) return false;
        garage_done(GR_SAVE);
        return true;
    }
    int a = kd & KEY_LEFT ? GA_LEFT : kd & KEY_RIGHT ? GA_RIGHT : kd & KEY_UP ? GA_PAINT_PREV : kd & KEY_DOWN ? GA_PAINT_NEXT :
            kd & KEY_A ? GA_OK : kd & KEY_B ? GA_BACK : kd & KEY_X ? GA_SWAP : kd & KEY_START ? GA_DRIVE : kd & KEY_Y ? garage.album ? GA_SAVE_CARD : garage.wardrobe ? GA_ALBUM : GA_LIVERY : kd & KEY_SELECT ? GA_COMPARE : kd & KEY_TOUCH ? garage_touch(t.px, t.py) : GA_NONE;
    garage_done(garage_act(&game, a));
    return true;
}

/* Start-up log on the SD card. If the last start never reached "running", its steps are shown before trying again,
 * because an emulator does not show every problem of the real console. */
#define BOOT_FILE SAVE_DIR "/boot.txt"
static void boot_step(const char *what) {
    FILE *f = fopen(BOOT_FILE, "a");
    if (f) { fprintf(f, "%s\n", what); fclose(f); }
}
static void boot_begin(void) {
    char text[400] = "";
    mkdir("sdmc:/3ds", 0777);
    mkdir(SAVE_DIR, 0777);
    FILE *f = fopen(BOOT_FILE, "r");
    if (f) { text[fread(text, 1, sizeof text - 1, f)] = 0; fclose(f); }
    if (text[0] && !strstr(text, "running")) {
        gfxInitDefault();
        consoleInit(GFX_TOP, NULL);
        printf("\n CRAZY RUNNER\n\n The last start did not finish.\n Please take a photo of this screen.\n\n%s\n Press A to start again.\n", text);
        while (aptMainLoop()) {
            hidScanInput();
            if (hidKeysDown() & KEY_A) break;
#ifdef CR_SELFTEST
            static int wait;
            if (++wait > 240) break;
#endif
            gfxFlushBuffers();
            gfxSwapBuffers();
            gspWaitForVBlank();
        }
        gfxExit();
    }
    f = fopen(BOOT_FILE, "w");
    if (f) { fputs("start " __DATE__ " " __TIME__ "\n", f); fclose(f); }
}


/* Memory for what the GPU reads. libctru gives 32 MB at most, too little for the pictures of 24 places, and leaves the rest
 * of the 124 MB of a New 3DS unused. Runs before main, in place of the function of libctru (--wrap in the Makefile). */
extern u32 __ctru_linear_heap_size;
void __real___system_allocateHeaps(void);
void __wrap___system_allocateHeaps(void);
void __wrap___system_allocateHeaps(void) {
    u32 left = osGetMemRegionFree(MEMREGION_APPLICATION);
    __ctru_linear_heap_size = left > (88u << 20) ? 64u << 20 : left > (56u << 20) ? 48u << 20 : 0; /* 0: as libctru wants */
    __real___system_allocateHeaps();
}

int main(void) {
    osSetSpeedupEnable(true); /* New 3DS: 804 MHz and L2 cache */
    boot_begin();
    gfxInitDefault();
    gfxSet3D(true);
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 2);
    for (int i = 0; i < 2; i++) {
        eye[i] = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
        C3D_RenderTargetSetOutput(eye[i], GFX_TOP, i ? GFX_RIGHT : GFX_LEFT, TRANSFER);
    }
    low = C3D_RenderTargetCreate(240, 320, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    C3D_RenderTargetSetOutput(low, GFX_BOTTOM, GFX_LEFT, TRANSFER);

    const struct { const void *data; u32 size; } CODE[P_COUNT] = { { model_shbin, model_shbin_size }, { loose_shbin, loose_shbin_size }, { ink_shbin, ink_shbin_size } };
    bool same = true;
    for (int i = 0; i < P_COUNT; i++) {
        static const char *const NAME[6] = { "mvp", "fogrow", "light", "nx", "ny", "inkp" };
        int *const at[6] = { &u_mvp, &u_fogrow, &u_light, &u_nx, &u_ny, &u_inkp };
        program_file[i] = DVLB_ParseFile((u32 *)CODE[i].data, CODE[i].size);
        shaderProgramInit(&program[i]);
        shaderProgramSetVsh(&program[i], &program_file[i]->DVLE[0]);
        for (int k = 0; k < 6; k++) {
            int u = shaderInstanceGetUniformLocation(program[i].vertexShader, NAME[k]);
            if (!i) *at[k] = u;
            else if (u != *at[k]) same = false; /* one set of numbers must fit all three */
        }
    }
    C3D_BindProgram(&program[P_LOOSE]);
    C3D_AttrInfo *attr = C3D_GetAttrInfo();
    AttrInfo_Init(attr);
    AttrInfo_AddLoader(attr, 0, GPU_FLOAT, 3);
    AttrInfo_AddLoader(attr, 1, GPU_BYTE, 4);
    AttrInfo_AddLoader(attr, 2, GPU_UNSIGNED_BYTE, 4);
    AttrInfo_AddLoader(attr, 3, GPU_SHORT, 2);

    int saved = load_best(), flip = 0; /* before upload(): the paints are needed there */
    bool ok = same;
    for (int i = 0; i < 2; i++) {
        dyn[i] = linearAlloc(sizeof(Vtx) * MAX_DYN);
        top[i] = linearAlloc(sizeof(Vtx) * (MAX_RECT + 1) * 6);
        bottom[i] = linearAlloc(sizeof(Vtx) * (MAX_RECT + CARD_COUNT + 1) * 6);
        ok = ok && dyn[i] && top[i] && bottom[i];
    }
    home.dyn = linearAlloc(sizeof(Vtx) * MAX_DYN);
    ok = ok && home.dyn;
    boot_step("screens");
    const u64 began = svcGetSystemTick();
    ok = ok && open_intro();
    boot_step(intro.on ? "opening" : "no opening");
    ok = ok && upload();
    boot_step(ok ? "models and textures" : same ? "FAILED: models and textures" : "FAILED: shaders");
    bool stats = false;
    float fps = 60, gpu = 0;
    game_init(&game, (u32)svcGetSystemTick(), saved);
    game.car = garage.car; game.letters = garage.letters;
    sound_init(SAVE_DIR);
    const int took = (int)((svcGetSystemTick() - began) / (SYSCLOCK_ARM11 / 1000));
    char room[160]; /* what is left, to know how much more the game can hold */
    snprintf(room, sizeof room, "%s, %d ms, free: %lu of %lu KB for pictures and models, %lu KB of video memory", ok ? "sound" : "FAILED: memory", took,
             (unsigned long)linearSpaceFree() / 1024, (unsigned long)__ctru_linear_heap_size / 1024, (unsigned long)vramSpaceFree() / 1024);
    boot_step(room);
    int sent = 0;
    float intro_dt = 0; /* seconds since the last picture */
    intro.load = 1;
#ifdef CR_SELFTEST
    float cmd = 0;
#endif
    u32 frame = C3D_FrameCounter(0);
    u64 tick = svcGetSystemTick();
    while (ok && aptMainLoop()) {
        hidScanInput();
        u32 kd = hidKeysDown(), kh = hidKeysHeld();
        circlePosition c;
        hidCircleRead(&c);
        if (game.state == ST_TITLE && (kh & KEY_L) && (kh & KEY_R)) break;
        if ((kd & KEY_SELECT) && game.state != ST_GARAGE) stats = !stats; /* there it opens the comparison */
        sound_keys(kd, kh);
        if (intro_step(&game, intro_dt, kd & ~(u32)(KEY_L | KEY_R | KEY_SELECT) ? IN_BUTTON : kd || kh ? IN_RADIO : IN_NONE)) kd = kh = 0;
        static bool greeted; /* the radio says what it plays when the title appears */
        if (!greeted && (!intro.on || intro.t >= INTRO_END)) { greeted = true; sound_show(); }
        intro_dt = 0;
        if (garage_input(kd)) kd = kh = 0;
        Input in = { 0 };
        in.steer = c.dx > 20 || c.dx < -20 ? c.dx / 140.0f : 0;
        if (kh & KEY_DLEFT) in.steer -= 1;
        if (kh & KEY_DRIGHT) in.steer += 1;
        in.steer = in.steer < -1 ? -1 : in.steer > 1 ? 1 : in.steer;
        in.jump = (kd & (KEY_A | KEY_DUP)) != 0;
        in.duck = (kh & (KEY_B | KEY_DDOWN)) != 0 || c.dy < -110;
#ifdef CR_TURBO_KEY
        in.turbo = (kd & KEY_Y) != 0;
#endif
        in.start = (kd & (game.state == ST_DEAD && game.can_repair ? KEY_START : KEY_START | KEY_TOUCH)) != 0; /* a touch beside REPAIR does nothing */

#ifdef CR_SELFTEST
        static int frames;
#if CR_SELFTEST == 3 /* the wardrobe */
        if (frames == 0) { garage.coins = 1234; garage_open(&game); garage_act(&game, GA_SWAP); garage_act(&game, GA_RIGHT); garage_act(&game, GA_OK); }
        if (++frames > 200) {
#elif CR_SELFTEST == 10 /* the album: a card in large, then the page */
        if (frames == 0) { garage.clothes |= 0x3F; garage_open(&game); garage_act(&game, GA_SWAP); garage_act(&game, GA_ALBUM); }
        if (frames == 420) { garage.reveal = 2; garage.turned = false; garage.album = true; garage.card = CARD_SECRET; garage.clothes = (1u << OUTFIT_COUNT) - 1; garage.card_at = game.state_time; } /* the show of a card just won */
        if (frames == 620) { dump(SAVE_DIR "/reveal.raw", GFX_TOP, GFX_LEFT, 400); garage_act(&game, GA_OK); }
        if (frames >= 20 && frames < 140 && frames % 10 == 0) garage_act(&game, GA_RIGHT); /* every card is loaded once */
        if (frames == 150) { garage_act(&game, GA_CARD + OUT_IDOL); garage_act(&game, GA_OK); }
        if (frames == 310) garage_done(garage_act(&game, GA_SAVE_CARD));
        if (frames == 300) { dump(SAVE_DIR "/big.raw", GFX_TOP, GFX_LEFT, 400); garage_act(&game, GA_BACK); }
        if (++frames > 660) {
#elif CR_SELFTEST == 11 /* the best score is beaten: her face, then a new run at once */
        if (frames == 0) { garage.coins = 4210; game_start(&game, 5, false); game.mark = game.best = 1000; }
        if (frames < 150) bot_drive(&game, &in);
        if (frames == 150) { game.points += 41250; game.score += 41250; game.ob[0] = (Obstacle){ OB_TRUCK, 0, 0, game.t + 9, game.x, 0, 0, 0, 0 }; game.safe = game.invuln = 0; }
        if (frames > 150) in = (Input){ 0 };
        if (frames == 330) { dump(SAVE_DIR "/record.raw", GFX_TOP, GFX_LEFT, 400); in.start = true; }
        if (++frames > 360) {
#elif CR_SELFTEST == 6 /* the wrenches */
        if (frames == 0) { garage.coins = 9876; garage.letters = 3; garage.total = 48210; game.word_done = false; garage_open(&game); garage_act(&game, GA_SWAP); garage_act(&game, GA_SWAP); for (int i = 0; i < 3; i++) garage_act(&game, GA_OK); }
        if (++frames > 200) {
#elif CR_SELFTEST == 8 /* the menus: options over the title, then the pause */
        if (frames == 0) { garage.volume[VOL_VOICE] = 3; bool used; menu_act(&game, MA_BACK, &used); }
        if (frames == 200) { dump(SAVE_DIR "/options.raw", GFX_BOTTOM, GFX_LEFT, 320); menu = (Menu){ 0 }; game_start(&game, 5, false); }
        if (frames == 292) { dump(SAVE_DIR "/start.raw", GFX_TOP, GFX_LEFT, 400); dump(SAVE_DIR "/dash.raw", GFX_BOTTOM, GFX_LEFT, 320); }
        if (frames == 330) menu.row = PR_OPTIONS;
        if (frames == 300) { in.start = true; } else if (frames > 200) bot_drive(&game, &in);
        if (frames > 300) in.start = in.jump = false;
        if (++frames > 400) {
#elif CR_SELFTEST == 5 /* the title screen, with a car and its livery on the bottom screen */
        if (frames == 0) { game.best = 12345; garage.owned |= 1u << CAR_COACH; garage_act(&game, GA_LEFT); garage.livery[game.car] = 1; garage_done(GR_REPAINT); }
        bot_drive(&game, &in);
        in.start = in.jump = false;
        if (++frames > 300) {
#elif CR_SELFTEST == 9 /* a crash with coins and no wrench: asks, then buys one and goes on */
        if (frames == 0) { garage.coins = 4210; garage.wrenches = 0; game_start(&game, 5, false); }
        if (frames < 150) bot_drive(&game, &in);
        if (frames == 150) { game.ob[0] = (Obstacle){ OB_TRUCK, 0, 0, game.t + 9, game.x, 0, 0, 0, 0 }; game.safe = game.invuln = 0; }
        if (frames > 150 && frames < 330) in = (Input){ 0 };
        if (frames == 300) { dump(SAVE_DIR "/buy.raw", GFX_BOTTOM, GFX_LEFT, 320); dump(SAVE_DIR "/buytop.raw", GFX_TOP, GFX_LEFT, 400); garage_repair(&game); }
        if (++frames > 330) {
#elif CR_SELFTEST == 7 /* every car: 20 pictures on the turntable, then 20 on the road, one saved in each */
        int turn = frames / 20, car = turn % CAR_COUNT;
        if (frames == 0) garage_open(&game);
        if (turn >= CAR_COUNT && frames % 20 == 0) { game_start(&game, 5, false); game.car = car; garage.shown = car; garage.livery[car] = (u8)(car % LIVERY_COUNT); garage_done(GR_REPAINT); }
        else if (frames % 20 == 0) { garage.shown = car; garage.livery[car] = 0; garage_done(GR_REPAINT); }
        if (frames % 20 == 18) {
            char name[64];
            snprintf(name, sizeof name, SAVE_DIR "/car%d.raw", turn);
            mkdir("sdmc:/3ds", 0777); mkdir(SAVE_DIR, 0777);
            dump(name, GFX_TOP, GFX_LEFT, 400);
        }
        if (turn >= CAR_COUNT) bot_drive(&game, &in);
        if (++frames >= CAR_COUNT * 40) {
#elif CR_SELFTEST == 12 /* the opening, the title, the road when nobody is there; intro0 comes from loading() */
        if (frames == 110) dump(SAVE_DIR "/intro1.raw", GFX_TOP, GFX_LEFT, 400);
        if (frames == 400) { dump(SAVE_DIR "/intro2.raw", GFX_TOP, GFX_LEFT, 400); dump(SAVE_DIR "/intro2r.raw", GFX_TOP, GFX_RIGHT, 400); dump(SAVE_DIR "/intro2b.raw", GFX_BOTTOM, GFX_LEFT, 320); }
        if (++frames > 1300) {
#elif CR_SELFTEST == 2 /* the garage instead of the road */
        if (frames == 0) { garage.coins = 1234; garage_open(&game); garage_act(&game, GA_RIGHT); garage_act(&game, GA_RIGHT); garage_act(&game, GA_LIVERY); garage_act(&game, GA_OK); garage.livery[CAR_P520] = LIVERY_COUNT - 1; garage_done(GR_REPAINT); }
        if (frames == 200) sound_keys(KEY_R, 0);
        if (frames == 250) { garage.shown = CAR_DORITO; garage_act(&game, GA_RIGHT); garage_done(GR_REPAINT); } /* so that Hinata is saying a name when the picture is taken */
        if (++frames > 300) {
#else
#if CR_SELFTEST == 4 /* every place in turn, one picture of each */
        static const u8 HOURS[PL_COUNT] = { TM_NIGHT, TM_STORM, TM_DUSK, TM_NIGHT, TM_STORM, TM_NIGHT, TM_DAWN, TM_DUSK, TM_NIGHT,
            TM_NIGHT, TM_NIGHT, TM_DAWN, TM_NIGHT, /* peaks */ TM_NIGHT, TM_NIGHT, TM_NIGHT,
            /* south */ TM_DAWN, TM_NIGHT, TM_NIGHT, TM_DUSK, TM_DAWN, /* bay */ TM_NIGHT, TM_NIGHT, TM_DUSK };
        route_place = frames / 95 % PL_COUNT; route_time = HOURS[route_place];
        if (frames % 95 == 93) {
            char name[64];
            snprintf(name, sizeof name, SAVE_DIR "/place%d.raw", route_place);
            mkdir("sdmc:/3ds", 0777); mkdir(SAVE_DIR, 0777);
            dump(name, GFX_TOP, GFX_LEFT, 400);
        }
#endif
        if (frames == 0) game_start(&game, 5, false);
        if (frames % 28 == 14) { garage.livery[game.car] = (u8)(garage.livery[game.car] % (LIVERY_COUNT - 1) + 1); garage_done(GR_REPAINT); }
        if (frames == 850) sound_keys(KEY_R, 0); /* so that the name of the station is in the picture */
        bot_drive(&game, &in);
        if (++frames > (CR_SELFTEST == 4 ? PL_COUNT * 95 : 900) && game.state == ST_PLAY) {
#endif
            mkdir("sdmc:/3ds", 0777);
            mkdir(SAVE_DIR, 0777);
            gspWaitForVBlank();
            dump(SAVE_DIR "/left.raw", GFX_TOP, GFX_LEFT, 400);
            dump(SAVE_DIR "/right.raw", GFX_TOP, GFX_RIGHT, 400);
            dump(SAVE_DIR "/bottom.raw", GFX_BOTTOM, GFX_LEFT, 320);
            FILE *f = fopen(SAVE_DIR "/stats.txt", "w");
            if (f) {
                fprintf(f, "fps %.1f cpu %.2f ms gpu %.2f ms t %.1f items %d world %d glow %d cmd %.2f detail %.2f linear free %lu vram free %lu livery %d top %d bottom %d\n", fps, C3D_GetProcessingTime(),
                        C3D_GetDrawingTime(), game.time, rl.n_item, rl.n[L_WORLD], rl.n[L_GLOW], cmd, view_detail, (unsigned long)linearSpaceFree(), (unsigned long)vramSpaceFree(), view_livery_loaded, rl.n_top, rl.n_bottom);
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
        intro_dt = (float)steps * STEP;
        if (game.state != ST_PLAY && game.state != ST_PAUSE && game.state != ST_DEAD) garage_daily(&game);
        for (int i = 0; i < steps; i++) { game_step(&game, &in); daily_step(&game); career_step(&game); sound_step(&game); in.jump = in.start = false; }
        if (game.best != saved) save_best(saved = game.best);
        if (game.state == ST_DEAD) { if (garage_bank(&game)) garage_done(GR_SAVE); garage_daily(&game); }

        flip ^= 1;
        rl.dyn = dyn[flip];
        u64 t = svcGetSystemTick();
        fps += ((float)SYSCLOCK_ARM11 / (float)(t - tick) - fps) * 0.05f;
        tick = t;
        /* if the graphics chip comes close to its limit, detail ends nearer; it comes back slowly */
        gpu += (C3D_GetDrawingTime() - gpu) * 0.1f;
        if (gpu > 14.5f && view_detail > 0.4f) view_detail -= 0.02f;
        if (gpu < 12.0f && view_detail < 1) view_detail += 0.002f;
        view_debug[0] = 0;
        if (stats) snprintf(view_debug, sizeof view_debug, "FPS %.1f  CPU %.0f%%  GPU %.0f%%  SND %.0f%%", fps,
                            C3D_GetProcessingTime() * 6.0f, C3D_GetDrawingTime() * 6.0f, sound_load() * 100);
        sound_hud(&view_radio, (float)steps * STEP);
        load_words();
        load_livery();
        load_card();
        intro_forget_wide();
        view_build(&game, &rl, "START");
        if (flip) view_build_low(&game, &home); /* one buffer is enough: it is drawn in every second picture only */
        int nt = rect_vertices(rl.top, rl.n_top, top[flip]), nb = rect_vertices(rl.bottom, rl.n_bottom, bottom[flip]), ns = rect_vertices(rl.small, rl.n_small, bottom[flip] + nb);
        rect_vertices(&rl.words_top, 1, top[flip] + nt);
        rect_vertices(&rl.words_low, 1, bottom[flip] + nb + ns);

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        draw_top(top[flip], nt);
        if (flip) { /* the dashboard is redrawn 30 times a second, the screen keeps the last one */
            if (home.n_item) draw_world(&home, low, C3D_AspectRatioBot, 0);
            else {
                C3D_RenderTargetClear(low, C3D_CLEAR_ALL, 0x241C3AFF, 0);
                C3D_FrameDrawOn(low);
            }
            draw_panel(bottom[flip], nb, BOT_W, BOT_H, TEX_UI);
            draw_panel(bottom[flip] + nb, ns, BOT_W, BOT_H, TEX_SMALL);
            draw_panel(bottom[flip] + nb + ns, rl.words_low.a ? 6 : 0, BOT_W, BOT_H, words_at);
        }
        C3D_FrameEnd(0);
        if (++sent <= 3) boot_step("picture sent");
        else if (sent == 60) boot_step("running"); /* the GPU has finished many pictures by now */
#ifdef CR_SELFTEST
        cmd = fmaxf(cmd, C3D_GetCmdBufUsage());
#endif
    }
    if (ok && sent < 60) boot_step("running: closed early"); /* left in the first second: that start did work */
    if (ok) { /* the score and the coins of a run that is left count too */
        game_record(&game);
        if (game.best != saved) save_best(game.best);
        garage_bank(&game); garage_done(GR_SAVE);
    }
    sound_exit();
    for (int i = 0; i < P_COUNT; i++) { shaderProgramFree(&program[i]); DVLB_Free(program_file[i]); }
    C3D_Fini();
    gfxExit();
    return 0;
}
