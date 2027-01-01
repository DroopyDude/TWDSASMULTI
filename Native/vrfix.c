// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int kb_mode, kb_was, kb_pass;
static uint8_t *kb_w, *kb_f;
static void np_tick(void);
static int kb_hit;
static void tn_name(const uint8_t* fn, char* out, int max);

static int kb_vr(void)
{
    return !g_is_flat;
}

static int kb_index(uint8_t* pg)
{
    uint8_t p[32] = {0};
    return pg && de_call(pg, "GetActiveWidgetIndex", p) ? *(int32_t*)p : -1;
}

static uint8_t* kb_front(void)
{
    int i = 0, best = -1;
    uint8_t *o, *w = NULL;
    char a[80];
    while ((o = gx_next(&i, CX("WBP_MPFront_C", 0))))
    {
        if (!strncmp(cb_name(o, a), "Default__", 9))
            continue;
        uint8_t* pg = de_member(o, "Pages");
        if (!pg || !obj_alive(pg))
            continue;
        int ix = kb_index(pg);
        uint8_t q[32] = {0};
        de_call(o, "GetParent", q);
        uint8_t *up = *(uint8_t**)q, q2[32] = {0};
        int sh = up && obj_alive(up) && de_call(up, "GetActiveWidget", q2) && *(uint8_t**)q2 == o, wd = 0;
        {
            uint8_t q3[32] = {0};
            wd = de_call(o, "GetOwningPlayer", q3) && *(uint8_t**)q3 && *(uint8_t**)q3 == gu_pc();
        }
        int s = sh * 8 + (ix > 0) * 4 + (up != NULL) * 2 + wd * 16;
        if (s >= best)
        {
            best = s;
            w = o;
        }
    }
    return w;
}

static void kb_label(uint8_t* f, const char* n, const char* s)
{
    hm_btn(f, n, s);
}

static int kb_ask(uint8_t* w, const char* fn)
{
    uint8_t p[32] = {0};
    return w && de_call(w, fn, p) && p[0];
}

static void kb_close(void)
{
    uint8_t* w = kb_w;
    uint8_t* f = kb_f;
    int back = kb_was;
    kb_mode = 0;
    kb_w = NULL;
    kb_f = NULL;
    kb_hit = 0;
    uint8_t* pg = f && obj_alive(f) ? de_member(f, "Pages") : NULL;
    if (pg)
    {
        uint8_t p[32] = {0};
        *(int32_t*)p = back;
        de_call(pg, "SetActiveWidgetIndex", p);
    }
    if (w && obj_alive(w))
    {
        uint8_t p[32] = {0};
        de_call(w, "RemoveFromParent", p);
    }
}

static void kb_tie(uint8_t* w, uint8_t* f)
{
    uint8_t* q = de_member(f, "BtnSaveName");
    uint8_t* b = q ? de_member(q, "Button_MainButton") : NULL;
    int from = b ? cb_prop(b, "OnClicked") : 0, to = cb_prop(w, "SubmitPressed");
    if (!from || !to)
    {
        return;
    }
    uint8_t* d = *(uint8_t**)(b + from);
    int n = *(int32_t*)(b + from + 8);
    uint8_t* e = w + to;
    if (!d || n < 2 || *(int32_t*)(e + 8))
    {
        return;
    }
    uint8_t* m = ck_malloc(16);
    if (!m)
        return;
    memcpy(m, d + (n - 1) * 16, 16);
    *(uint8_t**)e = m;
    *(int32_t*)(e + 8) = 1;
    *(int32_t*)(e + 12) = 1;
}

static void kb_open(int mode)
{
    static const char* const head[4] = {"", "Type your name, then press the button on the right. Leave it empty to go back.",
                                        "Type the server code, then press the button on the right. Leave it empty to go back.",
                                        "Type your 6-digit code, then press the button on the right. Leave it empty to go back."};
    uint8_t* f = kb_front();
    uint8_t* pg = f ? de_member(f, "Pages") : NULL;
    uint8_t* pc = gu_pc();
    if (!pg || !pc || kb_mode)
        return;
    uint8_t* c = de_load("/Game/UI/Widgets/WBP_VirtualKeyboard.WBP_VirtualKeyboard_C");
    uint8_t* k = de_object("Default__WidgetBlueprintLibrary");
    uint8_t* m = k ? de_method(k, "Create") : NULL;
    if (!c || !m)
    {
        return;
    }
    uint8_t p[256] = {0};
    *(uint8_t**)(p + ob_at(m, "WorldContextObject")) = pc;
    *(uint8_t**)(p + ob_at(m, "WidgetType")) = c;
    *(uint8_t**)(p + ob_at(m, "OwningPlayer")) = pc;
    o_PE(k, m, p);
    uint8_t* w = *(uint8_t**)(p + *(uint16_t*)(m + 0xB8));
    if (!w)
    {
        return;
    }
    int o = cb_prop(w, "MaxLength");
    if (o)
        *(int32_t*)(w + o) = mode == 1 ? 16 : 6;
    uint8_t* a = de_method(pg, "AddChild");
    if (!a)
        return;
    uint8_t q[128] = {0};
    *(uint8_t**)q = w;
    o_PE(pg, a, q);
    uint8_t* sl = *(uint8_t**)(q + *(uint16_t*)(a + 0xB8));
    if (sl)
    {
        uint8_t v[16] = {0};
        v[0] = 2;
        de_call(sl, "SetHorizontalAlignment", v);
        de_call(sl, "SetVerticalAlignment", v);
    }
    int was = kb_index(pg);
    uint8_t s[32] = {0};
    *(uint8_t**)s = w;
    de_call(pg, "SetActiveWidget", s);
    hm_text(de_member(w, "TXT_Header"), head[mode]);
    uint8_t z[32] = {0};
    de_call(w, "Clear", z);
    {
        uint8_t* e = de_member(w, "WBP_ButtonPrimary_Submit");
        uint8_t* x = e && obj_alive(e) ? de_member(e, "Button") : NULL;
        float big = 100;
        uint8_t v[16] = {0};
        memcpy(v, &big, 4);
        int h = e ? cb_prop(e, "ButtonMinHeight") : 0, d = e ? cb_prop(e, "ButtonMinWidth") : 0;
        if (h)
            *(float*)(e + h) = big;
        if (d)
            *(float*)(e + d) = big;
        if (x && obj_alive(x))
        {
            de_call(x, "SetMinDesiredHeight", v);
            de_call(x, "SetMinDesiredWidth", v);
        }
    }
    kb_w = w;
    kb_f = f;
    kb_was = mode == 2 ? 3 : mode == 1 ? 5 : was;
    kb_mode = mode;
    kb_hit = 0;
    kb_tie(w, f);
}

static int kb_want(int mode)
{
    if (!kb_vr() || kb_pass)
        return 0;
    if (kb_mode)
        kb_hit = 1;
    else
        kb_open(mode);
    return kb_mode != 0;
}

static void kb_done(void)
{
    uint8_t* w = kb_w;
    uint8_t* f = kb_f;
    int mode = kb_mode;
    wchar_t t[32] = {0};
    int o = cb_prop(w, "TextBuffer");
    wchar_t* d = o ? *(wchar_t**)(w + o) : NULL;
    int n = o ? *(int32_t*)(w + o + 8) : 0;
    for (int i = 0, j = 0; d && i < n - 1 && j < 31; i++)
        if (d[i] > 32 && d[i] < 127)
            t[j++] = d[i];
    kb_close();
    if (!t[0])
        return;
    for (int i = 0; t[i]; i++)
        t[i] = (wchar_t)(mode == 1 && i ? towlower(t[i]) : towupper(t[i]));
    char a[40];
    snprintf(a, sizeof a, "%ls", t);
    uint8_t* b = de_member(f, mode == 1 ? "NameBox" : mode == 2 ? "CodeBox" : "ImpCodeBox");
    if (b)
        hm_text(b, a);
    if (mode == 1)
        me_set_name(t);
    else if (mode == 2)
        join_start(t);
    else
    {
        uint8_t z[64] = {0};
        kb_pass = 1;
        de_call(f, "OnImpGo", z);
        kb_pass = 0;
    }
}

static void kb_tick(void)
{
    static DWORD t;
    static int last = -1, held;
    DWORD now = GetTickCount();
    if (kb_mode)
    {
        uint8_t* pg = kb_f && obj_alive(kb_f) ? de_member(kb_f, "Pages") : NULL;
        if (!pg || !obj_alive(kb_w))
        {
            kb_mode = 0;
            kb_w = kb_f = NULL;
            return;
        }
        if (kb_hit)
        {
            kb_hit = 0;
            kb_done();
        }
        return;
    }
    if (now - t < 150 || !cb_names)
        return;
    t = now;
    if (!kb_vr() || !g_mp_open || g_hosting || g_client || g_solo)
    {
        last = -1;
        return;
    }
    static uint8_t* f;
    static DWORD ft;
    if (!f || !obj_alive(f) || now - ft > 1000)
    {
        ft = now;
        uint8_t* g = kb_front();
        if (g != f)
            last = -1;
        f = g;
        if (!f)
            return;
    }
    uint8_t* pg = de_member(f, "Pages");
    if (!pg || !obj_alive(pg))
        return;
    int ix = kb_index(pg);
    int mode = ix == 5 ? 1 : ix == 3 ? 2 : ix == 9 ? 3 : 0;
    int came = ix != last;
    last = ix;
    if (!mode)
    {
        held = 0;
        return;
    }
    static DWORD lt;
    if (came || now - lt > 600)
    {
        lt = now;
        kb_label(f, mode == 1 ? "BtnSaveName" : mode == 2 ? "BtnDoJoin" : "BtnImpGo", mode == 1 ? "Change Name" : "Enter Code");
    }
    if (came)
    {
        held = 1;
        return;
    }
    uint8_t* b = de_member(f, mode == 1 ? "NameBox" : mode == 2 ? "CodeBox" : "ImpCodeBox");
    int on = b && obj_alive(b) && (kb_ask(b, "HasFocusedDescendants") || kb_ask(b, "HasKeyboardFocus"));
    if (on && !held)
        kb_open(mode);
    held = on;
}

static struct
{
    uint8_t* d;
    uint8_t* a;
    uint8_t* b;
    uint8_t p[24];
} g_so;

static void so_put(const wchar_t* shortc, const wchar_t* skin, int none, int first)
{
    char n[120];
    snprintf(n, sizeof n, "Default__%ls", shortc);
    uint8_t* d = de_object(n);
    if (!d)
        return;
    int a = cb_prop(d, "OverrideSkin"), b = cb_prop(d, "NonVROverrideSkin"), p = cb_prop(d, "PlatformOverrideSkin");
    if (!a || !b || !p)
        return;
    if (none)
    {
        if (first || g_so.d != d)
            return;
        *(uint8_t**)(d + a) = g_so.a;
        *(uint8_t**)(d + b) = g_so.b;
        memcpy(d + p, g_so.p, 24);
        g_so.d = NULL;
        return;
    }
    if (first)
    {
        if (g_so.d != d)
        {
            g_so.d = d;
            g_so.a = *(uint8_t**)(d + a);
            g_so.b = *(uint8_t**)(d + b);
            memcpy(g_so.p, d + p, 24);
        }
        return;
    }
    char s[300];
    snprintf(s, sizeof s, "%ls", skin);
    uint8_t* c = de_load(s);
    if (c)
    {
        *(uint8_t**)(d + a) = c;
        *(uint8_t**)(d + b) = c;
        memset(d + p, 0, 24);
        uint64_t nm = gu_name(s);
        memcpy(d + p, &nm, 8);
    }
}

static const float tn_mul[5][3] = {{1, 1, 1}, {.82f, .76f, .70f}, {.62f, .53f, .46f}, {.46f, .37f, .31f}, {.32f, .245f, .205f}};

static struct
{
    uint8_t *c, *m;
    int i, tone, skip;
    float v[4][4];
} tn_t[256];

static int tn_n;

static uint8_t* tn_mat(uint8_t* c, int i)
{
    uint8_t p[32] = {0};
    uint8_t* f = de_method(c, "GetMaterial");
    if (!f)
        return NULL;
    *(int32_t*)p = i;
    o_PE(c, f, p);
    return *(uint8_t**)(p + *(uint16_t*)(f + 0xB8));
}

static int tn_read(uint8_t* m, uint64_t nm, float* v)
{
    uint8_t* r = de_method(m, "K2_GetVectorParameterValue");
    if (!r)
        return 0;
    uint8_t p[64] = {0};
    memcpy(p + ob_at(r, "ParameterName"), &nm, 8);
    o_PE(m, r, p);
    memcpy(v, p + *(uint16_t*)(r + 0xB8), 16);
    return 1;
}

static uint8_t* tn_tex(uint8_t* m, const char* n)
{
    uint8_t* r = de_method(m, "K2_GetTextureParameterValue");
    if (!r)
        return NULL;
    uint64_t nm = gu_name(n);
    uint8_t p[64] = {0};
    memcpy(p + ob_at(r, "ParameterName"), &nm, 8);
    o_PE(m, r, p);
    return *(uint8_t**)(p + *(uint16_t*)(r + 0xB8));
}

static uint8_t* de_load_asset(const char* path);

static void tn_put(uint8_t* c, int i, uint8_t* m)
{
    uint8_t* f = de_method(c, "SetMaterial");
    if (!f)
        return;
    uint8_t p[32] = {0};
    *(int32_t*)(p + ob_at(f, "ElementIndex")) = i;
    *(uint8_t**)(p + ob_at(f, "Material")) = m;
    o_PE(c, f, p);
}

static float tn_mix = .2f;

static void tn_tint(uint8_t* m, int tone)
{
    static const char* nm[4] = {"Skin_Base", "Skin_Alt_R", "Skin_Alt_G", "Skin_Alt_B"};
    static const float was[4][3] = {
        {.412543f, .262251f, .168269f}, {.520996f, .417885f, .313989f}, {.0865f, .046665f, .061246f}, {.205079f, .078187f, .052861f}};
    uint8_t* s = de_method(m, "SetVectorParameterValue");
    if (!s)
        return;
    for (int k = 0; k < 4; k++)
    {
        uint64_t n = gu_name(nm[k]);
        uint8_t p[64] = {0};
        float* v = (float*)(p + ob_at(s, "Value"));
        memcpy(p + ob_at(s, "ParameterName"), &n, 8);
        for (int j = 0; j < 3; j++)
            v[j] = was[k][j] * tn_mul[tone][j];
        v[3] = 1;
        o_PE(m, s, p);
    }
    s = de_method(m, "SetScalarParameterValue");
    if (!s)
        return;
    uint64_t n = gu_name("DiffuseBaseBlend");
    uint8_t p[64] = {0};
    memcpy(p + ob_at(s, "ParameterName"), &n, 8);
    *(float*)(p + ob_at(s, "Value")) = tn_mix;
    o_PE(m, s, p);
}

static void tn_setx(uint8_t* m, const char* n, uint8_t* x)
{
    uint8_t* s = de_method(m, "SetTextureParameterValue");
    if (!s || !x)
        return;
    uint64_t nm = gu_name(n);
    uint8_t p[64] = {0};
    memcpy(p + ob_at(s, "ParameterName"), &nm, 8);
    *(uint8_t**)(p + ob_at(s, "Value")) = x;
    o_PE(m, s, p);
}

static uint8_t* tn_make(uint8_t* c, int i, uint8_t* from)
{
    static uint8_t* face;
    static int said, tries;
    if (!face || !obj_alive(face))
    {
        if (tries > 5)
            return NULL;
        tries++;
        face = de_load_asset("/Game/Characters/Human_Male/MaleNPC_01/Materials/MI_NPC_M_Head_01.MI_NPC_M_Head_01");
    }
    uint8_t* x = de_method(c, "CreateDynamicMaterialInstance");
    if (!face || !x)
    {
        return NULL;
    }
    static const char* k[] = {"Diffuse", "Normal", "AOMetalRough", "RegionTexture", "SeverMask"};
    uint8_t* o[5];
    for (int j = 0; j < 5; j++)
        o[j] = tn_tex(from, k[j]);
    uint8_t p[64] = {0};
    *(int32_t*)(p + ob_at(x, "ElementIndex")) = i;
    *(uint8_t**)(p + ob_at(x, "SourceMaterial")) = face;
    o_PE(c, x, p);
    uint8_t* m = *(uint8_t**)(p + *(uint16_t*)(x + 0xB8));
    if (!m)
        return NULL;
    for (int j = 0; j < 5; j++)
        tn_setx(m, k[j], o[j]);
    return m;
}

static struct
{
    uint8_t *c, *was, *now;
    int i, tone;
} tn_f[64];

static int tn_fn;

static int tn_face(uint8_t* c, int i, uint8_t* m, int tone)
{
    int e = -1;
    for (int k = 0; k < 64; k++)
        if (tn_f[k].c == c && tn_f[k].i == i)
            e = k;
    if (e >= 0 && m == tn_f[e].now)
    {
        if (tn_f[e].tone == tone)
            return 1;
        if (!tone && tn_f[e].was && obj_alive(tn_f[e].was))
        {
            tn_put(c, i, tn_f[e].was);
            tn_f[e].c = NULL;
            return 1;
        }
        tn_tint(m, tone);
        tn_f[e].tone = tone;
        return 1;
    }
    uint8_t g[32] = {0};
    char a[80] = "", h[80] = "";
    uint8_t* b = de_call(m, "GetBaseMaterial", g) ? *(uint8_t**)g : NULL;
    if (b)
        cb_name(b, a);
    uint8_t* up = de_member(m, "Parent");
    if (up)
        cb_name(up, h);
    int ours = 0;
    if (!strcmp(h, "MI_NPC_M_Head_01"))
    {
        uint8_t* dx = tn_tex(m, "Diffuse");
        char dn[80] = "";
        if (dx)
            cb_name(dx, dn);
        ours = !strcmp(dn, "T_maleNPC_Head01_D");
    }
    if (!ours && strncmp(a, "M_Char_Tintable_All_Head", 24))
        return 0;
    if (!ours)
    {
        uint8_t* x = tn_tex(m, "VariantMasks");
        char xn[80] = "";
        if (x)
            cb_name(x, xn);
        if (x && strncmp(xn, "T_Temp_Black", 12))
            return 0;
        if (!tone)
            return 1;
    }
    uint8_t* now = ours ? m : tn_make(c, i, m);
    if (!now)
        return 0;
    if (e < 0)
    {
        e = tn_fn;
        tn_fn = (tn_fn + 1) % 64;
    }
    tn_f[e].c = c;
    tn_f[e].i = i;
    tn_f[e].was = ours ? NULL : m;
    tn_f[e].now = now;
    tn_f[e].tone = tone;
    tn_tint(now, tone);
    return 1;
}

static void tn_paint(uint8_t* c, int tone)
{
    static uint64_t nm[4];
    if (!nm[0])
    {
        nm[0] = gu_name("Skin_Base");
        nm[1] = gu_name("Skin_Alt_R");
        nm[2] = gu_name("Skin_Alt_G");
        nm[3] = gu_name("Skin_Alt_B");
    }
    if (!c || !obj_alive(c) || tone < 0 || tone > 4)
        return;
    uint8_t q[32] = {0};
    uint8_t* f = de_method(c, "GetNumMaterials");
    if (!f)
        return;
    o_PE(c, f, q);
    int n = *(int32_t*)(q + *(uint16_t*)(f + 0xB8));
    for (int i = 0; i < n && i < 12; i++)
    {
        uint8_t* m = tn_mat(c, i);
        if (!m || !obj_alive(m))
            continue;
        int e = -1;
        for (int k = 0; k < 256; k++)
            if (tn_t[k].c == c && tn_t[k].i == i)
                e = k;
        if (!(e >= 0 && tn_t[e].m == m) && tn_face(c, i, m, tone))
            continue;
        if (e >= 0 && tn_t[e].m == m && tn_t[e].skip)
            continue;
        if (e >= 0 && tn_t[e].m == m && tn_t[e].tone >= 0)
        {
            float v[4];
            int off = 0;
            if (tn_read(m, nm[0], v))
                for (int j = 0; j < 3; j++)
                    if (fabsf(v[j] - tn_t[e].v[0][j] * tn_mul[tn_t[e].tone][j]) > .004f)
                        off = 1;
            if (off)
            {
                for (int k = 0; k < 256; k++)
                    if (tn_t[k].m == m)
                        tn_t[k].m = NULL;
            }
            else if (tn_t[e].tone == tone)
                continue;
        }
        if (e < 0 || tn_t[e].m != m)
        {
            if (e < 0)
            {
                e = tn_n;
                tn_n = (tn_n + 1) % 256;
            }
            memset(&tn_t[e], 0, sizeof tn_t[e]);
            tn_t[e].c = c;
            tn_t[e].i = i;
            tn_t[e].m = m;
            uint8_t g[32] = {0};
            char a[80] = "";
            uint8_t* b = de_call(m, "GetBaseMaterial", g) ? *(uint8_t**)g : NULL;
            if (b)
                cb_name(b, a);
            {
            }
            if (strncmp(a, "M_Char_Tintable_All_Head", 24) && strncmp(a, "M_Char_Tintable_Skin", 20))
            {
                tn_t[e].skip = 1;
                continue;
            }
            if (!tone)
            {
                tn_t[e].c = NULL;
                continue;
            }
            if (!cb_is(m, "MaterialInstanceDynamic"))
            {
                uint8_t* x = de_method(c, "CreateDynamicMaterialInstance");
                if (!x)
                    return;
                uint8_t p[64] = {0};
                *(int32_t*)(p + ob_at(x, "ElementIndex")) = i;
                *(uint8_t**)(p + ob_at(x, "SourceMaterial")) = m;
                o_PE(c, x, p);
                m = *(uint8_t**)(p + *(uint16_t*)(x + 0xB8));
                if (!m)
                {
                    tn_t[e].skip = 1;
                    continue;
                }
                tn_t[e].m = m;
            }
            int sm = -1;
            for (int k = 0; k < 256; k++)
                if (k != e && tn_t[k].m == m && !tn_t[k].skip && tn_t[k].c)
                    sm = k;
            if (sm >= 0)
                memcpy(tn_t[e].v, tn_t[sm].v, sizeof tn_t[e].v);
            else
                for (int k = 0; k < 4; k++)
                    if (!tn_read(m, nm[k], tn_t[e].v[k]))
                    {
                        tn_t[e].skip = 1;
                        break;
                    }
            if (tn_t[e].skip)
                continue;
        }
        uint8_t* s = de_method(tn_t[e].m, "SetVectorParameterValue");
        if (!s)
            continue;
        int pn = ob_at(s, "ParameterName"), pv = ob_at(s, "Value");
        for (int k = 0; k < 4; k++)
        {
            uint8_t p[64] = {0};
            float v[4];
            for (int j = 0; j < 4; j++)
                v[j] = tn_t[e].v[k][j] * (j < 3 ? tn_mul[tone][j] : 1);
            memcpy(p + pn, &nm[k], 8);
            memcpy(p + pv, v, 16);
            o_PE(tn_t[e].m, s, p);
        }
        tn_t[e].tone = tone;
    }
}

static uint8_t* tn_pre[16];
static int tn_pn;

static void tn_add(uint8_t* c)
{
    for (int i = 0; i < tn_pn; i++)
        if (tn_pre[i] == c)
            return;
    if (tn_pn == 16)
    {
        memmove(tn_pre, tn_pre + 1, sizeof(uint8_t*) * 15);
        tn_pn--;
    }
    tn_pre[tn_pn++] = c;
}

static void tn_name(const uint8_t* fn, char* out, int max)
{
    out[0] = 0;
    uint32_t ix = *(const uint32_t*)fn, bl = ix >> 16;
    if (!cb_names || bl >= 8192 || !cb_names[bl])
        return;
    uint8_t* e = cb_names[bl] + (ix & 0xFFFF) * 2;
    int l = *(uint16_t*)e >> 6;
    if ((e[0] & 1) || l >= max)
        return;
    memcpy(out, e + 2, l);
    out[l] = 0;
}

static int tn_of(uint8_t* a)
{
    int o = cb_prop(a, "Tags");
    uint8_t* d = o ? *(uint8_t**)(a + o) : NULL;
    int n = o ? *(int32_t*)(a + o + 8) : 0;
    char s[420];
    for (int i = 0; d && i < n && i < 16; i++)
    {
        tn_name(d + i * 8, s, sizeof s);
        if (strncmp(s, "AV:", 3))
            continue;
        size_t l = strlen(s);
        if (l < 5)
            return 0;
        char* c = strrchr(s, ',');
        if (!c || strncmp(c + 1, "hero", 4))
            return 0;
        return s[l - 1] >= '1' && s[l - 1] <= '4' ? s[l - 1] - '0' : 0;
    }
    return 0;
}

static void tn_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 300 || !cb_names)
        return;
    t = now;
    if (!g_hosting && !g_client && !g_solo)
    {
        int tone = av_find(g_me.npc) < 0 ? g_me.skin : 0;
        for (int i = 0; i < tn_pn; i++)
        {
            if (!obj_alive(tn_pre[i]))
            {
                tn_pre[i--] = tn_pre[--tn_pn];
                continue;
            }
            tn_paint(tn_pre[i], tone);
        }
        return;
    }
    tn_pn = 0;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    {
        int tone = av_find(g_me.npc) < 0 ? g_me.skin : 0;
        uint8_t* mm = de_member(me, "Mesh");
        static int had;
        if (mm && obj_alive(mm) && (tone || had))
        {
            had = 1;
            tn_paint(mm, tone);
            uint8_t q[32] = {0};
            de_call(mm, "GetNumChildrenComponents", q);
            int n = *(int32_t*)q;
            for (int i = 0; i < n && i < 60; i++)
            {
                memset(q, 0, 32);
                *(int32_t*)q = i;
                if (!de_call(mm, "GetChildComponent", q))
                    break;
                uint8_t* k = *(uint8_t**)(q + 8);
                if (k && obj_alive(k) && cb_is(k, "SkinnedMeshComponent"))
                    tn_paint(k, tone);
            }
        }
    }
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* a = g_sk[SK_SYNC][i];
        if (!obj_alive(a) || actor_world(a) != actor_world(me))
            continue;
        int tone = tn_of(a);
        if (!tone)
            continue;
        tn_paint(de_member(a, "Avatar"), tone);
        for (int j = 0; j < g_skn[SK_SEC]; j++)
        {
            uint8_t* c = g_sk[SK_SEC][j];
            if (obj_alive(c) && *(uint8_t**)(c + 0x20) == a)
                tn_paint(c, tone);
        }
    }
}

static fnExec o_LimbOff;

static void h_LimbOff(void* ctx, void* stack, void* res)
{
    uint8_t* st = (uint8_t*)stack;
    uint8_t* code = *(uint8_t**)(st + 0x20);
    uint8_t* node = *(uint8_t**)(st + 0x10);
    int arm = code && code[0] == 0x24 && (code[1] == 3 || code[1] == 4) ? code[1] : 0;
    o_LimbOff(ctx, stack, res);
    if (!arm || !res || !*(uint8_t*)res || !node)
        return;
    uint8_t* sc = *(uint8_t**)(node + 0x60);
    int n = *(int32_t*)(node + 0x68);
    if (!sc || n < 46660 || code < sc + 45950 || code >= sc + 46660)
        return;
    static uint64_t nm;
    if (!nm)
    {
        char a[80];
        if (strcmp(cb_name(node, a), "ExecuteUbergraph_BP_TWD_Walker"))
            return;
        nm = *(uint64_t*)(node + 0x18);
    }
    if (*(uint64_t*)(node + 0x18) != nm)
        return;
    *(uint8_t*)res = 0;
}

static void la_link(void)
{
    static uint8_t* f;
    static DWORD t;
    DWORD now = GetTickCount();
    if (f || now - t < 3000 || !cb_names)
        return;
    t = now;
    if (!gu_pawn())
        return;
    f = de_find("IsLimbDismembered", "TWDCharacter");
    if (!f)
        return;
    o_LimbOff = *(fnExec*)(f + 0xD8);
    *(fnExec*)(f + 0xD8) = h_LimbOff;
    static const uint8_t two[4] = {0x84, 0xC0, 0x74, 0x0E};
    uint8_t go = 0xEB;
    if (verify("TwoArms", 0x1F91FD0, two, sizeof two))
        write_code(g_base + 0x1F91FD2, &go, 1);
}

static void hn_sound(uint8_t* me, uint8_t* o);

static void vx_spy(void)
{
}

static void pv_tick(void)
{
    static DWORD t, chg;
    static char was[40];
    DWORD now = GetTickCount();
    if (g_hosting || g_client || g_solo || !cb_names || now - t < 100)
        return;
    t = now;
    uint8_t* cam = NULL;
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("SceneCaptureComponent2D", 1))))
    {
        if (!obj_alive(o))
            continue;
        uint8_t* u = *(uint8_t**)(o + 0x20);
        if (u && obj_alive(u) && cb_is(u, "Actor") && po_tag(u, "TWDMPPrevCap"))
        {
            cam = o;
            break;
        }
    }
    if (!cam)
        return;
    uint8_t* f = de_method(cam, "ShowOnlyActorComponents");
    int at = f ? ob_at(f, "InActor") : 0;
    uint8_t* done[4];
    int n = 0;
    i = 0;
    while (f && (o = gx_next(&i, CX("SkeletalMeshComponent", 1))))
    {
        if (!obj_alive(o))
            continue;
        uint8_t* u = *(uint8_t**)(o + 0x20);
        if (!u || !obj_alive(u) || !cb_is(u, "Actor") || !po_tag(u, "TWDMPPuppet"))
            continue;
        tn_add(o);
        int k = 0;
        for (int j = 0; j < n; j++)
            if (done[j] == u)
                k = 1;
        if (k || n == 4)
            continue;
        done[n++] = u;
        uint8_t p[32] = {0};
        *(uint8_t**)(p + at) = u;
        o_PE(cam, f, p);
    }
    int v = av_find(g_me.npc);
    char s[40];
    snprintf(s, sizeof s, "Avatar: %s", v >= 0 ? k_av[v].name : av_base_name());
    if (strcmp(s, was))
    {
        snprintf(was, sizeof was, "%s", s);
        chg = now;
    }
    if (now - chg < 900)
    {
        uint8_t* w = kb_front();
        uint8_t* x = w ? de_member(w, "TxtAvatarCur") : NULL;
        uint8_t p[64] = {0};
        if (x && obj_alive(x) && gu_text(s, p))
            de_call(x, "SetText", p);
        static int said;
    }
}

static int vx_n = -1;
static DWORD vx_t;
static char hp_want[60];
static int sc_pose_id(uint8_t* hand, const char* name);
static int sc_pose(uint8_t* hand, int id);
static uint8_t* pb_widget(uint8_t* ui);
static float hn_gap(const float* a, const float* b);
static int g_im_now;

static int im_kept(void)
{
    wchar_t k[MAX_PATH];
    if (g_slot < 1 || g_slot > 6)
        return 0;
    kp_path(g_slot, L"keep", k);
    return kp_there(k);
}

static void im_page(uint8_t* pg, int n)
{
    uint8_t p[32] = {0};
    *(int32_t*)p = n;
    de_call(pg, "SetActiveWidgetIndex", p);
}

static void im_tick(void)
{
    static uint8_t* f;
    static int on, last = -1;
    static DWORD t, ft;
    if (!cb_names)
        return;
    if (g_hosting || g_client || !g_mp_open)
    {
        on = 0;
        f = NULL;
        last = -1;
        return;
    }
    DWORD now = GetTickCount();
    if (g_im_now || now - t > 150)
    {
        int fresh = g_im_now;
        t = now;
        g_im_now = 0;
        on = im_kept();
        if (fresh)
            last = -1;
    }
    if (!on)
    {
        last = -1;
        return;
    }
    if (!f || !obj_alive(f) || now - ft > 1000)
    {
        ft = now;
        f = kb_front();
    }
    uint8_t* pg = f ? de_member(f, "Pages") : NULL;
    if (!pg || !obj_alive(pg))
        return;
    int ix = kb_index(pg);
    if (ix == 6 || ix == 8 || ix == 9)
    {
        int to = last == 7 ? 2 : 7;
        im_page(pg, to);
        ix = to;
    }
    last = ix;
}

static void au_all(void)
{
    uint8_t* g = de_object("Default__AkGameplayStatics");
    uint8_t p[32] = {0};
    if (g)
        de_call(g, "StopAll", p);
}

static void st_wake(uint8_t* world, DWORD now)
{
    static uint8_t* w;
    static DWORD t, t0;
    if (w != world)
    {
        w = world;
        t = 0;
        t0 = now;
    }
    if (now - t0 > 40000 || now - t < 700)
        return;
    t = now;
    uint8_t* pc = gu_pc();
    if (!pc || !obj_alive(pc) || actor_world(pc) != world)
        return;
    uint8_t was[0x600], p[32] = {0};
    memcpy(was, pc, sizeof was);
    if (!de_call(pc, "EnableInput", p))
        return;
    for (int i = 0x28; i < 0x600; i++)
        if (was[i] != pc[i])
        {
            break;
        }
}

static int st_twin_n[2];
static const char* const k_twin[2][3] = {{"BP_Melee_Crafted_Cleaver_C", "BP_Melee_Crafted_Cleaver"}, {"BP_Beretta_M9_C", "BP_Beretta_M9"}};

static int st_own(uint8_t* me, const char* cls, const char* name, uint8_t** hit)
{
    static CxF* f[2];
    int j = !strcmp(cls, k_twin[1][0]), i = 0, n = 0;
    uint8_t* o;
    char a[80];
    if (!f[j])
        f[j] = cx_f(cls, 0);
    while ((o = gx_next(&i, f[j])))
    {
        if (!obj_alive(o) || actor_world(o) != actor_world(me) || wk_owner(o) != me)
            continue;
        n++;
        cb_name(o, a);
        if (hit && !strcmp(a, name))
            *hit = o;
    }
    return n;
}

static void st_twins(int back)
{
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    for (int k = 0; k < 2; k++)
    {
        uint8_t* o = NULL;
        int n = st_own(me, k_twin[k][0], k_twin[k][1], &o);
        if (!back)
        {
            st_twin_n[k] = n;
            continue;
        }
        if (n <= st_twin_n[k] || !o)
            continue;
        uint8_t p[16] = {0};
        de_call(o, "DropFromInventory", p);
        memset(p, 0, 16);
        de_call(o, "K2_DestroyActor", p);
    }
}

static void st_paper(int back)
{
    st_twins(back);
    static int had;
    static const char* const p = "/Game/DLC2/Blueprints/Interactables/Props/BP_Mission1_Blueprints.BP_Mission1_Blueprints_C";
    uint8_t* me = gu_pawn();
    if (!me || g_client)
        return;
    int n = gx_count(me, p);
    if (!back)
    {
        had = n > 0;
        return;
    }
    if (had && n < 1)
    {
        uint8_t* c = de_load(p);
        uint8_t* o = c ? gu_spawn(me, c) : NULL;
        plog("The blueprints were missing after the fall, the host has them again");
        if (o)
            wk_put(o, me);
    }
    had = 0;
}

static void au_people(uint8_t* world, float far_from)
{
    uint8_t* g = de_object("Default__AkGameplayStatics");
    uint8_t* f = g ? de_method(g, "StopActor") : NULL;
    uint8_t* me = gu_pawn();
    float* z = me ? wa_loc(me) : NULL;
    if (!f || (!z && far_from > 0))
        return;
    uint8_t** ch = *(uint8_t***)(g_base + 0x69D5090);
    int nn = *(int32_t*)(g_base + 0x69D50A4), k = 0;
    for (int i = cx_at(CX("SDICharacter|DialogueCharacter|BP_DialogueCharacter_C", 1), 0); i < nn;
         i = cx_at(CX("SDICharacter|DialogueCharacter|BP_DialogueCharacter_C", 1), i + 1))
    {
        uint8_t* q = ch[i >> 16];
        uint8_t* o = q ? *(uint8_t**)(q + (size_t)(i & 0xFFFF) * 0x18) : NULL;
        if (!o || !obj_live(o) || o == me || actor_world(o) != world)
            continue;
        float* b = wa_loc(o);
        if (!b)
            continue;
        if (far_from > 0 && (b[0] - z[0]) * (b[0] - z[0]) + (b[1] - z[1]) * (b[1] - z[1]) < far_from * far_from)
            continue;
        uint8_t p[32] = {0};
        *(uint8_t**)p = o;
        o_PE(g, f, p);
        k++;
    }
    int m = 0, i = 0;
    uint8_t* c;
    char a[80];
    while ((c = gx_next(&i, CX("AkComponent", 1))))
    {
        uint8_t* o = *(uint8_t**)(c + 0x20);
        if (!obj_alive(c) || !o || !obj_alive(o) || o == me || !cb_is(o, "Actor") || actor_world(o) != world)
            continue;
        if (!cb_is(o, "SDICharacter") && !cb_is(o, "DialogueCharacter") && !strstr(cb_name(*(uint8_t**)(o + 0x10), a), "Dialogue"))
            continue;
        float* b = wa_loc(o);
        if (far_from > 0 && b && (b[0] - z[0]) * (b[0] - z[0]) + (b[1] - z[1]) * (b[1] - z[1]) < far_from * far_from)
            continue;
        uint8_t p[16] = {0};
        m += de_call(c, "Stop", p);
    }
}

static uint8_t* pb_hook(void)
{
    int i = 0;
    uint8_t* o;
    char a[80];
    uint8_t* me = gu_pc();
    while ((o = gx_next(&i, CX("BP_MPPauseHook_C", 0))))
        if (obj_alive(o) && strncmp(cb_name(o, a), "Default__", 9) && me && actor_world(o) == actor_world(me))
            return o;
    return NULL;
}

static int pb_count(uint8_t* w)
{
    uint8_t* b = de_member(w, "VBOX_Buttons");
    uint8_t q[16] = {0};
    if (!b || !obj_alive(b) || !de_call(b, "GetChildrenCount", q))
        return -1;
    return *(int32_t*)q;
}

static uint8_t* pb_widget(uint8_t* ui)
{
    uint8_t* c = de_member(ui, "WBP_PauseMenu");
    uint8_t q[16] = {0};
    if (!c || !obj_alive(c))
        return NULL;
    if (!de_call(c, "GetUserWidgetObject", q) || !*(uint8_t**)q)
        return de_member(c, "Widget");
    return *(uint8_t**)q;
}

static uint8_t* pb_child(uint8_t* box, int i)
{
    uint8_t q[24] = {0};
    *(int32_t*)q = i;
    if (!box || !obj_alive(box) || !de_call(box, "GetChildAt", q))
        return NULL;
    uint8_t* c = *(uint8_t**)(q + 8);
    return c && obj_alive(c) ? c : NULL;
}

static void pb_dress(uint8_t* w)
{
    uint8_t* b = pb_child(de_member(w, "VBOX_Buttons"), 2);
    int o = b ? cb_prop(b, "ButtonText") : 0;
    uint8_t z[64] = {0};
    if (o && gu_text("Multiplayer", z))
    {
        memcpy(b + o, z, 0x18);
        memset(z, 0, 64);
        if (gu_text("Multiplayer", z))
            de_call(de_member(b, "TextBlock_MainText"), "SetText", z);
    }
    uint8_t* sw = de_member(w, "WidgetSwitcher_Root");
    uint8_t q[16] = {0};
    if (!sw || !obj_alive(sw) || !de_call(sw, "GetChildrenCount", q))
        return;
    uint8_t* pg = pb_child(sw, *(int32_t*)q - 1);
    char a[80];
    if (!pg || strncmp(cb_name(*(uint8_t**)(pg + 0x10), a), "WBP_MPPause", 11))
        return;
    float s[4] = {.9f, .9f, 0, 0}, m[4] = {0, -42.f, 0, 0};
    de_call(pg, "SetRenderScale", s);
    de_call(pg, "SetRenderTranslation", m);
}

static void pb_version(uint8_t* w)
{
    uint8_t* t = de_member(w, "Text_Version");
    uint8_t* k = de_object("Default__KismetTextLibrary");
    uint8_t* f = k ? de_method(k, "Conv_TextToString") : NULL;
    uint8_t g[64] = {0}, p[256] = {0}, z[64] = {0};
    if (!t || !obj_alive(t) || !f || !de_call(t, "GetText", g))
        return;
    memcpy(p + gu_at(f, "InText"), g, 0x18);
    o_PE(k, f, p);
    FStr s;
    memcpy(&s, p + *(uint16_t*)(f + 0xB8), sizeof s);
    if (!s.d || s.n < 2 || s.n > 200 || wcsstr(s.d, L"TWDSASMULTI"))
        return;
    char a[400];
    snprintf(a, sizeof a, "%ls / TWDSASMULTI v%s", s.d, TWDMP_VERSION);
    if (gu_text(a, z))
        de_call(t, "SetText", z);
}

static void pb_sp(void)
{
    static uint8_t *f, old[3];
    static int cut;
    static DWORD t;
    int on = !g_hosting && !g_client && !g_solo;
    if (!cb_names)
        return;
    if (f && !obj_alive(f))
    {
        f = NULL;
        cut = 0;
    }
    if (!f)
    {
        DWORD now = GetTickCount();
        if (now - t < 500)
            return;
        t = now;
        f = de_find("TryInsert", "BP_MPPauseHook_C");
        if (!f)
            return;
    }
    if (on == cut)
        return;
    uint8_t* sc = *(uint8_t**)(f + 0x60);
    int n = *(int32_t*)(f + 0x68);
    if (!sc || n < 6 || n > 4096)
        return;
    if (on)
    {
        memcpy(old, sc, 3);
        sc[0] = 0x04;
        sc[1] = 0x0B;
        sc[2] = 0x53;
    }
    else
        memcpy(sc, old, 3);
    cut = on;
}

static void pb_tick(void)
{
    static uint8_t *was, *done;
    static DWORD born, t;
    static int tries;
    DWORD now = GetTickCount();
    if (now - t < 250 || !cb_names)
        return;
    t = now;
    uint8_t* pc = gu_pc();
    if ((!g_hosting && !g_client) || !pc || g_is_flat || !obj_alive(*(uint8_t**)(pc + 0x2F08)))
    {
        was = NULL;
        return;
    }
    uint8_t* ui = *(uint8_t**)(pc + 0x2F08);
    if (!ui || !obj_alive(ui))
        return;
    if (ui != was)
    {
        was = ui;
        born = now;
        tries = 0;
        done = NULL;
    }
    uint8_t* w = pb_widget(ui);
    if (!w || !obj_alive(w))
    {
        static int s;
        return;
    }
    if (w == done && now - born < 5000)
        pb_version(w);
    if (w != done && now - born > 300 && tries < 6)
    {
        int n = pb_count(w);
        if (n > 10)
        {
            done = w;
            pb_dress(w);
        }
        else
        {
            tries++;
            uint8_t* h = pb_hook();
            int o = h ? cb_prop(h, "FoundPause") : 0;
            if (o)
            {
                *(uint8_t**)(h + o) = w;
                uint8_t q[16] = {0};
                de_call(h, "TryInsert", q);
            };
        }
    }
    static int nf = -2;
    static DWORD bad;
    if (nf == -2)
        nf = ob_byte(ui, "NoFocusMode");
    if (nf >= 0 && ob_bool(ui, nf))
    {
        uint8_t q[16] = {0};
        uint8_t* k = de_object("Default__HeadMountedDisplayFunctionLibrary");
        int worn = k && de_call(k, "GetHMDWornState", q) ? q[0] : 0;
        if (worn == 2)
        {
            bad = 0;
            return;
        }
        if (!bad)
            bad = now;
        if (now - bad > 1200)
        {
            bad = now + 4000;
            uint8_t p[16] = {0};
            de_call(ui, "HideElements", p);
            p[0] = 1;
            de_call(ui, "EnableElements", p);
        }
    }
    else
        bad = 0;
}

static void vp_tick(void)
{
    static uint8_t* hand[2];
    static int down[2], mine[2];
    static DWORD t[2], lt;
    uint8_t* pc = gu_pc();
    if ((!g_hosting && !g_client) || g_is_flat || !pc || !obj_alive(*(uint8_t**)(pc + 0x2F08)))
    {
        hand[0] = hand[1] = NULL;
        down[0] = down[1] = 0;
        return;
    }
    uint8_t* ui = *(uint8_t**)(pc + 0x2F08);
    if (!ui || !obj_alive(ui))
        return;
    DWORD now = GetTickCount();
    for (int d = 0; d < 2; d++)
    {
        if (!hand[d] || !obj_alive(hand[d]))
        {
            hand[d] = NULL;
            uint8_t* cc = de_member(ui, d ? "HandRight" : "HandLeft");
            uint8_t* a = cc ? de_member(cc, "ChildActor") : NULL;
            if (a && obj_alive(a))
                hand[d] = a;
            else
                continue;
        }
        static const char* kn[] = {"OculusTouch_%s_Trigger_Axis",  "ValveIndex_%s_Trigger_Axis",      "Vive_%s_Trigger_Axis",
                                   "MixedReality_%s_Trigger_Axis", "MotionController_%s_TriggerAxis", "Cosmos_%s_Trigger_Axis",
                                   "PicoTouch_%s_Trigger_Axis"};
        float v = 0;
        uint8_t* f = de_method(pc, "GetInputAnalogKeyState");
        for (int i = 0; f && i < 7; i++)
        {
            char n[60];
            snprintf(n, sizeof n, kn[i], d ? "Right" : "Left");
            uint8_t p[64] = {0};
            uint64_t nm = gu_name(n);
            memcpy(p, &nm, 8);
            o_PE(pc, f, p);
            float x = *(float*)(p + *(uint16_t*)(f + 0xB8));
            if (x > v)
                v = x;
        }
        uint8_t* w = de_member(hand[d], "WidgetInteractionComponent");
        int bc = cb_prop(hand[d], "bClicking"), game = bc ? hand[d][bc] : 0;
        if (!w || !obj_alive(w))
            continue;
        if (v > .6f && !down[d])
        {
            down[d] = 1;
            t[d] = now;
            mine[d] = 0;
        }
        if (down[d] && !mine[d] && !game && now - t[d] > 60 && v > .6f)
        {
            mine[d] = 1;
            sc_key(w, "PressPointerKey");
        }
        if (v < .4f && down[d])
        {
            down[d] = 0;
            if (mine[d])
                sc_key(w, "ReleasePointerKey");
            mine[d] = 0;
        }
        if (now - lt > 3000)
        {
            if (d)
                lt = now;
            uint8_t q[16] = {0};
            de_call(w, "IsOverInteractableWidget", q);
            uint8_t* mc = de_member(hand[d], "MotionControllerComponent");
            float a[3] = {0}, b[3] = {0};
            if (mc)
                sc_vec(mc, "K2_GetComponentLocation", a);
            sc_vec(ui, "K2_GetActorLocation", b);
        }
    }
}

static void vx_tour(void)
{
}

static void vr_note(void)
{
    static DWORD t;
    static int n;
    DWORD now = GetTickCount();
    if (n >= 6 || now - t < 15000 || !kb_vr() || !cb_names || (!g_hosting && !g_client) || g_solo)
        return;
    uint8_t *me = gu_pawn(), *pc = gu_pc();
    if (!me || !pc || g_local_pause)
        return;
    t = now;
    n++;
    float c[4] = {0}, h[4] = {0}, tip[2][4] = {{0}}, mc[2][4] = {{0}}, ro[2][4] = {{0}};
    uint8_t q[64] = {0};
    uint8_t* cm = de_member(pc, "PlayerCameraManager");
    if (cm && obj_alive(cm))
        de_call(cm, "GetCameraLocation", c);
    uint8_t* f = de_method(pc, "GetHMDCamera");
    uint8_t* cam = NULL;
    if (f)
    {
        o_PE(pc, f, q);
        uint8_t* x = *(uint8_t**)(q + *(uint16_t*)(f + 0xB8));
        cam = x && obj_alive(x) ? de_member(x, "CameraComponent") : NULL;
    }
    if (cam && obj_alive(cam))
        sc_vec(cam, "K2_GetComponentLocation", h);
    float* b = wa_loc(me);
    if (!b)
        return;
    int ok[2];
    for (int d = 0; d < 2; d++)
    {
        ok[d] = hv_tip(d, tip[d]);
        uint8_t* x = sc_hand(d);
        if (!x)
            continue;
        memset(q, 0, 16);
        de_call(x, "K2_GetActorLocation", q);
        memcpy(ro[d], q, 12);
        memset(q, 0, 16);
        uint8_t* m = de_call(x, "GetMotionController", q) ? *(uint8_t**)q : NULL;
        if (m && obj_alive(m))
            sc_vec(m, "K2_GetComponentLocation", mc[d]);
    }
#define VN(v) v[0] - b[0], v[1] - b[1], v[2] - b[2]
    for (int d = 0; d < 2; d++)
    {
        uint8_t* hd = sc_hand(d);
        uint8_t g[16] = {0}, x[16] = {0}, l[16] = {0};
        if (!hd)
            continue;
        de_call(hd, "GetGripInputValue", g);
        de_call(hd, "IsGripDisabled", x);
        de_call(hd, "GetGripActor", l);
        char a[80] = "nothing";
        if (*(uint8_t**)l && obj_alive(*(uint8_t**)l))
            cb_name(*(uint8_t**)l, a);
    }
#undef VN
}

static void vx_tick(void)
{
    vr_note();
    vx_tour();
    pv_tick();
    pb_sp();
    pb_tick();
    kb_tick();
    np_tick();
    tn_tick();
    la_link();
    vp_tick();
}
