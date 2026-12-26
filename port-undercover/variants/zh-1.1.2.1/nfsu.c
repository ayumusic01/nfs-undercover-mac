/* nfsu.c - Need for Speed: Undercover's core mod (core.nfsu), for nfs.exe 1.1.2.1 (Chinese,
 * SHA-256 2dedfe5769b0b943a79b4ec47e885f050e5672459b4b9d99221e70345ac4933f).
 *
 * Carries the hooks the port needs to run the Chinese 1.1.2.1 executable:
 *  - render-thread wait yields (bring-up: the cooperative guest threads would otherwise spin forever),
 *  - missing MakeSceneryExtra.bin treated as an empty file (avoids the "-1 bytes" memset crash),
 *  - widescreen view and HUD, ported from the English 1.0.0.1 core mod (mods/core/nfsu/nfsu.c)
 *    by mapping each function and constant through the Chinese Ghidra analysis.
 *
 * WIDESCREEN. The game lays out its 3D view and HUD for 4:3 or for a wide screen from GetAspect
 * (FUN_00742750): the options' width / height only while a flag nothing sets is on
 * ([[0x01304e94]+0x198]), otherwise a stored 4/3 (0x01305378). Every resolution was therefore drawn
 * as 4:3 and stretched to the screen. Now GetAspect answers the real width / height, which switches
 * the game's own widescreen layout on (IsWidescreen FUN_0071d400: aspect > 1.34).
 *
 * The 3D projection (FUN_00722470) has a widescreen branch tuned for 16:9. Its sine/cosine call sites
 * are hooked so that the vertical half-angle is the game's at 16:9 (angle * 0.5 * 1.48 / (16/9)) on
 * every screen, and the horizontal one is atan(tan(vertical) * aspect), exactly the screen's shape.
 * The HUD's wide layout (1280 x 720 units) is fitted at one scale so its circles stay round and
 * nothing leaves the screen; in menus (world ticks still for 300 ms) it fills the height with a short
 * zoom. On 16:9 all HUD constants keep their original values (1280, 720, -2/720, 1/720).
 *
 * Address map (Chinese 1.1.2.1 -> English 1.0.0.1):
 *   GET_ASPECT 00742750 <- 0076b7f0    OPTIONS_GET 0071d890 <- 00745970 (this 01304e80)
 *   PROJECTION 00722470 <- 0074a710    wide check ret 0072256f <- 0074a811
 *   bSin 004a7bc0 <- 004b0cf0          bCos 004a7ac0 <- 004b0b80
 *   HUD_MATRIX_BUILD 00743ca0 <- 0076cfd0   MAIN_LOOP_STEP 00692cf0 <- 006ae4c0
 *   WORLD_TICKS 00cc967c <- 00d3c108
 *   HUD_WIDE_WIDTH 00bad2ac <- 00c21b00     HUD_HEIGHT 00bad2b0 (float 720, Chinese build)
 *   HUD_INV_HEIGHT 00b6dd04 (float 1/720, Chinese build)  HUD_Y_SCALE 00b8794c <- 00c22620
 */
#include <time.h>
#include <math.h>
#include "pop_mod_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>

POP_MOD_DECLARE_ABI();

#define RENDER_WAIT_STEP 0x007666f0u  /* void FUN_007666f0(void): body of 0071cff0's wait loop */
#define RENDER_WAIT_FLAG 0x013b31e4u  /* set: 007666f0 returns at once (busy-wait case) */
#define IAT_SLEEP 0x00b610a0u         /* KERNEL32!Sleep in nfs.exe's import table */
#define RENDER_RING_RUN 0x00687070u   /* command ring at 0x1783ca0, called by 007664d0's wait loop */
#define FILE_SIZE_QUERY_FN 0x0068fe30u

/* Widescreen addresses (Chinese 1.1.2.1) */
#define GET_ASPECT 0x00742750u
#define OPTIONS_GET 0x0071d890u
#define OPTIONS_THIS 0x01304e80u
#define PROJECTION_WIDE_CHECK_RET 0x0072256fu
#define SIN_ANGLE 0x004a7bc0u
#define COS_ANGLE 0x004a7ac0u
#define FOV_AT_SIN_ENTRY 0x30u /* param_6 (FOV in 65536=360 deg units) relative to bSin entry ESP */
#define HUD_WIDE_WIDTH 0x00bad2acu  /* float 1280 */
#define HUD_HEIGHT 0x00bad2b0u      /* float 720 -> tall */
#define HUD_HEIGHT2 0x00bad2b8u     /* float 720 -> tall */
#define HUD_INV_HEIGHT 0x00b6dd04u  /* float 1/720 -> 1/tall */
#define HUD_Y_SCALE 0x00b8794cu     /* float -2/720 -> -2/tall */
#define HUD_MATRIX_BUILD 0x00743ca0u
#define MAIN_LOOP_STEP 0x00692cf0u
#define WORLD_TICKS 0x00cc967cu
/* 1.1.2.1 input system (the 1.0.0.1 equivalents are 0x00da39a4 / 0x00da3be0) */
#define PAD_ACTIONS 0x012b46e4u /* TInputSpec* per action, two dwords each */
#define PAD_COUNT 0x012b4920u   /* number of pad devices */

static const PopModApi *g_api;
static uint32_t g_hooks[20];
static unsigned g_hook_count;
static unsigned long g_yields, g_extra_missing;

static uint32_t get_u32(uint32_t addr) {
    uint32_t v = 0;
    g_api->guest_read_u32(g_api, addr, &v);
    return v;
}

static int64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static void yield_baton(const PopModApi *api) {
    const uint32_t sleep = get_u32(IAT_SLEEP);
    if (!sleep)
        return;
    const uint32_t args[1] = {0};
    api->guest_call(api, sleep, 0, args, 1, NULL);
}

static void render_wait_yield(const PopModApi *api, pop_cpu_v1 *cpu, PopHookInvocation *inv, void *user) {
    (void)cpu;
    (void)inv;
    (void)user;
    if (!get_u32(RENDER_WAIT_FLAG))
        return;
    yield_baton(api);
    if (++g_yields == 1)
        api->log(api, "core.nfsu: render-thread wait yields the baton (first time)");
}

static void ring_wait_yield(const PopModApi *api, pop_cpu_v1 *cpu, PopHookInvocation *inv, void *user) {
    (void)inv;
    (void)user;
    const uint32_t ring = cpu->ecx;
    if (!ring)
        return;
    const int nothing = get_u32(ring + 0xc) == 0 || get_u32(ring + 0x18) >= get_u32(ring + 0x14) ||
                        get_u32(ring) == get_u32(ring + 4);
    if (!nothing)
        return;
    yield_baton(api);
    static unsigned long ring_yields;
    if (++ring_yields == 1)
        api->log(api, "core.nfsu: render command-ring wait yields the baton (first time)");
}

static void read_guest_str(uint32_t p, char *out, unsigned cap) {
    for (unsigned i = 0; p && i + 1 < cap; ++i) {
        const uint32_t w = get_u32((p + i) & ~3u);
        out[i] = (char)(w >> (8 * ((p + i) & 3)));
        if (!out[i])
            return;
    }
    out[cap - 1] = 0;
}

static void region_extra_size(const PopModApi *api, pop_cpu_v1 *cpu, PopHookInvocation *inv, void *user) {
    (void)user;
    char name[128] = {0};
    read_guest_str(get_u32(cpu->esp + 4), name, sizeof name);
    api->call_next(api, inv, cpu);
    if (cpu->eax != 0xffffffffu || !strstr(name, "\\MakeSceneryExtra.bin"))
        return;
    cpu->eax = 0;
    if (++g_extra_missing == 1) {
        char line[200];
        snprintf(line, sizeof line, "core.nfsu: %s is not installed; loading it as an empty file", name);
        api->log(api, line);
    }
}

/* ---- Widescreen: GetAspect, projection angles, HUD layout ---- */
static float g_aspect = 4.0f / 3.0f;
static int g_hud_fill = 1;
static uint32_t g_screen_rows = 1080;
static uint32_t g_hud_ticks;
static int64_t g_hud_tick_ns;
static int g_proj_wide;
static uint32_t g_proj_h, g_proj_v; /* half-angles, 65536 = 360 degrees */

static void write_float(const PopModApi *api, uint32_t addr, float v) {
    uint32_t bits;
    memcpy(&bits, &v, 4);
    api->guest_write_u32(api, addr, bits);
}

static void update_aspect(const PopModApi *api) {
    uint32_t w = 0, h = 0, arg = 0x14;
    if (api->guest_call(api, OPTIONS_GET, OPTIONS_THIS, &arg, 1, &w) != POP_OK)
        return;
    arg = 0x15;
    if (api->guest_call(api, OPTIONS_GET, OPTIONS_THIS, &arg, 1, &h) != POP_OK)
        return;
    if (w < 320 || h < 200 || w > 16384 || h > 16384)
        return;
    const float a = (float)w / (float)h;
    const uint32_t ticks = get_u32(WORLD_TICKS);
    const int64_t now = now_ns();
    if (ticks != g_hud_ticks || !g_hud_tick_ns) {
        g_hud_ticks = ticks;
        g_hud_tick_ns = now;
    }
    if (a == g_aspect && g_screen_rows == h)
        return;
    g_aspect = a;
    g_screen_rows = h;
    /* The wide HUD layout spans 1280 x 720. Narrower than 16:9 it keeps all 1280 across and gets
     * taller (1280 / aspect); wider it gets wider (720 x aspect). */
    const float wide = a > 16.0f / 9.0f ? 720.0f * a : 1280.0f;
    const float tall = a > 16.0f / 9.0f ? 720.0f : (a > 1.34f ? 1280.0f / a : 720.0f);
    write_float(api, HUD_WIDE_WIDTH, wide);
    write_float(api, HUD_Y_SCALE, -2.0f / tall);
    /* Chinese 1.1.2.1 stores float 720 and float 1/720 instead of English's double 720 division. */
    write_float(api, HUD_HEIGHT, tall);
    write_float(api, HUD_HEIGHT2, tall);
    write_float(api, HUD_INV_HEIGHT, 1.0f / tall);
    char line[160];
    snprintf(line, sizeof line, "core.nfsu: widescreen: %ux%u, aspect %.4f, HUD %.1f x %.1f", w, h, a, wide, tall);
    api->log(api, line);
}

static void get_aspect(const PopModApi *api, pop_cpu_v1 *cpu, PopHookInvocation *inv, void *user) {
    (void)user;
    const uint32_t ret = get_u32(cpu->esp);
    api->call_next(api, inv, cpu);
    update_aspect(api);
    cpu->st[cpu->fpu_top & 7u] = (double)g_aspect;
    if (ret == PROJECTION_WIDE_CHECK_RET)
        g_proj_wide = g_aspect > 1.34f;
}

static uint32_t angle_units(double radians) {
    long v = lround(radians * 65536.0 / (2.0 * M_PI));
    return (uint32_t)(v < 0 ? 0 : v > 0x7fff ? 0x7fff : v);
}

/* First sin/cos pair in FUN_00722470: the horizontal half-angle. The vertical one is derived from the
 * game's FOV (param_6, at [ESP+0x30] on bSin entry in this build) tuned for 16:9, then the horizontal
 * angle is atan(tan(vertical) * aspect). */
static void proj_h(const PopModApi *api, pop_cpu_v1 *cpu, PopHookInvocation *inv, void *user) {
    (void)inv;
    if (!g_proj_wide || (get_u32(cpu->edi + 4) == 0x0fu))
        return;
    if (user) {
        const double half = (double)(get_u32(cpu->esp + FOV_AT_SIN_ENTRY) & 0xffffu) * 0.5;
        const uint32_t v = (uint32_t)(half * (1.48 / (16.0 / 9.0)));
        const double tv = tan((double)(v & 0xffffu) * 2.0 * M_PI / 65536.0);
        g_proj_v = v & 0xffffu;
        g_proj_h = angle_units(atan(tv * (double)g_aspect));
    }
    api->guest_write_u32(api, cpu->esp + 4, g_proj_h);
}

/* Second sin/cos pair: the vertical half-angle. */
static void proj_v(const PopModApi *api, pop_cpu_v1 *cpu, PopHookInvocation *inv, void *user) {
    (void)inv;
    if (!g_proj_wide || (get_u32(cpu->edi + 4) == 0x0fu))
        return;
    api->guest_write_u32(api, cpu->esp + 4, g_proj_v);
    if (!user)
        g_proj_wide = 0; /* the cosine is the projection's last use of them */
}

/* HUD matrix (FUN_00743ca0 builds it at [this+0x30]). The driving values are remembered here and
 * hud_apply writes the right ones each main-loop pass; in menus (< 16:9) 720 units fill the height. */
static uint32_t g_hud_matrix_this;
static uint32_t g_hud_m;
static float g_hud_drive_ys, g_hud_drive_ty, g_hud_drive_xs, g_hud_drive_tx;
static int g_hud_applied = -1;

static void hud_matrix_enter(const PopModApi *api, pop_cpu_v1 *cpu, PopHookInvocation *inv, void *user) {
    (void)api;
    (void)inv;
    (void)user;
    g_hud_matrix_this = cpu->ecx;
}

static void hud_apply(const PopModApi *api) {
    if (!g_hud_m)
        return;
    {
        static int64_t read_at;
        const int64_t t = now_ns();
        if ((!read_at || t - read_at > 1000000000LL) && api->settings_get) {
            read_at = t;
            int64_t fill = 1;
            api->settings_get(api, "hud_fill", &fill);
            if (!getenv("NFSU_HUD_FILL") && (fill != 0) != g_hud_fill) {
                g_hud_fill = fill != 0;
                g_hud_applied = -1;
            }
        }
    }
    const uint32_t ticks = get_u32(WORLD_TICKS);
    const int64_t now = now_ns();
    if (ticks != g_hud_ticks || !g_hud_tick_ns) {
        g_hud_ticks = ticks;
        g_hud_tick_ns = now;
    }
    const int fill = g_hud_fill && g_aspect > 1.34f && g_aspect < 16.0f / 9.0f &&
                     now - g_hud_tick_ns > 300000000LL;
    static double zoom = -1.0; /* 0 driving .. 1 menus */
    static int64_t zoom_ns;
    static int64_t zoom_len = -1;
    if (zoom_len < 0)
        zoom_len = getenv("NFSU_HUD_ZOOM_MS") ? (int64_t)atoi(getenv("NFSU_HUD_ZOOM_MS")) * 1000000LL : 320000000LL;
    const double goal = fill ? 1.0 : 0.0;
    if (g_hud_applied == -1 || zoom < 0.0 || zoom_len <= 0) {
        zoom = goal;
    } else {
        if (zoom == goal && fill == g_hud_applied)
            return;
        const double step = zoom_ns ? (double)(now - zoom_ns) / (double)zoom_len : 1.0;
        zoom = goal > zoom ? (zoom + step < goal ? zoom + step : goal) : (zoom - step > goal ? zoom - step : goal);
    }
    zoom_ns = now;
    g_hud_applied = fill;
    float ys = g_hud_drive_ys, ty = g_hud_drive_ty, xs = g_hud_drive_xs, tx = g_hud_drive_tx;
    if (zoom > 0.0) {
        const float d = 2.0f / (float)(g_screen_rows ? g_screen_rows : 1080);
        const float fys = -(2.0f + 2.0f * d) / 720.0f, fty = 1.0f + d;
        const float fxs = (2.0f + 2.0f * d) / (720.0f * g_aspect), ftx = -640.0f * fxs;
        const float e = (float)(zoom * zoom * (3.0 - 2.0 * zoom));
        ys += (fys - ys) * e;
        ty += (fty - ty) * e;
        xs += (fxs - xs) * e;
        tx += (ftx - tx) * e;
    }
    write_float(api, g_hud_m + 0 * 4, xs);
    write_float(api, g_hud_m + 12 * 4, tx);
    write_float(api, g_hud_m + 5 * 4, ys);
    write_float(api, g_hud_m + 13 * 4, ty);
}

static void hud_matrix_leave(const PopModApi *api, pop_cpu_v1 *cpu, PopHookInvocation *inv, void *user) {
    (void)cpu;
    (void)inv;
    (void)user;
    const uint32_t m = g_hud_matrix_this + 0x30;
    g_hud_matrix_this = 0;
    if (m == 0x30 || !(g_aspect > 1.34f && g_aspect < 16.0f / 9.0f))
        return;
    uint32_t raw = get_u32(m + 5 * 4);
    memcpy(&g_hud_drive_ys, &raw, 4);
    raw = get_u32(m + 0 * 4);
    memcpy(&g_hud_drive_xs, &raw, 4);
    raw = get_u32(m + 12 * 4);
    memcpy(&g_hud_drive_tx, &raw, 4);
    raw = get_u32(m + 13 * 4);
    float cur;
    memcpy(&cur, &raw, 4);
    g_hud_drive_ty = cur > 0.99f && cur < 1.01f ? 720.0f / (1280.0f / g_aspect) : cur;
    g_hud_m = m;
    g_hud_applied = -1;
    hud_apply(api);
}

/* padlayout - console pad layout and linear triggers (ported from 1.0.0.1).
 * The PC game's input table has no pad binding for driving actions, and it
 * reads only the upper half of the Rx/Ry trigger axes; an XInput trigger byte
 * t becomes (t - 127) * 514, so the upper half counts only t 191..255 and
 * three quarters of the trigger travel is dead. Rewriting the console bindings
 * plus recomp_xinput_remap("lt=lt@190:255,rt=rt@190:255") makes RT/LT analog
 * throttle/brake over the full pull. Specs are {type, pad, code} at
 * [PAD_ACTIONS + 8*action] + 0x18 + 0x18*pad, primary then secondary.
 * Type 7 = Ry high half (RT), 4/5 = X low/high half, 2 = button. */
static const struct PadSpec {
    uint32_t action, type, code;
} k_pad_console[] = {
    {0, 7, 1},  /* GAME_ACTION_GAS: RT (Ry high half) */
    {1, 7, 0},  /* GAME_ACTION_BRAKE: LT (Rx high half) */
    {2, 4, 0},  /* STEERLEFT: left stick X low half */
    {3, 5, 0},  /* STEERRIGHT: X high half */
    {4, 2, 0},  /* HANDBRAKE: X */
    {5, 2, 2},  /* GAMEBREAKER (speedbreaker): B */
    {6, 2, 1},  /* NOS: A */
    {17, 2, 4}, /* RESET: LB */
    {18, 2, 5}, /* CAM_ACTION_CHANGE: RB */
    {19, 2, 3}, /* CAM_ACTION_LOOKBACK: Y */
};
static int g_pad_layout_set = -1;
static uint32_t g_pad_orig[25][2][3]; /* the game's pad 0 specs before ours */
static int g_pad_orig_saved;

static void pad_layout_pass(const PopModApi *api) {
    static int64_t at;
    const int64_t now = now_ns();
    if (now - at < 1000000000LL)
        return;
    at = now;
    int64_t v = 1;
    if (api->settings_get)
        api->settings_get(api, "pad_layout", &v);
    const int on = v != 0;
    static int (*remap)(const char *);
    static int looked;
    if (!looked) {
        looked = 1;
        remap = (int (*)(const char *))dlsym(RTLD_DEFAULT, "recomp_xinput_remap");
        if (!remap)
            api->log(api, "core.nfsu: pad layout: this host has no XInput remap (triggers stay as the game reads them)");
    }
    if (on != g_pad_layout_set && remap)
        remap(on ? "lt=lt@190:255,rt=rt@190:255" : "");
    const uint32_t pads = get_u32(PAD_COUNT);
    const uint32_t gas = get_u32(PAD_ACTIONS);
    if (!gas || pads == 0 || pads > 4) {
        g_pad_layout_set = on;
        return;
    }
    if (!g_pad_orig_saved) {
        g_pad_orig_saved = 1;
        for (size_t i = 0; i < sizeof k_pad_console / sizeof k_pad_console[0]; ++i) {
            const uint32_t sp = get_u32(PAD_ACTIONS + 8 * k_pad_console[i].action);
            for (int s = 0; s < 2; ++s)
                for (int w = 0; w < 3; ++w)
                    g_pad_orig[k_pad_console[i].action][s][w] =
                        sp > 0x012c0000u && sp < 0x10000000u ? get_u32(sp + 0x18 + 12 * s + 4 * w) : 0;
        }
    }
    int wrote = 0;
    for (size_t i = 0; i < sizeof k_pad_console / sizeof k_pad_console[0]; ++i) {
        const struct PadSpec *ps = &k_pad_console[i];
        const uint32_t sp = get_u32(PAD_ACTIONS + 8 * ps->action);
        if (sp <= 0x012c0000u || sp >= 0x10000000u)
            continue;
        for (uint32_t p = 0; p < pads; ++p) {
            const uint32_t at_ = sp + 0x18 + 0x18 * p;
            uint32_t want[2][3];
            if (on) {
                want[0][0] = ps->type, want[0][1] = 0, want[0][2] = ps->code;
                want[1][0] = want[1][1] = want[1][2] = 0;
            } else {
                if (g_pad_layout_set != 1) /* off from the start: the game's own, untouched */
                    continue;
                memcpy(want, g_pad_orig[ps->action], sizeof want);
            }
            for (int s = 0; s < 2; ++s)
                for (int w = 0; w < 3; ++w)
                    if (get_u32(at_ + 12 * s + 4 * w) != want[s][w]) {
                        api->guest_write_u32(api, at_ + 12 * s + 4 * w, want[s][w]);
                        ++wrote;
                    }
        }
    }
    if (wrote || on != g_pad_layout_set) {
        char l[140];
        snprintf(l, sizeof l, "core.nfsu: pad layout: %s (%d values written, %u pad%s)",
                 on ? "console (RT gas, LT brake, A nitro, B speedbreaker, X handbrake)" : "the game's own",
                 wrote, pads, pads == 1 ? "" : "s");
        api->log(api, l);
    }
    g_pad_layout_set = on;
}

static void hud_pass(const PopModApi *api, pop_cpu_v1 *cpu, PopHookInvocation *inv, void *user) {
    (void)cpu;
    (void)inv;
    (void)user;
    hud_apply(api);
    pad_layout_pass(api);
}

static void install_hook(uint32_t at, PopHookFn fn, int32_t mode, void *user) {
    uint32_t *h = g_hook_count < sizeof g_hooks / sizeof g_hooks[0] ? &g_hooks[g_hook_count++] : NULL;
    g_api->hook_install(g_api, at, fn, mode, user, h);
}

static void widescreen_install(const PopModApi *api) {
    if (!api->hook_install_at_callsite) {
        api->log(api, "core.nfsu: widescreen needs call-site hooks; not installed");
        return;
    }
    install_hook(GET_ASPECT, get_aspect, POP_HOOK_REPLACE, NULL);
    install_hook(HUD_MATRIX_BUILD, hud_matrix_enter, POP_HOOK_BEFORE, NULL);
    install_hook(HUD_MATRIX_BUILD, hud_matrix_leave, POP_HOOK_AFTER, NULL);
    install_hook(MAIN_LOOP_STEP, hud_pass, POP_HOOK_BEFORE, NULL);
    uint32_t h = 0;
    api->hook_install_at_callsite(api, SIN_ANGLE, 0x0072266au, proj_h, POP_HOOK_BEFORE, (void *)1, &h);
    if (h)
        g_hooks[g_hook_count++] = h;
    h = 0;
    api->hook_install_at_callsite(api, COS_ANGLE, 0x00722674u, proj_h, POP_HOOK_BEFORE, NULL, &h);
    if (h)
        g_hooks[g_hook_count++] = h;
    h = 0;
    api->hook_install_at_callsite(api, SIN_ANGLE, 0x007226ccu, proj_v, POP_HOOK_BEFORE, (void *)1, &h);
    if (h)
        g_hooks[g_hook_count++] = h;
    h = 0;
    api->hook_install_at_callsite(api, COS_ANGLE, 0x007226d6u, proj_v, POP_HOOK_BEFORE, NULL, &h);
    if (h)
        g_hooks[g_hook_count++] = h;
    api->log(api, "core.nfsu: widescreen view installed");
}

PopModStatus pop_mod_init(const PopModApi *api) {
    g_api = api;
    install_hook(FILE_SIZE_QUERY_FN, region_extra_size, POP_HOOK_REPLACE, 0);
    install_hook(RENDER_WAIT_STEP, render_wait_yield, POP_HOOK_BEFORE, 0);
    install_hook(RENDER_RING_RUN, ring_wait_yield, POP_HOOK_BEFORE, 0);
    widescreen_install(api);
    char line[180];
    snprintf(line, sizeof line, "core.nfsu: loaded; %u hooks installed", g_hook_count);
    api->log(api, line);
    return POP_OK;
}

PopModStatus pop_mod_exit(void) {
    for (unsigned i = 0; i < g_hook_count; ++i)
        if (g_hooks[i]) {
            g_api->hook_remove(g_api, g_hooks[i]);
            g_hooks[i] = 0;
        }
    return POP_OK;
}
