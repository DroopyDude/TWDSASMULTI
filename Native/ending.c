// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint8_t *en_w, *en_tr, *en_sp;
static DWORD en_ready, en_t0;
static DWORD en_turn;
static int en_state, en_idx;

static const struct
{
    uint8_t type;
    const wchar_t* tx;
} en_tx[] = {{0, L"Thank you for trying out TWDSASMULTI!"},
             {4, L" "},
             {4, L" "},
             {3, L"Please let me know what you thought of it,"},
             {3, L"and let me know anything you would change!"},
             {4, L" "},
             {4, L" "},
             {3, L"Report any bugs to me in the Discord server,"},
             {3, L"and please subscribe to me on YouTube!"},
             {4, L" "},
             {4, L" "},
             {0, L"--> @DroopyDude on YouTube <--"},
             {4, L" "},
             {4, L" "},
             {3, L"Have fun playing with the freedom"},
             {3, L"of not having a story,"},
             {3, L"or restart the story with the choice"},
             {3, L"of keeping your items"},
             {3, L"or leaving them behind. <3"}};

#define EN_N ((int)(sizeof en_tx / sizeof *en_tx))
#define EN_SLOW .6f

static uint8_t* en_find(const char* cls, const char* name)
{
    uint8_t* w = actor_world(gu_pawn());
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char a[120];
    for (int i = nn - 1; i >= 0; i--)
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || !cb_is(o, cls) || actor_world(o) != w)
            continue;
        if (!name || strstr(cb_name(o, a), name))
            return o;
    }
    return NULL;
}

static void en_hide1(uint8_t* a, int hide, int deep)
{
    if (!a || !obj_alive(a) || deep > 3)
        return;
    if (!!wa_bit(a, "bHidden") != hide)
    {
        uint8_t p[16] = {0};
        p[0] = (uint8_t)hide;
        de_call(a, "SetActorHiddenInGame", p);
    }
    uint8_t p[64] = {0};
    uint8_t* f = de_method(a, "GetAttachedActors");
    if (!f)
        return;
    o_PE(a, f, p);
    uint8_t** d = *(uint8_t***)p;
    int n = *(int32_t*)(p + 8);
    for (int i = 0; d && i < n && i < 40; i++)
        if (d[i] && obj_alive(d[i]) && d[i] != gu_pawn())
            en_hide1(d[i], hide, deep + 1);
}

static void en_others(uint8_t* me, int hide)
{
    uint8_t* l[8];
    int k = cb_players(me, l);
    for (int i = 0; i < k; i++)
        if (l[i] != me)
            en_hide1(l[i], hide, 0);
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* s = g_sk[SK_SYNC][i];
        if (!s || !obj_alive(s) || actor_world(s) != actor_world(me))
            continue;
        uint8_t* pw = de_member(s, "OwnerChar");
        if (pw && pw != me)
            en_hide1(s, hide, 0);
    }
}

static void en_words(uint8_t* o)
{
    int a = cb_prop(o, "CreditsDataArray");
    if (!a)
    {
        return;
    }
    uint8_t* d = *(uint8_t**)(o + a);
    int n = *(int32_t*)(o + a + 8);
    if (!d || n < EN_N)
    {
        return;
    }
    int so = -1;
    for (int t = 0; t < 2 && so < 0; t++)
    {
        int at = t ? 0 : 8, ok = 1;
        for (int i = 0; i < 6; i++)
        {
            uint8_t* e = d + i * 0x18;
            int l = *(int32_t*)(e + at + 8), m = *(int32_t*)(e + at + 12);
            if (l < 0 || l > 400 || m < l || m > 4000 || e[t ? 0x10 : 0] > 4)
                ok = 0;
        }
        if (ok)
            so = at;
    }
    if (so < 0)
    {
        return;
    }
    int to = so ? 0 : 0x10;
    for (int i = 0; i < EN_N; i++)
    {
        int l = (int)wcslen(en_tx[i].tx) + 1;
        wchar_t* s = (wchar_t*)ck_malloc(l * 2);
        if (!s)
            return;
        memcpy(s, en_tx[i].tx, l * 2);
        uint8_t* e = d + i * 0x18;
        *(wchar_t**)(e + so) = s;
        *(int32_t*)(e + so + 8) = l;
        *(int32_t*)(e + so + 12) = l;
        e[to] = en_tx[i].type;
    }
    *(int32_t*)(o + a + 8) = EN_N;
    int si = cb_prop(o, "SpawnIndex"), sc = cb_prop(o, "SpawnCountdown");
    if (si)
        *(int32_t*)(o + si) = 0;
    if (sc)
        *(float*)(o + sc) = 1.5f;
    uint8_t* x;
    while ((x = en_find("CreditTextObj_C", NULL)) != NULL)
    {
        uint8_t p[16] = {0};
        de_call(x, "K2_DestroyActor", p);
        if (obj_alive(x) && en_find("CreditTextObj_C", NULL) == x)
            break;
    }
    en_idx = 0;
}

static void en_slow(uint8_t* o)
{
    static float base;
    static int ts, lt;
    int si = cb_prop(o, "SpawnIndex"), sc = cb_prop(o, "SpawnCountdown"), sl = cb_prop(o, "LastCreditSpawnedLifetime");
    if (!si || !sc || !sl)
        return;
    int i = *(int32_t*)(o + si);
    if (i == en_idx)
        return;
    int nw = 0;
    float life = 0;
    uint8_t* w = actor_world(gu_pawn());
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int k = 0; k < nn; k++)
    {
        uint8_t* q = ch[k >> 16];
        uint8_t* x = q ? *(uint8_t**)(q + (size_t)(k & 0xFFFF) * 0x18) : NULL;
        if (!x || !obj_live(x) || !cb_is(x, "CreditTextObj_C") || actor_world(x) != w)
            continue;
        if (!ts)
        {
            ts = cb_prop(x, "TranslateSpeed");
            lt = cb_prop(x, "LifeTime");
        }
        if (!ts || !lt)
            return;
        if (base <= 0)
        {
            base = *(float*)(x + ts);
        }
        if (fabsf(*(float*)(x + ts) - base) > .1f)
            continue;
        *(float*)(x + ts) = base * EN_SLOW;
        *(float*)(x + lt) /= EN_SLOW;
        life = *(float*)(x + lt);
        nw++;
    }
    if (!nw)
        return;
    en_idx = i;
    *(float*)(o + sl) = life;
    *(float*)(o + sc) = 1 / EN_SLOW;
}

static void en_tick(uint8_t* me, DWORD now)
{
    static DWORD ft, ht, ct;
    uint8_t* w = actor_world(me);
    if (w != en_w)
    {
        en_w = w;
        en_tr = en_sp = NULL;
        en_on = 0;
        en_state = 0;
        en_ready = 0;
    }
    char a[80];
    static uint8_t* cw;
    static int here;
    if (cw != w)
    {
        cw = w;
        here = strstr(cb_name(w, a), "DT_Tower") != NULL;
    }
    if (!here)
        return;
    if (!en_tr)
    {
        if (now - ft < 2000)
            return;
        ft = now;
        if (!ex_level("DT_Tower_TowerMission04"))
            return;
        en_tr = en_find("TriggerBase", "FinaleIntentionalityTrigger");
        if (!en_tr)
            return;
    }
    if (!obj_alive(en_tr))
    {
        en_tr = NULL;
        return;
    }
    int c = !!wa_bit(en_tr, "bActorEnableCollision");
    if (en_state == 0 && c)
    {
        en_state = 1;
        en_ready = now;
    }
    if (en_state == 1 && !c)
    {
        if (now - en_ready < 1500)
            en_state = 0;
        else
        {
            en_state = 2;
            en_on = 1;
            en_t0 = now;
        }
    }
    float* z = wa_loc(me);
    if (en_state == 1 && z && z[2] > 15900)
    {
        float dx = z[0] - 1, dy = z[1] - 4496;
        if (now - en_ready > 1500 && (now - en_ready < 13500 || dx * dx + dy * dy < 650 * 650))
            rm_say("You will end the game\nonce you walk onto\nthe edge of the planks.", 300);
    }
    if (!en_on)
        return;
    if (now - ht > 300)
    {
        ht = now;
        en_others(me, 1);
    }
    if (!en_sp)
    {
        if (now - ct < 200)
            return;
        ct = now;
        en_sp = en_find("CreditSpawner_C", NULL);
        if (en_sp)
        {
            en_turn = now;
            en_words(en_sp);
            if (g_hosting)
            {
                static const float ox[6] = {0, 60, -60, 120, -120, 0};
                uint8_t* l[8];
                int k = cb_players(me, l), m = 0;
                for (int i = 0; i < k; i++)
                    if (l[i] != me)
                    {
                        m++;
                        int r = wa_put(l[i], ox[m % 6], -2340, 17362);
                    }
            }
        }
        return;
    }
    if (!obj_alive(en_sp))
    {
        return;
    }
    if (g_is_flat && en_turn && now - en_turn > 700)
    {
        en_turn = 0;
        uint8_t p[32] = {0};
        float r[3] = {2, 90, 0};
        memcpy(p, r, 12);
        de_call(gu_pc(), "SetControlRotation", p);
    }
    en_slow(en_sp);
}

static void en_bring(void)
{
    if (en_on)
        return;
    uint8_t* me = gu_pawn();
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0, m = 0;
    for (int i = 0; i < k; i++)
    {
        float* z = wa_loc(l[i]);
        if (!z || tg_dead(l[i]))
            continue;
        float dx = z[0] - 1, dy = z[1] - 4400;
        if (dx * dx + dy * dy < 700 * 700 && fabsf(z[2] - 16210) < 300)
            continue;
        int r = wa_put(l[i], -60 + 60 * (m++ % 3), 4330, 16225);
    }
}

static void iv_tick(uint8_t* me, DWORD now)
{
    static DWORD t;
    if (now - t < 1200)
        return;
    t = now;
    char a[80];
    uint8_t* w = actor_world(me);
    static uint8_t *cw, *lv;
    static int here;
    if (cw != w)
    {
        cw = w;
        lv = NULL;
        here = strstr(cb_name(w, a), "DT_Approach") != NULL;
    }
    if (!here || !ex_level("DT_Approach_TowerMission03"))
        return;
    if (!lv || !obj_alive(lv))
    {
        lv = en_find("LevelScriptActor", "TowerMission03_DES");
        if (!lv)
            return;
    }
    {
        static int le = -1;
        int o = cb_prop(lv, "EvidenceFound");
        int e = o ? *(int32_t*)(lv + o) : -1;
        if (e != le)
        {
            le = e;
        }
    }
    static const char* v[2] = {"InvestigatedBell", "InvestigatedBoard"};
    static const char* p[2] = {"BP_InvestigationPoint_Bell", "BP_InvestigationPoint_Board"};
    for (int i = 0; i < 2; i++)
    {
        int o = cb_prop(lv, v[i]);
        if (!o || !lv[o])
            continue;
        uint8_t* x = en_find("Actor", p[i]);
        if (!x)
            continue;
        uint8_t q[16] = {0};
        de_call(x, "K2_DestroyActor", q);
    }
}
