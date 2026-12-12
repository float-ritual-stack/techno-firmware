/* SPDX-License-Identifier: MPL-2.0 */
#ifndef sr_art_h
#define sr_art_h

/* One render-local sample of each volatile. It needn't be a coherent audio
 * tick: clamp independent fields before using them as indices/divisors. */
struct sa_frame {
    uint32_t sa_clock, sa_white, sa_mute, sa_bits[4];
    int sa_scene, sa_sub, sa_len[4], sa_pos[4], sa_meter[4];
};

static int sa_clip(int sa_v, int sa_lo, int sa_hi)
{
    return sa_v < sa_lo ? sa_lo : sa_v > sa_hi ? sa_hi : sa_v;
}

/* Interpolate in native RGB565 channels, with a sixteen-part weight. */
static uint16_t sa_mix(uint16_t sa_a, uint16_t sa_b, int sa_k)
{
    int sa_j = 16 - sa_k;
    int sa_r = (sa_j * (sa_a >> 11) + sa_k * (sa_b >> 11)) >> 4;
    int sa_g = (sa_j * ((sa_a >> 5) & 63) + sa_k * ((sa_b >> 5) & 63)) >> 4;
    int sa_blu = (sa_j * (sa_a & 31) + sa_k * (sa_b & 31)) >> 4;
    return (uint16_t)((sa_r << 11) | (sa_g << 5) | sa_blu);
}

struct sa_point { int sa_x, sa_y; };

static struct sa_point sa_orbit(int sa_ring, float sa_phase)
{
    float sa_s = fm_sin_turns(sa_phase);
    float sa_c = fm_sin_turns(sa_phase + 0.25f);
    struct sa_point sa_p = {
        120 + (int)((37 + 16 * sa_ring) * sa_s - (5 + 2 * sa_ring) * sa_c),
        86 - (int)((25 + 8 * sa_ring) * sa_c)
    };
    return sa_p;
}

static void sa_edge(struct sa_point sa_a, struct sa_point sa_b, uint16_t sa_c)
{
    cv_line(sa_a.sa_x, sa_a.sa_y, sa_b.sa_x, sa_b.sa_y, sa_c);
}

static void sa_crystal(const struct sa_frame *sa_f)
{
    const uint16_t sa_ice = RGB(248, 253, 255);
    float sa_t = (float)(sa_f->sa_clock & 63u) + sa_f->sa_sub * (1.0f / 256.0f);
    float sa_env = sa_f->sa_meter[0] * 0.007f;
    if ((sa_f->sa_bits[0] >> sa_f->sa_pos[0]) & 1u) {
        float sa_tail = (255 - sa_f->sa_sub) * (1.0f / 255.0f);
        sa_env += 0.30f * sa_tail * sa_tail;
    }
    if (sa_f->sa_mute & 1u) sa_env = 0.0f;

    /* An optical bench: registration marks outside the tilted orbits. */
    for (int sa_i = 0; sa_i < 2; ++sa_i) {
        int sa_x = sa_i ? 232 : 7, sa_dx = sa_i ? -1 : 1;
        uint16_t sa_rule = RGB(55, 66, 87);
        cv_line(sa_x, 35, sa_x + 19 * sa_dx, 35, sa_rule);
        cv_line(sa_x, 35, sa_x, 43, sa_rule);
        cv_line(sa_x, 137, sa_x + 19 * sa_dx, 137, sa_rule);
        cv_line(sa_x, 137, sa_x, 129, sa_rule);
        cv_line(sa_x, 86, sa_x + 8 * sa_dx, 86, sa_rule);
        cv_rect(sa_i ? 225 : 11, 140, 4, 2, RGB(90, 106, 133));
    }

    for (int sa_l = 0; sa_l < 5; ++sa_l) {
        int sa_player = sa_l == 4;
        int sa_off = !sa_player && ((sa_f->sa_mute >> sa_l) & 1u);
        uint16_t sa_ink = sa_player ? sa_ice : sr_ink[sa_l];
        int sa_n = sa_player ? 16 : sa_f->sa_len[sa_l];
        int sa_head = sa_player ? (int)(sa_f->sa_clock & 15u) : sa_f->sa_pos[sa_l];
        uint32_t sa_bits = sa_player ? sa_f->sa_white : sa_f->sa_bits[sa_l];
        float sa_beat = (sa_head + sa_f->sa_sub * (1.0f / 256.0f)) / sa_n;
        struct sa_point sa_first = sa_orbit(sa_l, 0.0f), sa_prev = sa_first;
        /* A short luminous wake locates each independent loop cursor. */
        for (int sa_i = 1; sa_i <= 24; ++sa_i) {
            struct sa_point sa_p = sa_i == 24 ? sa_first : sa_orbit(sa_l, sa_i * (1.0f / 24.0f));
            float sa_wake = sa_beat - (sa_i - 0.5f) * (1.0f / 24.0f);
            if (sa_wake < 0.0f) sa_wake += 1.0f;
            int sa_shade = sa_off ? 1 : sa_wake < 0.14f ? 8 - (int)(32.0f * sa_wake) : 3;
            sa_edge(sa_prev, sa_p, sa_mix(NIGHT, sa_ink, sa_shade));
            sa_prev = sa_p;
        }
        for (int sa_i = 0; sa_i < sa_n; ++sa_i) {
            struct sa_point sa_p = sa_orbit(sa_l, (float)sa_i / sa_n);
            int sa_x = sa_p.sa_x, sa_y = sa_p.sa_y;
            int sa_hit = (sa_bits >> sa_i) & 1u;
            if (sa_i == sa_head) {
                cv_rect(sa_x - 4, sa_y - 4, 9, 9, sa_mix(NIGHT, sa_ink, sa_off ? 3 : 7));
                cv_rect(sa_x - 3, sa_y - 3, 7, 7, sa_off ? NIGHT : sa_ink);
            }
            if (sa_hit) {
                int sa_r = sa_player ? 3 : 2;
                if (sa_i != sa_head)
                    cv_rect(sa_x - sa_r - 1, sa_y - sa_r - 1, 2 * sa_r + 3, 2 * sa_r + 3,
                            sa_mix(NIGHT, sa_ink, sa_off ? 2 : 5));
                cv_rect(sa_x - sa_r, sa_y - sa_r, 2 * sa_r + 1, 2 * sa_r + 1,
                        sa_off ? sa_mix(NIGHT, sa_ink, 5) : sa_i == sa_head ? sa_ice : sa_ink);
            } else if (sa_i == sa_head) {
                cv_rect(sa_x - 2, sa_y - 2, 5, 5, NIGHT);
            } else {
                cv_rect(sa_x, sa_y, 1, 1, sa_mix(NIGHT, sa_ink, sa_off ? 2 : 5));
            }
        }
    }

    /* Six rotating facets around an inclined axis. Draw the far facets
     * first, then print a cool fringe and hot filament for the near ones. */
    float sa_rot = sa_t * (1.0f / 32.0f);
    float sa_tilt = fm_sin_turns(sa_t * (1.0f / 64.0f));
    int sa_shear = (int)(sa_tilt * (5.0f + 3.0f * sa_env));
    int sa_h = 16 + (int)(7.0f * sa_env);
    struct sa_point sa_top = {120 + sa_shear, 86 - sa_h};
    struct sa_point sa_bottom = {120 - sa_shear, 86 + sa_h};
    struct sa_point sa_belt[6];
    float sa_depth[6];
    for (int sa_i = 0; sa_i < 6; ++sa_i) {
        float sa_p = sa_rot + sa_i * (1.0f / 6.0f);
        float sa_z = fm_sin_turns(sa_p + 0.25f);
        sa_depth[sa_i] = sa_z;
        sa_belt[sa_i].sa_x = 120 + (int)((21.0f + 11.0f * sa_env) * fm_sin_turns(sa_p));
        sa_belt[sa_i].sa_y = 86 + (int)((5.0f + 4.0f * sa_env) * sa_z);
    }
    uint16_t sa_flare = sa_mix(RGB(102, 248, 224), sa_ice, (int)(sa_env * 12.0f));
    for (int sa_pass = 0; sa_pass < 2; ++sa_pass) {
        for (int sa_i = 0; sa_i < 6; ++sa_i) {
            int sa_j = (sa_i + 1) % 6;
            struct sa_point sa_a = sa_belt[sa_i], sa_b = sa_belt[sa_j];
            if ((sa_depth[sa_i] + sa_depth[sa_j] >= 0.0f) == sa_pass) {
                cv_line(sa_a.sa_x, sa_a.sa_y + 1, sa_b.sa_x, sa_b.sa_y + 1,
                        sa_pass ? RGB(37, 127, 144) : RGB(34, 45, 80));
                sa_edge(sa_a, sa_b, sa_pass ? sa_flare : RGB(81, 114, 173));
            }
            if ((sa_depth[sa_i] >= 0.0f) == sa_pass) {
                uint16_t sa_glow = sa_pass ? RGB(34, 103, 116) : RGB(37, 46, 74);
                cv_line(sa_top.sa_x - 1, sa_top.sa_y, sa_a.sa_x - 1, sa_a.sa_y, sa_glow);
                cv_line(sa_bottom.sa_x + 1, sa_bottom.sa_y, sa_a.sa_x + 1, sa_a.sa_y, sa_glow);
                sa_edge(sa_top, sa_a, sa_pass ? sa_flare : RGB(103, 106, 166));
                sa_edge(sa_bottom, sa_a, sa_pass ? RGB(92, 209, 214) : RGB(77, 116, 161));
            }
        }
    }
    cv_rect(sa_top.sa_x - 1, sa_top.sa_y - 1, 3, 3, sa_ice);
    cv_rect(sa_bottom.sa_x - 1, sa_bottom.sa_y, 3, 2, sa_flare);
}

static void sa_scope(const struct sa_frame *sa_f)
{
    const uint16_t sa_paper = RGB(238, 242, 242);
    int sa_step = (int)(sa_f->sa_clock & 15u);
    float sa_t = ((float)(sa_f->sa_clock & 63u) + sa_f->sa_sub * (1.0f / 256.0f)) * (1.0f / 64.0f);
    for (int sa_i = 0; sa_i < 16; ++sa_i) {
        int sa_x = 8 + 14 * sa_i;
        int sa_h = 27 + 5 * sa_i + 13 * !(sa_i & 3);
        uint16_t sa_c = sa_i == sa_step ? RGB(42, 48, 62) :
                        !(sa_i & 3) ? RGB(29, 35, 48) : RGB(23, 28, 40);
        cv_rect(sa_x, 132 - sa_h, 11, sa_h, sa_c);
        cv_rect(sa_x, 134, 11, 1, sa_i == sa_step ? sa_paper : RGB(63, 70, 87));
        if ((sa_f->sa_white >> sa_i) & 1u)
            cv_rect(sa_x + 3, 139, 5, 4, sa_paper);
    }
    for (int sa_l = 0; sa_l < 4; ++sa_l) {
        int sa_y = 48 + 23 * sa_l, sa_prev = sa_y;
        int sa_n = sa_f->sa_len[sa_l], sa_head = sa_f->sa_pos[sa_l];
        int sa_off = (sa_f->sa_mute >> sa_l) & 1u;
        float sa_amp = sa_off ? 1.5f : 4.0f + sa_f->sa_meter[sa_l] * 0.050f;
        uint16_t sa_ink = sa_mix(sa_paper, sr_ink[sa_l], 5 + sa_l);
        uint16_t sa_soft = sa_mix(NIGHT, sa_ink, sa_off ? 4 : 11 - sa_l);
        cv_line(8, sa_y, 231, sa_y, RGB(37, 44, 58));
        /* Three samples per sixteenth. The trace is continuous even where
         * the lane changes step; only the ink and the note ticks are gated. */
        int sa_head_y = sa_y;
        for (int sa_i = 0; sa_i <= 48; ++sa_i) {
            float sa_u = sa_i * (1.0f / 48.0f);
            float sa_phi = sa_u * (4.0f + 0.35f * sa_l) - sa_t * (4.0f + sa_l) + 0.17f * sa_l;
            float sa_fold = fm_sin_turns(1.75f * sa_u + sa_t * 2.0f + 0.25f * sa_l);
            int sa_p = sa_y + (int)(sa_amp * fm_sin_turns(sa_phi + 0.11f * sa_fold));
            int sa_cell = (sa_i * sa_n) / 48;
            if (sa_cell == sa_n) --sa_cell;
            if (sa_i) {
                int sa_go = !sa_off && ((sa_f->sa_bits[sa_l] >> sa_cell) & 1u);
                cv_line(8 + 223 * (sa_i - 1) / 48, sa_prev, 8 + 223 * sa_i / 48, sa_p,
                        sa_go ? sa_ink : sa_soft);
            }
            if (sa_i == (48 * sa_head + 24) / sa_n) sa_head_y = sa_p;
            sa_prev = sa_p;
        }
        for (int sa_i = 0; sa_i < sa_n; ++sa_i) {
            if ((sa_f->sa_bits[sa_l] >> sa_i) & 1u)
                cv_rect(7 + 223 * (2 * sa_i + 1) / (2 * sa_n), sa_y + 10, 3, 1,
                        sa_off ? sa_soft : sr_ink[sa_l]);
        }
        cv_rect(7 + 223 * ((48 * sa_head + 24) / sa_n) / 48, sa_head_y - 1, 3, 3,
                sa_off ? sa_soft : sa_paper);
    }
}

/* Seven scores for the same pixel instrument: ramp, expanding annulus,
 * twin waves, weave, falling sparks, chevrons, and split interference. */
static void sa_matrix(const struct sa_frame *sa_f)
{
    static const uint16_t sa_neon[7][2] = {
        {RGB(105, 109, 255), RGB(172, 142, 255)},
        {RGB(24, 175, 198), RGB(108, 254, 228)},
        {RGB(211, 59, 140), RGB(255, 142, 200)},
        {RGB(66, 106, 247), RGB(250, 169, 79)},
        {RGB(202, 73, 70), RGB(255, 190, 99)},
        {RGB(53, 180, 119), RGB(204, 247, 126)},
        {RGB(106, 82, 233), RGB(99, 215, 254)}
    };
    const uint16_t sa_white = RGB(255, 255, 255);
    int sa_mode = sa_f->sa_scene, sa_step = (int)(sa_f->sa_clock & 15u);
    int sa_turn = (int)(sa_f->sa_clock & 63u);
    float sa_time = sa_turn + sa_f->sa_sub * (1.0f / 256.0f);
    float sa_frac = sa_f->sa_sub * (1.0f / 256.0f);
    float sa_radius = 1.8f + 0.65f * ((sa_turn & 7) + sa_frac);
    float sa_r2 = sa_radius * sa_radius, sa_decay = 0.69f / sa_radius;
    for (int sa_col = 0; sa_col < 16; ++sa_col) {
        int sa_x = 10 + 14 * sa_col, sa_v = sa_col + sa_turn;
        int sa_seed = (sa_col * 13 + sa_col * sa_col * 7) & 15;
        int sa_l = sa_col >> 2;
        int sa_drive = ((sa_f->sa_mute >> sa_l) & 1u) ? 0 : sa_f->sa_meter[sa_l];
        float sa_dx = (sa_col - 7.5f) * 0.85f;
        float sa_wave = 0.0f, sa_cross = 0.0f;
        if (sa_mode == 2 || sa_mode == 6) {
            sa_wave = 4.5f + 3.25f * fm_sin_turns(sa_col * 0.082f - sa_time * (1.0f / 16.0f));
            sa_cross = 4.5f + 2.8f * fm_sin_turns(sa_col * 0.108f + sa_time * (1.0f / 32.0f));
        }
        uint16_t sa_dark = sa_col == sa_step ? RGB(39, 44, 62) : RGB(24, 30, 43);
        for (int sa_row = 0; sa_row < 10; ++sa_row) {
            float sa_dy = (sa_row - 4.5f) * 1.15f;
            float sa_heat;
            int sa_flip = 0;
            switch (sa_mode) {
            case 0:
                sa_heat = 3.8f - 1.15f * fm_fabsf(sa_row - (8.5f - 0.55f * ((sa_v & 15) + sa_frac)));
                sa_flip = sa_row < 4;
                break;
            case 1:
                sa_heat = 3.9f - sa_decay * fm_fabsf(sa_dx * sa_dx + sa_dy * sa_dy - sa_r2);
                sa_flip = (sa_row + sa_col + (sa_turn >> 1)) & 2;
                break;
            case 2:
                sa_heat = 4.0f - 2.1f * fm_fabsf(sa_row - sa_wave);
                if (sa_heat < 1.0f) {
                    sa_heat = 2.9f - 1.9f * fm_fabsf(sa_row - sa_cross);
                    sa_flip = 1;
                }
                break;
            case 3:
                sa_flip = ((sa_v >> 2) ^ (sa_row >> 1)) & 1;
                sa_heat = (((sa_v + sa_row * 2) & 7) < 3) ? 3.9f :
                           sa_flip && ((sa_v + sa_row) & 3) == 1 ? 2.5f : 0.0f;
                break;
            case 4:
                sa_flip = (sa_seed ^ sa_col) & 2;
                sa_heat = sa_col % 4 == 2 ? 0.0f :
                          4.0f - (float)((sa_turn - sa_row * (1 + (sa_col & 1)) + sa_seed + 32) & 15);
                break;
            case 5: {
                int sa_tooth = (sa_v + sa_row * (sa_row < 5 ? 2 : -2) + 16) & 7;
                sa_heat = 3.6f - (float)sa_tooth;
                sa_flip = sa_row >= 5;
                break;
            }
            default:
                sa_flip = (sa_col < 8) ^ (sa_row < 5);
                sa_heat = 4.0f - 1.5f * fm_fabsf(sa_row - (sa_flip ? sa_wave : 9.0f - sa_cross));
                break;
            }
            int sa_k = sa_clip((int)(sa_heat * (3.4f + sa_drive * 0.008f)), 0, 16);
            uint16_t sa_c = sa_k ? sa_mix(sa_dark, sa_neon[sa_mode][!!sa_flip], sa_k) : sa_dark;
            cv_rect(sa_x, 29 + sa_row * 10, 11, 8, sa_c);
        }
        if ((sa_f->sa_white >> sa_col) & 1u) {
            /* The white overdub is a score, not another shader: its
             * height is pitch and a roll splits the dot into teeth. */
            uint32_t cell = sr_cell[sa_col];
            int sa_y = 119 - (int)(cell & 15u) * 6;
            int teeth = 1 + (int)((cell >> 11) & 3u);
            cv_rect(sa_x, sa_y, 11, 8, RGB(65, 69, 89));
            for (int j = 0; j < teeth; ++j)
                cv_rect(sa_x + 1 + j * 10 / teeth, sa_y + 1, 10 / teeth - 1, 6, sa_white);
        }
    }
    cv_rect(8 + 14 * sa_step, 27, 1, 101, sa_white);
    /* Four miniature scores keep the art tied to the actual voice loops. */
    for (int sa_l = 0; sa_l < 4; ++sa_l) {
        int sa_off = (sa_f->sa_mute >> sa_l) & 1u;
        int sa_y = 131 + 4 * sa_l;
        for (int sa_i = 0; sa_i < sa_f->sa_len[sa_l]; ++sa_i) {
            int sa_hit = (sa_f->sa_bits[sa_l] >> sa_i) & 1u;
            int sa_here = sa_i == sa_f->sa_pos[sa_l];
            uint16_t sa_c = sa_mix(NIGHT, sr_ink[sa_l], sa_off ? (sa_hit ? 4 : 2) : sa_hit ? 15 : 4);
            cv_rect(10 + 14 * sa_i, sa_y, sa_here ? 11 : 8, sa_here ? 3 : 2,
                    sa_here && !sa_off ? sa_mix(sa_c, sa_white, 6) : sa_c);
        }
    }
}

static void sr_art(int sa_view)
{
    struct sa_frame sa_f;
    sa_f.sa_clock = sr_clock;
    sa_f.sa_sub = sa_clip(sr_sub, 0, 255);
    sa_f.sa_scene = sa_clip(sr_scene, 0, 6);
    sa_f.sa_white = sr_white;
    sa_f.sa_mute = (uint32_t)sr_mute;
    for (int sa_l = 0; sa_l < 4; ++sa_l) {
        sa_f.sa_len[sa_l] = sa_clip(sr_len[sa_l], 1, 16);
        sa_f.sa_pos[sa_l] = sa_clip(sr_pos[sa_l], 0, sa_f.sa_len[sa_l] - 1);
        sa_f.sa_meter[sa_l] = sa_clip(sr_meter[sa_l], 0, 100);
        sa_f.sa_bits[sa_l] = sr_bits[sa_l];
    }
    cv_rect(0, 24, 240, 125, NIGHT);
    /* Worst-case primitive counts: crystal 336, scope 313, matrix 258. */
    if (sa_view == 0) sa_crystal(&sa_f);
    else if (sa_view == 1) sa_scope(&sa_f);
    else if (sa_view == 2) sa_matrix(&sa_f);
}
#endif
