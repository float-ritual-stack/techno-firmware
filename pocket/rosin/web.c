/* SPDX-License-Identifier: MPL-2.0 */
/* ROSIN with a crank for a finger (pocket/README.md): what the page can ask of it, and what it draws from. Compiled into a browser build of its
 * own (fm1-base's APP_WEB: this file sees all of the app's app.c), so neither the sketch's sources nor its firmware change.
 * The page calls between two quanta, on the thread the app runs on: it may go to the core directly. */
#define PH_EXPORT __attribute__((used, visibility("default")))
#define PH_HEAD 20
static struct { char text[96]; float st[PH_HEAD + RO_LANES + 32 + 16 + 2 * SK_DEEP]; } ph;

PH_EXPORT void ph_do(int what, int a, int b)          /* core.h's orders; what the screen shows of them goes with them.
                                                         ui.held and ui.brake stay out of it: they are the FM-1's own keys, and a frame that sees them differ lets go */
{
    if (what < 0 || what >= RO_CMDS || what == RO_ANCHOR)
        return;
    if (what == RO_STOP)
        ui.stop = a != 0;
    else if (what == RO_MUTE)
        ui.mute = (uint8_t)(a & 15);
    else if (what == RO_WEIGHT)
        ui.rim[a & 15] = (uint8_t)(b < 0 ? 0 : b > 4 ? 4 : b);
    ro_do(&core, what, a, b);
}
PH_EXPORT void ph_dial(int id, int v) { if (id >= 0 && id < SK_DEEP) set_to(id, v); }
PH_EXPORT void ph_wear(int k) { if (k >= 0 && k < RO_SKINS) wear(k); }
PH_EXPORT void ph_home(void) { anchor(); }            /* REC */
PH_EXPORT void ph_fresh(void) { button(B_ARP); ui.mute = 0; ro_do(&core, RO_MUTE, 0, 0); }
PH_EXPORT int ph_keep(void)                           /* SAVE; the page keeps the object */
{
    keep_all();
    return plat_store_save(OBJ_SETTINGS, &set, sizeof set) >= 0;
}
PH_EXPORT int ph_dials(void) { return SK_DEEP; }
PH_EXPORT int ph_lo(int id) { return SK_PAR[id].lo; }
PH_EXPORT int ph_hi(int id) { return SK_PAR[id].hi; }
PH_EXPORT int ph_pages(void) { return NPAGE; }
PH_EXPORT int ph_page(int p, int k) { return PAGE[p].k[k]; }

/* words, the firmware's own: 0 a dial's name; 1 what it is at (a: dial, b: value); 2 what it does; 3 a cellar's name; 4 a page's name */
PH_EXPORT const char *ph_text(int kind, int a, int b)
{
    char *t = ph.text;
    t[0] = 0;
    switch (kind) {
    case 0: put_s(t, LABEL[a]); break;
    case 1: put_value(t, a, b); break;
    case 2: put_s(t, SK_PAR[a].say); break;
    case 3: put_s(t, RO_SKIN[a].name); break;
    case 4: put_s(t, PAGE[a].name); break;
    default: break;
    }
    return t;
}

/* what the page draws from: PH_HEAD about the wheel (index.html's S names them); how many ms ago each lane, then each 32nd's rattle, sounded (-1 never);
 * the rim; the dials; and how far the drift leans each */
static float ago(uint32_t at) { return at ? (float)(core.now_n - at) * (1000.0f / P_SR) : -1.0f; }
PH_EXPORT int ph_state_n(void) { return (int)(sizeof ph.st / sizeof ph.st[0]); }
PH_EXPORT const float *ph_state(void)
{
    float *s = ph.st;
    int i;
    s[0] = (float)(core.ph >> 8) * (1.0f / 16777216.0f);
    s[1] = (float)core.turn;
    s[2] = core.e;
    s[3] = core.sp;
    s[4] = core.jerk;
    s[5] = core.bpm;
    s[6] = core.run;
    s[7] = core.rate;
    s[8] = (float)core.alone;
    s[9] = (float)core.nudges;
    s[10] = core.loud;
    s[11] = (float)core.stopped;
    s[12] = (float)core.mute;
    s[13] = (float)ui.skin;
    s[14] = (float)core.pinned;
    s[15] = (float)core.brake;
    s[16] = ro_second(&core);
    s[17] = (float)out_bad;
    s[18] = (float)out_clips;
    s[19] = core.event;
    for (i = 0; i < RO_LANES; i++)
        s[PH_HEAD + i] = ago(core.struck[i]);
    for (i = 0; i < 32; i++)
        s[PH_HEAD + RO_LANES + i] = ago(core.bark[i]);
    for (i = 0; i < 16; i++)
        s[PH_HEAD + RO_LANES + 32 + i] = (float)ui.rim[i];
    s += PH_HEAD + RO_LANES + 48;
    for (i = 0; i < SK_DEEP; i++) {
        s[i] = (float)want[i];
        s[SK_DEEP + i] = ro_leans(&core, i);
    }
    return ph.st;
}
