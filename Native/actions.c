// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define MY_MAX 160

static struct
{
    uint8_t *o, *w, *mon;
    DWORD t;
} my_t[MY_MAX];

static uint8_t* my_warw;
static DWORD my_wart;

static int my_war(uint8_t* w)
{
    return my_warw && my_warw == w;
}

static int my_calm;

static void my_fight(uint8_t* w, int calm)
{
    static DWORD t;
    static int was;
    DWORD now = GetTickCount();
    if (!g_hosting || now - t < (calm != was ? 150u : 1500u))
        return;
    t = now;
    was = calm;
    my_warw = w;
    char s[24];
    snprintf(s, 24, "V|x|f|%d", calm);
    tk_post(s);
}

static int my_path(uint8_t* m, char* out, int cap)
{
    char a[256], b[200];
    uint8_t* p = *(uint8_t**)(m + 0x20);
    if (!p || !gr_name(p, a, 256) || !gr_name(m, b, 200) || strncmp(a, "/Game/", 6) || strstr(a, "_Scenes/") || strchr(a, '|') ||
        strchr(b, '|'))
        return 0;
    return snprintf(out, cap, "%s.%s", a, b) < cap;
}

static uint8_t* my_now(uint8_t* o)
{
    char a[80];
    uint8_t q[32] = {0};
    uint8_t* m = de_call(o, "GetCurrentMontage", q) ? *(uint8_t**)q : NULL;
    if (!m || !obj_alive(m) || !cb_is(m, "AnimMontage"))
        return NULL;
    cb_name(m, a);
    return strncmp(a, "ADD_", 4) && !strstr(a, "rapple") && !strstr(a, "Death") ? m : NULL;
}

static uint32_t ni_of(uint8_t* o);
static uint8_t* ni_get(uint8_t* w, uint32_t id);

static int my_slot(uint8_t* m, char* out, int cap, char* slot)
{
    static int at;
    if (!at)
        at = cb_prop(m, "SlotAnimTracks");
    if (at <= 0)
        return 0;
    uint8_t* t = *(uint8_t**)(m + at);
    int n = *(int32_t*)(m + at + 8);
    if (n < 1 || n > 8 || !t || IsBadReadPtr(t, 0x18))
        return 0;
    uint8_t* s = *(uint8_t**)(t + 8);
    int k = *(int32_t*)(t + 0x10);
    if (k < 1 || !s || IsBadReadPtr(s, 0x20))
        return 0;
    uint8_t* q = *(uint8_t**)s;
    if (!q || CB_BAD(q) || !obj_alive(q) || !cb_is(q, "AnimSequenceBase"))
        return 0;
    _Alignas(8) uint8_t z[0x20] = {0};
    memcpy(z + 0x18, t, 8);
    cb_name(z, slot);
    return my_path(q, out, cap);
}

static void my_send(uint8_t* o, uint8_t* m, char k)
{
    char p[460], c[80], sl[80] = "", s[700];
    HiTf t;
    if (!my_path(m, p, 460))
    {
        if (!my_slot(m, p, 460, sl))
            return;
        k = k == 'm' ? 'd' : 'e';
    }
    if (!hi_tf(o, "GetTransform", &t))
        return;
    cb_name(*(uint8_t**)(o + 0x10), c);
    snprintf(s, 700, "V|x|%c|%s|%.0f|%.0f|%.0f|%s|%u|%s", k, c, t.p[0], t.p[1], t.p[2], p, ni_of(o), sl);
    tk_post(s);
}

static void my_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 60 || !cb_names || g_solo || !g_hosting)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    uint8_t* l[8];
    int n = cb_players(me, l);
    if (n < 2 || g_hub_map && !my_war(w))
        return;
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < g_skn[k ? SK_NPC : SK_WALKER]; i++)
        {
            uint8_t* o = g_sk[k ? SK_NPC : SK_WALKER][i];
            if (!obj_alive(o) || actor_world(o) != w || cb_is(o, "TWDPlayerCharacter") || wa_bit(o, "bHidden") == 1)
                continue;
            float* z = wa_loc(o);
            if (!z)
                continue;
            int by = 0;
            for (int j = 0; j < n; j++)
            {
                float* q = l[j] == me ? NULL : wa_loc(l[j]);
                if (q && hn_gap(q, z) < 4500)
                    by = 1;
            }
            int s = -1, f = -1;
            for (int j = 0; j < MY_MAX && s < 0; j++)
            {
                if (my_t[j].o == o && my_t[j].w == w)
                    s = j;
                else if (f < 0 && (!my_t[j].o || now - my_t[j].t > 5000))
                    f = j;
            }
            if (!by && s < 0)
                continue;
            if (s < 0)
            {
                if (f < 0)
                    continue;
                s = f;
                memset(&my_t[s], 0, sizeof my_t[s]);
                my_t[s].o = o;
                my_t[s].w = w;
            }
            my_t[s].t = now;
            uint8_t* m = tg_dead(o) || wt_busy(o) || k && fo_flag(o, "IsInDialogue") == 1 ? NULL : my_now(o);
            if (m == my_t[s].mon)
                continue;
            uint8_t* was = my_t[s].mon;
            my_t[s].mon = m;
            if (!by)
                continue;
            if (m)
                my_send(o, m, 'm');
            else if (was && obj_alive(was) && !tg_dead(o))
                my_send(o, was, 's');
        }
}

static uint8_t* my_find(uint8_t* w, const char* cls, const float* p)
{
    uint8_t* b = NULL;
    float bd = 260;
    char c[80];
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < g_skn[k ? SK_NPC : SK_WALKER]; i++)
        {
            uint8_t* o = g_sk[k ? SK_NPC : SK_WALKER][i];
            if (!obj_alive(o) || actor_world(o) != w || wa_bit(o, "bHidden") == 1)
                continue;
            float* z = wa_loc(o);
            if (!z)
                continue;
            float d = hn_gap(z, p);
            if (d < bd && !strcmp(cb_name(*(uint8_t**)(o + 0x10), c), cls) && !tg_dead(o))
            {
                bd = d;
                b = o;
            }
        }
    return b;
}

static void my_dyn(uint8_t* o, char** f, int n)
{
    uint8_t* an = ec_anim(o);
    if (!an || n < 10 || strlen(f[9]) > 60)
        return;
    uint64_t sl = gu_name(f[9]);
    if (f[2][0] == 'e')
    {
        uint8_t* g = de_method(an, "StopSlotAnimation");
        if (!g)
            return;
        uint8_t q[32] = {0};
        *(float*)(q + ob_at(g, "InBlendOutTime")) = .25f;
        memcpy(q + ob_at(g, "SlotNodeName"), &sl, 8);
        o_PE(an, g, q);
        return;
    }
    uint8_t* s = de_load_asset(f[7]);
    uint8_t* g = de_method(an, "PlaySlotAnimationAsDynamicMontage");
    if (!s || !g || !cb_is(s, "AnimSequenceBase"))
        return;
    uint8_t* k = de_method(an, "IsPlayingSlotAnimation");
    if (k)
    {
        uint8_t q[64] = {0};
        *(uint8_t**)(q + ob_at(k, "Asset")) = s;
        memcpy(q + ob_at(k, "SlotNodeName"), &sl, 8);
        o_PE(an, k, q);
        if (q[*(uint16_t*)(k + 0xB8)] & 1)
            return;
    }
    uint8_t q[96] = {0};
    *(uint8_t**)(q + ob_at(g, "Asset")) = s;
    memcpy(q + ob_at(g, "SlotNodeName"), &sl, 8);
    *(float*)(q + ob_at(g, "BlendInTime")) = .2f;
    *(float*)(q + ob_at(g, "BlendOutTime")) = .25f;
    *(float*)(q + ob_at(g, "InPlayRate")) = 1;
    *(int32_t*)(q + ob_at(g, "LoopCount")) = 1;
    *(float*)(q + ob_at(g, "BlendOutTriggerTime")) = -1;
    o_PE(an, g, q);
    static int said;
    char b[80];
    if (said++ < 40)
        cb_name(s, b);
}

static void my_hear(char** f, int n)
{
    if (g_hosting || !g_client)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    if (f[2][0] == 'f')
    {
        my_warw = w;
        my_wart = GetTickCount();
        my_calm = n > 3 ? atoi(f[3]) & 7 : 0;
        return;
    }
    if (n < 8 || strncmp(f[7], "/Game/", 6) || strstr(f[7], ".."))
        return;
    float p[3] = {(float)atof(f[4]), (float)atof(f[5]), (float)atof(f[6])};
    uint8_t* o = n >= 9 ? ni_get(w, (uint32_t)strtoul(f[8], NULL, 10)) : NULL;
    if (o)
    {
        char c9[80];
        if (strcmp(cb_name(*(uint8_t**)(o + 0x10), c9), f[3]))
            o = NULL;
    }
    if (!o)
        o = my_find(w, f[3], p);
    if (!o || tg_dead(o) || wt_busy(o))
        return;
    if (f[2][0] == 'd' || f[2][0] == 'e')
    {
        my_dyn(o, f, n);
        return;
    }
    uint8_t* m = de_load_asset(f[7]);
    if (!m || !cb_is(m, "AnimMontage"))
        return;
    uint8_t* an = ec_anim(o);
    if (!an)
        return;
    int on = ec_on(an, m);
    if (f[2][0] == 's')
    {
        uint8_t* g = de_method(o, "StopAnimMontage");
        if (!on || !g)
            return;
        uint8_t q[32] = {0};
        *(uint8_t**)(q + ob_at(g, "AnimMontage")) = m;
        o_PE(o, g, q);
        return;
    }
    if (on || f[2][0] != 'm')
        return;
    uint8_t* g = de_method(o, "PlayAnimMontage");
    if (!g)
        return;
    uint8_t q[64] = {0};
    *(uint8_t**)(q + ob_at(g, "AnimMontage")) = m;
    *(float*)(q + ob_at(g, "InPlayRate")) = 1;
    o_PE(o, g, q);
    float ln = *(float*)(q + *(uint16_t*)(g + 0xB8));
    int way = 0;
    if (!ec_on(an, m))
    {
        uint8_t* h = de_method(an, "Montage_Play");
        if (h)
        {
            uint8_t z[64] = {0};
            *(uint8_t**)(z + ob_at(h, "MontageToPlay")) = m;
            *(float*)(z + ob_at(h, "InPlayRate")) = 1;
            z[ob_at(h, "bStopAllMontages")] = 1;
            o_PE(an, h, z);
            ln = *(float*)(z + *(uint16_t*)(h + 0xB8));
            way = 1;
        }
    }
    static int said;
    char a[80];
    if (said++ < 60)
        cb_name(m, a);
}

static int ps_live(uint8_t* o, int own);
static void mt_tick(DWORD now);

static void my_trust(void)
{
    static int done;
    static float was;
    if (done || !g_hosting || g_solo)
        return;
    uint8_t* o = de_object("Default__GameNetworkManager");
    int a = o ? cb_prop(o, "MAXPOSITIONERRORSQUARED") : 0, b = o ? ob_byte(o, "ClientAuthorativePosition") : -1;
    if (!a || b < 0)
        return;
    done = 1;
    was = *(float*)(o + a);
    int on = ob_bool(o, b);
    *(float*)(o + a) = 900.f;
    o[b >> 8] |= (uint8_t)(b & 255);
}

static void my_rate(void)
{
    static int f, m, how;
    int line = 1;
    static uint8_t* mine;
    static DWORD t;
    if (!cb_names || g_solo || !(g_hosting || g_client))
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    uint8_t* pc = gu_pc();
    DWORD now = GetTickCount();
    int slow = now - t > 1000;
    if (slow)
        t = now;
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* o = g_sk[SK_SYNC][i];
        if (!obj_alive(o) || actor_world(o) != w)
            continue;
        int own = de_member(o, "Owner") == pc, st = ps_live(o, own);
        if (own && (o != mine || st != how))
        {
            uint8_t q[16] = {0};
            *(float*)q = st ? .026f : .009f;
            de_call(o, "SetActorTickInterval", q);
            mine = o;
            how = st;
        }
        if (!g_hosting)
            continue;
        if (!f)
        {
            f = cb_prop(o, "NetUpdateFrequency");
            m = cb_prop(o, "MinNetUpdateFrequency");
        }
        float hz = st ? 14.f : 120.f;
        if (f && m && (*(float*)(o + f) != hz || *(float*)(o + m) != hz))
            *(float*)(o + f) = *(float*)(o + m) = hz;
        line &= st;
        if (st)
            continue;
        uint8_t q[16] = {0};
        de_call(o, "ForceNetUpdate", q);
    }
    if (!g_hosting)
        return;
    if (slow)
    {
        my_trust();
        mt_tick(now);
    }
    uint8_t* l[8];
    int n = cb_players(me, l);
    for (int i = 0; i < n; i++)
    {
        if (slow && f && m)
        {
            float hz = line ? 45.f : 100.f;
            *(float*)(l[i] + f) = hz;
            *(float*)(l[i] + m) = hz;
        }
        if (line)
            continue;
        uint8_t q[16] = {0};
        de_call(l[i], "ForceNetUpdate", q);
    }
}

static void (*o_Put)(void*, float, float, float*, float*, void*, uint64_t, uint8_t);
static int mt_n, mt_all;
static float mt_far;

static void h_Put(void* c, float ts, float dt, float* ac, float* at, void* base, uint64_t bone, uint8_t mode)
{
    uint8_t* u = *(uint8_t**)((uint8_t*)c + 0xB8);
    float a[3] = {0}, d = 0;
    if (u)
        memcpy(a, u + 0x1E0, 12);
    int plain = !base;
    if (plain)
        d = hn_gap(a, at);
    o_Put(c, ts, dt, ac, at, base, bone, mode);
    uint8_t* q = *(uint8_t**)((uint8_t*)c + 0x4E8);
    mt_all++;
    if (q && !q[0x58] && *(float*)(q + 0x18) == ts)
    {
        mt_n++;
        if (plain && d < 1e6f && d > mt_far)
            mt_far = d;
    }
}

static void mt_hook(void)
{
    static const uint8_t p[22] = {0x48, 0x8B, 0xC4, 0x4C, 0x89, 0x48, 0x20, 0x55, 0x57, 0x41, 0x57,
                                  0x48, 0x8D, 0x68, 0xC1, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00};
    hook_fn("PlaceOfOthers", 0x3E469C0, p, 22, (void*)h_Put, (void**)&o_Put);
}

static void mt_tick(DWORD now)
{
    static DWORD t;
    static int said;
    if (now - t < 60000)
        return;
    t = now;
    if (mt_n && said++ < 40)
        plog("Other players were put back in their place %d times out of %d in the last minute, the furthest was %.0f cm.", mt_n, mt_all,
             mt_far);
    mt_n = mt_all = 0;
    mt_far = 0;
}

static int my_gh = 1;

static void my_ghost(uint8_t* me)
{
    static struct
    {
        uint8_t* h;
        float p[3];
        DWORD t, calm, gone, set;
        int show, mine;
    } g[2];

    if (g_is_flat)
        return;
    DWORD now = GetTickCount();
    float* b = wa_loc(me);
    if (!b)
        return;
    for (int d = 0; d < 2; d++)
    {
        uint8_t* h = sc_hand(d);
        if (!h || !obj_alive(h))
            continue;
        if (g[d].h != h)
        {
            memset(&g[d], 0, sizeof g[d]);
            g[d].h = h;
            g[d].show = -1;
            g[d].calm = g[d].gone = now;
        }
        if (now - g[d].t < 12)
            continue;
        uint8_t *a = de_member(h, "HandMesh"), *c = de_member(h, "TrackedHandMesh");
        if (!a || !c || !obj_alive(a) || !obj_alive(c))
            continue;
        float x[3], y[3], v[3];
        fo_spot(a, x);
        fo_spot(c, y);
        for (int i = 0; i < 3; i++)
            v[i] = y[i] - b[i];
        float dt = (now - g[d].t) * .001f, s = g[d].t && dt < .3f ? hn_gap(v, g[d].p) / dt : 0;
        memcpy(g[d].p, v, 12);
        g[d].t = now;
        if (s > 45)
            g[d].calm = now;
        if (hn_gap(x, y) < 9)
            g[d].gone = now;
        int show = now - g[d].calm > 450 && now - g[d].gone > 900;
        if (g[d].show == 1 && now - g[d].gone > 0 && s < 120)
            show = 1;
        {
            uint8_t q[16] = {0};
            int hid = de_call(h, "IsTrackedHandMeshHidden", q) && q[0];
            if (my_gh && !show && !hid)
            {
                memset(q, 0, 16);
                q[0] = 1;
                de_call(h, "SetTrackedHandMeshHidden", q);
                g[d].mine = 1;
            }
            else if ((show || !my_gh) && g[d].mine)
            {
                memset(q, 0, 16);
                de_call(h, "SetTrackedHandMeshHidden", q);
                g[d].mine = 0;
            }
        }
        if (show == g[d].show && now - g[d].set < 2000)
            continue;
        static int said;
        g[d].show = show;
        g[d].set = now;
        uint8_t q[16] = {0};
        *(float*)q = show || !my_gh ? 1.f : 40.f;
        de_call(h, "SetDebugTrackedHandMeshFadeStartDistanceScale", q);
    }
}

static void my_rest(void)
{
    static struct
    {
        uint8_t* p;
        DWORD t;
        int done;
    } r[8];

    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 500)
        return;
    t = now;
    if (!cb_names || !(g_hosting || g_client) || !g_hub_map)
    {
        memset(r, 0, sizeof r);
        return;
    }
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int n = me ? cb_players(me, l) : 0;
    for (int i = 0; i < n; i++)
    {
        int s = -1, e = -1;
        for (int j = 0; j < 8; j++)
        {
            if (r[j].p == l[i])
                s = j;
            else if (e < 0 && (!r[j].p || !obj_alive(r[j].p)))
                e = j;
        }
        if (s < 0)
        {
            if (e < 0)
                continue;
            r[e].p = l[i];
            r[e].t = now;
            r[e].done = 0;
            continue;
        }
        if (r[s].done || now - r[s].t < 3000)
            continue;
        r[s].done = 1;
        uint8_t* gi = de_alive_of("TWDGameInstance");
        uint8_t q[32] = {0};
        uint8_t* gp = gi && de_call(gi, "GetGameProgression", q) ? *(uint8_t**)q : NULL;
        memset(q, 0, 32);
        if (gp && de_call(gp, "GetMapLocationIdentifier", q) && *(uint64_t*)q == gu_name("Finale"))
            continue;
        memset(q, 0, 32);
        int f = cb_prop(l[i], "bDisableStaminaCosts");
        if (!f)
            continue;
        int was = wa_bit(l[i], "bDisableStaminaCosts");
        if (was != 1)
        {
            uint8_t* k = de_object("Default__KismetSystemLibrary");
            uint8_t* g = k ? de_method(k, "SetBoolPropertyByName") : NULL;
            if (!g)
                continue;
            uint64_t nm = gu_name("bDisableStaminaCosts");
            uint8_t z[64] = {0};
            memcpy(z + ob_at(g, "Object"), &l[i], 8);
            memcpy(z + ob_at(g, "PropertyName"), &nm, 8);
            z[ob_at(g, "Value")] = 1;
            o_PE(k, g, z);
        }
        char w[40] = "-";
        de_pawn_name(l[i], w);
    }
}
