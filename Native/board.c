// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static struct
{
    uint8_t *world, *flask, *map, *skiff, *sk[6], *maps[6], *lab[6];
    int nsk;
    DWORD find;
    int fs, ms, nm;
    float sz;
} bd;

static struct
{
    uint8_t *own, *comp, *wid;
    int on, say;
    DWORD t, made;
} bs[5];

static float bs_d = 1;
static int bd_drink, bd_block;
static float bd_home[3];
static int bd_homed;

static int bd_box(uint8_t* o, float* c, float* e)
{
    uint8_t* f = o ? de_method(o, "GetActorBounds") : NULL;
    if (!f)
        return 0;
    uint8_t p[128] = {0};
    int a = ob_parm(f, "bOnlyCollidingComponents"), b = ob_parm(f, "Origin"), d = ob_parm(f, "BoxExtent");
    if (b < 0 || d < 0)
        return 0;
    if (a >= 0)
        p[a] = 1;
    o_PE(o, f, p);
    memcpy(c, p + b, 12);
    memcpy(e, p + d, 12);
    return e[0] > 1 && e[1] > 1;
}

static void bd_sip(void)
{
    uint8_t* f = bd.flask ? de_method(bd.flask, "StartConsume") : NULL;
    uint8_t* me = gu_pawn();
    if (!f || !me)
        return;
    uint8_t z[64] = {0};
    memcpy(z, &me, 8);
    bd_drink = 1;
    bd_block = 0;
    o_PE(bd.flask, f, z);
}

static int bd_on(uint8_t* skiff, uint8_t* pawn)
{
    uint8_t* m = de_member(skiff, "MeshComponent");
    float* p = wa_loc(pawn);
    if (!m || !obj_alive(m) || !p)
        return -1;
    uint8_t* f = de_method(m, "GetLocalBounds");
    if (!f)
        return -1;
    uint8_t q[64] = {0};
    o_PE(m, f, q);
    int a = ob_parm(f, "Min"), b = ob_parm(f, "Max");
    if (a < 0 || b < 0)
        return -1;
    float mn[3], mx[3];
    memcpy(mn, q + a, 12);
    memcpy(mx, q + b, 12);
    if (mx[0] - mn[0] < 50)
        return -1;
    static uint8_t *km, *fi;
    if (!km)
    {
        km = de_object("Default__KismetMathLibrary");
        fi = km ? de_method(km, "InverseTransformLocation") : NULL;
    }
    uint8_t* ft = de_method(m, "K2_GetComponentToWorld");
    if (!fi || !ft)
        return -1;
    _Alignas(16) uint8_t tf[64] = {0}, k2[128] = {0};
    o_PE(m, ft, tf);
    memcpy(k2 + ob_parm(fi, "T"), tf + ob_at(ft, "ReturnValue"), 48);
    memcpy(k2 + ob_parm(fi, "Location"), p, 12);
    o_PE(km, fi, k2);
    float o[3];
    memcpy(o, k2 + ob_parm(fi, "ReturnValue"), 12);
    static DWORD lt;
    if (g_wa_watch && GetTickCount() - lt > 1500)
    {
        lt = GetTickCount();
    }
    return o[0] > mn[0] - 40 && o[0] < mx[0] + 40 && o[1] > mn[1] - 40 && o[1] < mx[1] + 40 && o[2] > mn[2] - 60 && o[2] < mx[2] + 250;
}

static void bd_find(void)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint8_t* w = actor_world(me);
    DWORD now = GetTickCount();
    if (bd.world != w)
    {
        bd_homed = 0;
        memset(&bd, 0, sizeof bd);
        bd.world = w;
        bd.fs = bd.ms = -1;
    }
    int bad = !bd.map || !obj_alive(bd.map) || !bd.skiff || !obj_alive(bd.skiff) || !bd.flask || !obj_alive(bd.flask);
    if (!bad || (bd.find && now - bd.find < 6000))
        return;
    bd.find = now;
    uint8_t* v[3] = {0};
    int nm = 0, ns = 0;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4);
    char a[80];
    for (int i = cx_at(CX("BP_Sleep_Flask_C|BP_Map_UI_C|BP_Skiff_C", 0), 0); i < nn;
         i = cx_at(CX("BP_Sleep_Flask_C|BP_Map_UI_C|BP_Skiff_C", 0), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o))
            continue;
        cb_name(*(uint8_t**)(o + 0x10), a);
        int k = !strcmp(a, "BP_Sleep_Flask_C") ? 0 : !strcmp(a, "BP_Map_UI_C") ? 1 : !strcmp(a, "BP_Skiff_C") ? 2 : -1;
        if (k < 0 || actor_world(o) != w)
            continue;
        v[k] = o;
        if (k == 2 && ns < 6)
            bd.sk[ns++] = o;
        if (k == 1 && nm < 6)
        {
            if (bd.maps[nm] != o)
            {
                bd.maps[nm] = o;
                bd.lab[nm] = NULL;
                bd.ms = -1;
            }
            nm++;
        }
    }
    if (ns != bd.nsk)
    {
        bd.nsk = ns;
    }
    if (nm != bd.nm)
    {
        bd.nm = nm;
        bd.ms = -1;
    }
    if (v[0] != bd.flask || v[1] != bd.map || v[2] != bd.skiff)
    {
        bd.flask = v[0];
        bd.map = v[1];
        bd.skiff = v[2];
        bd.fs = bd.ms = -1;
        float c[3] = {0}, e[3] = {0};
        bd_box(v[2], c, e);
    }
}

static int bd_all(int boat)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return 0;
    bd_find();
    uint8_t* o = boat ? bd.skiff : bd.flask;
    if (!o || !obj_alive(o))
        return tg_all();
    float c[3] = {0}, e[3] = {0};
    if (!boat)
    {
        if (!bd_homed)
            return tg_all();
        memcpy(c, bd_home, 12);
        e[0] = e[1] = 700;
        e[2] = 0;
    }
    uint8_t* l[8];
    int k = cb_players(me, l);
    for (int i = 0; i < k; i++)
    {
        float* p = wa_loc(l[i]);
        if (!p || tg_dead(l[i]))
            return 0;
        if (boat)
        {
            int n = bd_on(o, l[i]);
            if (n < 0)
                return tg_all();
            for (int j = 0; j < bd.nsk && n < 1; j++)
                if (bd.sk[j] != o && obj_alive(bd.sk[j]) && bd_on(bd.sk[j], l[i]) == 1)
                    n = 1;
            if (!n)
                return 0;
            continue;
        }
        float m = 0;
        if (fabsf(p[0] - c[0]) > e[0] + m || fabsf(p[1] - c[1]) > e[1] + m || fabsf(p[2] - c[2]) > e[2] + 250.f)
            return 0;
    }
    return k > 0;
}

static int bs_make(int k, uint8_t* own)
{
    memset(&bs[k], 0, sizeof bs[k]);
    bs[k].own = own;
    bs[k].say = -1;
    bs[k].made = GetTickCount();
    static uint8_t *wc, *lib;
    if (!wc)
        wc = de_object("WidgetComponent");
    if (!lib)
        lib = de_object("Default__WidgetBlueprintLibrary");
    uint8_t* cls = de_load("/Game/UI/Widgets/WBP_TutorialHelper.WBP_TutorialHelper_C");
    uint8_t* pc = gu_pc();
    uint8_t* fn = ob_fn(own, "AddComponentByClass");
    uint8_t* cr = lib ? ob_fn(lib, "Create") : NULL;
    if (!wc || !cls || !pc || !fn || !cr)
    {
        return 0;
    }
    __attribute__((aligned(16))) uint8_t p[256] = {0};
    ObT id = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
    memcpy(p + ob_at(fn, "Class"), &wc, 8);
    p[ob_at(fn, "bManualAttachment")] = 1;
    memcpy(p + ob_at(fn, "RelativeTransform"), &id, 48);
    o_PE(own, fn, p);
    uint8_t* c = *(uint8_t**)(p + ob_at(fn, "ReturnValue"));
    if (!c || !obj_alive(c))
        return 0;
    uint8_t q[64] = {0};
    de_call(c, "SetCollisionEnabled", q);
    int bm = cb_prop(c, "BlendMode");
    if (bm)
        c[bm] = 2;
    float dsz[2] = {620, 260};
    memcpy(q, dsz, 8);
    de_call(c, "SetDrawSize", q);
    ob_flag(c, "SetCastShadow", 0);
    ob_flag(c, "SetTwoSided", 1);
    ob_flag(c, "SetVisibility", 0);
    memset(p, 0, 256);
    memcpy(p + ob_at(cr, "WorldContextObject"), &own, 8);
    memcpy(p + ob_at(cr, "WidgetType"), &cls, 8);
    memcpy(p + ob_at(cr, "OwningPlayer"), &pc, 8);
    o_PE(lib, cr, p);
    uint8_t* w = *(uint8_t**)(p + ob_at(cr, "ReturnValue"));
    if (!w)
        return 0;
    memset(q, 0, 64);
    memcpy(q, &w, 8);
    de_call(c, "SetWidget", q);
    bs[k].comp = c;
    bs[k].wid = w;
    return 1;
}

static void bs_run(int k, uint8_t* own, const float* at, const char* text, int say, int want)
{
    DWORD now = GetTickCount();
    if (!own || !obj_alive(own))
    {
        bs[k].own = NULL;
        return;
    }
    if (bs[k].own != own || (bs[k].comp && !obj_alive(bs[k].comp)))
    {
        if (!want)
            return;
        bs_make(k, own);
    }
    if (!bs[k].comp || !bs[k].wid || !obj_alive(bs[k].wid))
        return;
    uint8_t* c = bs[k].comp;
    uint8_t* w = bs[k].wid;
    uint8_t* sh = de_member(w, "Border_Shrunk");
    if (sh && obj_alive(sh))
    {
        uint8_t v[16] = {1};
        de_call(sh, "SetVisibility", v);
    }
    if (now - bs[k].made < 700)
        return;
    if (want && (!bs[k].on || bs[k].say != say))
    {
        uint8_t z[64] = {0};
        uint8_t* tx = de_member(w, "Text_HelperText");
        if (tx && obj_alive(tx) && gu_text(text, z))
            de_call(tx, "SetText", z);
        bs[k].say = say;
        ob_flag(c, "SetVisibility", 1);
        if (!bs[k].on)
        {
            uint8_t e[16] = {0};
            de_call(w, "Expand", e);
        }
        bs[k].on = 1;
        bs[k].t = now;
    }
    else if (!want && bs[k].on)
    {
        uint8_t e[16] = {0};
        de_call(w, "Shrink", e);
        bs[k].on = 0;
        bs[k].t = now;
    }
    if (!bs[k].on && now - bs[k].t > 2500)
    {
        if (wa_bit(c, "bVisible") == 1)
            ob_flag(c, "SetVisibility", 0);
        return;
    }
    uint8_t* pc = gu_pc();
    uint8_t* cm = pc ? de_member(pc, "PlayerCameraManager") : NULL;
    if (!cm || !obj_alive(cm))
        return;
    float cam[16] = {0};
    de_call(cm, "GetCameraLocation", cam);
    float d[3] = {cam[0] - at[0], cam[1] - at[1], cam[2] - at[2]};
    float h = sqrtf(d[0] * d[0] + d[1] * d[1]);
    float rt[3] = {atan2f(d[2], h) * 57.29578f, atan2f(d[1], d[0]) * 57.29578f, 0};
    uint8_t* mv = ob_fn(c, "K2_SetWorldLocationAndRotation");
    if (!mv)
        return;
    uint8_t p[256] = {0};
    memcpy(p + ob_at(mv, "NewLocation"), at, 12);
    memcpy(p + ob_at(mv, "NewRotation"), rt, 12);
    p[ob_at(mv, "bTeleport")] = 1;
    o_PE(c, mv, p);
    float q0 = k == 2 ? .066f * bs_d : k > 2 ? .066f : .1f;
    float sc[4] = {q0, q0, q0, 0};
    de_call(c, "SetWorldScale3D", sc);
}

static float bd_far(const float* c)
{
    float* p = wa_loc(gu_pawn());
    if (!p)
        return 1e9f;
    float z = fabsf(p[2] - c[2]);
    return z > 350 ? 1e9f : sqrtf((p[0] - c[0]) * (p[0] - c[0]) + (p[1] - c[1]) * (p[1] - c[1]));
}

static void bd_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 60)
        return;
    t = now;
    if (!cb_names || (!g_hosting && !g_client) || g_solo || !gu_pawn())
        return;
    uint8_t* l[8];
    int k = cb_players(gu_pawn(), l);
    bd_find();
    static uint8_t* hf;
    static int bed, boat, dis;
    static DWORD ct;
    if (bd.flask && bd.flask != hf)
    {
        hf = bd.flask;
        float* z = wa_loc(hf);
        if (z && !bd_homed)
        {
            memcpy(bd_home, z, 12);
            bd_homed = 1;
        }
        bd_drink = bd_block = 0;
    }
    if (now - ct > 240)
    {
        ct = now;
        bed = k < 2 || bd_all(0);
        boat = k < 2 || bd_all(1);
        if (!dis && bd.flask)
            dis = cb_prop(bd.flask, "Disabled");
    }
    if (bd.flask && obj_alive(bd.flask))
    {
        if (g_hosting && bd_drink && !bed)
        {
            uint8_t* f = de_method(bd.flask, "CancelConsume");
            uint8_t z[64] = {0};
            if (f)
                o_PE(bd.flask, f, z);
            bd_drink = 0;
            bd_block = 1;
        }
        if (g_hosting && g_is_flat && !bd_drink && bed && k > 1)
        {
            static int was;
            uint8_t* h = cb_held_by(bd.flask);
            DWORD pid = 0;
            GetWindowThreadProcessId(GetForegroundWindow(), &pid);
            int dn = pid == GetCurrentProcessId() && ((GetAsyncKeyState('E') & 0x8000) || (GetAsyncKeyState(VK_LBUTTON) & 0x8000));
            if (h && obj_alive(h) && dn && !was)
                bd_sip();
            was = dn;
        }
        float at[3] = {bd_home[0], bd_home[1], bd_home[2] + 45};
        int near2me = bd_far(bd_home) < 700 && !(dis && (bd.flask[dis] & 1));
        int st = !near2me || k < 2 ? 0 : !bed ? 1 : g_client ? 2 : 0;
        bs_run(0, bd.flask, at, st == 2 ? "The host must sleep until morning." : "All players must be near the bed to sleep.",
               st ? st : bs[0].say, st != 0);
    }
    for (int j = 0; j < bd.nsk; j++)
        if (bd.sk[j] != bd.skiff && obj_alive(bd.sk[j]) && obj_alive(bd.skiff))
        {
            float *za = wa_loc(bd.sk[j]), *zb = wa_loc(bd.skiff);
            if (za && zb && bd_far(za) + 100 < bd_far(zb))
                bd.skiff = bd.sk[j];
        }
    if (bd.skiff && obj_alive(bd.skiff))
    {
        float* z = wa_loc(bd.skiff);
        if (z)
        {
            float at[3] = {z[0], z[1], z[2] + 215};
            bs_run(1, bd.skiff, at, "All players must be on the skiff to travel.", 1, k > 1 && !boat && bd_far(z) < 600);
        }
    }
}

static int bd_flask(uint8_t* o, uint8_t* f, const char* a, void* parms)
{
    if (!g_hosting)
        return 0;
    int all = !strcmp(a, "ReceiveTick") ? 1 : 0;
    if (all)
        return 0;
    if (!strcmp(a, "NonVRGripPress"))
    {
        if (bd_all(0))
        {
            bd_drink = 1;
            bd_block = 0;
            return 0;
        }
        uint8_t* me = gu_pawn();
        uint8_t* hf = me ? de_method(me, "GetPlayerHand") : NULL;
        uint8_t* g = de_method(o, "OnGripPress");
        if (!hf || !g)
            return 1;
        uint8_t c[64] = {0}, z[256] = {0};
        c[0] = 1;
        o_PE(me, hf, c);
        uint8_t* hd = *(uint8_t**)(c + *(uint16_t*)(hf + 0xB8));
        uint8_t* ms = de_member(o, "BP_Mesh");
        memcpy(z, &hd, 8);
        memcpy(z + 8, &ms, 8);
        o_PE(o, g, z);
        return 1;
    }
    if (!strcmp(a, "StartConsume"))
    {
        if (bd_all(0))
        {
            bd_drink = 1;
            bd_block = 0;
            return 0;
        }
        bd_block = 1;
        return 1;
    }
    if (!strcmp(a, "CancelConsume"))
    {
        bd_drink = 0;
        return 0;
    }
    if (!strcmp(a, "FinishConsume"))
    {
        if (bd_block || !bd_all(0))
        {
            bd_drink = 0;
            return 1;
        }
        bd_drink = 0;
        return 0;
    }
    return 0;
}

static int bd_turn;
