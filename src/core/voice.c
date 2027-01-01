#include "voice.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "song.h"
#include "pack.h"
#include "places.h"

#define MAX_LINE 320
#define RING 32768 /* one second, power of two */
#define BLOCK 1024
#define barrier() __sync_synchronize()

typedef struct { char id[28], caption[60]; } Line;
static Line *line;
static int n_line;
static char dir[64];
static u32 rng = 1;

/* ---- game thread asks, radio thread decodes, mixer thread plays --------------------- */
static s16 *ring;
static volatile u32 ring_w, ring_r, ring_skip; /* sample counters; everything before ring_skip is dropped */
static volatile int asked_line;
static volatile u32 asked, done;               /* number of the last line asked for, and of the last one decoded to its end */
static char guest_path[112];                   /* asked_line -1: this file, or nothing when empty */
static u32 current;                            /* radio thread: the one being decoded */
static Song *song;

bool voice_decode(void) {
    static s16 b[BLOCK][2];
    if (!ring) return false;
    u32 want = asked;
    if (want != current) {
        barrier();
        char path[112];
        song_close(song);
        if (asked_line < 0) snprintf(path, sizeof path, "%s", guest_path);
        else snprintf(path, sizeof path, "%s/%s.ogg", dir, line[asked_line].id);
        ring_skip = ring_w;
        current = want;
        song = path[0] ? song_open(path, false) : NULL;
        if (!song) { done = want; return false; }
    }
    if (!song || RING - (ring_w - ring_r) < BLOCK) return false;
    int n = song_read(song, b, BLOCK);
    if (n <= 0) { song_close(song); song = NULL; barrier(); done = current; return true; }
    for (int i = 0; i < n; i++) ring[(ring_w + (u32)i) & (RING - 1)] = b[i][0];
    barrier();
    ring_w += (u32)n;
    return true;
}
int voice_mix(s16 *mono, int frames) {
    if (!ring) return 0;
    u32 skip = ring_skip, w = ring_w, r = ring_r;
    int n = 0;
    barrier();
    if ((int32_t)(skip - r) > 0) r = skip;
    while (n < frames && r != w) mono[n++] = ring[r++ & (RING - 1)];
    barrier();
    ring_r = r;
    return n;
}
static bool busy(void) { return asked != done || ring_r != ring_w; }
static bool guest; /* the last one who spoke was not Hinata */
bool voice_busy(void) { return busy(); }
static bool speaking(void) { return !guest && busy(); }

/* ---- which line ---------------------------------------------------------------------- */
static bool variant(int i, const char *id) {
    size_t n = strlen(id);
    return !strncmp(line[i].id, id, n) && (!line[i].id[n] || (line[i].id[n] == '_' && line[i].id[n + 1] >= '0' && line[i].id[n + 1] <= '9' && !line[i].id[n + 2]));
}
bool voice_has(const char *id) {
    for (int i = 0; i < n_line; i++) if (variant(i, id)) return true;
    return false;
}
bool voice_say(const char *id) {
    int found[10], n = 0;
    for (int i = 0; i < n_line && n < 10; i++) if (variant(i, id)) found[n++] = i;
    if (!n) return false;
    static int last = -1;
    int k = rng_int(&rng, n);
    if (n > 1 && found[k] == last) k = (k + 1) % n; /* not the same words twice in a row */
    asked_line = last = found[k];
    guest = false;
    barrier();
    asked++;
    return true;
}
const char *voice_caption(void) { return n_line && speaking() ? line[asked_line].caption : ""; }

/* ---- when ------------------------------------------------------------------------------ */
#define QUIET 9.0f /* seconds between two remarks during a run */
static char next[40];   /* what she will say when next_in runs out */
static float next_in;
static bool patient;    /* it waits until she has finished speaking */
static void soon(const char *id, float wait, bool after) {
    snprintf(next, sizeof next, "%s", id);
    next_in = wait;
    patient = after;
}
/* ---- small talk: the places and the best score ------------------------------------------------
 * It never cuts anybody, and is dropped when it has waited too long. */
#define PLACE_GAP 50.0f    /* seconds between two remarks on the places: at high speed they go by faster than that */
#define RECORD_MIN 5000    /* below this, the best score is not worth a remark during the run */
static char chat[40];
static float chat_left;    /* seconds before it is old news */
static bool held;
void voice_hold(bool on) { held = on; }
static void later(const char *id, float keep) { snprintf(chat, sizeof chat, "%s", id); chat_left = keep; }
static struct { int best, leg; float next_place; bool near, passed; } run;
static int leg_of(const Game *g) { /* along the highway: a detour does not count, see exits.h */
    const Exit *e = &g->exit;
    return route_leg((e->state == EX_ON ? e->from : (int)(g->dist / SEG_LEN)) - e->shift);
}
static void talk_new_run(const Game *g) {
    memset(&run, 0, sizeof run);
    run.best = g->best;
    run.leg = leg_of(g);
    run.next_place = g->time + 20;
    chat[0] = 0;
}
static void talk_step(const Game *g) {
    int leg = leg_of(g);
    bool record = run.best >= RECORD_MIN;
    if (record && !run.passed && g->score > run.best) { run.passed = run.near = true; later("record", 10); }
    else if (record && !run.near && g->score > run.best * 0.9f) { run.near = true; later("near", 6); }
    if (leg != run.leg) { /* out of the tunnel */
        run.leg = leg;
        if (!chat[0] && g->time >= run.next_place) {
            char id[40];
            snprintf(id, sizeof id, "place_%s", place_key(travel_stop(g, leg).place));
            later(id, 9);
        }
    }
    if (!chat[0]) return;
    if ((chat_left -= STEP) <= 0) { chat[0] = 0; return; }
    if (held || busy() || next[0] || g->police > 0 || g->hold > 0) return;
    if (!strncmp(chat, "place_", 6)) run.next_place = g->time + PLACE_GAP;
    voice_say(chat);
    chat[0] = 0;
}
void voice_step(const Game *g) {
    static State state = ST_TITLE;
    static int car = -1, livery, tried;
    static bool wardrobe;
    static float note_until, quiet, run_time;
    static bool started, best_said;
    static bool options;
    static int level;
    static int milestones; /* wrenches won with points that she has announced */
    if (!n_line) return;
    if (!started) { started = true; if (g->state == ST_TITLE) soon("title", 1.0f, false); }
    if (quiet > 0) quiet -= STEP;
    if (g->state != state || (g->state == ST_PLAY && g->time < run_time)) {
        State was = state;
        state = g->state;
        next[0] = 0;
        switch (state) {
        case ST_GARAGE: voice_say("garage"); car = garage.shown; livery = garage.livery[car]; note_until = garage.note_until; wardrobe = false; break;
        case ST_PAUSE: voice_say("pause"); break;
        case ST_PLAY: {
            const char *id = was == ST_PAUSE && g->time >= run_time /* not a new run */ ? "resume" : was == ST_DEAD && g->repairs > 0 && g->popup_type == PW_REPAIRED ? "repaired" : "go";
            if (!strcmp(id, "go")) talk_new_run(g);
            voice_say(id); quiet = 4; break;
        }
        case ST_DEAD: soon(g->end == END_BUSTED ? "busted" : "crash", 0.8f, false); best_said = false; break; /* after the noise */
        case ST_TITLE: break;
        }
    } else if (state == ST_GARAGE) {
        char id[40];
        if (garage.wardrobe != wardrobe) {
            wardrobe = garage.wardrobe;
            tried = garage.tried;
            next[0] = 0;
            if (wardrobe) voice_say("wardrobe");
        } else if (wardrobe && garage.tried != tried) {
            tried = garage.tried;
            snprintf(id, sizeof id, "outfit_%s", OUTFITS[tried].key);
            if (garage_hidden(tried)) next[0] = 0; else soon(id, 0.3f, false); /* she keeps the secret */
        } else if (garage.shown != car) { /* waits a little: not every name when the player flicks through the cars */
            car = garage.shown;
            livery = garage.livery[car];
            snprintf(id, sizeof id, "car_%s", CARS[car].key);
            if (garage_mystery(car)) next[0] = 0; else soon(id, 0.3f, false); /* she keeps the secret */
        } else if (garage.livery[car] != livery) {
            livery = garage.livery[car];
            snprintf(id, sizeof id, "livery_%s", LIVERIES[livery].file);
            if (livery) soon(id, 0.3f, false); else next[0] = 0;
        }
        if (g->events & EV_COIN) { next[0] = 0; voice_say(wardrobe ? "dressed" : "choose"); }
        static int card_said; /* the card just won: she speaks when it shows its face */
        const int face = garage.turned ? garage.reveal : 0;
        if (face != card_said) { card_said = face; if (face) { next[0] = 0; voice_say(face == 2 ? "card_secret" : "card"); } }
        if (garage.note != NOTE_NONE && garage.note_until != note_until) {
            static const char *const SAY[] = { "", "poor", "sure", "bought", "locked" }; /* order of GarageNote */
            static GarageNote last;
            note_until = garage.note_until;
            next[0] = 0;
            if (garage_mystery(garage.shown) && !wardrobe && !garage.tools) last = NOTE_NONE; /* not for sale: her lines speak of buying */
            else if (garage.reveal) next[0] = 0;
            else if (garage.note != last || !speaking()) voice_say(wardrobe && garage.note == NOTE_BOUGHT ? "dressed" : SAY[garage.note]);
            last = garage.note;
        }
    } else if (state == ST_PLAY) {
        u32 e = g->events;
        bool saved = (e & EV_SMASH) && g->popup_type == PW_SAVED && g->popup > 1.375f;
        bool wrench = (e & EV_POWER) && g->popup_type == PW_WRENCH;
        if (saved) { next[0] = 0; voice_say("saved"); quiet = QUIET; }
        else if (wrench) { soon("wrench", 0.35f, false); quiet = QUIET; }
        else if ((e & EV_POWER) && g->popup_type >= PW_REST && g->popup_type <= PW_REST_LAST) { /* chosen a few seconds after she has named the rest area */
            static const char *const GOT[RS_COUNT] = { "rest_coffee", "rest_ramen", "rest_fuel", "rest_cat" };
            if (!voice_guest_on()) { soon(GOT[g->popup_type - PW_REST], 0.25f, true); quiet = QUIET; }
        }
        else if (quiet <= 0 && !speaking() && !next[0]) { /* she lets the radio host finish, except for a warning */
            const char *id = e & EV_POWER ? (voice_guest_on() ? NULL : g->popup_type == PW_DETOUR ? "exit" : g->popup_type == PW_PARKING ? "rest" : g->popup_type == PW_MAGNET ? "magnet" : g->popup_type == PW_TURBO ? "turbo" :
                g->popup_type == PW_LETTER && g->letters == LETTERS_LEN - 1 ? "letter_last" : NULL) /* the other letters pass in silence */ : e & EV_SCRAPE ? "police" : NULL;
            if (id) { soon(id, 0.35f, false); quiet = QUIET; }
        }
        talk_step(g);
    } else if (state == ST_DEAD && g->new_best && !best_said && !next[0]) {
        best_said = true;
        soon(run.best >= RECORD_MIN && g->score >= run.best * 1.5f ? "best_big" : "best", 0.2f, true);
    } else if (state == ST_DEAD && !best_said && !next[0] && run.best >= RECORD_MIN && g->score >= run.best * 0.9f && g->score <= run.best) {
        best_said = true;
        soon("almost", 0.2f, true);
    } else if (state == ST_DEAD && g->milestones > milestones && !next[0]) {
        milestones = g->milestones;
        soon("wrench", 0.2f, true);
    }
    bool open = menu_page(g) == MP_OPTIONS;
    if (open && (!options || garage.volume[VOL_VOICE] != level)) soon("options", options ? 0.3f : 0.1f, false); /* again at the new volume */
    options = open;
    level = garage.volume[VOL_VOICE];
    if (g->milestones < milestones) milestones = g->milestones; /* a new run */
    run_time = g->time;
    if (next[0] && (next_in -= STEP) <= 0 && !(patient && speaking())) { voice_say(next); next[0] = 0; }
}

/* ---- the radio host, between two of her lines --------------------------------------------- */
bool voice_guest_on(void) { return guest && busy(); }
bool voice_guest(const char *path) {
    if (!n_line || busy() || next[0]) return false; /* busy: the radio thread may still be reading the last path */
    snprintf(guest_path, sizeof guest_path, "%s", path);
    guest = true;
    asked_line = -1;
    barrier();
    asked++;
    return true;
}
void voice_guest_stop(void) {
    if (!voice_guest_on() || !guest_path[0]) return;
    guest_path[0] = 0;
    barrier();
    asked++;
}

/* ---- life cycle -------------------------------------------------------------------------- */
bool voice_init(const char *voice_dir, u32 seed) {
    char path[96], s[160];
    rng = seed ? seed : 1;
    if (!voice_dir) return false;
    snprintf(dir, sizeof dir, "%s", voice_dir);
    snprintf(path, sizeof path, "%s/voice.txt", dir);
    FILE *f = pack_text(path);
    if (!f) return false;
    line = calloc(MAX_LINE, sizeof *line);
    ring = calloc(RING, sizeof *ring);
    while (line && ring && n_line < MAX_LINE && fgets(s, sizeof s, f)) { /* id|caption */
        s[strcspn(s, "\r\n")] = 0;
        char *bar = strchr(s, '|');
        if (!bar) continue;
        *bar = 0;
        snprintf(line[n_line].id, sizeof line->id, "%.27s", s);
        snprintf(line[n_line++].caption, sizeof line->caption, "%.59s", bar + 1);
    }
    fclose(f);
    return n_line > 0;
}
void voice_exit(void) {
    song_close(song);
    song = NULL;
    n_line = 0;
    free(line); free(ring);
    line = NULL; ring = NULL;
}
