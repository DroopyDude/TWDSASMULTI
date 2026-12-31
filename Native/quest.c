// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int qi_patched;

static struct
{
    uint8_t* p;
    DWORD t;
} qi_p[8];

static uint8_t* qi_obj(uint8_t* o, const char* fn)
{
    uint8_t p[64] = {0};
    uint8_t* f = de_method(o, fn);
    if (!f)
        return NULL;
    o_PE(o, f, p);
    uint8_t* r = *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
    return r && obj_alive(r) ? r : NULL;
}

static int qi_yes(uint8_t* o, const char* fn, float v)
{
    uint8_t p[64] = {0};
    uint8_t* f = de_method(o, fn);
    if (!f)
        return 0;
    memcpy(p, &v, 4);
    o_PE(o, f, p);
    return p[*(uint16_t*)(f + 0xB8)] != 0;
}

static void qi_patch(void)
{
    static uint8_t* on;
    uint8_t* l[4];
    if (!sk_ones("BP_MPRules_C", l, 4) || l[0] == on)
        return;
    on = l[0];
    qi_patched = 0;
    uint8_t* f = de_method(l[0], "ExecuteUbergraph_BP_MPRules");
    if (!f)
        return;
    uint8_t* s = *(uint8_t**)(f + 0x60);
    int n = *(int32_t*)(f + 0x68);
    static const uint8_t end[5] = {0x06, 0xE0, 0x0F, 0x00, 0x00}, go[5] = {0x06, 0x79, 0x4A, 0x00, 0x00};
    if (!s || n < 19067 || n > 19070)
    {
        return;
    }
    if (memcmp(s + 17477, go, 5))
    {
        if (memcmp(s + 17517, end, 5) || s[17477] != 0x31 || s[19065] != 0x04)
        {
            return;
        }
        memcpy(s + 17477, go, 5);
    }
    qi_patched = 1;
}

static void qi_gone(uint8_t* o)
{
    uint8_t p[16] = {0};
    de_call(o, "DropFromInventory", p);
    memset(p, 0, 16);
    de_call(o, "K2_DestroyActor", p);
}

static struct
{
    uint8_t* o;
    DWORD t;
} qi_f[16];

static int qi_wait(uint8_t* o, DWORD now)
{
    for (int i = 0; i < 16; i++)
        if (qi_f[i].o == o && now - qi_f[i].t < 30000)
            return 1;
    return 0;
}

static void qi_floor(uint8_t* o, uint8_t* me, DWORD now)
{
    static int at;
    float* z = wa_loc(me);
    if (!z)
        return;
    uint8_t p[256] = {0};
    de_call(o, "DropFromInventory", p);
    uint8_t* f = de_method(o, "TeleportHeldActor");
    if (!f)
        return;
    memset(p, 0, 256);
    float t[12] = {0, 0, 0, 1, z[0], z[1], z[2] - 30, 0, 1, 1, 1, 0};
    memcpy(p + gu_at(f, "Transform"), t, 48);
    p[gu_at(f, "bDropIfHeld")] = 1;
    p[gu_at(f, "bStartPhysics")] = 1;
    o_PE(o, f, p);
    qi_f[at & 15].o = o;
    qi_f[at++ & 15].t = now;
    tg_say("A quest item is at your feet.");
}

static int qi_paper(uint8_t* o, uint8_t* who)
{
    if (!qi_patched || !cb_is(o, "BP_Mission1_Blueprints_C") || !rm_ishere(RM_CARTER))
        return -1;
    float* z = who && obj_alive(who) ? wa_loc(who) : NULL;
    return z ? rm_in(RM_CARTER, z) : 0;
}

static void qi_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 300 || !g_hosting || g_solo || !cb_names)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    qi_patch();
    if (!qi_patched)
        return;
    uint8_t* w = actor_world(me);
    static int ty, ps;
    if (!ps)
        ps = cb_prop(me, "PlayerState");

    static struct
    {
        uint8_t* c;
        int n;
    } h[64];

    int hn = 0, cut = 0;
    static uint8_t* q[SK_MAX];
    int qn = 0;
    static uint8_t* was;
    static DWORD came;
    if (was != w)
    {
        was = w;
        came = now;
    }
    for (int i = 0; i < g_skn[SK_PROP]; i++)
    {
        uint8_t* o = g_sk[SK_PROP][i];
        if (!obj_alive(o))
            continue;
        if (!ty)
            ty = cb_prop(o, "TWDInventoryData");
        if (!ty || !cb_prop(o, "TWDInventoryData") || o[ty] != 8 || cb_is(o, "BP_Walkie-Talkie_C") || actor_world(o) != w)
            continue;
        q[qn++] = o;
    }
    for (int i = 0; i < qn; i++)
    {
        uint8_t *o = q[i], *c = *(uint8_t**)(o + 0x10);
        if (wk_owner(o) != me)
            continue;
        int k = 0;
        while (k < hn && h[k].c != c)
            k++;
        if (k == hn)
        {
            if (hn == 64)
                continue;
            h[hn].c = c;
            h[hn++].n = 0;
        }
        h[k].n++;
    }
    for (int i = 0; i < qn; i++)
    {
        uint8_t *o = q[i], *c = *(uint8_t**)(o + 0x10), *ow = wk_owner(o);
        int k = 0;
        while (k < hn && h[k].c != c)
            k++;
        int have = k < hn ? h[k].n : 0;
        if (ow == me)
        {
            if ((have > 1 && cb_is(o, "BP_Mission1_Blueprints_C") || have > 6) && cut < 80 && !cb_held_by(o))
            {
                char a[80];
                static int said;
                if (said++ < 10)
                    cb_name(c, a);
                qi_gone(o);
                h[k].n--;
                cut++;
            }
            continue;
        }
        uint8_t *hb = cb_held_by(o), *last = qi_obj(o, "GetLastHeldByPawn");
        {
            int pr = qi_paper(o, hb ? hb : ow && cb_is(ow, "Pawn") ? ow : last);
            if (!pr)
                continue;
            if (pr > 0 && have && (hb ? hb != me : (ow || (last && last != me))))
            {
                char a[80];
                cb_name(c, a);
                plog("Everybody is at Father Carter, only the host's blueprints stay");
                if (hb)
                {
                    uint8_t z[16] = {0};
                    de_call(o, "K2_DestroyActor", z);
                }
                else
                    qi_gone(o);
                if (++cut > 80)
                    break;
                continue;
            }
        }
        if (hb || qi_wait(o, now))
            continue;
        int o1 = ow && obj_alive(ow) && cb_is(ow, "Pawn") && *(uint8_t**)(ow + ps),
            o2 = !ow && last && last != me && cb_is(last, "Pawn") && *(uint8_t**)(last + ps) && !qi_yes(o, "IsInsideInventory", 0);
        if (!o1 && !o2 || qi_yes(o, "WasRecentlyDropped", 1))
            continue;
        if (o1)
        {
            int s = -1, e = -1;
            for (int j = 0; j < 8; j++)
            {
                if (qi_p[j].p == ow)
                    s = j;
                if (e < 0 && (!qi_p[j].p || !obj_alive(qi_p[j].p)))
                    e = j;
            }
            if (s < 0 && e >= 0)
            {
                s = e;
                qi_p[s].p = ow;
                qi_p[s].t = now;
            }
            int young = s >= 0 && now - qi_p[s].t < 20000;
            if (!last && (have || (young && !cb_is(o, "BP_Mission1_Blueprints_C"))))
            {
                char a[80];
                static int said;
                if (said++ < 20)
                    cb_name(c, a);
                qi_gone(o);
                if (++cut > 80)
                    break;
                continue;
            }
        }
        uint8_t p[64] = {0};
        *(uint8_t**)p = me;
        de_call(o, "GiveTo", p);
        uint8_t* bp = de_member(me, "Backpack");
        int ok = -1;
        uint8_t* f = bp && obj_alive(bp) ? de_method(bp, "AutoPlaceInventory") : NULL;
        if (f)
        {
            memset(p, 0, 64);
            *(uint8_t**)p = o;
            p[9] = 1;
            o_PE(bp, f, p);
            ok = p[*(uint16_t*)(f + 0xB8)];
        }
        char a[80];
        cb_name(c, a);
        if (!ok)
            qi_floor(o, me, now);
    }
}
