// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint8_t* cw_weak(const int32_t* p)
{
    int32_t mx = *(int32_t*)(g_base + 0x69D50A4);
    if (p[0] < 0 || p[0] >= mx || !p[1])
        return NULL;
    uint8_t* k = (*(uint8_t***)(g_base + 0x69D5090))[p[0] >> 16];
    uint8_t* it = k ? k + (size_t)(p[0] & 0xFFFF) * 0x18 : NULL;
    if (!it || *(int32_t*)(it + 0x10) != p[1])
        return NULL;
    uint8_t* o = *(uint8_t**)it;
    return o && obj_alive(o) ? o : NULL;
}

static int cw_asleep(uint8_t* o)
{
    uint8_t* c = de_member(o, "Controller");
    if (!c || !obj_alive(c))
        return 0;
    uint8_t* b = de_member(c, "BrainComponent");
    if (!b || !obj_alive(b))
        return 0;
    uint8_t q[16] = {0};
    return de_call(b, "IsRunning", q) && !q[0];
}

static void cr_crowd(void)
{
    static DWORD t;
    static int gone;
    static uint8_t* w;
    DWORD now = GetTickCount();
    if (now - t < 2000)
        return;
    t = now;
    if (!g_hosting || g_solo || g_trial || !sc_sm || !obj_alive(sc_sm))
        return;
    uint8_t* me = gu_pawn();
    if (!me || actor_world(me) != actor_world(sc_sm))
        return;
    if (w != actor_world(me))
    {
        w = actor_world(me);
        gone = 0;
    }
    uint8_t* d = *(uint8_t**)(sc_sm + 0x2F8);
    int n = *(int32_t*)(sc_sm + 0x300);
    if (!d || n < 1 || n > 12)
        return;
    uint8_t* l[8];
    int np = cb_players(me, l);
    for (int i = 0; i < n; i++)
    {
        uint8_t* e = d + i * 0x58;
        int lim = *(int32_t*)(e + 0x30), c = *(int32_t*)(e + 0x40);
        int32_t* a = *(int32_t**)(e + 0x38);
        if (!a || c < 1 || c > 2000 || IsBadReadPtr(a, (size_t)c * 8))
            continue;
        if (lim < 0)
            lim = 0;
        int most = lim + lim / 2 + 4;
        if (c <= most)
            continue;
        uint8_t* fo = NULL;
        float bd = 3000;
        for (int j = 0; j < c; j++)
        {
            uint8_t* o = cw_weak(a + j * 2);
            if (!o || !cb_is(o, "TWDWalkerAICharacter") || tg_dead(o) || wa_bit(o, "bHidden") == 1 || sm_obj(o, "GetAttachParentActor"))
                continue;
            float* z = wa_loc(o);
            if (!z)
                continue;
            float m = 1e9f;
            for (int k = 0; k < np; k++)
            {
                float* p = wa_loc(l[k]);
                if (p)
                {
                    float g = hn_gap(z, p);
                    if (g < m)
                        m = g;
                }
            }
            if (m > bd && m < 1e8f && cw_asleep(o))
            {
                bd = m;
                fo = o;
            }
        }
        if (!fo)
            continue;
        uint8_t q[16] = {0};
        de_call(fo, "K2_DestroyActor", q);
        gone++;
        if (gone == 25)
            plog("Walkers that wandered off are being cleared away, %d so far", gone);
    }
}
