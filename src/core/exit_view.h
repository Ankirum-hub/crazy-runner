/* Part of view.c: the exits of the highway (exits.h). The highway and the small road are two chains of nodes, each worked out
 * exactly from the point where they part or meet, so nothing moves when the car passes from one to the other. */

#define FAR_GAP 1e6f
static Node path[NODES], other[NODES], lane_edge[NODES]; /* what the car drives on; the other road; the highway moved aside by its extra lane */
static Node *highway = path, *small_road = other;
static int highway_at[NODES], small_at[NODES]; /* segment of each road at this node: EXIT_NO, -1 = none */
static float lane_open[NODES];  /* 0..1: the extra lane */
static float between[NODES];    /* metres of ground between the two roads, negative while they touch */
static bool two_roads;
static int board_near = EXIT_NO; /* node of the first one: no gantry there */
static int exit_board(const Exit *e, int k) { return k ? e->from - e->lane * 9 / 20 : e->from - e->lane - 6; } /* segments of its two great signs */

static Node walk(Node n, Seg s) { /* the end of a segment that starts at n */
    float h = n.h + s.curve * SEG_LEN * 0.5f;
    return (Node){ n.x + sinf(h) * SEG_LEN, n.y + s.grade * SEG_LEN, n.z + cosf(h) * SEG_LEN, n.h + s.curve * SEG_LEN, s.grade };
}
static Node walk_back(Node n, Seg s) { /* the start of the segment that ends at n */
    float h = n.h - s.curve * SEG_LEN * 0.5f;
    return (Node){ n.x - sinf(h) * SEG_LEN, n.y - s.grade * SEG_LEN, n.z - cosf(h) * SEG_LEN, n.h - s.curve * SEG_LEN, s.grade };
}
static Node aside(Node n, float x) { n.x += cosf(n.h) * x; n.z -= sinf(n.h) * x; return n; }
/* the node of the path at index k, which may lie outside the picture */
static Node path_node(const Game *g, int first, int k) {
    Node n = path[k < 0 ? 0 : k > NODES - 1 ? NODES - 1 : k];
    for (int i = 0; i > k; i--) n = walk_back(n, path_seg(g, first + i - 1));
    for (int i = NODES - 1; i < k; i++) n = walk(n, path_seg(g, first + i));
    return n;
}
static void put(int k, Node n) { if (k >= 0 && k < NODES) other[k] = n; }
static void build_exit(const Game *g, int first) {
    const Exit *e = &g->exit;
    bool on = e->state == EX_ON;
    highway = on ? other : path; small_road = on ? path : other;
    two_roads = false;
    board_near = e->state == EX_NONE ? EXIT_NO : exit_board(e, 0) - first;
    int a = e->from - first, b = exit_end(e) - first; /* where they part, where they meet */
    for (int i = 0; i < NODES; i++) {
        int id = first + i, u = id - e->from;
        highway_at[i] = exit_highway(e, id);
        small_at[i] = (on || e->state == EX_AHEAD || e->state == EX_MISSED) && u >= 0 && u < e->len ? u : -1;
        lane_open[i] = exit_wide(e, id);
        between[i] = FAR_GAP;
        two_roads |= small_at[i] >= 0;
    }
    if (!on && two_roads) { /* the small road, seen from the highway */
        Node n = aside(path_node(g, first, a), -EXIT_GAP);
        for (int u = 0; u <= e->len && a + u < NODES; u++) { put(a + u, n); n = walk(n, exit_seg(e, u)); }
    }
    if (on) { /* the highway, seen from the small road */
        if (a + e->seen >= -1) {
            Node n = aside(path_node(g, first, a), EXIT_GAP), m = n;
            for (int u = 0; u <= e->seen + 1 && a + u < NODES; u++) { put(a + u, n); n = walk(n, *road_seg(&g->road, e->from - e->shift + u)); }
            for (int u = -1; a + u >= 0; u--) { m = walk_back(m, *road_seg(&g->road, e->from - e->shift + u)); put(a + u, m); }
        }
        if (b - e->seen < NODES) {
            int hw = e->from - e->shift + e->skip;
            Node n = aside(path_node(g, first, b), EXIT_GAP), m = n;
            for (int u = 0; b + u < NODES; u++) { put(b + u, n); n = walk(n, *road_seg(&g->road, hw + u)); }
            for (int u = -1; u >= -e->seen && b + u >= 0; u--) { m = walk_back(m, *road_seg(&g->road, hw + u)); put(b + u, m); }
        }
    }
    for (int i = 0; i < NODES; i++) {
        lane_edge[i] = aside(highway[i], -lane_open[i] * (EXIT_GAP + SIDE_WIDE - EDGE));
        bool small_here = small_at[i] >= 0 || (i && small_at[i - 1] >= 0), highway_here = highway_at[i] != EXIT_NO || (i && highway_at[i - 1] != EXIT_NO);
        if (!small_here || !highway_here) continue;
        float dx = highway[i].x - small_road[i].x, dz = highway[i].z - small_road[i].z;
        between[i] = sqrtf(dx * dx + dz * dz) - EDGE - SIDE_WIDE;
    }
}
/* the left side of the highway at segment i: moved aside by the extra lane; false where the small road takes its place */
static bool lane_here(int i) { return lane_open[i] > 0 || lane_open[i + 1] > 0; }
static bool left_side(int i) { node = lane_here(i) && small_at[i] < 0 ? lane_edge : highway; return small_at[i] < 0; }
/* Two segments from node i on that can be drawn as one: of the highway, with the same things of an exit beside them */
static bool alike(int i) {
    if (i + 2 >= NODES) return !two_roads && !lane_here(i);
    if (lane_here(i) || lane_here(i + 1) || highway_at[i] == EXIT_NO || highway_at[i + 1] != highway_at[i] + 1) return false;
    return (small_at[i] >= 0) == (small_at[i + 1] >= 0) && (small_at[i] < 0 || between[i] > 0.6f);
}
static bool ramp_at(const Exit *e, int u) { return u < e->turn + 2 || u >= e->len - e->turn - 2; }
static bool alike_small(const Exit *e, int i) { /* and of the small road */
    if (i + 2 >= NODES || small_at[i] < 0 || small_at[i + 1] < 0 || ramp_at(e, small_at[i]) != ramp_at(e, small_at[i + 1])) return false;
    if (exit_park(e, small_at[i]) != exit_park(e, small_at[i + 1])) return false;
    return (highway_at[i] == EXIT_NO) == (highway_at[i + 1] == EXIT_NO) && between[i] > 5 && between[i + 1] > 5;
}
static bool side_of_highway(int i, int side) { /* chooses the nodes for what stands on that side */
    node = highway;
    return side > 0 || left_side(i);
}
static bool clear_of_exit(int i) { return (i < board_near - 2 || i > board_near + 2) && !lane_here(i) && (small_at[i] < 0 || between[i] > 4) && (i < 1 || small_at[i - 1] < 0 || between[i] > 4); }

/* Which nodes something at distance s stands on, and how far across. False: out of sight, on a road that is not drawn there. */
static bool stands_on(const Game *g, float s, bool side, float *x) {
    const Exit *e = &g->exit;
    int i = (int)((s - node0) / SEG_LEN);
    if (i < 0) i = 0;
    if (i > NODES - 2) i = NODES - 2;
    node = path;
    if (!side) { node = highway; return highway_at[i] != EXIT_NO; }
    if (e->state == EX_ON) return true;
    if (e->state != EX_AHEAD && e->state != EX_MISSED) return false;
    if (g->dist + s < (float)e->from * SEG_LEN) { *x -= EXIT_GAP; return e->state == EX_AHEAD; }
    node = other;
    return small_at[i] >= 0;
}

/* a piece of asphalt from nodes a (x0 to x1) to nodes b, with the picture of the highway at its own scale */
static void asphalt(int i, const Node *a, float x0, const Node *b, float x1, const Node *c, float x2, const Node *d, float x3, int id) {
    float p[4][3];
    at(a, x0, 0, p[0]); at(b, x1, 0, p[1]); at(c, x2, 0, p[2]); at(d, x3, 0, p[3]);
    layer = L_ROAD;
    Vtx *o = room(6);
    if (!o) return;
    int v1 = (4 - (id & 3)) * 512, v0 = v1 - 512, u0 = 620;
    float k = 2048 / (2 * EDGE), w0 = hypotf(p[1][0] - p[0][0], p[1][2] - p[0][2]) * k, w1 = hypotf(p[2][0] - p[3][0], p[2][2] - p[3][2]) * k;
    Rgb k0 = glow_tint[i], k1 = glow_tint[i + 1];
    o[0] = o[3] = vtx(p[0], k0, 255, u0, v1); o[1] = vtx(p[1], k0, 255, u0 + (int)w0, v1);
    o[2] = o[4] = vtx(p[2], k1, 255, u0 + (int)w1, v0); o[5] = vtx(p[3], k1, 255, u0, v0);
}
static void build_exit_lane(int i, int id, const Biome *b) { /* between the highway and its rail that moves aside */
    asphalt(i, &lane_edge[i], -EDGE, &highway[i], -EDGE, &highway[i + 1], -EDGE, &lane_edge[i + 1], -EDGE, id);
    layer = L_WORLD;
    node = lane_edge;
    strip(i, -EDGE + 0.45f, 0.02f, -EDGE + 0.63f, 0.02f, b->line);
}
/* the picture of the fields, yards or snow beside the road, for the land between the two roads; none (u0 == u1) where that is water */
static void build_ground(int i, int place, int k, u32 zone);
static u32 small_zone(int id);
static Uv *seen_field; static float hand, edge; /* scenery.h */
static Uv land_picture(int i, u32 zone) {
    static int known = -1;
    static Uv picture[4];
    if (known != now.place) { /* once in each place: asks for the ground of the right side and keeps its picture */
        int n[L_COUNT], items = out->n_item;
        memcpy(n, out->n, sizeof n);
        hand = 1; edge = EDGE;
        for (u32 z = 0; z < 4; z++) { picture[z] = (Uv){ 0, 0, 0, 0 }; seen_field = &picture[z]; build_ground(i, now.place, 30, z); }
        seen_field = NULL;
        memcpy(out->n, n, sizeof n); out->n_item = items;
        known = now.place;
    }
    return picture[zone & 3];
}
/* p: corners of a piece of land, highway side first (near, far), then those of the small road: cut at the distances a and b from the highway */
static void slice(float p[4][3], float a0, float a1, float b0, float b1, float g0, float g1, float q[4][3]) {
    const float at_[4] = { a0 / g0, b0 / g0, b1 / g1, a1 / g1 };
    for (int j = 0; j < 4; j++) for (int k = 0; k < 3; k++) { const float *from = p[j == 0 || j == 1 ? 0 : 3], *to = p[j == 0 || j == 1 ? 1 : 2]; q[j][k] = from[k] + (to[k] - from[k]) * at_[j]; }
}
#define LAND_FROM 2.6f /* the picture of the land lies between these distances from the rail, as beside the road */
#define LAND_TO 27.0f
static void ground_between(int i, Rgb c, bool wall, float half) { /* from the shoulder of the highway to the small road, or to its car park */
    int j = i + reach;
    float g0 = between[i], g1 = between[j], p[4][3];
    if (g0 <= 0.01f && g1 <= 0.01f) return;
    bool paved = g1 < 5;
    float y = paved ? 0 : -0.06f;
    at(&highway[i], -EDGE, g0 < 5 ? 0 : -0.06f, p[0]); at(&small_road[i], half + fminf(0, g0), 0, p[1]);
    at(&small_road[j], half + fminf(0, g1), 0, p[2]); at(&highway[j], -EDGE, y, p[3]);
    if (paved) c = (Rgb){ 74, 72, 106 };
    layer = L_WORLD;
    if (i && highway_at[i - 1] == EXIT_NO) { /* its near end, seen from the small road */
        float q[2][3] = { { p[0][0], p[0][1] - 9, p[0][2] }, { p[1][0], p[1][1] - 9, p[1][2] } };
        quad(q[0], q[1], p[1], p[0], tint(c, glow_tint[i]));
    }
    if (wall && !paved) { /* the highway stands on a wall, the ground is level with the street */
        static const Rgb CONCRETE = { 92, 88, 124 };
        float q[2][3] = { { p[0][0], fminf(p[0][1], p[1][1]), p[0][2] }, { p[3][0], fminf(p[3][1], p[2][1]), p[3][2] } };
        quad2(q[0], p[0], p[3], q[1], tint(CONCRETE, glow_tint[i]), tint(CONCRETE, glow_tint[j]));
        memcpy(p[0], q[0], sizeof q[0]); memcpy(p[3], q[1], sizeof q[1]);
    }
    Uv t = { 0, 0, 0, 0 };
    if (!paved && !wall && fminf(g0, g1) > LAND_FROM + 1) t = land_picture(i, small_zone(field_id));
    layer = L_WORLD;
    if (t.u0 != t.u1) { /* the verge, the picture, and what is left before the small road */
        float q[4][3], e0 = fminf(LAND_TO, g0), e1 = fminf(LAND_TO, g1), w = (float)(t.u1 - t.u0) / (LAND_TO - LAND_FROM);
        Rgb k0 = glow_tint[i], k1 = glow_tint[j];
        slice(p, 0, 0, LAND_FROM, LAND_FROM, g0, g1, q);
        quad2(q[0], q[1], q[2], q[3], tint(c, k0), tint(c, k1));
        if (e0 < g0 || e1 < g1) { slice(p, e0, e1, g0, g1, g0, g1, q); quad2(q[0], q[1], q[2], q[3], tint(c, k0), tint(c, k1)); }
        slice(p, LAND_FROM, LAND_FROM, e0, e1, g0, g1, q);
        layer = L_PLACE;
        Vtx *o = room(6);
        if (!o) return;
        int half_ = (t.v0 - t.v1) / 2, v1 = t.v1 + (field_id & 1) * half_, vm = v1 + reach * half_, u0 = t.u0 + (int)((e0 - LAND_FROM) * w), u1 = t.u0 + (int)((e1 - LAND_FROM) * w);
        o[0] = o[3] = vtx(q[0], k0, 255, t.u0, v1); o[1] = vtx(q[1], k0, 255, u0, v1);
        o[2] = o[4] = vtx(q[2], k1, 255, u1, vm); o[5] = vtx(q[3], k1, 255, t.u0, vm);
        return;
    }
    quad2(p[0], p[1], p[2], p[3], tint(c, glow_tint[i]), tint(c, glow_tint[j]));
    if (paved && g1 > 0.4f && g0 > 0) { /* white bars where nobody drives */
        float q[4][3];
        for (int k = 0; k < 3; k++) for (int j = 0; j < 4; j++) q[0][k] = p[0][k] + (p[3][k] - p[0][k]) * 0.2f, q[1][k] = p[1][k] + (p[2][k] - p[1][k]) * 0.5f,
            q[2][k] = p[1][k] + (p[2][k] - p[1][k]) * 0.72f, q[3][k] = p[0][k] + (p[3][k] - p[0][k]) * 0.42f;
        for (int j = 0; j < 4; j++) q[j][1] += 0.02f;
        quad(q[0], q[1], q[2], q[3], tint(bio->line, glow_tint[i]));
    }
}
static void build_exit_signs(const Exit *e, int first) {
    if (e->state == EX_NONE || e->state == EX_BACK) return;
    for (int k = 0; k < 2; k++) {
        int i = exit_board(e, k) - first;
        if (i < 0 || i >= NODES - 1 || highway_at[i] == EXIT_NO || route_tunnel(highway_at[i])) continue;
        node = k ? lane_edge : highway;
        add(e->kind == EX_KIND_REST ? M_REST_SIGN : M_EXIT_SIGN, node0 + (float)i * SEG_LEN + 1, k ? -EDGE - 0.2f : -EDGE - 5.7f, 0, PLAIN);
    }
    for (int i = 0; i < NODES - 1; i++) { /* where there is room between the two roads */
        if (small_at[i] < 0 || small_at[i] > e->len / 2 || between[i] > 2.7f || between[i + 1] <= 2.7f || between[i + 1] == FAR_GAP) continue;
        node = highway;
        add(e->kind == EX_KIND_REST ? M_REST_GORE : M_EXIT_GORE, node0 + (float)(i + 1) * SEG_LEN - 0.5f, -EDGE - between[i + 1] / 2, 0, PLAIN);
    }
}
static void street_lamp(int i, float s, float y, float x0, int side, const Biome *b);
static void park_ground(int i, int u, float s, float right, const Biome *b); /* rest_view.h */
static void park_front(int i, float right);
static void park_things(const Exit *e, int i, int u, float s, bool right, const Biome *b);
static Node ground_level[NODES]; /* the small road without its way down: where the ground of a city lies */

static u32 small_zone(int id) { /* quarter beside the small road; the lake of Fuji stays with the highway */
    u32 zone = hash_u32((u32)(id / ZONE_LEN) * 2 + (hand > 0) + 311) & 3;
    return now.place == PL_FUJI && zone == 2 ? 3 : zone;
}
static void build_small_road(const Game *g, int i, int id, float s, const Biome *b) {
    const Exit *e = &g->exit;
    static const Rgb PAVEMENT = { 112, 110, 146 }, KERB = { 160, 158, 186 };
    int u = small_at[i];
    float g0 = between[i], g1 = between[i + 1], r0 = SIDE_WIDE + fminf(0, g0), r1 = SIDE_WIDE + fminf(0, g1);
    bool beside = highway_at[i] != EXIT_NO, ramp = ramp_at(e, u), town = city();
    bool right = !beside || g0 > 0.6f; /* there is something between the roads */
    bool park = exit_park(e, u); /* the car park of a rest area: as wide as there is room beside the highway */
    float wide = park ? REST_HALF : SIDE_WIDE, room_ = !beside ? 1e3f : SIDE_WIDE + fminf(g0, g1) - 0.3f, side = park ? fminf(REST_HALF, room_) : SIDE_WIDE;
    if (park) { r0 = r1 = fminf(5.9f, side); }
    node = small_road;
    asphalt(i, &node[i], park ? -5.9f : -SIDE_WIDE, &node[i], r0, &node[i + 1], r1, &node[i + 1], park ? -5.9f : -SIDE_WIDE, id);
    int even = i - (id & 1);
    bool pair = even >= BACK + 8 && alike_small(e, even);
    reach = pair ? 2 : 1;
    layer = L_WORLD;
    if (!(id & 1) && s < 170) { int r = reach; reach = 1; strip(i, -0.06f, 0.02f, 0.06f, 0.02f, b->line); reach = r; }
    float gap = beside ? g0 : FAR_GAP; /* room on the right for what stands there */
    field_id = id;
    if (pair && (id & 1)) goto models;
    if (beside) ground_between(i, town ? b->park : LAND[now.place].verge, town, side);
    node = small_road;
    layer = L_WORLD;
    if (park) { park_ground(i, u, s, side, b); if (u == e->park) park_front(i, side); }
    else strip(i, -SIDE_WIDE + 0.42f, 0.02f, -SIDE_WIDE + 0.56f, 0.02f, b->line);
    if (!park && g0 > -0.4f) strip(i, SIDE_WIDE - 0.56f, 0.02f, SIDE_WIDE - 0.42f, 0.02f, b->line);
    if (town) {
        ground_level[i] = node[i]; ground_level[i].y += exit_sunk(e, (float)u);
        ground_level[i + reach] = node[i + reach]; ground_level[i + reach].y += exit_sunk(e, (float)(u + reach));
        for (int side = -1; side <= 1; side += 2) {
            float f = (float)side;
            if (side > 0 && !right) continue;
            node = small_road;
            if (ramp) {
                panel_strip(i, f * SIDE_WIDE, 0, 0.98f, UV(WALL));
                strip(i, f * SIDE_WIDE, 0.98f, f * (SIDE_WIDE + 0.4f), 0.98f, b->wall_top);
            } else if (!park) {
                strip(i, f * SIDE_WIDE, 0, f * SIDE_WIDE, 0.14f, KERB); strip(i, f * SIDE_WIDE, 0.14f, f * (SIDE_WIDE + 2.4f), 0.14f, PAVEMENT);
                strip(i, f * (SIDE_WIDE + 2.4f), 0.14f, f * (SIDE_WIDE + 2.4f), -0.4f, KERB);
            }
            if (side > 0 && beside) continue;
            node = ground_level;
            strip(i, f * (park ? REST_HALF : SIDE_WIDE + (ramp ? 0.4f : 2.4f)), -7, f * 170, -7, b->ground);
        }
    } else {
        for (hand = -1; hand <= 1; hand += 2) {
            if (hand > 0 && !right) continue;
            edge = wide;
            layer = L_PLACE;
            if (ramp) panel_strip(i, hand * (SIDE_WIDE + 0.05f), 0, 0.98f, LAND[now.place].rail);
            if (now.place == PL_HOKKAIDO && !park) { Uv t = UV(HOKKAIDO_DRIFT); snow_edge(i, hand * (SIDE_WIDE + 0.05f), hand * (SIDE_WIDE - 0.7f), t); }
            if (hand > 0 && beside) continue;
            build_ground(i, now.place, 50, small_zone(id));
        }
    }
models:
    reach = 1;
    node = small_road;
    if (s < -10) return;
    u32 q = hash_u32((u32)id * 2654435761u);
    if (park) { park_things(e, i, u, s, right && side >= REST_HALF, b); node = small_road; }
    if (town) {
        if (!park && !(id % 6)) { int side = id % 12 ? 1 : -1; if (side < 0 || gap > 5) street_lamp(i, s, 0.1f, SIDE_WIDE + 0.8f, side, b); }
        bool low = exit_sunk(e, (float)u) > 0.8f * e->drop;
        for (int side = -1; side <= 1; side += 2) {
            u32 k = side < 0 ? q : q >> 12;
            if (side > 0 && gap < 9) continue;
            node = small_road;
            if (now.place == PL_TOKYO && low && !park && !((id + (side > 0)) & 1)) { /* a quiet street under the cherry trees */
                Pose t = PLAIN;
                t.yaw = (float)(k & 15) * 0.4f; t.sx = t.sy = t.sz = 0.86f + 0.04f * (float)(k >> 4 & 7);
                add(M_SAKURA, s, (float)side * (SIDE_WIDE + 2.9f), -0.1f, t);
            }
            bool neon = now.place == PL_OSAKA; /* a narrow street between the signs */
            if ((side > 0 && gap < (neon ? 20 : 34)) || (neon ? id & 1 : (id + (side > 0 ? 2 : 0)) % 3)) continue;
            ground_level[i] = node[i]; ground_level[i].y += exit_sunk(e, (float)u);
            ground_level[i + 1] = node[i + 1]; ground_level[i + 1].y += exit_sunk(e, (float)(u + 1));
            node = ground_level;
            add(now.place == PL_OSAKA ? SC(OS_BLOCK) + (int)(k % 5) : M_TOWER_A + (int)(k % 6), s, (float)side * (wide + (park && side < 0 && u < e->park + 8 ? 9 : 0) + (neon ? 9.6f : 12.5f) + (float)(k >> 3 & 3) * (neon ? 0.4f : 1.2f)), neon ? -7 : 0, PLAIN);
        }
        node = small_road;
        return;
    }
    if (!park && !(id % 12)) street_lamp(i, s, 0.1f, SIDE_WIDE + 0.9f, -1, b);
    int mid = e->len / 2 - u; /* a tunnel of gates over the road */
    bool gates = now.place == PL_KYOTO && e->kind == EX_KIND_COINS && mid > -9 && mid <= 9;
    if (gates && !(mid % 3)) add(SC(KY_TORII), s, 0, -0.1f, (Pose){ 0, 0, 0, 3.1f, 1.72f, 1.03f });
    for (hand = -1; hand <= 1 && !gates; hand += 2) {
        if (hand > 0 && gap < 40) continue;
        if (hand < 0 && e->kind == EX_KIND_REST && u > e->park && u < e->park + 8) continue; /* the restaurant stands there */
        edge = wide + 0.4f;
        u32 zone = small_zone(id);
        if (hand > 0 && beside) { /* they stand on the slope between the two roads, not at the height of the small one */
            for (int j = i; j <= i + 1; j++) { ground_level[j] = small_road[j]; ground_level[j].y -= LAND[now.place].gy + 0.1f; }
            node = ground_level; widest = 22; land_slope = (highway[i].y - small_road[i].y) / gap;
        }
        build_roadside(i, id, s, now.place, 10 + u % 80, zone, hand < 0 ? q : q >> 12);
        node = small_road; widest = 1000; land_slope = 0;
    }
    float land = gap - (wide - SIDE_WIDE); /* between the rail of the highway and this road or its car park */
    if (beside && land > 12 && !(e->kind == EX_KIND_REST && s > 110)) { /* a row along the highway too, as on its right side, as far as the one along the small road; nearer only where the car park has much to draw */
        for (int j = i; j <= i + 1; j++) { ground_level[j] = highway[j]; ground_level[j].y -= LAND[now.place].gy + 0.1f; }
        land_slope = (small_road[i].y - highway[i].y) / land;
        node = ground_level; widest = land < 40 ? land - 9 : land - 36; mirror = -1;
        hand = 1; edge = EDGE;
        light_models = true;
        build_roadside(i, id, s, now.place, 10 + (u + 21) % 48, small_zone(id), q >> 6);
        node = small_road; widest = 1000; mirror = 1; land_slope = 0; light_models = false;
    }
}
