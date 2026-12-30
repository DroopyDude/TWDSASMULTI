// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int cf_near(uint8_t* k, const float* z, int* cards)
{
    *cards = 0;
    int ok = 0;
    for (int i = 0; i < g_skn[SK_PAGE]; i++)
    {
        uint8_t* w = g_sk[SK_PAGE][i];
        if (!obj_alive(w))
            continue;
        uint8_t* r = de_member(w, "BP_Recipe");
        if (!r || !obj_alive(r))
            continue;
        float* c = wa_loc(r);
        if (!c)
            continue;
        float d = (c[0] - z[0]) * (c[0] - z[0]) + (c[1] - z[1]) * (c[1] - z[1]) + (c[2] - z[2]) * (c[2] - z[2]);
        if (d > 450.f * 450.f)
            continue;
        (*cards)++;
        if (k && de_member(r, "WeaponToBuild") == k)
            ok = 1;
    }
    if (k && !ok && *cards)
    {
        char a[80];
        cb_name(k, a);
        if (strstr(a, "SapGlove"))
            ok = 1;
    }
    return ok;
}

static void cf_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 250)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!g_client || g_solo || !cb_names || !me)
        return;
    float* z = wa_loc(me);
    int cards;
    if (!z)
        return;
    cf_near(NULL, z, &cards);
    if (!cards)
        return;
    uint8_t* w = actor_world(me);
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    static int ro;
    static uint8_t* hc;
    static uint64_t sent[16];
    static int sn;
    (void)hc;
    static uint8_t* bw;
    int old = bw != w;
    bw = w;
    for (int i = cx_at(CX("SDIInventoryActor", 1), 0); i < nn; i = cx_at(CX("SDIInventoryActor", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, "SDIInventoryActor") || actor_world(o) != w || (*(uint32_t*)(o + 8) & 0x00480000))
            continue;
        if (!ro)
            ro = cb_prop(o, "Role");
        if (!ro || o[ro] != 3 || de_member(o, "Owner"))
            continue;
        if (wa_bit(o, "bNetStartup") == 1 || wa_bit(o, "bReplicates") != 1)
            continue;
        uint8_t lp[32] = {0}, rp[32] = {0};
        if (!de_call(o, "K2_GetActorLocation", lp))
            continue;
        float* p = (float*)lp;
        if ((p[0] - z[0]) * (p[0] - z[0]) + (p[1] - z[1]) * (p[1] - z[1]) > 600.f * 600.f)
            continue;
        uint8_t* k = *(uint8_t**)(o + 0x10);
        if (!cf_near(k, p, &cards))
            continue;
        uint64_t id = *(uint64_t*)(o + 0x18) * 1000003ull ^ (uintptr_t)o;
        int had = 0;
        for (int j = 0; j < sn && j < 16; j++)
            if (sent[j] == id)
                had = 1;
        if (had || wa_bit(o, "bRepInsideInventory") == 1)
            continue;
        if (old)
        {
            uint8_t d[16] = {0};
            de_call(o, "K2_DestroyActor", d);
            continue;
        }
        char c[200], m[290];
        tk_path(k, c, 200);
        de_call(o, "K2_GetActorRotation", rp);
        float* r = (float*)rp;
        snprintf(m, 290, "V|c|%s|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f", c, p[0], p[1], p[2], r[0], r[1], r[2]);
        tk_post(m);
        sent[sn++ & 15] = id;
        if (sn > 32)
            sn -= 16;
        uint8_t d[16] = {0};
        de_call(o, "K2_DestroyActor", d);
    }
}

static void cf_hear(char** f)
{
    if (!g_hosting)
        return;
    static DWORD t;
    static int n;
    DWORD now = GetTickCount();
    if (now - t > 5000)
    {
        t = now;
        n = 0;
    }
    if (n++ > 12)
        return;
    float p[3] = {(float)atof(f[3]), (float)atof(f[4]), (float)atof(f[5])},
          r[3] = {(float)atof(f[6]), (float)atof(f[7]), (float)atof(f[8])};
    uint8_t* me = gu_pawn();
    if (!me || strncmp(f[2], "/Game/", 6))
        return;
    uint8_t* k = de_load(f[2]);
    int cards, ok = k ? cf_near(k, p, &cards) : 0;
    if (!ok)
    {
        return;
    }
    uint8_t* o = gu_spawn(me, k);
    if (!o)
    {
        return;
    }
    uint8_t z[16] = {0};
    de_call(o, "SetOwner", z);
    uint8_t* s = de_method(o, "K2_SetActorLocationAndRotation");
    if (s)
    {
        uint8_t q[512] = {0};
        memcpy(q + ob_at(s, "NewLocation"), p, 12);
        memcpy(q + ob_at(s, "NewRotation"), r, 12);
        int tp = ob_parm(s, "bTeleport");
        if (tp > 0)
            q[tp] = 1;
        o_PE(o, s, q);
    };
}

static int bc_off;

static int bc_inner(uint8_t* o, const char* a, const char* b)
{
    char nm[80];
    uint8_t* c = *(uint8_t**)(o + 0x10);
    for (int i = 0; !CB_BAD(c) && i < 40; i++, c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!strcmp(cb_name(p + 0x10, nm), a))
            {
                uint8_t* s = *(uint8_t**)(p + 0x78);
                if (!s || IsBadReadPtr(s, 0x60))
                    return 0;
                for (uint8_t* q = *(uint8_t**)(s + 0x50); !CB_BAD(q); q = *(uint8_t**)(q + 0x20))
                    if (!strcmp(cb_name(q + 0x10, nm), b))
                        return *(int32_t*)(p + 0x4C) + *(int32_t*)(q + 0x4C);
                return 0;
            }
    return 0;
}

static int bc_clear(uint8_t* o)
{
    static int r, g;
    if (!r)
    {
        r = bc_inner(o, "TWDInventoryData", "SalvageRecipe");
        g = bc_inner(o, "TWDInventoryData", "SalvageRecipeGuid");
        if (!r || !g)
        {
            static int said;
            r = 0;
            return 0;
        };
    }
    int32_t* ws = (int32_t*)(o + r);
    uint64_t* nm = (uint64_t*)(o + r + 0x10);
    uint8_t z[16] = {0};
    if (!*nm && !memcmp(o + g, z, 16))
        return 0;
    ws[0] = -1;
    ws[1] = 0;
    *nm = 0;
    *(int32_t*)(o + r + 0x18 + 8) = 0;
    memset(o + g, 0, 16);
    return 1;
}

static void bc_tick(void)
{
    static DWORD t;
    static uint8_t* k;
    DWORD now = GetTickCount();
    if (now - t < 2000 || bc_off || !gu_pawn())
        return;
    t = now;
    if (!k || !obj_live(k))
    {
        static DWORD f;
        k = NULL;
        if (now - f < 8000)
            return;
        f = now;
        k = de_object("BP_T2_Mission_BoltCutters_C");
        if (!k)
            return;
    }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), n = 0;
    for (int i = cx_at(CX("BP_T2_Mission_BoltCutters_C", 0), 0); i < nn; i = cx_at(CX("BP_T2_Mission_BoltCutters_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (o && *(uint8_t**)(o + 0x10) == k)
            n += bc_clear(o);
    }
}
