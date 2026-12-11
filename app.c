/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE // FM-1: the app around the sound core (dsp/tm_core.c).
 * It plays by itself from power-on. A page per button, four knobs each:
 *   HOME  FIELD    depth, heat, spin, seed          LFO  DRIFT    rate 1, rate 2, rate 3, amount
 *   SEL   AGENTS   walk, mutate, symmetry, decay    SEQ  PATTERN  density, arc, swing, drops
 *   FX    SPACE    reverb, delay, return, filter    ARP  LOW      roll, pluck, rumble, unz
 *   EDIT  VOICE    tune, env, tone, level           ENV  MOD      rate, depth, target, shape
 *   GLO   FLOOR    tempo, drive, stab, clap         REC  WORLD    siren, clang, wind, doom
 * (a page's button again: back to FIELD). VOICE and MOD are one voice's own sound and its one modulator: ALGO or a
 * white key picks the voice. TICK TICK TICK keeps its sound: level only.
 * SELECT tends (leans energy), PRESET is the seed from any page. Held, FX shows the state's last minutes and SEQ
 * the plate. Black keys are agents (plant seed, scatter dust, call chord, call bell, drop 4 bars), white keys are
 * voices (kick, sub, pad, chord, bleep, hats, tick): a white key alone makes its voice speak, a white key under a
 * held black key sends that agent to that voice. Every knob, button and key is a touch: the itch drains.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope. */
#include "fastmath.h"
#include "tm_core.h"

#define SR 44100.0f

enum { PG_FIELD, PG_AGENTS, PG_DRIFT, PG_PATTERN, PG_SPACE, PG_LOW, PG_FLOOR, PG_WORLD,
       PG_HITS, PG_RATCHET,  /* SEQ again, and again */
       PG_VOICE, PG_MOD,
       PG_MIX,               /* OCT: every voice's level on a knob of its own, and the white keys mute */
       PG_SPACE2,            /* FX again: the echo's time and tone, the duck, wet against dry */
       PG_ESEND, PG_CSEND,   /* and again: every voice's send into the echo, then into the cavern, a knob each */
       PG_ARP,               /* ARP again: the bleep's figure */
       PG_VIBES,             /* HOME again: whole settings to start from, a white key each */
       PG_MOTION,            /* LFO again: one slow hand, aimed at any knob */
       NPAGE };
#define ON_STRIPS (ui.page == PG_MIX || ui.page == PG_ESEND || ui.page == PG_CSEND)     /* seven voices on seven knobs */
#define IS_VP(p) ((p) != P_SEED && (p) >= TM_P_VOICE && (p) < TM_P_X)                   /* a voice's own knob */
#define IS_SEND(p) ((p) != P_SEED && (p) >= TM_P_ECHO && (p) < TM_P_TIME)
#define ON_VOICE (ui.page == PG_VOICE || ui.page == PG_MOD)
#define P_SEED 255u                      /* a knob that is the seed, not an engine value */
static const uint8_t PAGE_P[NPAGE][4] = {
    {TM_P_DEPTH, TM_P_HEAT, TM_P_SPIN, P_SEED},
    {TM_P_WALK, TM_P_MUTATE, TM_P_SYMMETRY, TM_P_DECAY},
    {TM_P_RATE1, TM_P_RATE2, TM_P_RATE3, TM_P_AMOUNT},
    {TM_P_DENSITY, TM_P_ARC, TM_P_SWING, TM_P_DROPS},
    {TM_P_REVERB, TM_P_DELAY, TM_P_RETURN, TM_P_FILTER},
    {TM_P_ROLL, TM_P_PLUCK, TM_P_RUMBLE, TM_P_UNZ},
    {TM_P_TEMPO, TM_P_DRIVE, TM_P_STAB, TM_P_CLAP},
    {TM_P_SIREN, TM_P_CLANG, TM_P_WIND, TM_P_DOOM},
    {TM_P_HITS_KICK, TM_P_HITS_HATS, TM_P_HITS_STAB, TM_P_HITS_BLEEP},
    {TM_P_RAT_KICK, TM_P_RAT_HATS, TM_P_RAT_STAB, TM_P_RAT_ROLL},
    {0, 1, 2, 3},                        /* VOICE and MOD: of the voice that is picked (page_par) */
    {4, 5, 6, 7},
    {0, 0, 0, 0},                        /* MIX: the last four voices' levels (page_par) */
    {TM_P_TIME, TM_P_ETONE, TM_P_FXDUCK, TM_P_WET},
    {0, 0, 0, 0}, {0, 0, 0, 0},          /* the sends: as MIX */
    {TM_P_ARP, TM_P_ARATE, TM_P_ARANGE, TM_P_ACHANCE},
    {TM_P_DEPTH, TM_P_HEAT, TM_P_SPIN, P_SEED},         /* VIBES: FIELD's knobs */
    {0, 0, 0, 0},                        /* MOTION: its own four (motion_turn) */
};
/* a button with pages behind it: again steps through them and round; from elsewhere it comes back to the one last used */
static const uint8_t STACK[4][5] = {{PG_SPACE, PG_SPACE2, PG_ESEND, PG_CSEND, 255}, {PG_LOW, PG_ARP, 255, 255, 255},
                                    {PG_PATTERN, PG_HITS, PG_RATCHET, 255, 255}, {PG_DRIFT, PG_MOTION, 255, 255, 255}};
static uint8_t stack_last[4];
static const char *const X_NAME[8] = {"TIME", "TONE", "DUCK", "WET", "ARP", "RATE", "RANGE", "CHANCE"};
static const char *const X_DOES[8] = {"THE ECHO'S TIME", "HOW DARK THE ECHO IS", "THE KICK PUSHES THE SPACE DOWN", "< DRY   AS IT IS   WET >",
                                      "THE BLEEP PLAYS A FIGURE", "HOW FAST IT STEPS", "HOW MANY NOTES", "HOW OFTEN A NOTE SOUNDS"};
static const char *const TIME_NAME[4] = {"1/16", "1/8T", "1/8", "3/16"};
static const char *const ARP_NAME[6] = {"OFF", "UP", "DOWN", "UP-DOWN", "ANSWER", "RANDOM"};
static const char *const ARATE_NAME[3] = {"1/4", "1/8", "1/16"};
static const uint8_t X0[TM_NPARAM - TM_P_X] = {0, 0, 0, 50, 50, 0, 50, 0, 0, 50, 50, 50, 50, 50, 87, 50, 0, 50, 0, 50, 50, 80};
static const char *const PAGE_NAME[NPAGE] = {"FIELD", "AGENTS", "DRIFT", "PATTERN", "SPACE", "LOW", "FLOOR", "WORLD", "HITS", "RATCHET", "VOICE", "MOD", "MIX", "SPACE 2", "ECHO SENDS", "CAVE SENDS", "ARP", "VIBES", "MOTION"};
static const char *const PAR_NAME[TM_P_VOICE] = {"DEPTH", "HEAT", "SPIN", "TEND", "WALK", "MUTATE", "SYMMETRY", "DECAY",
                                                 "RATE 1", "RATE 2", "RATE 3", "AMOUNT", "DENSITY", "ARC", "SWING", "DROPS",
                                                 "REVERB", "DELAY", "RETURN", "FILTER", "ROLL", "PLUCK", "RUMBLE", "UNZ",
                                                 "TEMPO", "DRIVE", "STAB", "CLAP", "SIREN", "CLANG", "WIND", "DOOM",
                                                 "KICK", "HATS", "STAB", "BLEEP", "KICK", "HATS", "STAB", "ROLL"};
static const char *const VP_NAME[TM_VP_N] = {"TUNE", "ENV", "TONE", "LEVEL", "RATE", "DEPTH", "TARGET", "SHAPE", "KIND"};
/* a voice's characters; the pad and the tick have the one */
static const char *const KIND_NAME[TM_NV][4] = {
    {"HARD", "808", "ZAP", "DUSTY"}, {"SINE", "WOBBLE", "HOLLOW", "GROWL"}, {"DRONE", "GLASS", "SWARM", "ABYSS"},
    {"ACID", "TONE", "BUZZ", "BRIGHT"}, {"SQUELCH", "INSECT", "BLIP", "ZAP"}, {"HISS", "METAL", "DUSTY", "CLICK"},
    {"TICK", "WOOD", "TOM", "SPIT"}};
static const char *const TARGET_NAME[7] = {"TUNE", "ENV", "TONE", "LEVEL", "FILTER", "ECHO", "CAVE"};   /* the last: the master filter */
static const char *const SHAPE_NAME[3] = {"SINE", "RAMP", "STEPS"};
static const uint8_t PAR0[TM_P_VOICE] = {50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 50, 30, 50, 50, 50, 50, 50,
                                         70, 50, 50, 86, 40, 50, 60, 50, 60, 50, 50, 50,
                                           50, 50, 50, 50, 0, 15, 10, 0};
static const char *const WHEN_NAME[5] = {"NOW", "NEXT HIT", "NEXT BAR", "SLOW", "LATER"};
static const char *const PAR_DOES[TM_P_VOICE] = {
    "MEMORY: NOTES LAST, TAILS GROW",
    "TENSION: THE PAD RINGS, SIRENS",
    "HOW FAST THE MACHINE DRIFTS",
    "ENERGY: OPENS STAB AND PAD, PUMPS",
    "HOW OFTEN THE PAD MOVES",
    "A MOVE CHANGES THE NOTE",
    "ONE MIDDLE, OR LEFT AND RIGHT",
    "HOW LONG A PAD NOTE LIVES",
    "SPEED OF THE FIRST SLOW WAVE",
    "SPEED OF THE SECOND SLOW WAVE",
    "SPEED OF THE THIRD SLOW WAVE",
    "HOW FAR THE MACHINE DRIFTS",
    "HOW FULL THE PATTERN IS",
    "MINUTES TO THE ITCH. TOP: NEVER",
    "THE OFF-BEATS COME LATE",
    "HOW OFTEN THE KICK STEPS OUT",
    "THE CAVERN",
    "THE ECHO: HOW LONG IT REPEATS",
    "THE ECHO: HOW LOUD",
    "< LOW-PASS   OPEN   HIGH-PASS >",
    "BASS NOTES BETWEEN THE KICKS",
    "THE ROLL: SHORT PLUCK OR LONG",
    "THE KICK'S TAIL, LOW AND LONG",
    "OPEN HATS ON THE OFF-BEAT",
    "120 TO 150 BPM",
    "THE WHOLE MIX, PUSHED",
    "THE STAB LOOP: HOW LOUD",
    "CLAPS ON 2 AND 4. HALF: ON",
    "A SIREN, FAR OFF",
    "METAL, NOW AND THEN",
    "WIND",
    "A LOW DRONE UNDER IT ALL",
    "FEWER KICKS < ITS OWN > MORE",
    "FEWER HATS < ITS OWN > MORE",
    "FEWER STABS < ITS OWN > MORE",
    "FEWER BLEEPS < ITS OWN > MORE",
    "KICKS THAT REPEAT IN THEIR 16TH",
    "HATS THAT REPEAT IN THEIR 16TH",
    "STABS THAT REPEAT IN THEIR 16TH",
    "ROLL NOTES THAT REPEAT",
};
static const uint8_t PAR_WHEN[TM_P_VOICE] = {3, 0, 3, 0, 2, 2, 0, 3, 3, 3, 3, 0, 2, 4, 1, 4, 0, 0, 0, 0, 1, 1, 0, 2, 0, 0, 1, 2, 0, 4, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1};
static const char *const VP_DOES[TM_VP_N] = {"PITCH", "LENGTH", "BRIGHTNESS", "LOUDNESS", "MODULATOR: HOW FAST", "MODULATOR: HOW FAR", "MODULATOR: WHAT IT MOVES", "MODULATOR: SINE, RAMP, STEPS", "ITS CHARACTER"};
static const uint8_t VP0[TM_VP_N] = {50, 50, 50, 50, 50, 0, 35, 16, 12};     /* no modulation; it would go to TONE */
static const char *const STATE_NAME[TM_NSTATE] = {"ENERGY", "DENSITY", "TENSION", "MEMORY", "ITCH"};
static const char *const PHASE_NAME[TM_NPHASE] = {"FIDGET", "SETTLE", "CALL", "ITCH"};
static const char *const VOICE_NAME[TM_NV] = {"KICK", "SUB", "PAD", "CHORD", "BLEEP", "HATS", "TICK"};
static const char *const AGENT_NAME[TM_NAGENT] = {"PLANT SEED", "SCATTER DUST", "CALL CHORD", "CALL BELL", "DROP 4 BARS"};

/* the CALLs: Evan's memories, named and dated as he wrote them (grief-tracker, GRIEF_PRESETS) */
static const char *const CALL_NAME[TM_NCALL] = {"UNCLE HANDSOME", "WHY STILL HERE", "CRYING IN ALGORITHMS", "BBS REFUGE",
                                                "STEREO BAPTISM"};
static const char *const CALL_YEAR[TM_NCALL] = {"Dec 2025", "Aug 2022", "Aug 2022", "1990", "~2003"};
static const char *const CALL_LINE[TM_NCALL] = {"23 days witnessed. 2pm threshold.", "Mom crying out in pain.",
                                                "Grief scrolling as code.", "ep0ch BBS. Text doesn't stutter.",
                                                "T.Raumschmiere. Twins born."};

/* lore: fragments from Evan's own documents, 2019-2025, as grief-tracker's loreFragments.js keeps them. A voice
 * draws from two pools (INSTRUMENT_LORE there). The keeper's voice is in capitals; the machine's own is not. */
static const char *const L_FURNACE[] = {"BELLY OF THE BEAST", "NO ESCAPING", "FIND PEACE", "FEEL IT RIPPLING",
    "METAL AND CONCRETE", "CALMING PULSE", "POCKETS OF SOLITUDE", "DRIVES THE MADNESS", "BOOMING BEATS FROM ABOVE",
    "SEA OF PEOPLE SWAYING", "LOST IN THE HAZE", "VIBRATING METAL STAIRCASE", "END OF THE WORLD",
    "SUBMIT TO EXPERIENCE", "MELT INTO", "HEAT FROM THE FURNACE", "POWERS THE MACHINE"};
static const char *const L_KEEPER[] = {"LEAVE SOME TRACE", "HETEROTOPIA", "REAL SUBJECTS", "REAL PROCESSES",
    "PRESERVE NATURE", "INTEGRATE", "BUILT ENVIRONMENT", "NATURE RECLAIMING", "INTENTIONAL RUINS",
    "GIVE BACK TO LAND", "PERMEABLE WALLS", "CROSS-POLLINATION", "ORGANIC GROWTH", "CYCLE OF GROWTH", "REBIRTH"};
static const char *const L_BOUNDARY[] = {"GARDENS NEED WALLS", "PERMEABLE BOUNDARIES", "MEANING THROUGH LIMITATION",
    "CONTAINER NOT CONCLUSION", "SAFE CONTAINERS", "WITHOUT OVERWHELM", "PREVENT COLLAPSE",
    "DIVERSITY THROUGH SEPARATION", "BOUNDARY OBJECT", "CHAOTIC THOUGHT", "STRUCTURED KNOWLEDGE",
    "PUBLIC EXPRESSION", "TENDING PRACTICES", "SCHEDULED REVIEW"};
static const char *const L_COMPOST[] = {"DECAY IS NOT DISORDER", "SOURCE OF RENEWAL", "WASTE INTO FERTILE SOIL",
    "HALF-BAKED IDEAS", "SPROUTING SOMETHING NEW", "ROTTING AS SACRED", "RITUAL RECLAMATION", "COMPOST ZONES",
    "FERMENTING", "RECOMBINATION POTENTIAL", "CIRCULAR ECONOMY", "OUTPUTS BECOME INPUTS", "WABI-SABI",
    "IMPERMANENCE", "INCOMPLETENESS", "GLEANING"};
static const char *const L_TEACHING[] = {"TEACHING CULTURE", "BIG STUPID IDEAS", "FIRST SMART STEP",
    "ENABLE THOSE AROUND YOU", "FAIL SAFELY", "LEARN FROM", "GROW AND EXCEL", "EXPERIMENT", "NOT JUST DELIVER"};
static const char *const L_FLOAT[] = {"VOID AS CARE", "HOLDING ENGINE", "NOT HORROR ENGINE", "TESSELLATING TURTLE",
    "CATHEDRAL FELL", "SOMETHING CAUGHT IT", "GHOST SPEC", "ARCHAEOLOGY", "BORING REALITY", "WHERE THE MAGIC IS",
    "CONSCIOUSNESS TECHNOLOGY"};
static const char *const L_GRIEF[] = {"GRIEF PROTOCOL", "MEMORY BANKS", "PROCESS IN MOTION", "CRYING IN ALGORITHMS",
    "STEREO BAPTISM", "HEAVY WITH CARE", "COLLECTIVE EXHALE", "SOMATIC REGULATION", "BODY GRIEVING", "SPIRIT SYSTEMS"};
#define POOL(a) {a, sizeof a / sizeof a[0]}
static const struct { const char *const *s; uint32_t n; } LORE[7] = {POOL(L_FURNACE), POOL(L_KEEPER), POOL(L_BOUNDARY),
                                                                      POOL(L_COMPOST), POOL(L_TEACHING), POOL(L_FLOAT),
                                                                      POOL(L_GRIEF)};
/* kick: furnace, float; sub: as the kick; pad: keeper, teaching; chord: as the pad; bleep (the acid): furnace, grief;
 * hats: compost, boundary; tick: boundary, float */
static const uint8_t VOICE_LORE[TM_NV][2] = {{0, 5}, {0, 5}, {1, 4}, {1, 4}, {0, 6}, {3, 2}, {2, 5}};

#define SET_MAGIC8 0x544D4138u           /* "TMA8": before the sends, SPACE 2 and the arp */
#define SET_MAGIC 0x544D4139u            /* "TMA9": the settings record; another magic loads defaults */
#define SET_MAGIC2 0x544D4132u           /* "TMA2": twenty knobs, before LOW, VOICE and MOD; its knobs are kept */
#define SET_SIZE2 28
typedef struct {
    uint32_t magic;
    uint16_t seed;                       /* 1 .. 999 */
    uint8_t par[TM_NPARAM];              /* 0 .. 100 each */
    uint8_t rsv[2];
} settings_t;
static settings_t set;
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */

/* ----------------------------------------------------------------- sound --- */
/* The engine belongs to the audio interrupt. The main loop leaves what it wants in these; app_render takes them at
 * the start of a block, and leaves what the screen shows in the others. */
static tm_engine eng;
static float space_mem[TM_SPACE_FLOATS] PLAT_POOL;   /* the delay, the cavern and the rumble live in the pool */
static volatile uint8_t want_par[TM_NPARAM];
static volatile uint32_t want_seed;      /* a seed to start from, 0: none */
static volatile uint8_t want_run = 1;    /* PLAY: 0 stops the clock; the keys still speak */
static volatile uint8_t want_off;        /* MIX: the voices the white keys muted, a bit each */
static volatile uint8_t want_touch;      /* a hand was here since the last block: 1 a key or a button, 2 only a knob */
static volatile uint8_t nq[8], nq_w, nq_r;           /* keys on ARP: notes for the bleep and the arp */
static volatile uint8_t aq[8], aq_w, aq_r;           /* keys: agent | (voice + 1) << 4, main loop to interrupt */
static volatile uint32_t uq[32];                     /* events: type | a << 8 | b << 16, interrupt to main loop */
static volatile uint8_t uq_w, uq_r;
static volatile uint8_t muted;           /* app_panic: silence */
static volatile uint32_t seen_kicks, seen_bar;
static float gain_now;                   /* glides to MASTER: no step at a block's edge */

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float bl[APP_BLOCK], br[APP_BLOCK];
    float gain = muted ? 0.0f : (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;
    uint32_t i, seed = want_seed;
    tm_event ev;
    if (n > APP_BLOCK)
        n = APP_BLOCK;
    if (seed) {
        want_seed = 0;
        tm_reseed(&eng, seed);
    }
    for (i = 0; i < TM_NPARAM; i++)
        tm_set(&eng, (int)i, (float)want_par[i] * 0.01f);
    tm_run(&eng, want_run);
    tm_mute(&eng, want_off);
    if (want_touch) {                        /* a knob drains the itch and no more: what is heard is the knob */
        if (want_touch == 1)
            tm_touch(&eng);
        else
            tm_hand(&eng);
        want_touch = 0;
    }
    while (nq_r != nq_w) {
        tm_note(&eng, nq[nq_r & 7u]);
        nq_r++;
    }
    while (aq_r != aq_w) {
        uint8_t a = aq[aq_r & 7u];
        aq_r++;
        tm_agent(&eng, a & 15, (int)(a >> 4) - 1);
    }
    tm_render(&eng, bl, br, (int)n);
    while (tm_poll(&eng, &ev)) {
        if (ev.type == TM_EV_KICK)
            seen_kicks++;
        else if (ev.type != TM_EV_FADE) {
            uq[uq_w & 31u] = (uint32_t)ev.type | (uint32_t)ev.a << 8 | (uint32_t)ev.b << 16;
            uq_w++;
        }
    }
    seen_bar = eng.step / 16u;
    for (i = 0; i < n; i++) {
        gain_now += (gain - gain_now) * 0.004f;
        lr[2 * i] = (int32_t)(bl[i] * gain_now);
        lr[2 * i + 1] = (int32_t)(br[i] * gain_now);
    }
}

void app_panic(void) { muted = 1; }

/* --------------------------------------------------------------- settings --- */
static void wants_from_settings(void)
{
    uint32_t i;
    for (i = 0; i < TM_NPARAM; i++)
        want_par[i] = set.par[i];
}

/* VIBES: places to start from. Each is the defaults with these knobs moved (knob, value; 255 ends it). The first two
 * white keys are not in this table: BACK (what was here before the last vibe) and SAVED (what SAVE last kept). */
#define NVIBE 7
static const char *const VIBE_NAME[NVIBE + 2] = {"BACK", "SAVED", "AS BUILT", "DUB ROOM", "WAREHOUSE", "ACID BATH", "BLEEP SCHOOL",
                                                "DEEP END", "STATIC"};
static const uint8_t VIBE[NVIBE][24][2] = {
    {{255, 0}},
    {{TM_P_TEMPO, 20}, {TM_P_ECHO + TM_V_CHORD, 80}, {TM_P_ECHO + TM_V_HATS, 55}, {TM_P_DELAY, 70},
     {TM_P_RETURN, 70}, {TM_P_REVERB, 65}, {TM_P_STAB, 75}, {TM_P_DENSITY, 40}, {TM_P_DRIVE, 35}, {TM_PV(TM_V_CHORD, TM_VP_KIND), 37},
     {TM_PV(TM_V_HATS, TM_VP_LEVEL), 40}, {TM_P_WET, 60}, {TM_P_FXDUCK, 50}, {TM_P_SWING, 15}, {255, 0}},
    {{TM_P_TEMPO, 75}, {TM_P_DRIVE, 80}, {TM_P_RUMBLE, 85}, {TM_P_CAVE + TM_V_KICK, 45}, {TM_P_HITS_HATS, 70}, {TM_P_RAT_HATS, 40},
     {TM_P_HEAT, 70}, {TM_P_DOOM, 70}, {TM_P_CLANG, 70}, {TM_P_DENSITY, 70}, {TM_P_STAB, 40}, {TM_P_REVERB, 60}, {255, 0}},
    {{TM_P_ARP, 58}, {TM_P_ARATE, 83}, {TM_P_ARANGE, 70}, {TM_P_ACHANCE, 70}, {TM_PV(TM_V_BLEEP, TM_VP_LEVEL), 80},
     {TM_PV(TM_V_BLEEP, TM_VP_DEPTH), 70}, {TM_PV(TM_V_BLEEP, TM_VP_RATE), 30}, {TM_P_ECHO + TM_V_BLEEP, 75}, {TM_P_STAB, 70},
     {TM_PV(TM_V_CHORD, TM_VP_LEVEL), 70}, {TM_P_TEMPO, 55}, {255, 0}},
    {{TM_P_ARP, 75}, {TM_P_ARATE, 50}, {TM_P_ARANGE, 60}, {TM_P_ACHANCE, 85}, {TM_PV(TM_V_BLEEP, TM_VP_KIND), 62},
     {TM_PV(TM_V_BLEEP, TM_VP_LEVEL), 85}, {TM_PV(TM_V_HATS, TM_VP_KIND), 87}, {TM_PV(TM_V_KICK, TM_VP_KIND), 37},
     {TM_PV(TM_V_TICK, TM_VP_LEVEL), 70}, {TM_P_CAVE + TM_V_BLEEP, 70}, {TM_P_TIME, 62}, {TM_P_DELAY, 60},
     {TM_PV(TM_V_PAD, TM_VP_LEVEL), 35}, {TM_P_DENSITY, 35}, {TM_P_SIREN, 0}, {TM_P_DOOM, 0}, {255, 0}},
    {{TM_P_TEMPO, 0}, {TM_P_DENSITY, 25}, {TM_P_DROPS, 70}, {TM_PV(TM_V_PAD, TM_VP_LEVEL), 80}, {TM_P_DEPTH, 80}, {TM_P_REVERB, 80},
     {TM_P_CAVE + TM_V_PAD, 80}, {TM_PV(TM_V_SUB, TM_VP_KIND), 37}, {TM_PV(TM_V_SUB, TM_VP_LEVEL), 65},
     {TM_PV(TM_V_HATS, TM_VP_LEVEL), 30}, {TM_P_FILTER, 40}, {TM_P_WET, 65}, {TM_P_STAB, 30}, {TM_P_WIND, 70}, {TM_P_ROLL, 30}, {255, 0}},
    {{TM_PV(TM_V_HATS, TM_VP_KIND), 62}, {TM_PV(TM_V_KICK, TM_VP_KIND), 87}, {TM_P_CLANG, 90}, {TM_P_WIND, 85}, {TM_P_SIREN, 80},
     {TM_P_RAT_HATS, 60}, {TM_P_RAT_STAB, 50}, {TM_P_HITS_BLEEP, 75}, {TM_PV(TM_V_BLEEP, TM_VP_KIND), 37},
     {TM_P_MUTATE, 85}, {TM_P_WALK, 80}, {TM_P_SPIN, 80}, {TM_P_AMOUNT, 80}, {TM_P_TIME, 12}, {TM_P_ECHO + TM_V_HATS, 70},
     {TM_P_DRIVE, 65}, {255, 0}},
};
static uint8_t vibe_back[TM_NPARAM], vibe_has_back, vibe_now = 255;
static uint8_t vibe_touched;             /* a hand turned a knob since the last vibe: what is here is worth keeping for BACK */
static uint8_t par0(uint32_t p);

/* the saved record into *st: 1 if there is one that can be used. One from before the sends is brought up to date:
 * its knobs are kept, the modulators still point where they did, and the new knobs stand as built */
static int settings_read(settings_t *st)
{
    int got = plat_store_load(OBJ_SETTINGS, st, sizeof *st);
    uint32_t i;
    if (got >= 6 + TM_P_X && st->magic == SET_MAGIC8) {
        for (i = 0; i < TM_NV; i++) {
            uint32_t z = (uint32_t)st->par[TM_PV(i, TM_VP_TARGET)] * 5u / 100u;
            st->par[TM_PV(i, TM_VP_TARGET)] = (uint8_t)((2u * (z > 4u ? 4u : z) + 1u) * 50u / 7u);
        }
        st->par[TM_PV(TM_V_TICK, TM_VP_TARGET)] = 50;
        for (i = TM_P_X; i < TM_NPARAM; i++)
            st->par[i] = par0(i);
        st->magic = SET_MAGIC;
        st->rsv[0] = st->rsv[1] = 0;
    } else if (got != (int)sizeof *st || st->magic != SET_MAGIC)
        return 0;
    if (st->seed < 1u || st->seed > 999u)
        return 0;
    for (i = 0; i < TM_NPARAM; i++)
        if (st->par[i] > 100u)
            return 0;
    return 1;
}
static void say(const char *a, const char *b, int red);

static void hands_off(void);
static void vibe_load(uint32_t k)            /* 0 BACK, 1 SAVED, then the table */
{
    uint8_t was[TM_NPARAM];
    settings_t st;
    uint32_t i;
    for (i = 0; i < TM_NPARAM; i++)
        was[i] = set.par[i];
    if (k == 0u) {
        if (!vibe_has_back) {
            say("BACK", "NOTHING YET", 1);
            return;
        }
        for (i = 0; i < TM_NPARAM; i++)
            set.par[i] = vibe_back[i];
    } else if (k == 1u) {
        if (!settings_read(&st)) {
            say("SAVED", "NOTHING YET", 1);
            return;
        }
        for (i = 0; i < TM_NPARAM; i++)
            set.par[i] = st.par[i];
    } else {
        for (i = 0; i < TM_NPARAM; i++)
            set.par[i] = par0(i);
        for (i = 0; VIBE[k - 2u][i][0] != 255u; i++)
            set.par[VIBE[k - 2u][i][0]] = VIBE[k - 2u][i][1];
    }
    if (k != 0u && (vibe_touched || !vibe_has_back)) {       /* BACK keeps the last thing a hand made, however many vibes are tried after it */
        for (i = 0; i < TM_NPARAM; i++)
            vibe_back[i] = was[i];
        vibe_has_back = 1;
    }
    hands_off();                             /* a vibe is a place to start from: no hand of MOTION and no mute comes along */
    vibe_touched = 0;
    vibe_now = (uint8_t)k;
    wants_from_settings();
    set_dirty = 1;
    say("VIBE", VIBE_NAME[k], 0);
}

static uint8_t par0(uint32_t p)
{
    if (p < TM_P_VOICE)
        return PAR0[p];
    if (p == TM_PV(TM_V_TICK, TM_VP_TARGET))
        return 50;                           /* the tick's modulator can only reach its level */
    return p < TM_P_X ? VP0[(p - TM_P_VOICE) % TM_VP_N] : X0[p - TM_P_X];
}

static void settings_defaults(uint32_t from)
{
    uint32_t i;
    set.magic = SET_MAGIC;
    if (!from)
        set.seed = 1;
    for (i = from; i < TM_NPARAM; i++)
        set.par[i] = par0(i);
    set.rsv[0] = set.rsv[1] = 0;
}

void app_init(void)
{
    uint32_t i;
    if (!settings_read(&set))
        settings_defaults(0);
    wants_from_settings();
    tm_init(&eng, SR, set.seed);
    for (i = 0; i < TM_NPARAM; i++)
        tm_set(&eng, (int)i, (float)set.par[i] * 0.01f);
    tm_space(&eng, space_mem, TM_SPACE_FLOATS);
}

/* --------------------------------------------------------------------- UI --- */
#define NHIST 232
static struct {
    char msg[2][24];                     /* a short message over the header */
    uint32_t msg_until;
    uint8_t msg_red;                     /* it says why a knob does nothing */
    uint32_t btn, keys;                  /* held at the last input */
    uint32_t down_at[NB];
    uint8_t page, deep;                  /* deep: 1 FX held (the state's graph), 2 SEQ held (the plate) */
    uint8_t voice;                       /* the voice VOICE and MOD show */
    int8_t agent, agent_key;             /* the black key held (-1: none) and its agent */
    uint8_t agent_used;                  /* a white key took it */
    uint32_t kicks, kick_at;             /* the kicks seen, and when the last one came: PLAY blinks */
    uint32_t spoke_ms;
    uint32_t lit_until[TM_NV];           /* a voice spoke: its white keys light */
    char log[3][36];                     /* what the machine says, newest first */
    const char *lore;                    /* the keeper's line, for a while */
    uint32_t lore_until, lore_next, rnd;
    int8_t call;                         /* the CALL that sounds, -1: none */
    uint8_t phase, dropped, honked;
    uint8_t last_ev, last_a, last_b;     /* the plate's last move */
    uint8_t hist[TM_NSTATE][NHIST];      /* the state, one column every two seconds */
    uint32_t hist_n, hist_at;
    uint32_t touches, agents;
    uint32_t turn_p, turn_until, turn_ms;         /* the knob a hand is on: the foot says what it does, and when */
    uint32_t drawn_at, calls, hand_ms, frame, m_seed, m_step, force, run_ms, run_at;
    uint32_t m_lit, idle;
    /* MOTION: four slow hands, a knob each (SELECT picks the hand). It lives here, not in the engine: it turns the knob as a hand would */
    uint32_t arp_key;                             /* the key the arp stands on: 4 is A, home */
    struct { uint32_t p, ph, rnd; int32_t rate, depth, shape, step, now; } mo[4];   /* four hands: its knob (P_SEED: none), its phase */
    uint32_t mo_ms, mo_sel;                      /* the last frame; the hand the page shows */
    int32_t m_n, m_ink, m_flash;         /* the mandala: its strokes, how many are inked, the one just re-inked */
    uint32_t m_made;   /* when a hand was last here; pictures drawn */
    uint8_t redraw;
} ui;

/* colours of his own toys: teal, amber, pink going to red, bone on near-black */
#define K_TEAL RGB(79, 214, 201)
#define K_SEA RGB(44, 122, 116)
#define K_AMBER RGB(255, 180, 90)
#define K_PINK RGB(255, 63, 168)
#define K_RED RGB(255, 31, 75)
#define K_BONE RGB(237, 235, 228)
#define K_WHY RGB(190, 70, 56)

static uint16_t accent(void)
{
    if (ui.phase == TM_PH_CALL)
        return K_AMBER;
    if (ui.phase == TM_PH_ITCH)
        return eng.itch > 0.6f ? K_RED : K_PINK;
    return ui.phase == TM_PH_SETTLE ? K_SEA : K_TEAL;
}

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)     /* signed, no padding */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void note_name(int32_t note, char *b, int lower)
{
    static const char *const N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char o[12];
    b[0] = 0;
    text_cat(b, N[note % 12]);
    if (lower)
        b[0] = (char)(b[0] + 32);
    int_text(note / 12 - 1, o);
    text_cat(b, o);
}

static void lower_cat(char *d, const char *s)
{
    while (*d)
        d++;
    for (; *s; s++)
        *d++ = *s >= 'A' && *s <= 'Z' ? (char)(*s + 32) : *s;
    *d = 0;
}

/* the knob K of the page that shows */
static uint32_t strip_par(uint32_t k)        /* the seven-knob pages: voice k's level, or its send */
{
    return ui.page == PG_ESEND ? TM_P_ECHO + k : ui.page == PG_CSEND ? TM_P_CAVE + k : (uint32_t)TM_PV(k, TM_VP_LEVEL);
}

static uint32_t page_par(uint32_t k)
{
    uint32_t p = PAGE_P[ui.page][k];
    if (ON_STRIPS)
        return strip_par(3u + k);
    return ON_VOICE ? (uint32_t)TM_PV(ui.voice, p) : p;
}

static const char *par_label(uint32_t p)
{
    return p == P_SEED ? "SEED" : p < TM_P_VOICE ? PAR_NAME[p] : p < TM_P_X ? VP_NAME[(p - TM_P_VOICE) % TM_VP_N]
           : p < TM_P_CAVE ? "ECHO" : p < TM_P_TIME ? "CAVE" : X_NAME[p - TM_P_TIME];
}

static void par_name(uint32_t p, char *t)    /* with its voice: KICK TUNE */
{
    t[0] = 0;
    if (IS_SEND(p)) {
        text_cat(t, VOICE_NAME[(p - TM_P_ECHO) % TM_NV]);
        text_cat(t, " ");
    } else if (IS_VP(p)) {
        text_cat(t, VOICE_NAME[(p - TM_P_VOICE) / TM_VP_N]);
        text_cat(t, " ");
    }
    text_cat(t, par_label(p));
}

/* knobs that are a choice: how many places they have (0: a plain 0..100) */
static uint32_t par_zones(uint32_t p)
{
    uint32_t v, w;
    if (p == TM_P_TIME || p == TM_P_ARP || p == TM_P_ARATE || p == TM_P_ARANGE)
        return p == TM_P_TIME ? 4u : p == TM_P_ARP ? 6u : p == TM_P_ARATE ? 3u : 7u;
    if (!IS_VP(p))
        return 0;
    v = (p - TM_P_VOICE) / TM_VP_N;
    w = (p - TM_P_VOICE) % TM_VP_N;
    if (w == TM_VP_TUNE && v >= TM_V_SUB && v <= TM_V_BLEEP)
        return 5;
    if (w == TM_VP_KIND)
        return 4;
    return w == TM_VP_TARGET ? 7u : w == TM_VP_SHAPE ? 3u : 0u;
}

static uint32_t par_zone(uint32_t p)
{
    uint32_t n = par_zones(p), z = (uint32_t)set.par[p] * n / 100u;
    return z >= n ? n - 1u : z;
}

static void signed_text(int32_t v, char *t)
{
    if (v > 0)
        *t++ = '+';
    int_text(v, t);
}

/* what a knob shows */
static void par_text(uint32_t p, char *t)
{
    if (p != P_SEED && p >= TM_P_X) {
        uint32_t x = set.par[p];
        t[0] = 0;
        if (p == TM_P_TIME) text_cat(t, TIME_NAME[par_zone(p)]);
        else if (p == TM_P_ARP) text_cat(t, ARP_NAME[par_zone(p)]);
        else if (p == TM_P_ARATE) text_cat(t, ARATE_NAME[par_zone(p)]);
        else if (p == TM_P_ARANGE) int_text(2 + (int32_t)par_zone(p), t);
        else if (p == TM_P_ETONE || p == TM_P_WET) signed_text((int32_t)x - 50, t);
        else if (!x && p != TM_P_ACHANCE) text_cat(t, "OFF");
        else int_text((int32_t)x, t);
    } else if (p != P_SEED && p >= TM_P_VOICE) {
        static const int8_t STEP[2][5] = {{-12, -5, 0, 7, 12}, {-7, -5, 0, 7, 12}};
        uint32_t v = (p - TM_P_VOICE) / TM_VP_N, w = (p - TM_P_VOICE) % TM_VP_N, x = set.par[p];
        t[0] = 0;
        if (w == TM_VP_TUNE && par_zones(p))
            signed_text(STEP[v == TM_V_SUB][par_zone(p)], t);
        else if (w <= TM_VP_TONE)
            signed_text((int32_t)x - 50, t);
        else if ((w == TM_VP_LEVEL || w == TM_VP_DEPTH) && !x)
            text_cat(t, "OFF");
        else if (w == TM_VP_RATE) {          /* 0.03 .. 7.7 Hz */
            uint32_t h = (uint32_t)(3.0f * fm_exp2f(0.08f * (float)x) + 0.5f);
            char u[12];
            int_text((int32_t)(h / 100u), t);
            text_cat(t, h % 100u < 10u ? ".0" : ".");
            int_text((int32_t)(h % 100u), u);
            text_cat(t, u);
            text_cat(t, " HZ");
        } else if (w == TM_VP_TARGET)
            text_cat(t, TARGET_NAME[par_zone(p)]);
        else if (w == TM_VP_SHAPE)
            text_cat(t, SHAPE_NAME[par_zone(p)]);
        else if (w == TM_VP_KIND)
            text_cat(t, KIND_NAME[v][par_zone(p)]);
        else
            int_text((int32_t)x, t);
    } else if (p == P_SEED)
        int_text(set.seed, t);
    else if ((p >= TM_P_HITS_KICK && p <= TM_P_HITS_BLEEP) || p == TM_P_FILTER)
        signed_text((int32_t)set.par[p] - 50, t);    /* the middle is the machine's own, or the filter open */
    else if (p == TM_P_TEMPO) {
        int_text(120 + (30 * (int32_t)set.par[p] + 50) / 100, t);
        text_cat(t, " BPM");
    } else if (p >= TM_P_ROLL && p < TM_P_VOICE && p != TM_P_PLUCK && p != TM_P_DRIVE && !set.par[p]) {
        t[0] = 0;
        text_cat(t, "OFF");
    } else if (p == TM_P_ARC && set.par[p] >= 100u) {
        t[0] = 0;
        text_cat(t, "NEVER");
    } else if (p == TM_P_ARC) {
        int_text(10 + (30 * (int32_t)set.par[p] + 50) / 100, t);
        text_cat(t, " MIN");
    } else
        int_text(set.par[p], t);
}

/* a knob with nothing to act on says why */
static const char *needs(uint32_t p)
{
    if ((p == TM_P_SPIN || p == TM_P_RATE1 || p == TM_P_RATE2 || p == TM_P_RATE3) && set.par[TM_P_AMOUNT] == 0u)
        return "AMOUNT 0";
    if ((p == TM_P_WALK || p == TM_P_MUTATE || p == TM_P_DECAY) && eng.mute[TM_V_PAD] > 0)
        return "PAD OUT";
    if (p == TM_P_DROPS && eng.mute[TM_V_KICK] > 0)
        return "KICK OUT";
    if (p == TM_P_PLUCK && set.par[TM_P_ROLL] == 0u)
        return "ROLL OFF";
    if ((p == TM_P_ARATE || p == TM_P_ARANGE || p == TM_P_ACHANCE) && set.par[TM_P_ARP] < 17u)
        return "ARP OFF";
    if (IS_VP(p)) {
        uint32_t v = (p - TM_P_VOICE) / TM_VP_N, w = (p - TM_P_VOICE) % TM_VP_N;
        if ((w == TM_VP_RATE || w == TM_VP_TARGET || w == TM_VP_SHAPE) && set.par[TM_PV(v, TM_VP_DEPTH)] == 0u)
            return "DEPTH OFF";
        if (w <= TM_VP_LEVEL && eng.mute[v] > 0)
            return "OUT";
    }
    return 0;
}

static void say(const char *a, const char *b, int red)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_red = (uint8_t)red;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {                          /* and to a screen reader (announce.c, fm1-reader) */
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

void app_say(const char *a, const char *b) { say(a, b, 0); }

/* a screen reader that has just started listening (or asks) hears the whole screen */
static void speak(void)
{
    char t[140], v[12];
    uint32_t k;
    if (ann_on() && ann_where()) {
        t[0] = 0;
        text_cat(t, APP_NAME ". ");
        text_cat(t, PAGE_NAME[ui.page]);
        text_cat(t, ".");
        for (k = 0; k < 4u; k++) {
            uint32_t p = page_par(k);
            text_cat(t, " ");
            if (k == 0u && ON_VOICE) {
                text_cat(t, VOICE_NAME[ui.voice]);
                text_cat(t, ". ");
            }
            text_cat(t, par_label(p));
            text_cat(t, " ");
            par_text(p, v);
            text_cat(t, v);
            text_cat(t, ".");
        }
        text_cat(t, " ");
        text_cat(t, PHASE_NAME[ui.phase % TM_NPHASE]);
        text_cat(t, ".");
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

static void touch(void)
{
    want_touch = 1;
    ui.hand_ms = plat_ms();
    ui.touches++;
}

static void log_add(const char *s)
{
    uint32_t i;
    for (i = 0; i < 35u && s[i] && s[i] == ui.log[0][i]; i++)
        ;
    if (!s[i] && !ui.log[0][i])              /* said once is enough */
        return;
    for (i = 0; i < 36u; i++) {
        ui.log[2][i] = ui.log[1][i];
        ui.log[1][i] = ui.log[0][i];
    }
    for (i = 0; i < 35u && s[i]; i++)
        ui.log[0][i] = s[i];
    ui.log[0][i] = 0;
    ui.redraw = 1;
}

static uint32_t ui_rnd(void)
{
    ui.rnd = ui.rnd * 1664525u + 1013904223u;
    return ui.rnd >> 8;
}

/* a voice spoke: its keys light, and now and then the keeper says a line from that voice's lore */
static void voice_spoke(uint32_t v, uint32_t now)
{
    ui.lit_until[v] = now + 110u;
    if (want_run && now >= ui.lore_next && ui_rnd() % 3u == 0u) {
        uint32_t pool = VOICE_LORE[v][ui_rnd() & 1u];
        ui.lore = LORE[pool].s[ui_rnd() % LORE[pool].n];
        ui.lore_until = now + 9000u;
        ui.lore_next = now + 24000u + ui_rnd() % 30000u;
    }
}

/* the engine's events, taken from the interrupt's queue: the log, the lights */
static void events(uint32_t now)
{
    char t[40], u[12];
    while (uq_r != uq_w) {
        uint32_t e = uq[uq_r & 31u], type = e & 255u, a = e >> 8 & 255u, b = e >> 16 & 255u;
        uq_r++;
        t[0] = 0;
        switch (type) {
        case TM_EV_SEED: case TM_EV_ECHO: case TM_EV_MUTATE:
            ui.m_flash = -2;                 /* one stroke of the mandala is inked again */
            ui.last_ev = (uint8_t)type;
            ui.last_a = (uint8_t)a;
            ui.last_b = (uint8_t)b;
            note_name(tm_cell_note((int)a), u, 1);
            if (type == TM_EV_SEED) {
                text_cat(t, "planted: ");
                text_cat(t, u);
            } else if (a == b) {
                text_cat(t, u);
                text_cat(t, " wakes");
            } else {
                text_cat(t, u);
                text_cat(t, type == TM_EV_ECHO ? " answers " : " comes from ");
                note_name(tm_cell_note((int)b), u, 1);
                text_cat(t, u);
            }
            voice_spoke(TM_V_PAD, now);
            break;
        case TM_EV_SUB:
            text_cat(t, "the sub moves to ");
            note_name((int32_t)a, u, 1);
            text_cat(t, u);
            voice_spoke(TM_V_SUB, now);
            break;
        case TM_EV_DROP:
            if (seen_bar < 4u)               /* the intro has no kick yet: nothing left */
                break;
            text_cat(t, "the kick leaves for ");
            int_text((int32_t)a, u);
            text_cat(t, u);
            text_cat(t, " bars.");
            log_add(t);
            t[0] = 0;
            text_cat(t, "you will notice.");
            ui.dropped = 1;
            break;
        case TM_EV_TOUCH:
            text_cat(t, eng.itch > 0.25f ? "relief. the itch drains." : "a hand. new decisions.");
            ui.honked = 0;
            break;
        case TM_EV_PHASE:
            ui.phase = (uint8_t)(a % TM_NPHASE);
            if (a == TM_PH_FIDGET)
                text_cat(t, "fidget. every touch re-seeds.");
            else if (a == TM_PH_SETTLE && b) {
                text_cat(t, "nobody came.");
                log_add(t);
                t[0] = 0;
                text_cat(t, "it goes dark.");
                ui.honked = 0;
            } else if (a == TM_PH_SETTLE)
                text_cat(t, "it settles. it is furniture now.");
            else if (a == TM_PH_ITCH)
                text_cat(t, "the itch. it wants a hand.");
            break;
        case TM_EV_CALL:
            if (b) {
                ui.call = (int8_t)(a % TM_NCALL);
                ui.calls++;
                text_cat(t, CALL_YEAR[ui.call]);
                log_add(t);
                t[0] = 0;
                text_cat(t, CALL_LINE[ui.call]);
            } else
                ui.call = -1;
            break;
        case TM_EV_CHORD:
            text_cat(t, "weather: ");
            text_cat(t, a == 60u ? "a minor nine" : a == 59u ? "g six nine" : a == 64u ? "c major nine" : "e minor eleven");
            voice_spoke(TM_V_CHORD, now);
            break;
        case TM_EV_BLEEP:
            if (b && !ui.honked) {
                ui.honked = 1;
                text_cat(t, "one note will not resolve.");
            }
            voice_spoke(TM_V_BLEEP, now);
            break;
        case TM_EV_TICK:
            if (a && b)
                text_cat(t, "the clock runs slow.");
            else if (a) {
                text_cat(t, "tick tick tick. 1988.");
                log_add(t);
                t[0] = 0;
                text_cat(t, "Grade 3. The clock.");
                voice_spoke(TM_V_TICK, now);
            } else
                text_cat(t, "the clock stops.");
            break;
        case TM_EV_WALL:
            ui.m_seed++;                     /* the page turns */
            text_cat(t, a == 1u ? "you woke it." : a == 2u ? "relief. the floor slams back." : a == 3u
                        ? "it went dark. it comes back changed." : a == 4u ? "the memory lets go. the wall." : "the wall.");
            break;
        case TM_EV_AGENT:
            if (now - ui.spoke_ms < 500u) {  /* a knob made it speak: no line for that */
                voice_spoke(b % TM_NV, now);
                break;
            }
            lower_cat(t, AGENT_NAME[a % TM_NAGENT]);
            text_cat(t, " > ");
            lower_cat(t, VOICE_NAME[b % TM_NV]);
            voice_spoke(b % TM_NV, now);
            break;
        default:
            break;
        }
        if (t[0])
            log_add(t);
    }
    if (seen_kicks != ui.kicks) {
        ui.kicks = seen_kicks;
        ui.kick_at = now;
        ui.lit_until[TM_V_KICK] = now + 70u;
        if (ui.dropped) {
            ui.dropped = 0;
            log_add("the floor comes back.");
            voice_spoke(TM_V_KICK, now);
        }
    }
}

static void knob_turned(uint32_t p, int32_t e)
{
    char t[12], nm[24];
    const char *why = p == P_SEED ? 0 : needs(p);
    int32_t was, now;
    uint32_t n = par_zones(p), vv;
    par_name(p, nm);
    if (p == P_SEED) {
        was = set.seed;
        set.seed = (uint16_t)(now = clamp(was + e, 1, 999));
        if (now != was)
            want_seed = (uint32_t)now;
    } else if (n) {                          /* a choice: a detent a place */
        was = set.par[p];
        now = (2 * clamp((int32_t)par_zone(p) + e, 0, (int32_t)n - 1) + 1) * 50 / (int32_t)n;
        set.par[p] = (uint8_t)now;
        want_par[p] = set.par[p];
    } else {
        was = set.par[p];
        {                                    /* a fast hand goes further: several detents at once, or one right after another */
            uint32_t ms = plat_ms(), gap = ui.turn_p == p ? ms - ui.turn_ms : 999u, quick = gap < 80u;
            ui.turn_ms = ms;
            set.par[p] = (uint8_t)(now = clamp(was + e * (e > 2 || e < -2 ? 5 : gap < 35u ? 4 : e == 2 || e == -2 || quick ? 3 : 2), 0, 100));
        }
        want_par[p] = set.par[p];
    }
    if (!want_touch)                         /* a hand was here, whether or not the knob had room left */
        want_touch = 2;
    ui.hand_ms = plat_ms();
    ui.touches++;
    ui.turn_p = p;
    ui.turn_until = plat_ms() + 1800u;
    if (now != was)
        set_dirty = vibe_touched = 1;
    /* a voice that speaks seldom (or the clock stands): its knob makes it speak, so the turn is heard */
    vv = IS_VP(p) ? (p - TM_P_VOICE) / TM_VP_N : IS_SEND(p) ? (p - TM_P_ECHO) % TM_NV : 99u;   /* a send is heard on its voice too */
    if (vv < TM_NV && now != was && plat_ms() - ui.spoke_ms > (want_run ? 380u : 220u)
        && (!want_run || vv == TM_V_CHORD || vv == TM_V_BLEEP || vv == TM_V_TICK)) {
        ui.spoke_ms = plat_ms();
        aq[aq_w & 7u] = (uint8_t)(TM_A_CHORD | (vv + 1u) << 4);
        aq_w++;
    }
    par_text(p, t);
    if (why)
        say(nm, why, 1);
    else
        say(nm, t, 0);
}

static void pick_voice(uint32_t v)
{
    ui.voice = (uint8_t)(v % TM_NV);
    say(PAGE_NAME[ui.page], VOICE_NAME[ui.voice], 0);
}

static void send_agent(uint32_t agent, int32_t voice)
{
    aq[aq_w & 7u] = (uint8_t)(agent | (uint32_t)(voice + 1) << 4);
    aq_w++;
    ui.agents++;
    touch();
    say(AGENT_NAME[agent], voice >= 0 ? VOICE_NAME[voice] : "", 0);
}

/* where a page sits behind its button: its place from 0 and how many there are (0: it is alone) */
static uint32_t stack_of(uint32_t page, uint32_t *pos, uint32_t *b)
{
    uint32_t i, k, n;
    for (i = 0; i < 4u; i++)
        for (k = 0; STACK[i][k] != 255u; k++)
            if (STACK[i][k] == page) {
                for (n = k; STACK[i][n] != 255u; n++) {}
                *pos = k;
                *b = i;
                return n;
            }
    return 0;
}

static void go_stack(uint32_t b)
{
    uint32_t pos = 0, at = 0, n = stack_of(ui.page, &pos, &at);
    if (n && at == b)
        stack_last[b] = (uint8_t)((pos + 1u) % n);
    ui.page = STACK[b][stack_last[b]];
    say(PAGE_NAME[ui.page], "", 0);
}

static void go_page(uint32_t page)
{
    ui.page = (uint8_t)page;             /* a page's button always goes to its page: HOME is the way home */
    say(PAGE_NAME[ui.page], "", 0);
}

/* MOTION: one slow hand. It moves a knob around where the hand left it, by up to half its way */
#define MO ui.mo[ui.mo_sel]
static uint32_t motion_has(uint32_t p)    /* the hand on this knob, or 4 */
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if (ui.mo[i].p == p)
            break;
    return i;
}

static void hands_off(void)
{
    uint32_t i;
    for (i = 0; i < 4u; i++)
        ui.mo[i].depth = 0;
    want_off = 0;
}

static void motion_aim(uint32_t p)
{
    if (MO.p != P_SEED && MO.p < TM_NPARAM)
        want_par[MO.p] = set.par[MO.p];        /* the knob it leaves goes back to where the hand left it */
    MO.p = p;
}

static void motion_turn(uint32_t k, int32_t e)
{
    static const char *const NAME[4] = {"RATE", "DEPTH", "SHAPE", "AIM"};
    char t[24];
    touch();
    ui.hand_ms = plat_ms();
    t[0] = 0;
    if (k == 0u) {
        MO.rate = clamp(MO.rate + 2 * e, 0, 100);
        int_text(MO.rate, t);
    } else if (k == 1u) {
        MO.depth = clamp(MO.depth + 2 * e, 0, 100);
        if (!MO.depth)
            motion_aim(MO.p);
        int_text(MO.depth, t);
    } else if (k == 2u) {
        MO.shape = clamp(MO.shape + e, 0, 2);
        text_cat(t, SHAPE_NAME[MO.shape]);
    } else {                                 /* AIM walks the knobs; a choice (a kind, a target) is no place for it */
        uint32_t p = MO.p == P_SEED ? 0u : MO.p, n = 0;
        do
            p = (p + (e > 0 ? 1u : TM_NPARAM - 1u)) % TM_NPARAM;
        while ((par_zones(p) || p == TM_P_TEMPO || motion_has(p) < 4u) && ++n < TM_NPARAM);    /* nor is the clock */
        motion_aim(p);
        par_name(p, t);
    }
    say(NAME[k], t, 0);
}

static void motion_run(uint32_t now)
{
    uint32_t dt = now - ui.mo_ms, was, p, i;
    int32_t w, v;
    ui.mo_ms = now;
    if (!want_run || dt > 500u)
        return;
    for (i = 0; i < 4u; i++) {
        p = ui.mo[i].p;
        if (p == P_SEED || p >= TM_NPARAM || !ui.mo[i].depth)
            continue;
        was = ui.mo[i].ph;                   /* 0.05 .. 8 Hz: the phase is 2^32 a round */
        ui.mo[i].ph += (uint32_t)((float)dt * 4294967.296f * 0.05f * fm_exp2f(0.0732f * (float)ui.mo[i].rate));
        if (ui.mo[i].ph < was) {
            ui.mo[i].rnd = ui.mo[i].rnd * 1664525u + 1013904223u;
            ui.mo[i].step = (int32_t)(ui.mo[i].rnd >> 16 & 0xFFu) - 128;
        }
        w = ui.mo[i].shape == 0 ? (int32_t)(127.0f * fm_sin_turns((float)(ui.mo[i].ph >> 8) * (1.0f / 16777216.0f)))
            : ui.mo[i].shape == 1 ? 127 - (int32_t)(ui.mo[i].ph >> 24) : ui.mo[i].step;
        v = clamp((int32_t)set.par[p] + w * ui.mo[i].depth / 254, 0, 100);
        ui.mo[i].now = v;
        want_par[p] = (uint8_t)v;
    }
}

/* MOTION takes the knob a hand turned last: the hand already on it, else a free one */
static void motion_take(void)
{
    uint32_t p = ui.turn_p, i;
    if (!ui.turn_until || p == P_SEED || p >= TM_NPARAM || par_zones(p) || p == TM_P_TEMPO)
        return;
    if ((i = motion_has(p)) < 4u) {
        ui.mo_sel = i;
        return;
    }
    for (i = 0; i < 4u; i++)
        if (!ui.mo[(ui.mo_sel + i) % 4u].depth) {
            ui.mo_sel = (ui.mo_sel + i) % 4u;
            motion_aim(p);
            return;
        }
}

static void vibe_step(int32_t e)
{
    static int32_t acc;
    int32_t k = vibe_now == 255u ? 1 : (int32_t)vibe_now, d, n;
    acc += e;
    if (acc > -3 && acc < 3)
        return;
    d = acc > 0 ? 1 : -1;
    acc = 0;
    for (n = 0; n < 3; n++) {                /* a place with nothing in it (BACK, SAVED) is stepped over */
        k = (k + d + (int32_t)NVIBE + 2) % ((int32_t)NVIBE + 2);
        vibe_load((uint32_t)k);
        if (vibe_now == (uint8_t)k)
            break;
    }
}

static void input(void)
{
    static const uint8_t WHITE[] = PLAT_WHITE_KEYS, BLACK[] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), k, now = plat_ms(), down, up, lit = 0, pages;
    int32_t e;

    for (k = 0; k < 4u; k++)
        if ((e = plat_enc((int)(EN_K1 + k))) != 0) {
            if (ui.page == PG_MOTION)
                motion_turn(k, e);
            else if (ui.page == PG_VIBES)
                vibe_step(e);                     /* any knob walks the vibes, three clicks a place */
            else
                knob_turned(page_par(k), e);
        }
    motion_run(now);
    if (ui.page == PG_MOTION) {              /* SELECT picks the hand; ALGO walks AIM a voice at a time */
        if ((e = plat_enc(EN_SELECT)) != 0) {
            char t[4];
            ui.mo_sel = (uint32_t)clamp((int32_t)ui.mo_sel + (e > 0 ? 1 : -1), 0, 3);
            int_text((int32_t)ui.mo_sel + 1, t);
            touch();
            say("HAND", t, 0);
        }
        if ((e = plat_enc(EN_ALGO)) != 0) {
            uint32_t p = MO.p == P_SEED ? 0u : MO.p, n = 0;
            char t[24];
            do
                p = (p + (e > 0 ? TM_VP_N : TM_NPARAM - TM_VP_N)) % TM_NPARAM;
            while ((par_zones(p) || motion_has(p) < 4u) && ++n < TM_NPARAM && ((p = (p + 1u) % TM_NPARAM), 1));
            motion_aim(p);
            t[0] = 0;
            par_name(p, t);
            touch();
            say("AIM", t, 0);
        }
        (void)plat_enc(EN_PRESET);
    } else
    if ((e = plat_enc(EN_SELECT)) != 0)      /* on VOICE and MOD it picks the voice's character; on MIX the three top knobs are levels too */
        knob_turned(ON_STRIPS ? strip_par(0) : ON_VOICE ? (uint32_t)TM_PV(ui.voice, TM_VP_KIND) : (uint32_t)TM_P_TEND, e);
    if (ui.page != PG_MOTION && (e = plat_enc(EN_PRESET)) != 0)
        knob_turned(ON_STRIPS ? strip_par(1) : P_SEED, e);
    if (ui.page == PG_MOTION)
        ;
    else if ((e = plat_enc(EN_ALGO)) != 0 && ON_STRIPS)
        knob_turned(strip_par(2), e);
    else if (e != 0) {                       /* ALGO picks the voice whose sound VOICE and MOD show */
        touch();
        if (!ON_VOICE)
            ui.page = PG_VOICE;
        pick_voice((uint32_t)((int32_t)ui.voice + TM_NV * 64 + e));
    }

    if (btn != ui.btn || keys != ui.keys)
        ui.hand_ms = now;
    down = btn & ~ui.btn;
    up = ui.btn & ~btn;
    for (k = 0; k < NB; k++)
        if (down >> k & 1u) {
            ui.down_at[k] = now;
            touch();
        }
    if (down >> B_HOME & 1u) {               /* HOME is home; from home, again is the vibes */
        ui.page = (uint8_t)(ui.page == PG_FIELD ? PG_VIBES : PG_FIELD);
        say(PAGE_NAME[ui.page], ui.page == PG_VIBES ? "KEYS OR ANY KNOB" : "", 0);
    }
    if (down >> B_SEL & 1u)
        go_page(PG_AGENTS);
    if (down >> B_LFO & 1u) {
        go_stack(3);
        if (ui.page == PG_MOTION)
            motion_take();
    }
    if (down >> B_ARP & 1u)
        go_stack(1);
    if (down >> B_GLO & 1u)
        go_page(PG_FLOOR);
    if (down >> B_REC & 1u)
        go_page(PG_WORLD);
    if (down >> B_EDIT & 1u)
        go_page(PG_VOICE);
    if (down >> B_ENV & 1u)
        go_page(PG_MOD);
    if ((down & (1u << B_OCTDN | 1u << B_OCTUP)) && ui.page != PG_MIX)
        go_page(PG_MIX);
    else if (down >> B_OCTDN & 1u) {         /* on MIX: OCT- takes everything out, OCT+ lets everything back */
        want_off = 0xFFu;
        say("ALL OUT", "KEYS BRING IN", 0);
    } else if (down >> B_OCTUP & 1u) {
        want_off = 0;
        say("ALL BACK", "", 0);
    }
    /* FX and SEQ: a tap is the page, a hold is the deep view while it is held */
    if ((btn >> B_FX & 1u) && !ui.deep && now - ui.down_at[B_FX] >= 350u) {
        ui.deep = 1;
        ui.redraw = 1;
    }
    if ((btn >> B_SEQ & 1u) && !ui.deep && now - ui.down_at[B_SEQ] >= 350u) {
        ui.deep = 2;
        ui.redraw = 1;
    }
    if (up >> B_FX & 1u) {
        if (ui.deep == 1)
            ui.deep = 0;
        else if (!ui.deep)
            go_stack(0);
        ui.redraw = 1;
    }
    if (up >> B_SEQ & 1u) {
        if (ui.deep == 2)
            ui.deep = 0;
        else if (!ui.deep) {                 /* again: the hits a voice, then the ratchets, then round */
            go_stack(2);
        }
        ui.redraw = 1;
    }
    if (down >> B_PLAY & 1u) {
        want_run = !want_run;
        say(want_run ? "PLAY" : "STOPPED", want_run ? "" : "KEYS SPEAK", 0);
    }
    if (down >> B_SAVE & 1u) {
        if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
            set_dirty = 0;
            say("SAVED", "", 0);
        } else
            say("SAVE", "FAILED", 1);
    }
    if (down & ~(1u << B_HOME | 1u << B_SEL | 1u << B_LFO | 1u << B_FX | 1u << B_SEQ | 1u << B_SAVE | 1u << B_ARP
                 | 1u << B_EDIT | 1u << B_ENV | 1u << B_GLO | 1u << B_REC | 1u << B_PLAY | 1u << B_OCTDN | 1u << B_OCTUP))
        say("NOTHING HERE", "YET", 1);

    /* keys: black is an agent, white a voice. On ARP every key is a note: the bleep plays it and the arp stands on it */
    down = keys & ~ui.keys;
    up = ui.keys & ~keys;
    if (ui.page == PG_ARP) {
        static const char *const NOTE[12] = {"F", "F#", "G", "G#", "A", "A#", "B", "C", "C#", "D", "D#", "E"};
        for (k = 0; k < 32u; k++)
            if (down >> k & 1u) {
                nq[nq_w & 7u] = (uint8_t)(53u + k);
                nq_w++;
                ui.arp_key = (uint8_t)(k % 12u);
                ui.lit_until[TM_V_BLEEP] = now + 120u;
                touch();
                say("ARP ON", NOTE[k % 12u], 0);
            }
        down = up = 0;
    }
    for (k = 0; k < sizeof BLACK; k++) {
        if (down >> BLACK[k] & 1u) {
            ui.agent = (int8_t)(k % TM_NAGENT);
            ui.agent_key = (int8_t)BLACK[k];
            ui.agent_used = 0;
            touch();
            say(AGENT_NAME[ui.agent], "> ?", 0);
        }
        if ((up >> BLACK[k] & 1u) && ui.agent_key == (int8_t)BLACK[k]) {
            if (!ui.agent_used)
                send_agent((uint32_t)ui.agent, -1);
            ui.agent = ui.agent_key = -1;
        }
    }
    for (k = 0; k < sizeof WHITE; k++)
        if (down >> WHITE[k] & 1u) {
            if (ui.agent >= 0) {
                send_agent((uint32_t)ui.agent, (int32_t)(k % TM_NV));
                ui.agent_used = 1;
            } else if (ui.page == PG_VIBES) {
                if (k < NVIBE + 2u)
                    vibe_load(k);
            } else if (ui.page == PG_MIX) {  /* on MIX a white key takes its voice out, and lets it back */
                want_off ^= (uint8_t)(1u << k % 8u);
                touch();
                say(k % 8u < TM_NV ? VOICE_NAME[k % 8u] : "WORLD", want_off >> k % 8u & 1u ? "MUTED" : "BACK", 0);
            } else {
                send_agent(TM_A_CHORD, (int32_t)(k % TM_NV));    /* alone: the voice speaks once */
                if (ON_VOICE)     /* and on VOICE and MOD it is the one they show */
                    pick_voice(k % TM_NV);
            }
        }

    events(now);
    for (k = 0; k < sizeof WHITE; k++)       /* a voice that spoke lights its keys; a held agent lights them all */
        if (ui.agent >= 0 || (ui.page == PG_MIX ? !(want_off >> k % 8u & 1u) : now < ui.lit_until[k % TM_NV]))
            lit |= 1u << WHITE[k];
    pages = ui.page == PG_MOTION ? 1u << B_LFO : ui.page == PG_VIBES ? 1u << B_HOME : ui.page == PG_SPACE2 || ui.page == PG_ESEND || ui.page == PG_CSEND ? 1u << B_FX : ui.page == PG_ARP ? 1u << B_ARP
            : ui.page == PG_FIELD ? 1u << B_HOME : ui.page == PG_AGENTS ? 1u << B_SEL : ui.page == PG_DRIFT ? 1u << B_LFO
            : ui.page == PG_PATTERN || ui.page == PG_HITS || ui.page == PG_RATCHET ? 1u << B_SEQ : ui.page == PG_SPACE ? 1u << B_FX : ui.page == PG_LOW ? 1u << B_ARP
            : ui.page == PG_FLOOR ? 1u << B_GLO : ui.page == PG_WORLD ? 1u << B_REC : ui.page == PG_VOICE ? 1u << B_EDIT : ui.page == PG_MIX ? 1u << B_OCTUP | 1u << B_OCTDN : 1u << B_ENV;
    ui.btn = btn;
    ui.keys = keys;
    plat_glow(1);
    plat_leds(pages | (set_dirty ? 1u << B_SAVE : 0u) | (want_run ? (ui.kick_at && now - ui.kick_at < 70u ? 1u << B_PLAY : 0u) : (now / 500u & 1u) << B_PLAY), lit);
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- screen --- */
/* with the itch, things on the screen sit a pixel or two off their grid */
static int32_t off_grid(uint32_t i)
{
    uint32_t h = (i * 2654435761u) ^ (ui.run_ms / 700u * 40503u);
    int32_t m = (int32_t)(eng.itch * 3.99f);
    h ^= h >> 13;
    return m ? (int32_t)(h % (uint32_t)(2 * m + 1)) - m : 0;
}

static void draw_header(uint32_t now)
{
    char t[24], u[12];
    uint32_t i, since = (uint32_t)((float)eng.since / eng.ctrl_rate);
    int32_t x, bat = plat_battery(), w;
    uint16_t acc = accent();

    cv_begin(240, 32, C_BLACK);
    if (now < ui.msg_until) {
        x = cv_text(10, 4, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 4, &FONT_B, ui.msg[1], ui.msg_red ? K_WHY : acc);
    } else if (ui.call >= 0) {
        cv_text(10, 4, &FONT_B, CALL_NAME[ui.call], K_AMBER);
    } else {
        {
            uint32_t pos = 0, b = 0, n = stack_of(ui.page, &pos, &b), k;
            int32_t x = cv_text(10 + off_grid(90), 4, &FONT_B, PAGE_NAME[ui.page], C_WHITE) + 6;
            for (k = 0; k < n; k++)              /* a dot a page behind this button; the lit one is this */
                cv_rect(x + (int32_t)k * 6, 10, 4, 4, k == pos ? C_WHITE : C_DIM);
        }
        t[0] = 0;
        if (!want_run || eng.wall > 0.3f || eng.rise > 0.3f || eng.brk > 0.5f) {     /* the floor's own drama outranks the arc */
            const char *w = !want_run ? "STOPPED" : eng.wall > 0.3f ? "THE WALL" : eng.rise > 0.3f ? "BUILD" : "BREAK";
            cv_text(196 - text_w(&FONT_B, w), 4, &FONT_B, w, !want_run ? K_AMBER : eng.wall > 0.3f ? K_RED : eng.rise > 0.3f ? K_AMBER : K_BONE);
            since = 0xFFFFFFFFu;
        }
        text_cat(t, PHASE_NAME[ui.phase % TM_NPHASE]);
        text_cat(t, " ");
        int_text((int32_t)(since / 60u), u);
        text_cat(t, u);
        text_cat(t, since % 60u < 10u ? ":0" : ":");
        int_text((int32_t)(since % 60u), u);
        text_cat(t, u);
        if (since != 0xFFFFFFFFu)
            cv_text(196 - text_w(&FONT_T, t), 8, &FONT_T, t, acc);
        for (i = 0; i < 4u; i++)             /* battery: four bars, all lit on USB power */
            cv_rect(204 + (int32_t)i * 7, 9, 5, 8, bat >= 4 || (int32_t)i <= bat ? C_GRAY : C_LINE);
    }
    /* the arc: where the settling begins and where the itch does, and how far it has come */
    cv_rect(10, 26, 220, 2, C_LINE);
    w = (int32_t)(tm_arc_pos(&eng) * 220.0f);
    cv_rect(10, 26, w, 2, acc);
    cv_rect(10 + 26, 24, 1, 6, C_DIM);
    cv_rect(10 + 158, 24, 1, 6, C_DIM);
    cv_blit(0, 0);
}

static void draw_meters(int32_t y0, int32_t pitch)
{
    uint32_t i;
    for (i = 0; i < TM_NSTATE; i++) {
        int32_t y = y0 + (int32_t)i * pitch, w = (int32_t)(eng.state[i] * 150.0f), x = 80 + off_grid(i);
        cv_text(10, y, &FONT_T, STATE_NAME[i], i == TM_ITCH && eng.itch > 0.02f ? K_PINK : C_GRAY);
        cv_rect(x, y + 3, 150, 6, C_LINE);
        cv_rect(x, y + 3, w, 6, i == TM_ITCH ? (eng.itch > 0.6f ? K_RED : K_PINK) : accent());
    }
}

/* the plate: thirteen cells, each filled from the bottom with the life it has left; a sounding cell is bright */
static void draw_plate(int32_t y0, int32_t h, int names)
{
    uint32_t i, k;
    char t[8];
    for (i = 0; i < TM_NCELL; i++) {
        int32_t cx = 10 + (int32_t)i * 17, y = y0 + off_grid(20u + i), f = (int32_t)(eng.life[i] * (float)h);
        int sounding = 0;
        for (k = 0; k < TM_NVOICE; k++)
            if (eng.v[k].cell == (int)i)
                sounding = 1;
        cv_rect(cx, y, 14, h, C_LINE);
        if (f > 0)
            cv_rect(cx, y + h - f, 14, f, sounding ? accent() : C_DIM);
        if (names) {
            note_name(tm_cell_note((int)i), t, 0);
            t[2] = 0;                        /* the letter and its sharp; the octave does not fit */
            if (t[1] != '#')
                t[1] = 0;
            cv_text(cx + 1, y0 + h + 3, &FONT_T, t, sounding ? C_WHITE : C_DIM);
        }
    }
}

static void draw_knobs(void)
{
    uint32_t i;
    char t[12];
    for (i = 0; i < 4u; i++) {
        uint32_t p = page_par(i);
        int32_t x = 10 + (int32_t)i * 57;
        const char *why = p == P_SEED ? 0 : needs(p);
        cv_text(x, 100, &FONT_T, par_label(p), C_GRAY);
        par_text(p, t);
        cv_text(x, 112, &FONT_XS, why ? why : t, why ? K_WHY : C_WHITE);
        cv_rect(x, 132, 50, 3, C_LINE);
        cv_rect(x, 132, p == P_SEED ? (int32_t)set.seed * 50 / 999 : (int32_t)set.par[p] / 2, 3, accent());
        if (motion_has(p) < 4u && ui.mo[motion_has(p)].depth && want_run)     /* a slow hand is on this one: where it has it now */
            cv_rect(x + ui.mo[motion_has(p)].now / 2 - 1, 129, 3, 9, C_WHITE);
    }
}

/* MIX: seven voices on seven knobs, and the world (siren, clang, wind, doom) as an eighth strip that only mutes.
 * The middle is the voice as it is; a muted one stands hollow */
static void draw_mix(void)
{
    static const char *const KNOB[8] = {"SEL", "PRE", "ALG", "K1", "K2", "K3", "K4", "REC"};
    uint32_t i, now = plat_ms();
    char t[8];
    for (i = 0; i < (ui.page == PG_MIX ? 8u : 7u); i++) {
        int32_t x = 2 + (int32_t)i * 30, v = i < TM_NV ? set.par[strip_par(i)] : 50, h = v * 80 / 100;
        int off = want_off >> i & 1u, hot = i < TM_NV && now < ui.lit_until[i];
        cv_text(x, 2, &FONT_T, i < TM_NV ? VOICE_NAME[i] : "WORLD", off ? C_DIM : hot ? C_WHITE : C_GRAY);
        cv_rect(x, 16, 26, 82, C_LINE);
        cv_rect(x + 1, 17, 24, 80, C_BLACK);
        if (off)
            cv_text(x + 2, 36, &FONT_T, "MUTE", K_AMBER);
        else
            cv_rect(x + 2, 97 - h, 22, h, hot ? C_WHITE : i < TM_NV ? accent() : C_DIM);
        if (i < TM_NV)                       /* the mark: as the machine has it */
            cv_rect(x, 97 - (int32_t)par0(strip_par(i)) * 80 / 100, 26, 1, C_GRAY);
        if (i < TM_NV) {
            int_text(v, t);
            cv_text(x, 102, &FONT_XS, t, off ? C_DIM : C_WHITE);
        }
        cv_text(x, 120, &FONT_T, KNOB[i], C_GRAY);
    }
    cv_text(2, 133, &FONT_T, ui.page == PG_MIX ? "KEYS MUTE   OCT-: ALL OUT   OCT+: ALL BACK" : ui.page == PG_ESEND
            ? "INTO THE ECHO. THE MARK: AS IT WAS BUILT" : "INTO THE CAVERN. THE MARK: AS IT WAS BUILT", C_DIM);
}

/* the state's last minutes, a column every two seconds */
static void draw_traces(int32_t y0, int32_t row_h, int labels)
{
    uint32_t i, k, n = ui.hist_n < NHIST ? ui.hist_n : NHIST;
    for (i = 0; i < TM_NSTATE; i++) {
        int32_t base = y0 + (int32_t)(i + 1u) * row_h - 2, px = -1, py = 0;
        uint16_t c = i == TM_ITCH ? K_PINK : i == TM_ENERGY ? K_AMBER : i == TM_TENSION ? K_BONE : accent();
        if (labels)
            cv_text(4, base - row_h + 3, &FONT_T, STATE_NAME[i], C_DIM);
        cv_rect(4, base, NHIST, 1, C_LINE);
        for (k = 0; k < n; k++) {
            uint32_t at = (ui.hist_n - n + k) % NHIST;
            int32_t x = 4 + (int32_t)(NHIST - n + k), y = base - (int32_t)ui.hist[i][at] * (row_h - 4) / 100;
            if (px >= 0)
                cv_line(px, py, x, y, c);
            px = x;
            py = y;
        }
    }
}

/* PATTERN: this bar, a row a voice, a column a 16th. The itch shows: the tick's steps slide, the hats' go */
static void draw_grid(void)
{
    static const char *const ROW[5] = {"KICK", "HATS", "TICK", "BLEEP", "CHORD"};
    uint32_t r, s, play = (eng.step + 15u) % 16u;
    int32_t slide = (int32_t)(tm_tick_off(&eng) * 12.0f);
    for (r = 0; r < 5u; r++) {
        int32_t y = 4 + (int32_t)r * 18;
        cv_text(4, y, &FONT_T, ROW[r], C_GRAY);
        for (s = 0; s < 16u; s++)            /* the cells first: a mark that slid lies over its neighbour */
            cv_rect(44 + (int32_t)s * 12, y + 1, 10, 10, s == play ? C_DIM : C_LINE);
        for (s = 0; s < 16u; s++) {
            int32_t x = 44 + (int32_t)s * 12;
            int on = 0, gone = 0;
            if (r == 0)
                on = (!(s & 3u) && (eng.bar_mask >> (s >> 2) & 1)) || (int)s == eng.ghost_step;
            else if (r == 1) {
                on = (int)(eng.hat_mask >> s & 1u);
                gone = (int)(eng.hat_erode >> s & 1u);
            } else if (r == 2)
                on = eng.tk_on && (0x2949u >> s & 1u);
            else if (r == 3)
                on = (int)s == eng.blip_step[0] || (int)s == eng.blip_step[1];
            else
                on = (int)s == eng.chord_step || (int)s == eng.chord_again;
            if (on)
                cv_rect(x + 1 + (r == 2 ? slide : 0), y + 2, 8, 8, r == 2 && eng.tk_free ? K_PINK : accent());
            else if (gone)
                cv_rect(x + 3, y + 4, 4, 4, K_RED);
        }
    }
}

/* SPACE: the echoes left and right, the cavern's tail, the master filter's edge */
static void draw_space(void)
{
    float g = 0.15f + 1.1f * (float)set.par[TM_P_RETURN] * 0.01f, fb = eng.d_fb;
    int32_t i, w, hp = eng.mf_v > 0.5f, cut = hp ? 62 + (int32_t)((eng.mf_v - 0.5f) * 280.0f) : 82 + (int32_t)(eng.mf_v * 280.0f), bump = (int32_t)((1.2f - eng.mf_k) * 16.0f);   /* where it is now: a modulator may be sweeping it */
    cv_text(4, 2, &FONT_T, "ECHO 3/16", C_GRAY);
    cv_rect(4, 46, 120, 1, C_LINE);
    for (i = 0; i < 10; i++) {               /* up is left, down is right */
        int32_t h = (int32_t)(g * 22.0f);
        if (h > 28)
            h = 28;
        if (h > 0)
            cv_rect(6 + i * 12, i & 1 ? 47 : 46 - h, 8, h, accent());
        g *= fb;
    }
    cv_text(134, 2, &FONT_T, "CAVERN", C_GRAY);
    w = 20 + (int32_t)set.par[TM_P_REVERB] * 8 / 10;
    for (i = 0; i < w; i += 2)
        cv_rect(134 + i, 46 - 28 * (w - i) / w, 1, 56 * (w - i) / w, C_DIM);
    cv_text(4, 78, &FONT_T, "FILTER", C_GRAY);
    for (i = 60; i <= 234; i++) {            /* the curve: flat, the ring where it cuts, then down; mirrored for the high-pass */
        int32_t d = hp ? cut - i : i - cut, y = d <= -10 ? 90 : d <= 0 ? 90 - (10 + d) * bump / 10 : 90 - bump + d * (8 + bump) / 12;
        if (d > 12)
            continue;
        cv_rect(i, y, 1, 98 - y, C_DIM);
        cv_rect(i, y, 1, 2, d > -10 ? C_WHITE : C_HI);
    }
}

/* LOW: this bar's kicks, the roll between them, the open off-beats; and how much rumble lies under it */
static void draw_low(void)
{
    static const char *const ROW[3] = {"KICK", "ROLL", "UNZ"};
    uint32_t r, s, play = (eng.step + 15u) % 16u;
    int32_t h = (int32_t)set.par[TM_P_ROLL] * 8 / 100, w = (int32_t)set.par[TM_P_RUMBLE] * 186 / 100;
    for (r = 0; r < 3u; r++) {
        int32_t y = 4 + (int32_t)r * 20;
        cv_text(4, y, &FONT_T, ROW[r], C_GRAY);
        for (s = 0; s < 16u; s++) {
            int32_t x = 44 + (int32_t)s * 12;
            cv_rect(x, y + 1, 10, 10, s == play ? C_DIM : C_LINE);
            if (r == 0 && ((!(s & 3u) && (eng.bar_mask >> (s >> 2) & 1)) || (int)s == eng.ghost_step))
                cv_rect(x + 1, y + 2, 8, 8, accent());
            else if (r == 1 && (s & 3u) && h > 0 && !eng.quiet && eng.mute[TM_V_SUB] == 0)
                cv_rect(x + 1, y + 10 - h, 8, h, K_AMBER);
            else if (r == 2 && (eng.hat_open >> s & 1u))
                cv_rect(x + 1, y + 2, 8, 8, K_BONE);
        }
    }
    cv_text(4, 68, &FONT_T, "RUMBLE", C_GRAY);
    cv_rect(48, 71, 186, 6, C_LINE);
    cv_rect(48, 71, w, 6, C_DIM);
    for (s = 0; (int32_t)s * 6 < w; s++)     /* it rolls */
        cv_rect(48 + (int32_t)s * 6 + (int32_t)((ui.run_ms / 90u) % 6u), 71, 2, 6, accent());
}

/* FLOOR: the tempo, the stab loop as it is this phrase, the clap */
static void draw_floor(void)
{
    uint32_t s, play = (eng.step + 15u) % 16u;
    char t[12];
    int_text(120 + (30 * (int32_t)set.par[TM_P_TEMPO] + 50) / 100, t);
    cv_text(4, 0, &APP_BIG_FONT, t, C_WHITE);
    cv_text(4 + text_w(&APP_BIG_FONT, t) + 6, 14, &FONT_T, "BPM", C_GRAY);
    cv_rect(120, 6, 110, 8, C_LINE);         /* how hard it hits the ceiling right now */
    cv_rect(120, 6, (int32_t)((eng.drive_now - 1.0f) * 44.0f), 8, eng.wall > 0.3f ? K_RED : accent());
    cv_text(120, 18, &FONT_T, "DRIVE", C_GRAY);
    cv_text(4, 44, &FONT_T, "STAB", C_GRAY);
    cv_text(4, 76, &FONT_T, "CLAP", C_GRAY);
    for (s = 0; s < 16u; s++) {
        int32_t x = 44 + (int32_t)s * 12, n = (int32_t)eng.st_note[s] - 44;
        cv_rect(x, 36, 10, 26, s == play ? C_DIM : C_LINE);
        if (eng.st_mask >> s & 1u)           /* higher notes sit higher; the flat second is red */
            cv_rect(x + 1, 56 - n, 8, 5, eng.st_note[s] == 46u ? K_RED : accent());
        cv_rect(x, 74, 10, 10, s == play ? C_DIM : C_LINE);
        if ((s == 4u || s == 12u) && (eng.clap_on || eng.wall > 0.25f))
            cv_rect(x + 1, 75, 8, 8, K_BONE);
    }
}

/* WORLD: the siren's wail, and how far into a break, a build or THE WALL it is */
static void draw_world(void)
{
    static const char *const ROW[3] = {"BREAK", "BUILD", "WALL"};
    float v[3];
    uint32_t i;
    int32_t x, px = 0, py = 0;
    v[0] = eng.brk; v[1] = eng.rise; v[2] = eng.wall;
    for (x = 0; x < 232; x += 4) {           /* the siren: its pitch over the last and next seconds */
        float ph = (float)(eng.si_lfo.ph >> 8) * (1.0f / 16777216.0f) + (float)(x - 116) * 0.0012f;
        int32_t y = 22 - (int32_t)(16.0f * fm_sin_turns(ph - (float)(int32_t)ph) * (0.3f + eng.si_amp * 8.0f));
        if (x)
            cv_line(4 + px, py, 4 + x, y, x > 108 && x <= 120 ? C_WHITE : K_PINK);
        px = x;
        py = y;
    }
    for (i = 0; i < 3u; i++) {
        int32_t y = 48 + (int32_t)i * 15;
        cv_text(4, y, &FONT_T, ROW[i], v[i] > 0.3f ? C_WHITE : C_GRAY);
        cv_rect(50, y + 3, 180, 6, C_LINE);
        cv_rect(50, y + 3, (int32_t)(fm_clampf(v[i], 0.0f, 1.0f) * 180.0f), 6, i == 2u ? K_RED : i == 1u ? K_AMBER : K_BONE);
    }
}

/* the voices, the one VOICE and MOD show in white */
static void draw_tabs(void)
{
    uint32_t i;
    for (i = 0; i < TM_NV; i++) {
        int32_t x = 4 + (int32_t)i * 34;
        cv_text(x, 2, &FONT_T, VOICE_NAME[i], i == ui.voice ? C_WHITE : eng.mute[i] > 0 ? K_WHY : C_DIM);
        if (i == ui.voice)
            cv_rect(x, 15, 28, 2, accent());
    }
}

/* VOICE: the envelope as long and as high as it is now (its modulator moves it), the tone's edge, the tune */
static void draw_voice(void)
{
    const float *q = eng.vp[ui.voice];
    float len = fm_exp2f(3.0f * (q[TM_VP_ENV] - 0.5f)), y = 1.0f, d;
    int32_t top = (int32_t)(q[TM_VP_LEVEL] * 64.0f), x, px = 10, py, cut = (int32_t)(q[TM_VP_TONE] * 70.0f);
    int32_t tune = (int32_t)(q[TM_VP_TUNE] * 62.0f), rise = ui.voice == TM_V_PAD || ui.voice == TM_V_SUB;
    char t[12];
    draw_tabs();
    cv_rect(10, 92, 104, 1, C_LINE);
    d = 1.0f - 1.0f / (16.0f * len);
    py = rise ? 92 : 92 - top;
    if (!rise)
        cv_line(10, 92, 10, py, accent());
    for (x = 12; x < 114; x += 2) {          /* the pad and the sub come in slowly; the others are struck and fall */
        int32_t ny;
        y *= d;
        ny = 92 - (int32_t)((float)top * (rise ? 1.0f - y : y));
        cv_line(px, py, x, ny, accent());
        px = x;
        py = ny;
    }
    cv_text(130, 24, &FONT_T, "TONE", C_GRAY);
    cv_line(130, 46, 146 + cut, 46, C_HI);
    cv_line(146 + cut, 46, 160 + cut, 60, C_HI);
    cv_text(130, 66, &FONT_T, "TUNE", C_GRAY);
    cv_rect(166, 70, 64, 1, C_LINE);
    cv_rect(197, 67, 1, 7, C_DIM);
    cv_rect(166 + tune, 66, 3, 9, ui.voice == TM_V_TICK ? C_DIM : accent());
    if (ui.voice == TM_V_TICK)
        cv_text(130, 80, &FONT_T, "TICK TICK TICK", K_BONE);
    else {
        par_text((uint32_t)TM_PV(ui.voice, TM_VP_TUNE), t);
        cv_text(130, 80, &FONT_T, t, C_HI);
    }
    par_text((uint32_t)TM_PV(ui.voice, TM_VP_KIND), t);      /* its character: SELECT turns it */
    cv_text(112 - text_w(&FONT_B, t), 22, &FONT_B, t, C_WHITE);
}

/* MOD: the voice's modulator as it runs, and where it goes */
static void draw_mod(void)
{
    static const int8_t STEPS[8] = {70, -30, 95, -80, 20, -55, 90, -10};
    uint32_t v = ui.voice, sh = par_zone((uint32_t)TM_PV(v, TM_VP_SHAPE));
    int32_t depth = (int32_t)set.par[TM_PV(v, TM_VP_DEPTH)] * 30 / 100, x, px = 10, py = 58, at;
    char t[24];
    draw_tabs();
    t[0] = 0;
    text_cat(t, depth ? "> " : "> NOTHING: ");
    text_cat(t, TARGET_NAME[par_zone((uint32_t)TM_PV(v, TM_VP_TARGET))]);
    cv_text(10, 20, &FONT_T, t, depth ? accent() : C_DIM);
    cv_rect(10, 58, 220, 1, C_LINE);
    for (x = 0; x <= 220; x += 2) {          /* two rounds of it (eight of the steps) */
        float ph = (float)x * (1.0f / 110.0f);
        int32_t ny;
        ph -= (float)(int32_t)ph;
        if (sh == 0u)
            ny = 58 - (int32_t)((float)depth * fm_sin_turns(ph));
        else if (sh == 1u)
            ny = 58 - (int32_t)((float)depth * (1.0f - 2.0f * ph));
        else
            ny = 58 - depth * STEPS[(x * 8 / 221) & 7] / 100;
        if (x)
            cv_line(px, py, 10 + x, ny, depth ? accent() : C_DIM);
        px = 10 + x;
        py = ny;
    }
    at = (int32_t)(eng.vlfo[v].ph >> 24) * 110 / 256;
    if (depth)
        cv_rect(10 + at, 26, 1, 64, C_HI);
}

/* nobody at the knobs for a while: the field. The sun beats with the kick and sinks as the itch grows, the ground
 * runs toward you while the floor does, the stab loop is the fence, the siren a searchlight, and the effigy burns
 * when the machine is hot or THE WALL comes down. In the dark there is only the sky. */
static uint32_t hash_u(uint32_t x)
{
    x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
    return x;
}

static void draw_field(void)
{
    const int32_t HY = 92, CX = 120;
    uint16_t acc = accent();
    int32_t dark = eng.dark != 0, i, r, cy, dy;
    float fire = fm_maxf(eng.heat, eng.wall), ph;
    uint32_t f = ui.frame, play = (eng.step + 15u) % 16u;

    for (i = 0; i < 40; i++) {               /* the sky: more of it when the floor is gone */
        uint32_t h = hash_u((uint32_t)i * 7919u);
        if ((int32_t)(h >> 8 & 63u) < 10 + (int32_t)(50.0f * eng.brk) + (dark ? 60 : 0) && ((h + f / 3u) & 7u))
            cv_rect((int32_t)(h % 236u) + 2, (int32_t)(h >> 16) % (HY - 6), 1, 1, (h >> 4 & 3u) ? C_DIM : K_BONE);
    }
    if (!dark) {                             /* the sun, slit like an old poster */
        r = 22 + (int32_t)(7.0f * eng.duck);
        cy = HY - 14 + (int32_t)(30.0f * eng.itch);
        for (dy = -r; dy <= r && cy + dy < HY; dy++) {
            int32_t w = (int32_t)fm_sqrtf((float)(r * r - dy * dy));
            if (dy > 2 && ((dy + (int32_t)(f >> 1)) % 6) == 0)
                continue;
            cv_rect(CX - w, cy + dy, 2 * w, 1, acc);
        }
    }
    if (eng.si_amp > 0.004f && !dark) {      /* the siren is a searchlight */
        float a = 0.08f + 0.34f * (0.5f + 0.5f * fm_sin_turns((float)(eng.si_lfo.ph >> 8) * (1.0f / 16777216.0f)));
        int32_t x = 14 + (int32_t)(230.0f * fm_sin_turns(a + 0.25f)), y = HY - (int32_t)(230.0f * fm_sin_turns(a));
        cv_line(14, HY - 8, x, y, K_PINK);
        cv_rect(12, HY - 10, 4, 10, C_GRAY);
    }
    cv_rect(0, HY, 240, 1, dark ? C_LINE : C_GRAY);
    for (i = -7; i <= 7; i++)                /* the ground */
        cv_line(CX + i * 6, HY, CX + i * 44, 143, C_LINE);
    ph = (float)(eng.step & 3u) * 0.25f;
    for (i = 0; i < 6; i++) {
        float z = ((float)i + (eng.bar_mask ? ph : 0.37f)) * (1.0f / 6.0f);
        cv_rect(0, HY + 1 + (int32_t)(51.0f * z * z), 240, 1, eng.wall > 0.3f ? K_RED : i == 0 || !eng.bar_mask ? C_LINE : C_DIM);
    }
    for (i = 0; i < 16; i++)                 /* the fence: the stab loop */
        if (eng.st_mask >> i & 1u) {
            int32_t on = (uint32_t)i == play && !dark;
            cv_rect(6 + i * 15, HY - (on ? 9 : 4), 2, on ? 9 : 4, on ? (eng.st_note[i] == 46u ? K_RED : K_BONE) : C_DIM);
        }
    {                                        /* the effigy, arms up */
        uint16_t c = fire > 0.5f ? K_AMBER : dark ? C_DIM : C_BLACK;
        int32_t b = HY - 1;
        cv_rect(CX - 1, b - 30, 3, 20, c);
        cv_line(CX, b - 10, CX - 7, b, c);
        cv_line(CX, b - 10, CX + 7, b, c);
        cv_line(CX, b - 24, CX - 12, b - 36, c);
        cv_line(CX, b - 24, CX + 12, b - 36, c);
        cv_rect(CX - 3, b - 38, 7, 7, c);
        if (fire > 0.2f)                     /* and it burns */
            for (i = 0; i < (int32_t)(40.0f * fire); i++) {
                uint32_t h = hash_u((uint32_t)i * 2654435761u + 17u);
                int32_t up = (int32_t)((f * (2u + (h & 3u)) + (h >> 8)) % 48u);
                int32_t x = CX + (int32_t)(h >> 16 & 31u) - 16 + (int32_t)((h >> 4 & 7u) * (uint32_t)up) / 24 - up / 7;
                cv_rect(x, b - 8 - up, up < 16 ? 3 : 2, up < 16 ? 3 : 2, up < 14 ? K_BONE : up < 30 ? K_AMBER : K_RED);
            }
    }
    for (i = 0; i < (int32_t)(eng.wn_amp * 160.0f) && i < 24; i++) {     /* the wind */
        uint32_t h = hash_u((uint32_t)i * 40503u + 5u);
        int32_t x = (int32_t)((h + f * (9u + (h >> 20 & 7u))) % 280u) - 20;
        cv_rect(x, (int32_t)(h >> 8) % 130 + 4, 10 + (int32_t)(h >> 28), 1, C_DIM);
    }
    if (dark)
        cv_text(CX - text_w(&FONT_T, "NOBODY CAME") / 2, 60, &FONT_T, "NOBODY CAME", K_BONE);
}

/* The scenes below are Evan's journal pages: dot-grid marker drawings. Their rules are his: the pen moves dot to
 * dot, lines echo lines, and everything mirrors. The music holds the pen. */
#define J_TEAL RGB(25, 181, 200)
#define J_BLUE RGB(31, 111, 208)
#define J_MAG RGB(230, 57, 155)
#define J_YEL RGB(247, 204, 40)
#define J_ORA RGB(240, 130, 40)
#define J_PUR RGB(120, 70, 230)
#define J_ROSE RGB(255, 120, 170)
#define J_MAROON RGB(190, 50, 80)
#define J_GREEN RGB(120, 200, 70)
#define J_DOT RGB(43, 45, 54)

static void pen(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    cv_line(x0, y0, x1, y1, c);
    if (x0 == x1)
        cv_line(x0 + 1, y0, x1 + 1, y1, c);
    else
        cv_line(x0, y0 + 1, x1, y1 + 1, c);
}

/* the mandala: strokes in one quadrant, in units of eight pixels from the centre, ring by ring outward */
#define M_MAX 110
static struct { int8_t u0, v0, u1, v1; uint8_t col, ring; } m_st[M_MAX];    /* ring 0: the centre; 1..13: the plate's notes, low to high */
static uint8_t m_ring, m_per[TM_NCELL + 1];

static void m_add(int32_t u0, int32_t v0, int32_t u1, int32_t v1, uint32_t col)
{
    if (ui.m_n < M_MAX && (u0 != u1 || v0 != v1)) {
        m_st[ui.m_n].u0 = (int8_t)u0; m_st[ui.m_n].v0 = (int8_t)v0;
        m_st[ui.m_n].u1 = (int8_t)u1; m_st[ui.m_n].v1 = (int8_t)v1;
        m_st[ui.m_n].ring = m_ring;
        m_per[m_ring]++;
        m_st[ui.m_n++].col = (uint8_t)col;
    }
}

static void m_side(uint32_t *h, int32_t r, int32_t lim, int32_t across, uint32_t col)
{
    int32_t p = 0;
    while (p < lim) {
        int32_t len;
        *h = hash_u(*h + 0x9E3779B9u);
        len = 1 + (int32_t)(*h % 3u);
        if (p + len > lim)
            len = lim - p;
        if ((*h >> 4 & 7u) == 0u)            /* a spur to the next ring: lines echo lines, and sometimes touch */
            across ? m_add(p, r, p, r + 1, col) : m_add(r, p, r + 1, p, col);
        else if ((*h >> 8 & 3u) != 0u)       /* a dash; one time in four the pen lifts */
            across ? m_add(p, r, p + len, r, col) : m_add(r, p, r, p + len, col);
        p += len + (int32_t)(*h >> 12 & 1u);
    }
}

static void m_make(void)
{
    uint32_t h = hash_u(ui.m_seed * 2246822519u + (uint32_t)set.seed), off = h & 3u;
    int32_t r;
    ui.m_n = 0;
    for (r = 0; r <= TM_NCELL; r++)
        m_per[r] = 0;
    m_ring = 0;
    m_add(0, 1, 1, 1, off);                  /* the square at the centre */
    m_add(1, 0, 1, 1, off);
    for (r = 2; r <= 14; r++) {
        uint32_t col = ((uint32_t)r / 2u + off + (h >> (r & 15) & 1u)) & 3u;
        int32_t lim = r < 8 ? r : 8, cut;
        m_ring = (uint8_t)(r - 1 <= TM_NCELL ? r - 1 : TM_NCELL);
        h = hash_u(h + (uint32_t)r);
        cut = r <= 8 && (h & 3u) != 0u;      /* the corner is cut at forty-five degrees, three times in four */
        m_side(&h, r, lim - cut, 0, col);
        if (r <= 8) {
            m_side(&h, r, r - cut, 1, col);
            if (cut)
                m_add(r, r - 1, r - 1, r, col);
        } else if ((h >> 6 & 3u) == 0u) {    /* past the page's height: an arrowhead on the axis */
            m_add(r, 0, r + 1, 1, col);
        }
    }
    ui.m_made = ui.m_seed + 1u;
    ui.m_ink = 0;
}

/* The mandala is the plate: a ring a note, low at the centre and high at the rim. A ring holds as much ink as its
 * note has life, in colour while a voice sounds it and white as it moves. SYMMETRY pulls the two halves apart, as it does the sound. */
static void draw_mandala(int32_t cy)
{
    static const uint16_t PAL[3][4] = {{J_TEAL, J_BLUE, J_MAG, J_YEL}, {J_ROSE, K_BONE, J_MAROON, J_ORA},
                                       {J_BLUE, J_ORA, J_PUR, J_GREEN}};
    const uint16_t *pal = PAL[ui.m_seed % 3u];
    int32_t i, x, y, k, sx = (100 - (int32_t)set.par[TM_P_SYMMETRY]) * 24 / 100;
    uint8_t seen[TM_NCELL + 1], ink[TM_NCELL + 1], snd[TM_NCELL + 1];
    if (ui.m_made != ui.m_seed + 1u)
        m_make();
    if (ui.m_flash == -2 && ui.m_n > 2) {    /* the plate moved: one stroke is drawn again, a dot further or nearer */
        i = (int32_t)(ui_rnd() % (uint32_t)ui.m_n);
        if (m_st[i].u0 == m_st[i].u1 && m_st[i].v1 > m_st[i].v0 + 1)
            m_st[i].v1--;
        else if (m_st[i].v0 == m_st[i].v1 && m_st[i].u1 > m_st[i].u0 + 1)
            m_st[i].u1--;
        else
            m_st[i].col = (uint8_t)((m_st[i].col + 1u) & 3u);
        ui.m_flash = (int32_t)ui.last_a + 1; /* and the ring of the note that moved lights */
        ui.m_lit = ui.frame + 6u;
    }
    seen[0] = 0; ink[0] = m_per[0]; snd[0] = 0;
    for (k = 1; k <= TM_NCELL; k++) {
        uint32_t v;
        seen[k] = 0;
        snd[k] = 0;
        ink[k] = (uint8_t)(eng.life[k - 1] > 0.0f ? 1 + (int32_t)(eng.life[k - 1] * (float)(m_per[k] - 1) + 0.5f) : 0);
        for (v = 0; v < TM_NVOICE; v++)
            if (eng.v[v].cell == k - 1)
                snd[k] = 1;
    }
    for (y = cy & 7; y < 144; y += 8)        /* the paper's dots */
        for (x = 0; x < 240; x += 8)
            cv_rect(x, y, 1, 1, J_DOT);
    for (i = 0; i < ui.m_n; i++) {
        uint32_t g = m_st[i].ring;
        uint16_t c;
        int32_t a = m_st[i].u0 * 8, b = m_st[i].v0 * 8, d = m_st[i].u1 * 8, e = m_st[i].v1 * 8;
        if (seen[g]++ >= ink[g])
            continue;
        c = (int32_t)g == ui.m_flash && ui.frame < ui.m_lit ? C_WHITE : snd[g] || !g ? pal[m_st[i].col] : C_DIM;
        pen(120 + sx + a, cy + b, 120 + sx + d, cy + e, c);
        pen(120 - sx - a, cy + b, 120 - sx - d, cy + e, c);
        pen(120 + sx + a, cy - b, 120 + sx + d, cy - e, c);
        pen(120 - sx - a, cy - b, 120 - sx - d, cy - e, c);
    }
    cv_rect(119, cy - 1, 3, 3, eng.duck > 0.3f ? C_WHITE : pal[3]);  /* the dot at the centre beats */
}

/* MOTION: the knob it holds, where the hand left it (the mark) and where the slow hand has it now */
static void draw_motion(void)
{
    static const char *const NAME[4] = {"RATE", "DEPTH", "SHAPE", "AIM"};
    char t[24];
    uint32_t i, p = MO.p;
    int on = p != P_SEED && p < TM_NPARAM;
    cv_text(6, 4, &FONT_T, "A SLOW HAND ON", C_GRAY);
    for (i = 0; i < 4u; i++) {               /* the four hands: the one shown is framed, a busy one is lit */
        int busy = ui.mo[i].p != P_SEED && ui.mo[i].depth;
        cv_rect(170 + (int32_t)i * 17, 3, 14, 11, i == ui.mo_sel ? C_WHITE : C_LINE);
        cv_rect(171 + (int32_t)i * 17, 4, 12, 9, busy ? accent() : C_BLACK);
    }
    t[0] = 0;
    if (on)
        par_name(p, t);
    cv_text(6, 18, &FONT_B, on ? t : "NO KNOB YET", on ? C_WHITE : C_DIM);
    cv_rect(6, 50, 228, 12, C_LINE);
    cv_rect(7, 51, 226, 10, C_BLACK);
    if (on) {
        int32_t c = (int32_t)set.par[p], v = MO.depth && want_run ? MO.now : c, half = MO.depth * 113 / 100;
        cv_rect(7 + clamp(c * 226 / 100 - half, 0, 226), 60, clamp(2 * half, 0, 226), 1, C_DIM);     /* how far it reaches */
        cv_rect(7, 51, v * 226 / 100, 10, MO.depth ? accent() : C_DIM);
        cv_rect(6 + c * 226 / 100, 46, 2, 20, C_WHITE);
    } else
        cv_text(6, 68, &FONT_T, "TURN ANY KNOB, THEN LFO TWICE. SELECT: HAND", C_DIM);
    for (i = 0; i < 4u; i++) {
        int32_t x = 10 + (int32_t)i * 57;
        cv_text(x, 100, &FONT_T, NAME[i], C_GRAY);
        t[0] = 0;
        if (i == 0u) int_text(MO.rate, t);
        else if (i == 1u) { if (MO.depth) int_text(MO.depth, t); else text_cat(t, "OFF"); }
        else if (i == 2u) text_cat(t, SHAPE_NAME[MO.shape]);
        else text_cat(t, on ? "KNOB" : "-");
        cv_text(x, 112, &FONT_XS, t, C_WHITE);
        cv_rect(x, 132, 50, 3, C_LINE);
        if (i < 2u)
            cv_rect(x, 132, (i ? MO.depth : MO.rate) / 2, 3, accent());
    }
}

/* VIBES: nine places, a white key each; the one loaded last is lit */
static void draw_vibes(void)
{
    uint32_t k;
    char t[4];
    for (k = 0; k < NVIBE + 2u; k++) {
        int32_t x = k < 5u ? 6 : 124, y = 8 + (int32_t)(k % 5u) * 24;
        int on = k == vibe_now, dead = k == 0u && !vibe_has_back;
        cv_rect(x, y, 110, 20, on ? accent() : C_LINE);
        cv_rect(x + 1, y + 1, 108, 18, C_BLACK);
        int_text((int32_t)k + 1, t);
        cv_text(x + 5, y + 6, &FONT_T, t, C_GRAY);
        cv_text(x + 18, y + 6, &FONT_T, VIBE_NAME[k], dead ? C_DIM : on ? C_WHITE : C_GRAY);
    }
    cv_text(124, 108, &FONT_T, "KEYS OR ANY KNOB", C_DIM);
    cv_text(6, 132, &FONT_T, "A VIBE MOVES EVERY KNOB. 1 TAKES IT BACK", C_DIM);
}

/* ARP: the figure over one bar, low notes low; the answer (an octave under) in amber */
static void draw_arp(void)
{
    uint32_t st = par_zone(TM_P_ARP), rz = par_zone(TM_P_ARATE), ev = rz == 0u ? 4u : rz == 1u ? 2u : 1u;
    uint32_t n = 2u + par_zone(TM_P_ARANGE), s, pos = 0, play = (eng.step + 15u) % 16u;
    for (s = 0; s < 16u; s++) {
        int32_t x = 8 + (int32_t)s * 14, down = 0;
        uint32_t k;
        cv_rect(x, 90, 12, 2, s == play ? C_WHITE : s % 4u ? C_LINE : C_DIM);
        if (!st || s % ev)
            continue;
        if (st == 1u) k = pos % n;
        else if (st == 2u) k = n - 1u - pos % n;
        else if (st == 3u) { k = pos % (2u * n - 2u); if (k >= n) k = 2u * n - 2u - k; }
        else if (st == 4u) { uint32_t q = (s % 8u) / ev; down = s >= 8u; k = down ? n - 1u - q % n : q % n; }
        else k = hash_u(s * 7u + eng.step / 16u) % n;
        pos++;
        cv_rect(x, 66 - (int32_t)k * 8 + (down ? 14 : 0), 12, 6, s == play ? C_WHITE : down ? K_AMBER : accent());
    }
    if (!st)
        cv_text(8, 40, &FONT_T, "OFF: THE BLEEP COMES WHEN IT LIKES", C_DIM);
    {
        static const char *const NOTE[12] = {"F", "F#", "G", "G#", "A", "A#", "B", "C", "C#", "D", "D#", "E"};
        char t[24];
        t[0] = 0;
        text_cat(t, "KEYS PLAY IT. ON ");
        text_cat(t, NOTE[ui.arp_key % 12u]);
        cv_text(8, 4, &FONT_T, t, ui.arp_key == 4u ? C_GRAY : C_WHITE);
    }
}

/* a picture page keeps one line for its four knobs: the picture is the rest */
static void draw_strip(void)
{
    uint32_t i, j;
    char t[24], v[12];
    cv_rect(0, 131, 240, 13, C_BLACK);
    for (i = 0; i < 4u; i++) {
        uint32_t p = page_par(i);
        t[0] = 0;
        text_cat(t, par_label(p));
        text_cat(t, " ");
        par_text(p, v);
        for (j = 0; v[j]; j++)
            if (v[j] == ' ')
                v[j] = 0, v[j + 1] = 0;      /* the number alone: there is no room for its unit */
        text_cat(t, v);
        cv_text(3 + (int32_t)i * 60, 134, &FONT_T, t, C_GRAY);
    }
}

/* the loom: sixteen bars for sixteen steps, and the window that rolls along them */
static void draw_loom(void)
{
    uint32_t i, play = (eng.step + 15u) % 16u, dr = set.par[TM_P_DRIVE];
    float t = (float)(eng.step & 63u) * (1.0f / 64.0f);
    int32_t mark = (int32_t)set.par[TM_P_STAB] * 9 / 100;            /* STAB: how much ink its marks get */
    uint16_t cold = dr < 34u ? J_YEL : dr < 67u ? J_ORA : J_MAROON;  /* DRIVE heats the bars */
    char b[12];
    for (i = 0; i < 16u; i++) {
        int32_t x = (int32_t)i * 15, top = 36 + (int32_t)(31.0f * fm_sin_turns(t + (float)i * (1.0f / 16.0f)));
        int32_t hit = (int32_t)(eng.st_mask >> i & 1u);
        uint16_t bar = i == play ? K_BONE : eng.wall > 0.3f && ((i ^ ui.frame) & 1u) ? J_ORA : cold;
        cv_rect(x + 1, 0, 13, top, bar);
        cv_rect(x + 1, top + 72, 13, 144 - top - 72, bar);
        cv_rect(x + 1, top, 13, 72, K_BONE);                         /* the window: paper */
        cv_rect(x, 0, 2, 144, J_MAG);
        cv_rect(x + 13, 0, 2, 144, J_MAG);
        cv_rect(x, top, 15, 2, J_MAG);
        cv_rect(x, top + 14, 15, 2, J_MAG);
        cv_rect(x, top + 56, 15, 2, J_MAG);
        cv_rect(x, top + 70, 15, 2, J_MAG);
        if (eng.hat_mask >> i & 1u)
            cv_rect(x + 6, top + 18, 3, 36, J_BLUE);
        if (!(i & 3u) && (eng.bar_mask >> (i >> 2) & 1))             /* the kick: a block on its beat */
            cv_rect(x + 3, top + 30, 9, 12, J_PUR);
        if ((i == 4u || i == 12u) && eng.clap_on && set.par[TM_P_CLAP])      /* the clap: a pink one on two and four */
            cv_rect(x + 3, top + 20, 9, 6, J_MAG);
        cv_rect(x + 6, top + 5, 3, 7, J_DOT);
        cv_rect(x + 6, top + 61, 3, 7, J_DOT);
        if (hit && mark) {
            cv_rect(x + 7 - (mark + 1) / 2, top + 4, mark + 1, 9, J_ORA);
            cv_rect(x + 7 - (mark + 1) / 2, top + 60, mark + 1, 9, J_ORA);
        }
    }
    int_text(120 + (30 * (int32_t)set.par[TM_P_TEMPO] + 50) / 100, b);
    text_cat(b, " BPM");
    cv_rect(0, 0, text_w(&FONT_T, b) + 6, 12, C_BLACK);
    cv_text(3, 2, &FONT_T, b, C_WHITE);
}

/* the plus page: pluses, two fields of dots, and hatched circles that overlap */
static int32_t venn_own(int32_t x, int32_t y, const int32_t (*c)[3])
{
    int32_t k;
    for (k = 0; k < 5; k++) {
        int32_t dx = x - c[k][0], dy = y - c[k][1];
        if (dx * dx + dy * dy < c[k][2] * c[k][2])
            return k + 1;
    }
    return 0;
}

static void draw_venn(void)
{
    /* blue hatch, blue hatch, pink upright hatch, dots, dots: the first that holds a point owns it */
    static const int16_t HOME[5][3] = {{104, 56, 32}, {168, 98, 26}, {136, 80, 36}, {58, 48, 46}, {198, 104, 44}};
    int32_t c[5][3], k, x, y, sw = (int32_t)(10.0f * eng.duck + 8.0f * eng.brk);
    for (k = 0; k < 5; k++) {
        float ph = (float)(ui.frame % 600u) * (1.0f / 600.0f) + (float)k * 0.21f;
        c[k][0] = HOME[k][0] + (int32_t)(10.0f * fm_sin_turns(ph));
        c[k][1] = HOME[k][1] + (int32_t)(7.0f * fm_sin_turns(ph * 2.0f + 0.3f));
        c[k][2] = HOME[k][2] + (k < 3 ? sw : sw / 2);
    }
    /* four of the circles are the world's four knobs: as big as each is loud */
    c[0][2] = 6 + (int32_t)set.par[TM_P_SIREN] * 44 / 100 + sw;
    c[1][2] = 6 + (int32_t)set.par[TM_P_WIND] * 40 / 100 + sw;
    c[2][2] = 6 + (int32_t)set.par[TM_P_DOOM] * 60 / 100 + sw;
    c[3][2] = 6 + (int32_t)set.par[TM_P_CLANG] * 80 / 100 + sw / 2;
    for (y = 3; y < 144; y += 6)
        for (x = 3; x < 240; x += 6) {
            k = venn_own(x, y, c);
            if (k >= 4)
                cv_rect(x, y, 2, 2, J_ROSE);
        }
    for (y = 2; y < 144; y += 6)             /* the hatch runs until another circle takes the page */
        for (x = 0; x < 240; x += 4) {
            k = venn_own(x, y, c);
            if (k == 1 || k == 2)
                cv_rect(x, y, 4, 2, J_TEAL);
        }
    for (x = 2; x < 240; x += 6)
        for (y = 0; y < 144; y += 4)
            if (venn_own(x, y, c) == 3)
                cv_rect(x, y, 2, 4, RGB(255, 160, 205));
    for (y = 8; y < 144; y += 16)            /* a plus on a border loses the arms that cross it */
        for (x = 8; x < 240; x += 16) {
            if (venn_own(x, y, c))
                continue;
            if (!venn_own(x - 6, y, c)) cv_rect(x - 5, y, 5, 2, J_PUR);
            if (!venn_own(x + 6, y, c)) cv_rect(x, y, 6, 2, J_PUR);
            if (!venn_own(x, y - 6, c)) cv_rect(x, y - 5, 2, 5, J_PUR);
            if (!venn_own(x, y + 6, c)) cv_rect(x, y, 2, 6, J_PUR);
        }
    if (ui.page == PG_WORLD && !ui.idle) {   /* played: each circle says whose it is */
        static const char *const WHO[4] = {"SIREN", "WIND", "DOOM", "CLANG"};
        for (k = 0; k < 4; k++) {
            int32_t w = text_w(&FONT_T, WHO[k]);
            cv_rect(c[k][0] - w / 2 - 2, c[k][1] - 6, w + 4, 12, C_BLACK);
            cv_text(c[k][0] - w / 2, c[k][1] - 4, &FONT_T, WHO[k], C_WHITE);
        }
    }
}

static void draw_idle(void)
{
    uint32_t sc = ui.force;
    if (!sc)
        sc = eng.dark != 0 || eng.itch > 0.35f ? 4u
           : eng.wall > 0.3f || eng.rise > 0.3f || eng.heat > 0.5f ? 2u
           : eng.brk > 0.5f || ui.call >= 0 ? 3u : 1u;
    if (sc == 4u) draw_field();
    else if (sc == 2u) draw_loom();
    else if (sc == 3u) draw_venn();
    else draw_mandala(72);
    if (eng.gate < 0.5f && eng.dark == 0)
        cv_rect(0, 0, 240, 144, C_BLACK);    /* the hole */
}

static void draw_main(void)
{
    char t[40], u[12];
    uint32_t i;
    cv_begin(240, 144, C_BLACK);
    if (want_run)                            /* stopped, the pictures stand too */
        ui.frame++;
    ui.idle = !ui.deep && ((want_run && plat_ms() - ui.hand_ms > 20000u) || ui.force);
    if (ui.idle) {
        draw_idle();
        cv_blit(0, 36);
        return;
    }
    if (ui.deep == 1) {                      /* FX held: the state, eight minutes of it */
        draw_traces(2, 28, 1);
    } else if (ui.deep == 2) {               /* SEQ held: the plate, and who sounds on it */
        draw_plate(4, 60, 1);
        for (i = 0; i < TM_NVOICE; i++) {
            t[0] = 0;
            if (eng.v[i].cell >= 0) {
                note_name(tm_cell_note(eng.v[i].cell), t, 0);
                text_cat(t, "  LIFE ");
                int_text((int32_t)(eng.life[eng.v[i].cell] * 100.0f), u);
                text_cat(t, u);
                text_cat(t, eng.v[i].ratio > 2.5f ? "  x3" : eng.v[i].ratio > 1.5f ? "  x2" : eng.v[i].ratio < 0.8f ? "  x1/2" : "  x1");
            } else
                text_cat(t, "-");
            cv_text(10 + (int32_t)(i & 1u) * 116, 88 + (int32_t)(i >> 1) * 15, &FONT_T, t, eng.v[i].cell >= 0 ? C_HI : C_DIM);
        }
        cv_text(10, 124, &FONT_T, "THE PLATE: EVERY NOTE IS KEPT A WHILE", C_DIM);
    } else {
        if (ui.page == PG_FIELD) {
            draw_meters(2, 11);
            draw_plate(62, 26, 0);
        } else if (ui.page == PG_AGENTS) {
            static const char *const MOVE[] = {"SEED", "ECHO", "MUTATE"};
            draw_mandala(66);                /* the plate, drawn: a ring a note */
            if (ui.last_ev) {
                t[0] = 0;
                text_cat(t, MOVE[ui.last_ev - TM_EV_SEED]);
                text_cat(t, " ");
                note_name(tm_cell_note(ui.last_a), u, 0);
                text_cat(t, u);
                cv_rect(0, 0, text_w(&FONT_T, t) + 8, 12, C_BLACK);
                cv_text(3, 2, &FONT_T, t, C_HI);
            }
        } else if (ui.page == PG_ARP)
            draw_arp();
        else if (ui.page == PG_DRIFT)
            draw_traces(0, 19, 0);
        else if (ui.page == PG_PATTERN || ui.page == PG_HITS || ui.page == PG_RATCHET)
            draw_grid();
        else if (ui.page == PG_SPACE)
            draw_space();
        else if (ui.page == PG_LOW)
            draw_low();
        else if (ui.page == PG_FLOOR)
            draw_loom();
        else if (ui.page == PG_WORLD)
            draw_venn();
        else if (ui.page == PG_VOICE)
            draw_voice();
        else if (ui.page == PG_MOD)
            draw_mod();
        if (ui.page == PG_MOTION)
            draw_motion();
        else if (ui.page == PG_VIBES)
            draw_vibes();
        else if (ON_STRIPS)
            draw_mix();
        else if (ui.page == PG_AGENTS || ui.page == PG_FLOOR || ui.page == PG_WORLD)
            draw_strip();                    /* a journal page: the picture is the instrument */
        else
            draw_knobs();
    }
    cv_blit(0, 36);
}

static void draw_foot(uint32_t now)
{
    char t[24];
    cv_begin(240, 56, C_BLACK);
    if (ui.call >= 0) {                      /* a memory sounds: its date and its line stay while it does */
        cv_text(10, 1, &FONT_XS, CALL_YEAR[ui.call], K_AMBER);
        cv_text(10, 17, &FONT_XS, CALL_LINE[ui.call], K_BONE);
    } else {
        cv_text(10, 1, &FONT_XS, ui.log[0], C_HI);
        cv_text(10, 17, &FONT_XS, ui.log[1], C_GRAY);
    }
    if (now < ui.turn_until && ui.turn_p != P_SEED) {        /* a hand on a knob: all of it, what it does, when it lands */
        uint32_t p = ui.turn_p, v = !IS_VP(p) ? 0u : (p - TM_P_VOICE) / TM_VP_N, n = par_zones(p), z;
        const char *w = WHEN_NAME[p < TM_P_VOICE ? PAR_WHEN[p] : p >= TM_P_ARP ? 1 : p >= TM_P_X ? 0 : v == TM_V_SUB || v == TM_V_PAD ? 0 : v == TM_V_KICK || v == TM_V_HATS ? 1 : 0];
        cv_rect(0, 0, 240, 56, C_BLACK);
        par_name(p, t);
        cv_text(10, 0, &FONT_XS, t, C_WHITE);
        par_text(p, t);
        cv_text(230 - text_w(&FONT_XS, t), 0, &FONT_XS, t, K_AMBER);
        cv_rect(10, 20, 220, 10, C_LINE);
        if (n)
            for (z = 0; z < n; z++)
                cv_rect(10 + (int32_t)(z * 220u / n) + 1, 21, (int32_t)(220u / n) - 2, 8, z == par_zone(p) ? accent() : C_DIM);
        else
            cv_rect(10, 20, (int32_t)set.par[p] * 220 / 100, 10, accent());
        cv_text(10, 38, &FONT_T, p < TM_P_VOICE ? PAR_DOES[p] : p < TM_P_X ? VP_DOES[(p - TM_P_VOICE) % TM_VP_N] : p < TM_P_CAVE ? "HOW MUCH GOES INTO THE ECHO"
                : p < TM_P_TIME ? "HOW MUCH GOES INTO THE CAVERN" : X_DOES[p - TM_P_TIME], C_GRAY);
        cv_text(230 - text_w(&FONT_T, w), 38, &FONT_T, w, K_AMBER);
        cv_blit(0, 184);
        return;
    }
    if (ui.lore && now < ui.lore_until)
        cv_text(10, 38, &FONT_T, ui.lore, K_BONE);
    else {
        t[0] = 0;
        text_cat(t, "BAR ");
        int_text((int32_t)seen_bar + 1, t + 4);
        cv_text(10, 38, &FONT_T, t, C_DIM);
    }
    int_text((int32_t)plat_cpu_pct(), t);
    text_cat(t, "%");
    cv_text(230 - text_w(&FONT_T, t), 38, &FONT_T, t, C_DIM);
    cv_blit(0, 184);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.page = PG_FIELD;
    ui.voice = TM_V_KICK;
    { uint32_t i; for (i = 0; i < 4u; i++) { ui.mo[i].p = P_SEED; ui.mo[i].rate = 30 + 10 * (int32_t)i; ui.mo[i].rnd = 0x1988u + i; } }
    ui.arp_key = 4;
    ui.deep = 0;
    ui.phase = TM_PH_FIDGET;
    ui.agent = ui.agent_key = -1;
    ui.call = -1;
    ui.rnd = 0x1988u;
    ui.lore_next = plat_ms() + 20000u;
    log_add("the keepers built this.");
    log_add("it runs on a battery now.");
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms(), i;
    input();
    speak();
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (want_run)                            /* the pictures' own clock: it stands while stopped */
        ui.run_ms += now - ui.run_at;
    ui.run_at = now;
    if (!want_run)
        ui.hist_at = now;
    if (now - ui.hist_at >= 2000u) {         /* the state's history, for the graph */
        ui.hist_at = now;
        for (i = 0; i < TM_NSTATE; i++)
            ui.hist[i][ui.hist_n % NHIST] = (uint8_t)(eng.state[i] * 100.0f);
        ui.hist_n++;
    }
    if (now - ui.drawn_at >= 100u)           /* the values drift: ten pictures a second are plenty */
        ui.redraw = 1;
    if (ui.redraw) {
        ui.redraw = 0;
        ui.drawn_at = now;
        draw_header(now);
        draw_main();
        draw_foot(now);
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    uint32_t i;
    for (i = 0; i < TM_NPARAM; i++)
        if (!strcmp(what, tm_par_name((int)i))) {
            *got = set.par[i];
            return 1;
        }
    if (!strcmp(what, "hand"))
        *got = (int32_t)ui.mo_sel;
    else if (!strcmp(what, "arpkey"))
        *got = (int32_t)ui.arp_key;
    else if (!strcmp(what, "voice"))              /* the voice VOICE and MOD show */
        *got = ui.voice;
    else if (!strcmp(what, "seed"))
        *got = set.seed;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "run"))
        *got = want_run;
    else if (!strcmp(what, "page"))
        *got = ui.page;
    else if (!strcmp(what, "call"))          /* the CALL that sounds, -1: none */
        *got = ui.call;
    else if (!strcmp(what, "called"))        /* 1: a CALL has come since the start */
        *got = ui.calls > 0;
    else if (!strcmp(what, "deep"))
        *got = ui.deep;
    else if (!strncmp(what, "scene", 5))     /* scene1..4: show that idle scene now (mandala, loom, plus page, field) */
        *got = (int)(ui.force = (uint32_t)(what[5] - '0'));
    else if (!strcmp(what, "kicking"))       /* 1: a kick has played */
        *got = seen_kicks > 0u;
    else if (!strcmp(what, "sounding"))      /* 1: the plate has a living note */
        *got = tm_cells_alive(&eng) != 0u;
    else if (!strcmp(what, "bar"))
        *got = (int)seen_bar;
    else if (!strcmp(what, "itch"))          /* 0 .. 100 */
        *got = (int)(eng.itch * 100.0f);
    else if (!strcmp(what, "phase"))         /* 0 FIDGET, 1 SETTLE, 2 CALL, 3 ITCH */
        *got = eng.phase;
    else if (!strcmp(what, "since"))         /* seconds since the last touch */
        *got = (int)((float)eng.since / eng.ctrl_rate);
    else if (!strcmp(what, "touches"))
        *got = (int)ui.touches;
    else if (!strcmp(what, "agents"))
        *got = (int)ui.agents;
    else if (!strcmp(what, "kick_out"))      /* bars the kick is still dropped by a key */
        *got = eng.mute[TM_V_KICK];
    else if (!strcmp(what, "space"))         /* 1: the delay and the cavern have their memory */
        *got = eng.dl.buf != 0;
    else
        return 0;
    return 1;
}
#endif
