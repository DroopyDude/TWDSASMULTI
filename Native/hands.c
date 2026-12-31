// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static struct
{
    uint8_t* o;
    DWORD t, gone, last;
    int say;
    float near0;
} hn_h[2];

static uint8_t* hn_ret(uint8_t* o, const char* fn, int arg, uint8_t* p)
{
    uint8_t* f = de_method(o, fn);
    if (!f)
        return NULL;
    memset(p, 0, 256);
    p[0] = (uint8_t)arg;
    o_PE(o, f, p);
    uint16_t r = *(uint16_t*)(f + 0xB8);
    return r < 200 ? p + r : NULL;
}

static uint8_t* vx_walkie(uint8_t* me)
{
    (void)me;
    return NULL;
}

static uint8_t* hn_ptr(uint8_t* o, const char* fn, int arg)
{
    _Alignas(16) uint8_t p[256];
    uint8_t* r = hn_ret(o, fn, arg, p);
    uint8_t* v = r ? *(uint8_t**)r : NULL;
    return v && obj_alive(v) ? v : NULL;
}

static int hn_vec(uint8_t* o, const char* fn, int arg, float* v)
{
    _Alignas(16) uint8_t p[256];
    uint8_t* r = hn_ret(o, fn, arg, p);
    if (!r)
        return 0;
    memcpy(v, r, 12);
    return 1;
}

static float hn_gap(const float* a, const float* b)
{
    float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return sqrtf(x * x + y * y + z * z);
}

static uint8_t* hn_root(uint8_t* o)
{
    uint8_t* r = *(uint8_t**)(o + 0x138);
    return r && obj_alive(r) ? r : NULL;
}

static void hn_held(uint8_t* me, DWORD now)
{
    static DWORD t;
    static int said;
    if (!kb_vr() || now - t < 50)
        return;
    t = now;
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = sc_hand(d);
        uint8_t* o = h ? hn_ptr(h, "GetGripActor", 0) : NULL;
        if (!o || !cb_is(o, "TWDWeaponActor") || cb_is(o, "TWDWeaponGun") || cb_held_by(o) != me || hn_ptr(o, "GetPrimaryHeldHand", 0) != h)
        {
            hn_h[d].o = NULL;
            continue;
        }
        {
            static int ls[2] = {-1, -1};
            static int cnt;
            uint8_t sp[64] = {0}, dp[64] = {0};
            int v = (de_call(o, "GetStabState", sp) ? sp[0] : 0) * 10 + (de_call(o, "GetDismemberState", dp) ? dp[0] : 0);
            if (v != ls[d])
            {
                ls[d] = v;
                if (cnt++ < 60)
                {
                    char q1[80], q2[80] = "-";
                    uint8_t cp[64] = {0};
                    uint8_t* sc = v && de_call(o, "GetStabComponent", cp) ? *(uint8_t**)cp : NULL;
                    uint8_t* so = sc && obj_alive(sc) ? *(uint8_t**)(sc + 0x20) : NULL;
                    if (so && obj_alive(so))
                        cb_name(*(uint8_t**)(so + 0x10), q2);
                }
            }
        }
        float g[3], w[3], c[3];
        ObT x;
        uint8_t* m = hn_ptr(h, "GetMotionController", 0);
        if (!m || !vb_rig(d) || !vb_r[d].have[0] || !ob_sock_w(vb_r[d].rig, vb_r[d].b[0], &x) || !hn_vec(o, "GetAvgGripLocation", 1, g) ||
            !sc_vec(m, "K2_GetComponentLocation", c))
            continue;
        memcpy(w, x.t, 12);
        float a = hn_gap(g, w), b = hn_gap(g, c);
        if (hn_h[d].o != o)
        {
            memset(&hn_h[d], 0, sizeof hn_h[d]);
            hn_h[d].o = o;
            hn_h[d].t = now;
            hn_h[d].near0 = 999;
        }
        if (a < hn_h[d].near0)
            hn_h[d].near0 = a;
        if (now - hn_h[d].t < 1200 || hn_h[d].near0 > 60)
            continue;
        int off = a > hn_h[d].near0 + 28, away = b > 75;
        if (!off && !away)
        {
            hn_h[d].gone = 0;
            continue;
        }
        if (!hn_h[d].gone)
            hn_h[d].gone = now;
        uint8_t sp[64] = {0}, dp[64] = {0};
        int sv = de_call(o, "GetStabState", sp) ? sp[0] : -1, dv = de_call(o, "GetDismemberState", dp) ? dp[0] : -1;
        if (said < 40 && now - hn_h[d].last > 300)
        {
            said++;
            hn_h[d].last = now;
            char n1[80], n2[80] = "-", n3[80] = "-";
            uint8_t* r = *(uint8_t**)(o + 0x138);
            uint8_t* pa = r && obj_alive(r) ? de_member(r, "AttachParent") : NULL;
            if (pa && obj_alive(pa))
            {
                uint8_t* ow = *(uint8_t**)(pa + 0x20);
                if (ow && obj_alive(ow))
                    cb_name(*(uint8_t**)(ow + 0x10), n3);
            }
        }
    }
}

static void hn_sound(uint8_t* me, uint8_t* o)
{
    _Alignas(16) uint8_t p[256];
    uint8_t* bag = de_member(me, "Backpack");
    uint8_t* s = hn_ptr(o, "GetSlot", 0);
    if (!bag || !obj_alive(bag) || !s)
        return;
    uint8_t* so = de_member(s, "Owner");
    int in = so == bag;
    if (!in)
    {
        int q = cb_prop(bag, "InventorySlots");
        uint8_t** v = q ? *(uint8_t***)(bag + q) : NULL;
        int c = q ? *(int32_t*)(bag + q + 8) : 0;
        for (int i = 0; v && i < c && i < 200; i++)
            if (v[i] == s)
                in = 1;
    }
    uint8_t* e = de_member(bag, "AudioItemPlace");
    uint8_t* pc = gu_pc();
    int r = 0;
    if (in && e && obj_alive(e) && pc)
    {
        memset(p, 0, 256);
        *(uint8_t**)p = e;
        r = de_call(pc, "PostUIAkEvent", p);
    }
    char a[80], b[80] = "-";
    static int said;
    if (said++ < 20)
    {
        cb_name(*(uint8_t**)(o + 0x10), a);
        if (e && obj_alive(e))
            cb_name(e, b);
    }
}

static void hn_store(uint8_t* me, DWORD now)
{
    static struct
    {
        uint8_t* o;
        DWORD t;
    } l[2];

    static DWORD t;
    if (now - t < 40)
        return;
    t = now;
    for (int d = 0; d < 2; d++)
    {
        _Alignas(16) uint8_t p[256] = {0};
        uint8_t* h = hi_hand(me, d);
        uint8_t* o = h && obj_alive(h) ? hn_ptr(h, "GetGripActor", 0) : NULL;
        if (o && cb_is(o, "SDIInventoryActor"))
        {
            l[d].o = o;
            l[d].t = now;
            continue;
        }
        o = l[d].o;
        if (!o)
            continue;
        if (!obj_alive(o) || now - l[d].t > 700)
        {
            l[d].o = NULL;
            continue;
        }
        if (cb_is(o, "TWDBackpack") || fo_flag(o, "IsInsideInventory") != 1)
            continue;
        l[d].o = NULL;
        hn_sound(me, o);
    }
}

static void hn_hiss(uint8_t* me, DWORD now)
{
    static uint8_t *on, *snd, *ev;
    static int was;
    static DWORD t;
    int go = g_walk_on && g_walkie;
    if (go != was)
    {
        was = go;
        t = now;
    }
    if (now - t < 120)
        return;
    if (!was && !on && !snd)
        return;
    uint8_t* w = NULL;
    if (was)
        for (int i = 0; i < 24; i++)
            if (wk_t[i].o && obj_alive(wk_t[i].o) && cb_held_by(wk_t[i].o) == me)
                w = wk_t[i].o;
    if (was && !w)
        w = vx_walkie(me);
    if (w == on && (!w || (snd && obj_alive(snd))))
        return;
    uint8_t p[256] = {0};
    if (snd && obj_alive(snd))
    {
        de_call(snd, "Stop", p);
        memset(p, 0, 256);
        *(uint8_t**)p = snd;
        de_call(snd, "K2_DestroyComponent", p);
    }
    snd = NULL;
    on = w;
    if (!w)
        return;
    uint8_t* e = gu_keep("/Game/WwiseAudio/Events/Interactables_01/WalkieTalkie/"
                         "AKe_Play_Int_Walkie_Talkie_Button_Pressed_Loop.AKe_Play_Int_Walkie_Talkie_Button_Pressed_Loop",
                         &ev);
    uint8_t* cls = de_object("AkComponent");
    uint8_t* fn = ob_fn(w, "AddComponentByClass");
    if (!e || !cls || !fn)
        return;
    __attribute__((aligned(16))) uint8_t q[256] = {0};
    ObT id = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
    memcpy(q + ob_at(fn, "Class"), &cls, 8);
    memcpy(q + ob_at(fn, "RelativeTransform"), &id, 48);
    o_PE(w, fn, q);
    snd = *(uint8_t**)(q + ob_at(fn, "ReturnValue"));
    if (!snd || !obj_alive(snd))
    {
        snd = NULL;
        return;
    }
    memset(p, 0, 256);
    float v = .22f;
    memcpy(p, &v, 4);
    de_call(snd, "SetOutputBusVolume", p);
    memset(p, 0, 256);
    *(uint8_t**)p = e;
    de_call(snd, "PostAkEventDefault", p);
}

#include "wrists.h"

static float hn_thick(char* mn)
{
    mn[0] = 0;
    if (!g_vb_worn)
        return 0;
    for (int i = 0; i < g_obn; i++)
    {
        ObSec* s = g_ob[i];
        if (!s->own || s->ok != 1 || !s->seen || !s->mesh || !obj_alive(s->mesh))
            continue;
        cb_name(s->mesh, mn);
        for (int k = 0; k < (int)(sizeof k_wrist / sizeof *k_wrist); k++)
            if (!strcmp(k_wrist[k].n, mn))
                return k_wrist[k].r;
        return 2.9f;
    }
    return 0;
}

static void hn_watch(DWORD now)
{
    static DWORD t;
    static uint8_t* on;
    static float base = 1;
    if (!kb_vr() || now - t < 250)
        return;
    t = now;
    uint8_t* h = sc_hand(0);
    uint8_t* w = h ? de_member(h, "WatchReference") : NULL;
    if (!w || !obj_alive(w))
    {
        on = NULL;
        return;
    }
    uint8_t* r = hn_root(w);
    if (!r)
        return;
    int la = cb_prop(r, "RelativeLocation"), sa = cb_prop(r, "RelativeScale3D");
    if (!la || !sa)
        return;
    float *rl = (float*)(r + la), *rs = (float*)(r + sa);
    if (on != w)
    {
        on = w;
        base = rs[0] > .01f ? rs[0] : 1;
    }
    char mn[80];
    float th = hn_thick(mn), k = 1, up = 0;
    if (th > 2.9f)
    {
        k = 1 + (th - 2.9f) * .05f;
        if (k > 1.15f)
            k = 1.15f;
        up = th - 2.9f * k - (th > 4 ? .7f : 0);
        if (up < 0)
            up = 0;
    }
    if (fabsf(rl[2] - up) < .05f && fabsf(rs[0] - base * k) < .01f)
        return;
    uint8_t q[512] = {0};
    uint8_t* fl = de_method(r, "K2_SetRelativeLocation");
    if (!fl)
        return;
    float z[3] = {0, 0, up}, c[3] = {base * k, base * k, base * k};
    memcpy(q + ob_at(fl, "NewLocation"), z, 12);
    q[ob_at(fl, "bTeleport")] = 1;
    o_PE(r, fl, q);
    memset(q, 0, 64);
    memcpy(q, c, 12);
    de_call(r, "SetRelativeScale3D", q);
}

static void hn_loose(uint8_t* me, DWORD now)
{
    static struct
    {
        uint8_t *o, *h;
        DWORD t;
    } c[8];

    static uint8_t* last[2];
    if ((!g_client && !g_hosting) || g_solo)
        return;
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = hi_hand(me, d);
        uint8_t* g = h && obj_alive(h) ? hn_ptr(h, "GetGripActor", 0) : NULL;
        if (g == last[d])
            continue;
        uint8_t* o = last[d];
        last[d] = g;
        if (!o || !obj_alive(o) || !cb_is(o, "SDIHeldActor"))
            continue;
        for (int i = 0; i < 8; i++)
            if (!c[i].o || now - c[i].t > 6000)
            {
                c[i].o = o;
                c[i].h = h;
                c[i].t = now;
                break;
            }
    }
    static int ro;
    for (int i = 0; i < 8; i++)
    {
        uint8_t* o = c[i].o;
        if (!o)
            continue;
        if (!obj_alive(o) || now - c[i].t > 5000 || cb_held_by(o))
        {
            c[i].o = NULL;
            continue;
        }
        if (!ro)
            ro = cb_prop(o, "Role");
        int own = ro && o[ro] == 3;
        if (now - c[i].t < (g_client && own ? 60u : g_client ? 1500u : 700u))
            continue;
        uint8_t* r = hn_root(o);
        uint8_t* p = r ? de_member(r, "AttachParent") : NULL;
        if (!p || !obj_alive(p) || *(uint8_t**)(p + 0x20) != c[i].h)
        {
            if (now - c[i].t > 1800)
                c[i].o = NULL;
            continue;
        }
        uint8_t q[16] = {1, 1, 1};
        de_call(o, "K2_DetachFromActor", q);
        int card = cb_is(o, "BP_Recipe_C");
        if (!card)
        {
            uint8_t* m = de_member(o, "SimulatePhysicsComponent");
            uint8_t on[16] = {1};
            if (m && obj_alive(m))
                de_call(m, "SetSimulatePhysics", on);
        }
        static int said;
        char a[80];
        if (said++ < 12)
            cb_name(*(uint8_t**)(o + 0x10), a);
        c[i].o = NULL;
    }
}

static uint8_t* hn_my[2];

static void hn_note(uint8_t* me)
{
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = hi_hand(me, d);
        uint8_t* it = h ? hn_ptr(h, "GetGripActor", 0) : NULL;
        hn_my[d] = g_client && !g_solo && it && obj_alive(it) && cb_is(it, "SDIInventoryActor") && !cb_is(it, "Pawn") ? it : NULL;
    }
}

static void hn_still(uint8_t* c)
{
    if (!c || !obj_alive(c))
        return;
    uint8_t p[64] = {0};
    de_call(c, "SetAllPhysicsLinearVelocity", p);
    memset(p, 0, 64);
    de_call(c, "SetAllPhysicsAngularVelocityInDegrees", p);
}

static void hn_out(void)
{
    static struct
    {
        uint8_t* o;
        DWORD t;
        int out, n;
    } s[2];

    DWORD now = GetTickCount();
    for (int d = 0; d < 2; d++)
    {
        uint8_t* o = hn_my[d];
        if (!o)
        {
            s[d].o = NULL;
            continue;
        }
        int in = wa_bit(o, "bRepInsideInventory") == 1;
        if (s[d].o != o)
        {
            s[d].o = o;
            s[d].t = now;
            s[d].out = in;
            s[d].n = 0;
        }
        if (in)
        {
            lm_flag(o, "bRepInsideInventory", 0);
            uint8_t q[16] = {0};
            de_call(o, "OnRep_bRepInsideInventory", q);
            static int said;
            char n[80];
            if (said++ < 20)
                cb_name(*(uint8_t**)(o + 0x10), n);
        }
        if (s[d].out && now - s[d].t < 160 && s[d].n++ < 3)
        {
            uint8_t* h = hi_hand(gu_pawn(), d);
            hn_still(hn_root(o));
            hn_still(h ? de_member(h, "HandMesh") : NULL);
        }
    }
}

static int hn_mine(uint8_t* o, uint8_t* f)
{
    if (o != hn_my[0] && o != hn_my[1])
        return 0;
    static uint64_t n[2];
    if (!n[0])
    {
        n[0] = gu_name("OnRep_ReplicatedMovement");
        n[1] = gu_name("OnRep_AttachmentReplication");
        if (!n[0] || !n[1])
        {
            n[0] = 0;
            return 0;
        }
    }
    uint64_t w = *(uint64_t*)(f + 0x18);
    if (w != n[0] && w != n[1])
        return 0;
    uint8_t* me = gu_pawn();
    uint8_t* by = cb_held_by(o);
    if (by && by != me && obj_alive(by) && cb_is(by, "TWDPlayerCharacter"))
        return 0;
    return 1;
}

static void hn_lines(uint8_t* c, int d)
{
    int ca = cb_prop(c, "AttachChildren");
    if (!ca || d > 10)
        return;
    if (cb_is(c, "ShapeComponent") && wa_bit(c, "bHiddenInGame") == 0)
    {
        uint8_t p[16] = {1};
        de_call(c, "SetHiddenInGame", p);
        static int said;
        if (said++ < 10)
        {
        }
    }
    uint8_t** l = *(uint8_t***)(c + ca);
    int m = *(int32_t*)(c + ca + 8);
    for (int i = 0; l && i < m && i < 200; i++)
        if (l[i] && obj_alive(l[i]))
            hn_lines(l[i], d + 1);
}

static uint8_t* hn_any(uint8_t* me, int d)
{
    uint8_t* o = hn_item(me, d);
    if (o)
        return o;
    uint8_t* f = de_method(me, "GetHeldActor");
    if (!f)
        return NULL;
    uint8_t p[64] = {0};
    p[0] = (uint8_t)d;
    o_PE(me, f, p);
    o = *(uint8_t**)(p + ob_at(f, "ReturnValue"));
    return o && obj_alive(o) ? o : NULL;
}

static void hn_plain(uint8_t* me, DWORD now)
{
    static uint8_t* was[2];
    static DWORD t;
    int all = now - t > 2000;
    if (all)
        t = now;
    for (int d = 0; d < 2; d++)
    {
        uint8_t* o = hn_any(me, d);
        if (!o || !obj_alive(o))
        {
            was[d] = NULL;
            continue;
        }
        if (o == was[d] && !all)
            continue;
        was[d] = o;
        uint8_t* r = *(uint8_t**)(o + 0x138);
        if (r && obj_alive(r))
            hn_lines(r, 0);
    }
}

static void hn_tick(void)
{
    vx_spy();
    uint8_t* me = gu_pawn();
    if (!me || !cb_names || !ob_in())
        return;
    DWORD now = GetTickCount();
    hn_note(me);
    hn_out();
    hn_loose(me, now);
    hn_hiss(me, now);
    if (tg_dead(me))
        return;
    hn_plain(me, now);
    hn_held(me, now);
    hn_watch(now);
    hn_store(me, now);
}
