// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int po_tag(uint8_t* a, const char* want)
{
    int o = cb_prop(a, "Tags");
    if (!o)
        return 0;
    uint8_t* d = *(uint8_t**)(a + o);
    int n = *(int32_t*)(a + o + 8);
    char s[80];
    for (int i = 0; d && i < n && i < 16; i++)
        if (!strcmp(cb_name(d + i * 8 - 0x18, s), want))
            return 1;
    return 0;
}

static uint8_t* po_arm_a[4];
static int po_arm_n;

static void po_arms(const char* id)
{

    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    for (int i = cx_at(CX("SkeletalMeshComponent", 1), 0); i < nn; i = cx_at(CX("SkeletalMeshComponent", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* c = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!c || !obj_live(c) || !cb_is(c, "SkeletalMeshComponent"))
            continue;
        uint8_t* a = *(uint8_t**)(c + 0x20);
        if (!a || !obj_live(a) || !cb_is(a, "Actor") || !po_tag(a, "TWDMPPuppet"))
            continue;
        if (!arm_for(de_member(c, "SkeletalMesh")))
            continue;
        int m = cb_prop(c, "MasterPoseComponent");
        (void)m;
        int had = 0;
        for (int k = 0; k < 4; k++)
            had |= po_arm_a[k] && obj_alive(po_arm_a[k]) && *(uint8_t**)(po_arm_a[k] + 0x20) == a;
        if (had)
            continue;
        uint8_t* w[ARM_N];
        if (arm_set(a, c, w))
        {
            for (int k = 0; k < ARM_N; k++)
                if (w[k])
                {
                    po_arm_a[po_arm_n++ & 3] = w[k];
                    break;
                }
            int g = 0;
            for (int j = cx_at(CX("SceneCaptureComponent2D", 1), 0); j < nn; j = cx_at(CX("SceneCaptureComponent2D", 1), j + 1))
            {
                uint8_t* q2 = ch[j >> 16];
                uint8_t* s2 = q2 ? *(uint8_t**)(q2 + (size_t)(j & 0xFFFF) * 0x18) : NULL;
                if (!s2 || !obj_live(s2) || !cb_is(s2, "SceneCaptureComponent2D"))
                    continue;
                g++;
                for (int k = 0; k < ARM_N; k++)
                    if (w[k])
                    {
                        uint8_t z[16] = {0};
                        memcpy(z, &w[k], 8);
                        de_call(s2, "ShowOnlyComponent", z);
                    }
            };
        }
        return;
    }
}

static void tn_add(uint8_t* c);

static void po_sharp(void)
{
    static DWORD t;
    if (!cb_names || GetTickCount() - t < 1500)
        return;
    t = GetTickCount();
    if (g_shot_i < 0)
    {
        uint8_t* p = gu_pawn();
        uint8_t* w = p ? actor_world(p) : NULL;
        char n[80] = "";
        if (w)
            cb_name(w, n);
        if (w && !strstr(n, "FrontEnd"))
            return;
    }
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), k = 0;
    static int said;
    for (int i = cx_at(CX("MeshComponent", 1), 0); i < nn; i = cx_at(CX("MeshComponent", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* c = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!c || !obj_live(c) || !cb_is(c, "MeshComponent"))
            continue;
        uint8_t* a = *(uint8_t**)(c + 0x20);
        if (!a || !obj_live(a) || !cb_is(a, "Actor") || (!po_tag(a, "TWDMPPuppet") && g_shot_i < 0))
            continue;
        if (cb_is(c, "SkeletalMeshComponent") && po_tag(a, "TWDMPPuppet"))
            tn_add(c);
        uint8_t* f = de_method(c, "PrestreamTextures");
        if (!f)
            continue;
        uint8_t p[64] = {0};
        *(float*)p = 6;
        int b = ob_parm(f, "bPrioritizeCharacterTextures");
        if (b > 0)
            p[b] = 1;
        o_PE(c, f, p);
        k++;
    }
    if (k != said)
    {
        said = k;
    }
}

static void po_tick(void)
{
    po_sharp();
    static DWORD lt;
    DWORD ln = GetTickCount();
    if (cb_names && ln - lt > 600 && !strcmp(g_me.npc, "desiree"))
    {
        lt = ln;
        po_arms("live");
    }
}
