/* Part of main.c: what a real graphics card adds to the picture of the console. The scene is drawn as before into a buffer
 * with several samples per pixel, then finished here: shadows cast on the road and on the cars, darker corners where things touch,
 * the scene mirrored in the asphalt, light that spreads around lamps and signs. The writing comes last, always as fine as the window.
 * Nothing of this reaches the console: the core only tells the hour and the bends (RenderList.pc_*). */

/* ---- the size of the scene and how much is added: chosen on the page OPTIONS, kept in graphics.txt ---- */
static const int RES_H[RES_COUNT] = { 0, 720, 1080, 1440, 2160 };
static int scene_w, scene_h;         /* pixels of the scene; the window has win_w x win_h */
static float auto_scale = 1;         /* RES_AUTO: lowered if the card cannot follow */
static bool auto_plain;              /* and at last without the effects */
static bool effects_on(void) { return pc_page.graphics == GFX_HIGH && !auto_plain; }
static void graphics_save(void) {
    FILE *f = fopen("graphics.txt", "w");
    if (f) { fprintf(f, "resolution %d\neffects %d\n", RES_H[pc_page.resolution], pc_page.graphics); fclose(f); }
}
static void graphics_load(void) {
    FILE *f = fopen("graphics.txt", "r");
    int h = 0, fx = GFX_HIGH;
    if (!f) return;
    if (fscanf(f, "resolution %d effects %d", &h, &fx) == 2) {
        for (int i = 0; i < RES_COUNT; i++) if (RES_H[i] == h) pc_page.resolution = (u8)i;
        pc_page.graphics = fx == GFX_FAST ? GFX_FAST : GFX_HIGH;
    }
    fclose(f);
}
/* RESOLUTION AUTO: as fine as the window while the card follows. A slower screen looks the same as a slow card, so a step
 * that does not help is taken back and nothing more is tried. */
static void auto_reset(void);
static struct { double sum; int n, wait; float before, was_scale; bool was_plain, done; } pace;
static void auto_reset(void) { memset(&pace, 0, sizeof pace); pace.wait = 90; auto_scale = 1; auto_plain = false; }
static void auto_pace(double dt) {
    static int w, h, res = -1, fx = -1;
    if (w != win_w || h != win_h || res != pc_page.resolution || fx != pc_page.graphics) { w = win_w; h = win_h; res = pc_page.resolution; fx = pc_page.graphics; auto_reset(); return; }
    if (pc_page.resolution != RES_AUTO || pace.done || dt > 0.2) return; /* a long stop is not the card's */
    if (pace.wait > 0) { pace.wait--; return; }
    pace.sum += dt;
    if (++pace.n < 120) return;
    float ms = (float)(pace.sum / pace.n * 1000);
    pace.sum = 0; pace.n = 0;
    if (pace.before > 0 && ms > pace.before * 0.92f) { auto_scale = pace.was_scale; auto_plain = pace.was_plain; pace.done = true; return; }
    pace.before = 0;
    if (ms < 19) return;
    float tall = (float)win_h * auto_scale;
    pace.was_scale = auto_scale; pace.was_plain = auto_plain;
    if (tall > 1450) auto_scale = 1440.0f / (float)win_h;
    else if (tall > 1090) auto_scale = 1080.0f / (float)win_h;
    else if (effects_on()) auto_plain = true;
    else if (tall > 730) auto_scale = 720.0f / (float)win_h;
    else { pace.done = true; return; }
    pace.before = ms; pace.wait = 30;
}

/* ---- shaders ---- */
#define FXV "#version 120\nvarying vec2 uv; void main() { uv = gl_Vertex.xy * 0.5 + 0.5; gl_Position = vec4(gl_Vertex.xy, 0.0, 1.0); }\n"
/* position in front of the camera, z forward; lens: 1/P[0], 1/P[1], and the two that turn depth into metres; shift: view_shift */
#define FX_EYE \
    "uniform sampler2D color, depth; uniform vec4 lens, unit, opt; uniform mat4 cam; varying vec2 uv;\n" \
    "vec3 eye(vec2 p) { float z = lens.w / (texture2D(depth, p).r * 2.0 - 1.0 - lens.z); return vec3((p.x * 2.0 - 1.0 - opt.x) * z * lens.x, (p.y * 2.0 - 1.0) * z * lens.y, z); }\n" \
    "vec2 seen(vec3 p) { return vec2(p.x / (p.z * lens.x) + opt.x, p.y / (p.z * lens.y)) * 0.5 + 0.5; }\n" \
    "vec3 facing(vec2 p, vec3 e) {\n" /* the smaller of the two differences on each side: no halo along the edge of things */ \
    "  vec3 a = eye(p + vec2(unit.x, 0.0)) - e, b = e - eye(p - vec2(unit.x, 0.0)), c = eye(p + vec2(0.0, unit.y)) - e, d = e - eye(p - vec2(0.0, unit.y));\n" \
    "  return normalize(cross(abs(c.z) < abs(d.z) ? c : d, abs(a.z) < abs(b.z) ? a : b)); }\n" \
    "float grain(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }\n"
/* corners: how much of the space around a point is filled, 0.75 m around */
static const char *const FX_CORNER = "#version 120\n" FX_EYE
    "void main() {\n"
    "  vec3 e = eye(uv);\n"
    "  if (e.z > 110.0) { gl_FragColor = vec4(1.0); return; }\n"
    "  vec3 n = facing(uv, e); if (dot(n, e) > 0.0) n = -n;\n"
    "  float turn = grain(gl_FragCoord.xy) * 6.2831853, sum = 0.0, r = 0.8 + e.z * 0.01;\n"
    "  vec2 size = vec2(0.5 / lens.x, 0.5 / lens.y) * r / e.z; size *= min(1.0, 0.16 / max(size.x, size.y));\n"
    "  for (int i = 0; i < 14; i++) {\n"
    "    float k = (float(i) + 0.5) / 14.0, a = turn + float(i) * 2.3999632;\n"
    "    vec3 v = eye(uv + vec2(cos(a), sin(a)) * k * size) - e;\n"
    "    float d = length(v);\n"
    "    sum += max(0.0, dot(v, n) / max(d, 0.001) - 0.12 - 0.0015 * e.z) * max(0.0, 1.0 - d / (r * 1.5));\n"
    "  }\n"
    "  gl_FragColor = vec4(mix(clamp(1.0 - sum * 0.24, 0.0, 1.0), 1.0, smoothstep(70.0, 110.0, e.z)));\n"
    "}\n";
static const char *const FX_CORNER_SOFT = "#version 120\n" FX_EYE
    "void main() {\n"
    "  float z = eye(uv).z, sum = 0.0, all = 0.0;\n"
    "  for (int x = -2; x < 2; x++) for (int y = -2; y < 2; y++) {\n"
    "    vec2 p = uv + (vec2(float(x), float(y)) + 0.5) * unit.xy; float w = 1.0 / (0.02 * z + abs(eye(p).z - z));\n"
    "    sum += texture2D(color, p).r * w; all += w; }\n"
    "  gl_FragColor = vec4(sum / all);\n"
    "}\n";
/* mirror: only where the picture says road (alpha below 1). The asphalt is rough: each point looks a little up or down */
static const char *const FX_MIRROR = "#version 120\n" FX_EYE
    "void main() {\n"
    "  gl_FragColor = vec4(0.0);\n"
    "  float wet = 1.0 - texture2D(color, uv).a;\n"
    "  if (wet < 0.02) return;\n"
    "  vec3 e = eye(uv), up = cam[1].xyz;\n"
    "  vec3 n = facing(uv, e); if (dot(n, up) < 0.0) n = -n;\n"
    "  if (dot(n, up) < 0.9) return;\n"
    "  vec3 look = normalize(e);\n"
    "  n = normalize(n + look * vec3(1.0, 0.0, 1.0) * (grain(gl_FragCoord.xy) - 0.5) * opt.y);\n"
    "  vec3 r = reflect(look, n);\n"
    "  float t = 0.15 + 0.004 * e.z, was = 0.0, hit = 0.0, grow = 1.0 + 0.24 * grain(gl_FragCoord.yx + 7.0);\n"
    "  t *= grow;\n"
    "  for (int i = 0; i < 26; i++) {\n"
    "    vec3 p = e + r * t; if (p.z < 0.7) break;\n"
    "    vec2 q = seen(p); if (q.x < 0.0 || q.x > 1.0 || q.y > 1.0) break;\n"
    "    float d = p.z - eye(q).z;\n"
    "    if (d > 0.0 && d < 0.6 + (t - was) * 1.6) { hit = 1.0; break; }\n"
    "    was = t; t *= 1.27;\n"
    "  }\n"
    "  vec2 q;\n"
    "  if (hit > 0.5) {\n"
    "    float a = was, b = t;\n"
    "    for (int i = 0; i < 5; i++) { float m = (a + b) * 0.5; vec3 p = e + r * m; if (p.z > eye(seen(p)).z) b = m; else a = m; }\n"
    "    q = seen(e + r * b);\n"
    "  } else { q = seen(e + r * 400.0); q.y = min(q.y, 0.995); q.x = clamp(q.x, 0.005, 0.995); }\n"
    "  float side = smoothstep(0.0, 0.08, min(q.x, 1.0 - q.x)) * 0.5 + 0.5;\n"
    "  float graze = 0.25 + 0.75 * pow(1.0 - max(0.0, -dot(look, n)), 3.0);\n"
    "  gl_FragColor = vec4(texture2D(color, q).rgb, 1.0) * side * graze * (hit > 0.5 ? 1.0 : 0.8);\n"
    "}\n";
static const char *const FX_MIRROR_SOFT = "#version 120\n" FX_EYE /* long from top to bottom, as on real asphalt */
    "void main() {\n"
    "  vec4 sum = vec4(0.0); float all = 0.0;\n"
    "  for (int y = -6; y <= 6; y++) for (int x = -1; x <= 1; x++) {\n"
    "    float w = exp(-float(y * y) * 0.06 - float(x * x) * 0.5);\n"
    "    vec4 s = texture2D(color, uv + vec2(float(x) * unit.x, float(y) * unit.y * opt.y)); sum += s * w; all += w * step(0.001, s.a); }\n"
    "  gl_FragColor = all > 0.0 ? sum / all : vec4(0.0);\n"
    "}\n";
/* light that spreads: what is bright, made smaller and smaller, then larger again */
static const char *const FX_BRIGHT = "#version 120\n" FX_EYE
    "vec3 only(vec2 p) { vec3 c = texture2D(color, p).rgb; float m = max(c.r, max(c.g, c.b)), l = min(c.r, min(c.g, c.b));\n"
    "  return c * smoothstep(opt.y, 1.0, m + (m - l) * 0.12); }\n"
    "void main() { vec2 s = unit.xy; gl_FragColor = vec4((only(uv + s * vec2(-1.0, -1.0)) + only(uv + s * vec2(1.0, -1.0)) + only(uv + s * vec2(-1.0, 1.0)) + only(uv + s)) * 0.25, 1.0); }\n";
static const char *const FX_SMALLER = "#version 120\n" FX_EYE
    "void main() { vec2 s = unit.xy; gl_FragColor = texture2D(color, uv) * 0.5 + 0.125 * (texture2D(color, uv - s) + texture2D(color, uv + s) + texture2D(color, uv + vec2(s.x, -s.y)) + texture2D(color, uv + vec2(-s.x, s.y))); }\n";
static const char *const FX_LARGER = "#version 120\n" FX_EYE
    "void main() { vec2 s = unit.xy; gl_FragColor = vec4(((texture2D(color, uv - s) + texture2D(color, uv + s) + texture2D(color, uv + vec2(s.x, -s.y)) + texture2D(color, uv + vec2(-s.x, s.y))) * 2.0\n"
    "  + (texture2D(color, uv + vec2(s.x * 2.0, 0.0)) + texture2D(color, uv - vec2(s.x * 2.0, 0.0)) + texture2D(color, uv + vec2(0.0, s.y * 2.0)) + texture2D(color, uv - vec2(0.0, s.y * 2.0)))).rgb / 12.0 * opt.y, 1.0); }\n";
/* everything together. opt: -, light spread, 1 = effects */
static const char *const FX_FINISH = "#version 120\n" FX_EYE "uniform sampler2D corner, mirror, spread;\n"
    "void main() {\n"
    "  vec4 s = texture2D(color, uv); vec3 c = s.rgb;\n"
    "  if (opt.z > 0.5) {\n"
    "    vec3 soft = c * c * (3.0 - 2.0 * c);\n" /* a little more contrast, ink stays ink */
    "    c = mix(c, soft, 0.22);\n"
    "    c *= mix(vec3(0.42, 0.36, 0.58), vec3(1.0), texture2D(corner, uv).r);\n" /* corners fill with violet, not with black */
    "    vec4 m = texture2D(mirror, uv); float wet = 1.0 - s.a;\n"
    "    c = mix(c, m.rgb / max(m.a, 0.001) * vec3(0.92, 0.94, 1.0), clamp(wet * m.a, 0.0, 0.9));\n"
    "    vec3 l = texture2D(spread, uv).rgb * opt.y; c = 1.0 - (1.0 - min(c, 1.0)) * (1.0 - min(l, 1.0));\n"
    "    vec2 v = uv * 2.0 - 1.0; c *= 1.0 - 0.10 * dot(v, v) * 0.5;\n"
    "    c += (grain(gl_FragCoord.xy) - 0.5) / 255.0;\n" /* no steps in the sky */
    "  }\n"
    "  gl_FragColor = vec4(c, 1.0);\n"
    "}\n";

/* ---- buffers ---- */
typedef struct { GLuint fbo, tex; int w, h; } Sheet;
enum { FP_CORNER, FP_CORNER_SOFT, FP_MIRROR, FP_MIRROR_SOFT, FP_BRIGHT, FP_SMALLER, FP_LARGER, FP_FINISH, FP_COUNT };
static struct { GLuint id; GLint lens, step, opt, cam; } fx[FP_COUNT];
#define SPREADS 6
static Sheet plain, corner[2], mirror[2], spread[SPREADS], cast;
static GLuint plain_depth;
static float lens[4]; /* see FX_EYE */

static bool make_sheet(Sheet *s, int w, int h, GLenum kind) {
    if (!s->tex) { glGenTextures(1, &s->tex); glGenFramebuffers(1, &s->fbo); }
    s->w = w = w > 1 ? w : 1; s->h = h = h > 1 ? h : 1;
    glBindTexture(GL_TEXTURE_2D, s->tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
    glTexImage2D(GL_TEXTURE_2D, 0, (GLint)kind, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glBindFramebuffer(0x8D40, s->fbo);
    glFramebufferTexture2D(0x8D40, 0x8CE0, GL_TEXTURE_2D, s->tex, 0);
    return glCheckFramebufferStatus(0x8D40) == 0x8CD5;
}
static GLuint depth_texture(int w, int h, bool compare) {
    GLuint t;
    glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
    GLint f = compare ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, f); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, f);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
    if (compare) { glTexParameteri(GL_TEXTURE_2D, 0x884C, 0x884E); glTexParameteri(GL_TEXTURE_2D, 0x884D, GL_LEQUAL); }
    glTexImage2D(GL_TEXTURE_2D, 0, 0x81A6, w, h, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL);
    return t;
}
#define CAST 4096 /* the map of the shadows */
static bool effects_size(void) { /* sheets for a scene of scene_w x scene_h */
    bool ok = make_sheet(&plain, scene_w, scene_h, GL_RGBA8);
    if (plain_depth) glDeleteTextures(1, &plain_depth);
    plain_depth = depth_texture(scene_w, scene_h, false);
    glFramebufferTexture2D(0x8D40, 0x8D00, GL_TEXTURE_2D, plain_depth, 0);
    ok = ok && glCheckFramebufferStatus(0x8D40) == 0x8CD5;
    for (int i = 0; i < 2; i++) ok = make_sheet(&corner[i], scene_w / 2, scene_h / 2, GL_RGBA8) && make_sheet(&mirror[i], scene_w / 2, scene_h / 2, GL_RGBA8) && ok;
    for (int i = 0; i < SPREADS; i++) ok = make_sheet(&spread[i], scene_w >> (i + 1), scene_h >> (i + 1), 0x881A /* RGBA16F */) && ok;
    if (!cast.fbo) {
        cast.tex = depth_texture(CAST, CAST, true);
        cast.w = cast.h = CAST;
        glGenFramebuffers(1, &cast.fbo); glBindFramebuffer(0x8D40, cast.fbo);
        glFramebufferTexture2D(0x8D40, 0x8D00, GL_TEXTURE_2D, cast.tex, 0);
        glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
        ok = ok && glCheckFramebufferStatus(0x8D40) == 0x8CD5;
    }
    return ok;
}
static void effects_init(void) {
    static const char *const *const SRC[FP_COUNT] = { &FX_CORNER, &FX_CORNER_SOFT, &FX_MIRROR, &FX_MIRROR_SOFT, &FX_BRIGHT, &FX_SMALLER, &FX_LARGER, &FX_FINISH };
    for (int i = 0; i < FP_COUNT; i++) {
        GLuint p = fx[i].id = glCreateProgram();
        glAttachShader(p, shader(0x8B31, FXV)); glAttachShader(p, shader(0x8B30, *SRC[i]));
        glLinkProgram(p); glUseProgram(p);
        fx[i].lens = glGetUniformLocation(p, "lens"); fx[i].step = glGetUniformLocation(p, "unit"); fx[i].opt = glGetUniformLocation(p, "opt"); fx[i].cam = glGetUniformLocation(p, "cam");
        glUniform1i(glGetUniformLocation(p, "color"), 0); glUniform1i(glGetUniformLocation(p, "depth"), 3);
        glUniform1i(glGetUniformLocation(p, "corner"), 4); glUniform1i(glGetUniformLocation(p, "mirror"), 5); glUniform1i(glGetUniformLocation(p, "spread"), 6);
    }
}
static void bind(int unit, GLuint t) { glActiveTexture(0x84C0u + (GLenum)unit); glBindTexture(GL_TEXTURE_2D, t); glActiveTexture(0x84C0); }
/* one shader over a whole sheet; sx, sy: one step in the picture it reads; b, c: see the shader */
static void pass(int p, GLuint to, int w, int h, const Sheet *from, float b, float c) {
    glBindFramebuffer(0x8D40, to); glViewport(0, 0, w, h);
    glUseProgram(fx[p].id);
    bind(0, from->tex);
    glUniform4f(fx[p].lens, lens[0], lens[1], lens[2], lens[3]);
    glUniform4f(fx[p].step, 1.0f / (float)from->w, 1.0f / (float)from->h, 0, 0);
    glUniform4f(fx[p].opt, view_shift, b, c, 0);
    if (fx[p].cam >= 0) { /* rows of the camera as columns: cam[1] is the sky seen from the camera */
        float m[16] = { 0 };
        for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) m[k * 4 + j] = rl.view.m[j][k];
        m[15] = 1;
        glUniformMatrix4fv(fx[p].cam, 1, 0, m);
    }
    glBegin(GL_TRIANGLES); glVertex2f(-1, -1); glVertex2f(3, -1); glVertex2f(-1, 3); glEnd();
}
static void to_sheet(int p, const Sheet *to, const Sheet *from, float b, float c) { pass(p, to->fbo, to->w, to->h, from, b, c); }

/* the scene, already in `plain`, finished into the buffer `to` of win_w x win_h */
static void finish(GLuint to) {
    bool on = effects_on();
    static const float SPREAD[4] = { 0.85f, 0.35f, 0.5f, 0.9f }; /* by hour: TimeId */
    for (GLuint k = 0; k < 4; k++) glDisableVertexAttribArray(k);
    glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(0x809E); glDisable(GL_CULL_FACE);
    bind(3, plain_depth);
    if (on) {
        const bool wet = rl.pc_wet;
        to_sheet(FP_CORNER, &corner[0], &plain, 0, 0);
        to_sheet(FP_CORNER_SOFT, &corner[1], &corner[0], 0, 0);
        to_sheet(FP_MIRROR, &mirror[0], &plain, wet ? 0.05f : 0.16f, 0);
        to_sheet(FP_MIRROR_SOFT, &mirror[1], &mirror[0], (wet ? 1.0f : 2.4f) * (float)scene_h / 2160, 0);
        to_sheet(FP_BRIGHT, &spread[0], &plain, 0.80f, 0);
        for (int i = 1; i < SPREADS; i++) to_sheet(FP_SMALLER, &spread[i], &spread[i - 1], 0, 0);
        glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE);
        for (int i = SPREADS - 1; i > 0; i--) to_sheet(FP_LARGER, &spread[i - 1], &spread[i], 0.75f, 0);
        glDisable(GL_BLEND);
        bind(4, corner[1].tex); bind(5, mirror[1].tex); bind(6, spread[0].tex);
    }
    pass(FP_FINISH, to, win_w, win_h, &plain, SPREAD[rl.pc_time & 3] * 0.42f, on);
    for (GLuint k = 0; k < 4; k++) glEnableVertexAttribArray(k);
    glUseProgram(program);
}

/* ---- shadows: the scene seen from the moon or from the low sun, 104 m around the road ahead ---- */
static float cast_force;    /* 0 in tunnels */
static float cast_mat[16];  /* place to map, 0..1 */
static void cast_shadows(void) {
    static const float SUN[4][3] = { { -0.50f, 1.0f, -0.30f }, { 0.85f, 0.75f, 0.35f }, { -0.90f, 0.72f, 0.25f }, { -0.3f, 1.0f, -0.2f } }; /* TimeId */
    static const float FORCE[4] = { 0.50f, 0.62f, 0.66f, 0.30f };
    cast_force = FORCE[rl.pc_time & 3] * rl.pc_open;
    if (cast_force <= 0.01f) return;
    const float *s = SUN[rl.pc_time & 3], co = cosf(rl.pc_turn), si = sinf(rl.pc_turn); /* it stays where it is while the road turns */
    float d[3] = { s[0] * co - s[2] * si, s[1], s[0] * si + s[2] * co }, n = 1 / sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    for (int k = 0; k < 3; k++) d[k] *= n;
    float r[3] = { d[1], -d[0], 0 }, l = 1 / sqrtf(r[0] * r[0] + r[1] * r[1]);
    r[0] *= l; r[1] *= l;
    const float u[3] = { d[1] * r[2] - d[2] * r[1], d[2] * r[0] - d[0] * r[2], d[0] * r[1] - d[1] * r[0] };
    const float C[3] = { rl.view.m[2][0] * 40, 0, rl.view.m[2][2] * 40 }, R = 52, Z = 110;
    float m[16] = { 0 };
    for (int k = 0; k < 3; k++) { m[k * 4] = r[k] / R; m[k * 4 + 1] = u[k] / R; m[k * 4 + 2] = -d[k] / Z; m[12] -= r[k] * C[k] / R; m[13] -= u[k] * C[k] / R; m[14] += d[k] * C[k] / Z; }
    m[15] = 1;
    for (int k = 0; k < 16; k++) cast_mat[k] = k % 4 < 3 ? m[k] * 0.5f + (k > 11 ? 0.5f : 0) : m[k];
    bind(2, 0);
    glBindFramebuffer(0x8D40, cast.fbo); glViewport(0, 0, CAST, CAST);
    glDepthMask(1); glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL);
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.5f, 4);
    glUniformMatrix4fv(u_pv, 1, 0, m);
    set_model(&IDENTITY);
    casting = true;
    draw_layer(L_PLACE); draw_layer(L_WORLD);
    draw_items();
    casting = false;
    glDisable(GL_POLYGON_OFFSET_FILL);
    bind(2, cast.tex);
}
