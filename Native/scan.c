// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int wa_bit(uint8_t* o, const char* n);
static int ob_byte(uint8_t* o, const char* n);
static int ob_bool(uint8_t* o, int bm);

enum
{
    SK_CAM,
    SK_SEC,
    SK_WALKER,
    SK_CONN,
    SK_NPC,
    SK_SYNC,
    SK_LIGHT,
    SK_PAGE,
    SK_HAT,
    SK_ICON,
    SK_SLOT,
    SK_ONE,
    SK_PROP,
    SK_KINDS
};

#define SK_MAX 2048
static uint8_t* g_sk[SK_KINDS][SK_MAX];
static int g_skn[SK_KINDS], g_sk_round;

static int sk_kind(uint8_t* o)
{
    char a[80];
    if (cb_is(o, "BP_BaseVR3HMDCameraActor_C"))
        return SK_CAM + 1;
    if (cb_is(o, "BP_TWD_Walker_C"))
        return SK_WALKER + 1;
    if (cb_is(o, "BP_MPPlayerSync_C"))
        return SK_SYNC + 1;
    if (cb_is(o, "NetConnection"))
        return SK_CONN + 1;
    if (cb_is(o, "BP_Flashlight_C"))
        return SK_LIGHT + 1;
    if (cb_is(o, "WBP_RecipePage_C"))
        return SK_PAGE + 1;
    if (cb_is(o, "BP_AlterHat_C") || cb_is(o, "BP_FisherMansHat_C"))
        return SK_HAT + 1;
    if (cb_is(o, "SDIHeldActor") || cb_is(o, "SDIInventoryActor") || cb_is(o, "BP_Prop_C"))
        return SK_PROP + 1;
    if (cb_is(o, "TWDCharacter") && !cb_is(o, "TWDPlayerCharacter"))
        return SK_NPC + 1;
    if (cb_is(o, "MaterialBillboardComponent"))
        return SK_ICON + 1;
    if (cb_is(o, "TWDPlayerInventorySlot"))
        return SK_SLOT + 1;
    if (!strncmp(cb_name(*(uint8_t**)(o + 0x10), a), "BP_MP", 5) || !strcmp(a, "WBP_MPFrontHook_C"))
        return SK_ONE + 1;
    return !strcmp(cb_name(*(uint8_t**)(o + 0x10), a), "SkeletalMeshComponent") ? SK_SEC + 1 : 0;
}

static uint32_t gw_now[CX_KINDS], gw_was[CX_KINDS], gw_base[CX_KINDS];
static int gw_gen;
static uint8_t* gw_w;
static DWORD gw_t;
static int gw_set;

static void gw_round(void)
{
    uint8_t* me = gu_pawn();
    uint8_t* w = me ? actor_world(me) : NULL;
    DWORD now = GetTickCount();
    memcpy(gw_was, gw_now, sizeof gw_was);
    memset(gw_now, 0, sizeof gw_now);
    if (!w)
        return;
    if (w != gw_w || gw_gen != cx_gen)
    {
        gw_w = w;
        gw_gen = cx_gen;
        gw_t = now;
        gw_set = 0;
        return;
    }
    if (!gw_set && now - gw_t > 45000)
    {
        gw_set = 1;
        memcpy(gw_base, gw_was, sizeof gw_base);
    }
}

static void gw_text(char* out, size_t cap)
{
    out[0] = 0;
    if (!gw_set || gw_gen != cx_gen)
        return;
    int top[4] = {0}, n = 0;
    for (int i = 1; i < cx_n && i < CX_KINDS; i++)
    {
        int d = (int)gw_was[i] - (int)gw_base[i];
        if (d < 40)
            continue;
        int j = 3;
        if (n < 4)
            j = n++;
        else if (d <= (int)gw_was[top[3]] - (int)gw_base[top[3]])
            continue;
        while (j > 0 && d > (int)gw_was[top[j - 1]] - (int)gw_base[top[j - 1]])
        {
            top[j] = top[j - 1];
            j--;
        }
        top[j] = i;
    }
    size_t k = 0;
    char a[80];
    for (int i = 0; i < n; i++)
    {
        uint8_t* c = cx_cls[top[i]];
        if (!c || !obj_live(c) || *(uint64_t*)(c + 0x18) != cx_nm[top[i]])
            continue;
        k += (size_t)snprintf(out + k, cap - k, "%s%d more %s", k ? ", " : "", (int)gw_was[top[i]] - (int)gw_base[top[i]], cb_name(c, a));
        if (k + 100 > cap)
            break;
    }
}

static void sk_tick(void)
{
    static uint8_t kv[CX_KINDS];
    static int kg;
    static uint8_t* w[SK_KINDS][SK_MAX];
    static int wn[SK_KINDS], at, tg;
    static uint64_t tag;
    static DWORD lt;
    if (!cb_names)
        return;
    if (!tag)
        tag = gu_name("TWDMPSec");
    DWORD now = GetTickCount(), dt = lt ? now - lt : 11;
    lt = now;
    uint8_t** chunks = *(uint8_t***)(g_base + 0x69D5090);
    int num = *(int32_t*)(g_base + 0x69D50A4);
    static float owe;
    owe += num * (dt > 60 ? 60 : dt) / 320.f;
    int step = (int)owe;
    if (step < 500)
        return;
    owe = 0;
    if (step > 24000)
        step = 24000;
    int end = at + step;
    if (!chunks)
        return;
    if (end > num)
        end = num;
    if (kg != cx_gen)
    {
        kg = cx_gen;
        memset(kv, 0, sizeof kv);
    }
    LARGE_INTEGER q0, q1, qf;
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&q0);
    int from = at;
    for (int i = at; i < end; i++)
    {
        if (!((i - from + 1) & 2047))
        {
            QueryPerformanceCounter(&q1);
            if ((q1.QuadPart - q0.QuadPart) * 1000 > qf.QuadPart)
            {
                end = i;
                break;
            }
        }
        uint8_t* c = chunks[i >> 16];
        if (!c)
            continue;
        uint8_t* it = c + (size_t)(i & 0xFFFF) * 0x18;
        if ((i & 0xFFFF) < 0xFFF0)
            __builtin_prefetch(*(uint8_t**)(it + 12 * 0x18));
        uint8_t* o = *(uint8_t**)it;
        if (!o)
            continue;
        uint8_t* cc = *(uint8_t**)(o + 0x10);
        if (!cc)
            continue;
        int id = i < CX_SLOTS && cx_id[i] && cx_cls[cx_id[i]] == cc && cx_nm[cx_id[i]] == *(uint64_t*)(cc + 0x18) ? cx_id[i] : cx_kind(cc);
        if (i < CX_SLOTS)
            cx_set(i, id);
        if (*(int32_t*)(it + 8) & (3 << 28))
            continue;
        gw_now[id]++;
        if (nr_w)
            nr_see(o, id);
        int k;
        if (id)
        {
            if (!kv[id])
                kv[id] = (uint8_t)(sk_kind(o) + 1);
            k = kv[id] - 1;
        }
        else
            k = sk_kind(o);
        if (!k)
            continue;
        k--;
        if (wn[k] >= SK_MAX)
            continue;
        if (k == SK_SEC)
        {
            if (!tg)
            {
                tg = cb_prop(o, "ComponentTags");
                if (!tg)
                    continue;
            }
            uint64_t* ta = *(uint64_t**)(o + tg);
            if (*(int32_t*)(o + tg + 8) != 1 || !ta || IsBadReadPtr(ta, 8) || ta[0] != tag)
                continue;
        }
        else
        {
            char a[80];
            if (!strncmp(cb_name(o, a), "Default__", 9))
                continue;
        }
        w[k][wn[k]++] = o;
    }
    at = end;
    if (at >= num)
    {
        at = 0;
        memcpy(g_sk, w, sizeof g_sk);
        memcpy(g_skn, wn, sizeof g_skn);
        memset(wn, 0, sizeof wn);
        g_sk_round++;
        nr_begin();
        gw_round();
    }
}

static int sk_1off;

static int sk_ones(const char* cls, uint8_t** out, int cap)
{
    int n = 0;
    if (sk_1off)
        return 0;
    for (int i = 0; i < g_skn[SK_ONE] && n < cap; i++)
    {
        uint8_t* o = g_sk[SK_ONE][i];
        if (obj_alive(o) && cb_is(o, cls))
            out[n++] = o;
    }
    return n;
}

static void sk_speed(void)
{
    static int seen;
    if (seen == g_sk_round)
        return;
    seen = g_sk_round;
    for (int i = 0; i < g_skn[SK_CONN]; i++)
    {
        uint8_t* o = g_sk[SK_CONN][i];
        if (!obj_alive(o))
            continue;
        int ns = cb_prop(o, "CurrentNetSpeed");
        if (!ns)
            return;
        int* q = (int*)(o + ns);
        if (*q >= 400000)
            continue;
        *q = 400000;
    }
}

static int npm_shown(uint8_t* o);
static int g_far = 1;

static void sk_relevant(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 300)
        return;
    t = now;
    if (!g_hosting || g_solo || !g_far)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    static int off, mask;
    static int n;
    int c = 0;
    if (!off)
    {
        char a[80];
        for (uint8_t* k = *(uint8_t**)(me + 0x10); k && !off; k = *(uint8_t**)(k + 0x40))
            for (uint8_t* p = *(uint8_t**)(k + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
                if (!strcmp(cb_name(p + 0x10, a), "bAlwaysRelevant"))
                {
                    off = *(int32_t*)(p + 0x4C) + p[0x79];
                    mask = p[0x7A];
                }
        if (!off)
            return;
    }
    static int hb;
    if (!hb)
        hb = ob_byte(me, "bHidden");
    for (int k = 0; k < 2; k++)
    {
        int kd = k ? SK_NPC : SK_WALKER;
        for (int i = 0; i < g_skn[kd]; i++)
        {
            uint8_t* o = g_sk[kd][i];
            if (!obj_alive(o) || actor_world(o) != w)
                continue;
            int vis = !ob_bool(o, hb);
            int on = (o[off] & mask) != 0;
            if (vis && !on)
            {
                o[off] |= (uint8_t)mask;
                c++;
            }
            else if (!vis && on)
                o[off] &= (uint8_t)~mask;
        }
    }
}

static void sk_icons(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 700)
        return;
    t = now;
    if (!g_client || !cb_names || !gu_pawn())
        return;
    char a[80];
    for (int i = 0; i < g_skn[SK_ICON]; i++)
    {
        uint8_t* o = g_sk[SK_ICON][i];
        if (!obj_alive(o) || strcmp(cb_name(o, a), "ThreatMeterIconComponent") || wa_bit(o, "bHiddenInGame"))
            continue;
        {
            uint8_t* ow = *(uint8_t**)(o + 0x20);
            if (npm_shown(ow))
                continue;
        }
        uint8_t p[16] = {0};
        p[0] = 1;
        de_call(o, "SetHiddenInGame", p);
    }
}
