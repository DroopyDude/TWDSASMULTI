// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static void null_guard(const char* name, uint32_t rva, const uint8_t* orig, size_t n, size_t skip)
{
    if (!verify(name, rva, orig, n))
        return;
    uint8_t* t = cave(64);
    size_t k = 0;
    static const uint8_t h[11] = {0x48, 0x85, 0xC9, 0x74, 0x05, 0x48, 0x85, 0xD2, 0x75, 0x01, 0xC3};
    memcpy(t, h, 11);
    k = 11;
    memcpy(t + k, orig + skip, n - skip);
    k += n - skip;
    emit_absjmp(t + k, (uint64_t)(g_base + rva + n));
    uint8_t j[32];
    memset(j, 0x90, sizeof j);
    emit_absjmp(j, (uint64_t)(uintptr_t)t);
    write_code(g_base + rva, j, n);
}

typedef void (*fnSrcGone)(uint8_t*, void*, void*);
static fnSrcGone o_SrcGone;

static void h_SrcGone(uint8_t* p, void* who, void* sense)
{
    CRITICAL_SECTION* c = (CRITICAL_SECTION*)(p + 0x128);
    if (TryEnterCriticalSection(c))
    {
        o_SrcGone(p, who, sense);
        LeaveCriticalSection(c);
        return;
    }
    DWORD t = GetTickCount();
    while (GetTickCount() - t < 500)
    {
        if (TryEnterCriticalSection(c))
        {
            o_SrcGone(p, who, sense);
            LeaveCriticalSection(c);
            return;
        }
        Sleep(1);
    }
    static int n;
    if (n++ < 10)
        plog("The game was about to freeze, it goes on now");
}

static fnExec o_RegMenace, o_ResetHunt;
static void (*o_UnregHunt)(void*, void*, void*, void*);

static void ng_skip(void* stack)
{
    uint8_t** c = (uint8_t**)((uint8_t*)stack + 0x20);
    if (*c)
        (*c)++;
}

static void h_RegMenace(void* c, void* s, void* r)
{
    if (g_client)
    {
        ng_skip(s);
        return;
    }
    o_RegMenace(c, s, r);
}

static void h_ResetHunt(void* c, void* s, void* r)
{
    if (g_client)
    {
        ng_skip(s);
        return;
    }
    o_ResetHunt(c, s, r);
}

static void h_UnregHunt(void* a, void* b, void* c, void* d)
{
    if (g_client)
        return;
    o_UnregHunt(a, b, c, d);
}

typedef uint64_t (*fnReach)(uint8_t*, uint64_t, uint64_t, uint64_t);
static fnReach o_Reach;

static uint64_t h_Reach(uint8_t* p, uint64_t hand, uint64_t item, uint64_t e)
{
    if (!p || !*(uint8_t**)(p + 0xE50) || !*(uint8_t**)(p + 0xE58))
    {
        return 0;
    }
    return o_Reach(p, hand, item, e);
}

static uint64_t (*o_Held)(uint8_t*);

static uint64_t h_Held(uint8_t* mv)
{
    uint8_t* p = mv ? *(uint8_t**)(mv + 0x150) : NULL;
    int32_t* n = p ? (int32_t*)(p + 0x31A8) : NULL;
    uint8_t* a = p ? *(uint8_t**)(p + 0x31A0) : NULL;
    if (n && a && *n > 0 && *n < 64)
    {
        int k = 0;
        int32_t mx = *(int32_t*)(g_base + 0x69D50A4);
        uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
        for (int i = 0; i < *n; i++)
        {
            int32_t ix = *(int32_t*)(a + i * 8), sn = *(int32_t*)(a + i * 8 + 4);
            uint8_t* c = ix >= 0 && ix < mx ? ch[ix >> 16] : NULL;
            uint8_t* it = c ? c + (size_t)(ix & 0xFFFF) * 0x18 : NULL;
            if (!it || !*(uint8_t**)it || *(int32_t*)(it + 0x10) != sn || (*(uint32_t*)(it + 8) & 0x30000000))
                continue;
            if (k != i)
                memcpy(a + k * 8, a + i * 8, 8);
            k++;
        }
        if (k != *n)
        {
            *n = k;
        }
    }
    return o_Held(mv);
}

static void (*o_Rootless)(uint8_t*);

static void h_Rootless(uint8_t* a)
{
    if (a && !*(uint8_t**)(a + 0x138) && *(uint8_t**)(a + 0x4F0))
    {
        static int n;
        char b[80] = "?", c[80] = "?";
        if (n++ < 8)
        {
            if (cb_names)
            {
            };
        }
        return;
    }
    o_Rootless(a);
}

static void ng_flush(uint8_t* w)
{
    static uint8_t *lw, *ll;
    static DWORD t0, tl, last, seen;
    static int said;
    ((void (*)(uint8_t*))(g_base + 0x445CEC0))(w);
    uint8_t *a = *(uint8_t**)(w + 0xD0), *b = *(uint8_t**)(w + 0xD8), *l = a ? a : b;
    DWORD now = GetTickCount();
    if (!l)
    {
        ll = NULL;
        lw = NULL;
        return;
    }
    if (w != lw || now - last > 2000)
    {
        lw = w;
        t0 = now;
        ll = NULL;
        seen = 0;
    }
    last = now;
    if (l != ll)
    {
        ll = l;
        tl = now;
        seen++;
    }
    int same = now - tl > 12000, all = now - t0 > 60000;
    if (!same && !all)
        return;
    if (said++ < 12)
    {
        char n[80] = "?";
        uint8_t* o = *(uint8_t**)(l + 0x20);
        uint8_t* p = o ? *(uint8_t**)(o + 0x20) : NULL;
        if (cb_names)
            cb_name(p ? p : o ? o : l, n);
    }
    *(uint8_t**)(w + 0xD0) = NULL;
    *(uint8_t**)(w + 0xD8) = NULL;
    ll = NULL;
    if (all)
        t0 = now;
}

static void ng_flush_patch(void)
{
    static const uint8_t o[5] = {0xE8, 0xF6, 0xF9, 0xFF, 0xFF};
    uint32_t rva = 0x445D4C5;
    if (!verify("LoadingNeverEnds", rva, o, 5))
        return;
    uint8_t* c = cave(16);
    emit_absjmp(c, (uint64_t)(uintptr_t)ng_flush);
    int64_t d = c - (g_base + rva + 5);
    if (d > 0x7FFFFFFF || d < -0x7FFFFFFFLL)
        return;
    uint8_t j[5] = {0xE8};
    int32_t r = (int32_t)d;
    memcpy(j + 1, &r, 4);
    write_code(g_base + rva, j, 5);
}

static void ng_grab_patch(void)
{
    static const uint8_t o[12] = {0x49, 0x8B, 0x01, 0x49, 0x8B, 0xC9, 0xFF, 0x90, 0x50, 0x07, 0x00, 0x00},
                         q[7] = {0x80, 0xBF, 0xF8, 0x00, 0x00, 0x00, 0x03};
    uint32_t rva = 0x1F7CA76;
    if (!verify("GrabbedByNobody", rva, o, 12) || !verify("GrabLetsGo", 0x1F7C89C, q, 7))
        return;
    static const uint8_t h[11] = {0x4D, 0x85, 0xC9, 0x74, 0x14, 0x49, 0x8B, 0x01, 0x49, 0x8B, 0xC9};
    uint8_t* c = cave(48);
    memcpy(c, h, 11);
    emit_absjmp(c + 11, (uint64_t)(uintptr_t)(g_base + rva + 6));
    c[25] = 0x31;
    c[26] = 0xDB;
    emit_absjmp(c + 27, (uint64_t)(uintptr_t)(g_base + 0x1F7C89C));
    int64_t d = c - (g_base + rva + 5);
    if (d > 0x7FFFFFFF || d < -0x7FFFFFFFLL)
        return;
    uint8_t j[6] = {0xE9, 0, 0, 0, 0, 0x90};
    int32_t r = (int32_t)d;
    memcpy(j + 1, &r, 4);
    write_code(g_base + rva, j, 6);
}

static uint32_t* sg_n;

static void stab_guard(const char* name, uint32_t rva, const uint8_t* orig, size_t n)
{
    if (!verify(name, rva, orig, n))
        return;
    if (!sg_n)
    {
        sg_n = (uint32_t*)cave(16);
        *sg_n = 0;
    }
    static const uint8_t h[32] = {0x80, 0xB9, 0x28, 0x19, 0x00, 0x00, 0x00, 0x74, 0x17, 0x48, 0x83, 0xB9, 0x20, 0x19, 0x00, 0x00,
                                  0x00, 0x75, 0x0D, 0xC6, 0x81, 0x28, 0x19, 0x00, 0x00, 0x00, 0xFF, 0x05, 0,    0,    0,    0};
    uint8_t* t = cave(96);
    memcpy(t, h, 32);
    int32_t d = (int32_t)((uint8_t*)sg_n - (t + 32));
    memcpy(t + 28, &d, 4);
    memcpy(t + 32, orig, n);
    emit_absjmp(t + 32 + n, (uint64_t)(g_base + rva + n));
    uint8_t j[32];
    memset(j, 0x90, sizeof j);
    emit_absjmp(j, (uint64_t)(uintptr_t)t);
    write_code(g_base + rva, j, n);
}

static int ng_hands = 1;
static void (*o_Packed)(uint8_t*, uint8_t*, uint8_t*, uint8_t*);

static void h_Packed(uint8_t* mv, uint8_t* now, uint8_t* wait, uint8_t* old)
{
    static DWORD t;
    static int on;
    if (ng_hands && g_client && !g_solo && now)
    {
        int hold = mv[0x179] == 6 || (now[0x2C0 + 0x7C + 0x5D] & 1) || (now[0x2C0 + 0x17C + 0x5D] & 1);
        DWORD n = GetTickCount();
        if (hold)
        {
            on = 1;
            t = n;
        }
        else if (on && n - t > 1500)
            on = 0;
        if (on)
            ((void (*)(uint8_t*, uint8_t*, uint8_t*))(g_base + 0x13ED8C0))(mv, now, old);
    }
    o_Packed(mv, now, wait, old);
}

static void ng_climb(void)
{
    static const uint8_t a[15] = {0x40, 0x53, 0x56, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0xE0, 0x00, 0x00, 0x00},
                         b[14] = {0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x48, 0x8D, 0xA8, 0x48, 0xFA};
    if (!verify("ClimbMove", 0x13ED8C0, b, 14))
        return;
    hook_fn("MoveWithHands", 0x3E449B0, a, 15, (void*)h_Packed, (void**)&o_Packed);
}

static void ng_hooks(void)
{
    ng_climb();
    static const uint8_t s1[15] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x56, 0x48, 0x8D, 0xAC, 0x24, 0x50, 0xEF, 0xFF, 0xFF},
                         s2[16] = {0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x56, 0x57, 0x41, 0x57, 0x49, 0x8D, 0xAB, 0x18, 0xFF, 0xFF, 0xFF},
                         s3[18] = {0x4C, 0x8B, 0xDC, 0x55, 0x57, 0x41, 0x56, 0x49, 0x8D,
                                   0x6B, 0xA8, 0x48, 0x81, 0xEC, 0x40, 0x01, 0x00, 0x00};
    stab_guard("StabWithoutBlade", 0x2131760, s1, 15);
    stab_guard("EndStabWithoutBlade", 0x2128970, s2, 16);
    stab_guard("StabCurveWithoutBlade", 0x2123700, s3, 18);
    ng_flush_patch();
    ng_grab_patch();
    static const uint8_t rl[15] = {0x40, 0x55, 0x57, 0x48, 0x8D, 0x6C, 0x24, 0x88, 0x48, 0x81, 0xEC, 0x78, 0x01, 0x00, 0x00};
    hook_fn("ItemWithoutRoot", 0x142A740, rl, 15, (void*)h_Rootless, (void**)&o_Rootless);
    static const uint8_t sg[16] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x50, 0x10, 0x56, 0x48, 0x83, 0xEC, 0x70, 0x48, 0x89, 0x58, 0x18};
    hook_fn("SeenThingGone", 0x48E9B90, sg, 16, (void*)h_SrcGone, (void**)&o_SrcGone);
    static const uint8_t hd[16] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x99, 0x50, 0x01, 0x00, 0x00, 0x48, 0x85, 0xDB};
    hook_fn("HeldByNobody", 0x1FDBCE0, hd, 16, (void*)h_Held, (void**)&o_Held);
    static const uint8_t w[20] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10,
                                  0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20};
    hook_fn("ReachWithoutHands", 0x14A6D70, w, 20, (void*)h_Reach, (void**)&o_Reach);
    static const uint8_t a[17] = {0x48, 0x85, 0xD2, 0x0F, 0x84, 0xE0, 0x02, 0x00, 0x00, 0x56, 0x57, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x70};
    static const uint8_t b[20] = {0x48, 0x85, 0xD2, 0x0F, 0x84, 0xC4, 0x00, 0x00, 0x00, 0x48,
                                  0x89, 0x7C, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20};
    static const uint8_t m[15] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x20};
    static const uint8_t r[14] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x4C, 0x8B, 0x42, 0x20};
    static const uint8_t u[17] = {0x40, 0x53, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x41, 0xB8, 0x01, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xD1};
    null_guard("HuntingWithoutDirector", 0x1EFC540, a, 17, 9);
    null_guard("MenaceWithoutDirector", 0x1EFC470, b, 20, 9);
    hook_fn("MenaceOnPlayers", 0x218FA20, m, 15, (void*)h_RegMenace, (void**)&o_RegMenace);
    hook_fn("ResetHuntOnPlayers", 0x218F760, r, 14, (void*)h_ResetHunt, (void**)&o_ResetHunt);
    hook_fn("UnregHuntOnPlayers", 0x1F359C0, u, 17, (void*)h_UnregHunt, (void**)&o_UnregHunt);
}

static int ng_ai(const char* a)
{
    static const char* const k[] = {"MaintainPopulation",          "Maintain Population",  "PlayerAreaChanged",  "Ambusher Move Assignment",
                                    "HandleFailedMoveAssignments", "CheckRespawnAmbusher", "IntroTowerAmbusher", "FillPool"};
    for (int i = 0; i < 8; i++)
        if (strstr(a, k[i]))
            return 1;
    return 0;
}

static void ng_begin(uint8_t* o, uint8_t* f)
{
    static uint32_t id;
    if (!g_client || !cb_names)
        return;
    if (!id)
    {
        uint64_t n = gu_name("ReceiveBeginPlay");
        id = (uint32_t)n;
        if (!id)
            return;
    }
    if (*(uint32_t*)(f + 0x18) != id || !cb_is(o, "LevelScriptActor"))
        return;
    char a[80];
    uint8_t* c = *(uint8_t**)(o + 0x10);
    for (uint8_t* p = *(uint8_t**)(c + 0x48); !CB_BAD(p); p = *(uint8_t**)(p + 0x28))
    {
        if (!ng_ai(cb_name(p, a)))
            continue;
        uint8_t* s = *(uint8_t**)(p + 0x60);
        int n = *(int32_t*)(p + 0x68);
        if (!s || n < 8 || n > 200000 || (s[0] == 0x04 && s[1] == 0x0B))
            continue;
        s[0] = 0x04;
        s[1] = 0x0B;
        s[2] = 0x53;
    }
}
