// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static int strcasestr_(const char* a, const char* b)
{
    size_t n = strlen(b);
    for (; *a; a++)
        if (!_strnicmp(a, b, n))
            return 1;
    return 0;
}

typedef struct
{
    char id[4][48];
    int n;
    char tag[48];
} NpBan;

static uint8_t *np_f, *np_w, *np_sw, *np_row, *np_bb;
static int np_back, np_first, np_bn;
static NpBan np_b[64];

static uint8_t* np_make(const char* path, uint8_t* pc)
{
    uint8_t *c = de_load(path), *lib = de_object("Default__WidgetBlueprintLibrary"), *m = lib ? ob_fn(lib, "Create") : NULL;
    if (!c || !m)
    {
        return NULL;
    }
    uint8_t p[256] = {0};
    memcpy(p + ob_at(m, "WorldContextObject"), &pc, 8);
    memcpy(p + ob_at(m, "WidgetType"), &c, 8);
    memcpy(p + ob_at(m, "OwningPlayer"), &pc, 8);
    o_PE(lib, m, p);
    return *(uint8_t**)(p + ob_at(m, "ReturnValue"));
}

static uint8_t* np_add(uint8_t* box, uint8_t* w)
{
    uint8_t* a = box && obj_alive(box) ? de_method(box, "AddChild") : NULL;
    if (!a || !w)
        return NULL;
    uint8_t q[128] = {0};
    *(uint8_t**)q = w;
    o_PE(box, a, q);
    return *(uint8_t**)(q + *(uint16_t*)(a + 0xB8));
}

static uint8_t* np_up(uint8_t* w)
{
    uint8_t q[32] = {0};
    return w && obj_alive(w) && de_call(w, "GetParent", q) ? *(uint8_t**)q : NULL;
}

static void np_slot(uint8_t* s, int h, float top, float bottom)
{
    if (!s)
        return;
    uint8_t v[32] = {0};
    v[0] = (uint8_t)h;
    de_call(s, "SetHorizontalAlignment", v);
    float m[4] = {0, top, 0, bottom};
    memset(v, 0, 32);
    memcpy(v, m, 16);
    de_call(s, "SetPadding", v);
}

static uint8_t* np_inner(uint8_t* w, const char* n)
{
    uint8_t* b = de_member(w, n);
    return b && obj_alive(b) ? de_member(b, "Button_MainButton") : NULL;
}

static void np_cur(uint8_t* o)
{
    uint8_t q[16] = {0};
    q[0] = 1;
    de_call(o, "SetCursor", q);
}

static int np_hit(uint8_t* w, const char* n)
{
    uint8_t *o = de_member(w, n), *b = np_inner(w, n);
    if (!b || !obj_alive(b) || !obj_alive(o))
        return 0;
    static uint64_t nm;
    static int at;
    if (!nm)
        nm = gu_name("ResetCursor");
    if (!at)
        at = cb_prop(b, "OnClicked");
    if (!nm || at <= 0)
        return 0;
    uint8_t* d = *(uint8_t**)(b + at);
    int k = *(int32_t*)(b + at + 8);
    if (k < 1 || k > 8 || !d)
        return 0;
    if (*(uint64_t*)(d + (k - 1) * 16 + 8) != nm)
    {
        uint8_t* own = lz_weak(d);
        if (own != o)
        {
            return 0;
        }
        uint8_t* e = ck_malloc((k + 1) * 16);
        if (!e)
            return 0;
        memcpy(e, d, k * 16);
        memcpy(e + k * 16, d, 8);
        memcpy(e + k * 16 + 8, &nm, 8);
        *(uint8_t**)(b + at) = e;
        *(int32_t*)(b + at + 8) = *(int32_t*)(b + at + 12) = k + 1;
        np_cur(o);
        return 0;
    }
    if (wa_bit(o, "bOverride_Cursor"))
        return 0;
    np_cur(o);
    return 1;
}

static int np_index(void)
{
    return np_w && obj_alive(np_w) ? kb_index(np_sw) : -1;
}

static void np_show(uint8_t* pg, int i, int back)
{
    uint8_t p[32] = {0};
    *(int32_t*)p = i;
    de_call(np_sw, "SetActiveWidgetIndex", p);
    memset(p, 0, 32);
    *(uint8_t**)p = np_w;
    de_call(pg, "SetActiveWidget", p);
    np_back = back;
}

static void np_page(uint8_t* pg, int i)
{
    uint8_t p[32] = {0};
    *(int32_t*)p = i;
    de_call(pg, "SetActiveWidgetIndex", p);
}

static uint8_t *np_top, *np_logo[6];
static int np_ln, np_hid;

static uint8_t* np_box(const char* cls, uint8_t* owner)
{
    uint8_t *gs = de_object("Default__GameplayStatics"), *so = gs ? ob_fn(gs, "SpawnObject") : NULL, *c = de_object(cls);
    if (!so || !c)
        return NULL;
    uint8_t p[256] = {0};
    memcpy(p + ob_at(so, "ObjectClass"), &c, 8);
    memcpy(p + ob_at(so, "Outer"), &owner, 8);
    o_PE(gs, so, p);
    return *(uint8_t**)(p + ob_at(so, "ReturnValue"));
}

static void np_pad(uint8_t* s, float l, float t, float r, float b, int h)
{
    if (!s)
        return;
    uint8_t q[32] = {0};
    float m[4] = {l, t, r, b};
    memcpy(q, m, 16);
    de_call(s, "SetPadding", q);
    memset(q, 0, 32);
    q[0] = (uint8_t)h;
    if (h >= 0)
        de_call(s, "SetHorizontalAlignment", q);
}

static void np_see(uint8_t* w, int v)
{
    uint8_t q[16] = {0};
    q[0] = (uint8_t)v;
    if (w && obj_alive(w))
        de_call(w, "SetVisibility", q);
}

static uint8_t* np_text(uint8_t* tree, uint8_t* like, const char* s)
{
    uint8_t* t = np_box("TextBlock", tree);
    int o = like ? cb_prop(like, "Font") : 0;
    uint8_t* f = t ? de_method(t, "SetFont") : NULL;
    if (!o || !f)
        return t;
    uint8_t q[256] = {0};
    int n = *(uint16_t*)(f + 0xB6);
    if (n > 200)
        return t;
    memcpy(q, like + o, n);
    o_PE(t, f, q);
    float c[4] = {.92f, .88f, .78f, 1};
    memset(q, 0, 256);
    memcpy(q, c, 16);
    de_call(t, "SetColorAndOpacity", q);
    hm_text(t, s);
    return t;
}

static void np_wide(uint8_t* w, float v)
{
    uint8_t *box = np_up(w), *b = w && obj_alive(w) ? de_member(w, "Button_MainButton") : NULL,
            *sl = b && obj_alive(b) ? de_member(b, "Slot") : NULL;
    uint8_t q[32] = {0};
    if (sl && obj_alive(sl))
    {
        char a[80];
        static int said;
        if (said++ < 2)
            cb_name(*(uint8_t**)(sl + 0x10), a);
        de_call(sl, "SetHorizontalAlignment", q);
    }
    uint8_t* in = b ? np_up(b) : NULL;
    if (in && cb_is(in, "SizeBox"))
    {
        memset(q, 0, 32);
        memcpy(q, &v, 4);
        de_call(in, "SetWidthOverride", q);
    }
    if (box && cb_is(box, "SizeBox"))
    {
        memcpy(q, &v, 4);
        de_call(box, "SetWidthOverride", q);
    }
}

static uint8_t *np_bk, *np_real, *np_col[3], *np_op[2];
static int np_two;

static void np_turn(int k)
{
    np_two = k;
    for (int i = 0; i < 3; i++)
        np_see(np_col[i], i == k ? 4 : 1);
    np_see(np_real, k ? 1 : 4);
    np_see(np_bk, k ? 4 : 1);
}

static void np_home(uint8_t* f)
{
    static const char* const n[6] = {"BtnServers", "BtnJoin", "BtnTrial", "BtnAvatar", "BtnStatus", "BtnDiscord"};
    uint8_t *tree = de_member(f, "WidgetTree"), *row = np_up(de_member(f, "PageHome_Btns")), *vb = np_up(row), *b[6], *pc = gu_pc();
    np_real = de_member(f, "BtnBackHome");
    if (!tree || !vb || !np_real)
        return;
    uint8_t *like = de_member(f, "TxtHomeDesc"), *end = np_box("VerticalBox", tree);
    np_top = np_box("VerticalBox", tree);
    np_bk = np_make("/Game/TWDMP/WBP_MPBansBtn.WBP_MPBansBtn_C", pc);
    for (int i = 0; i < 2; i++)
    {
        np_op[i] = np_make("/Game/TWDMP/WBP_MPBansBtn.WBP_MPBansBtn_C", pc);
        if (!np_op[i])
            return;
        np_wide(de_member(np_op[i], "BtnBans"), 420);
    }
    if (!end || !np_top || !np_bk)
        return;
    for (int i = 0; i < 6; i++)
    {
        uint8_t* w = de_member(f, n[i]);
        np_wide(w, 560);
        b[i] = np_up(w);
    }
    np_wide(de_member(np_bb, "BtnBans"), 560);
    np_wide(np_real, 270);
    np_wide(de_member(np_bk, "BtnBans"), 270);
    np_col[0] = np_box("HorizontalBox", tree);
    if (!np_col[0])
        return;
    np_pad(np_add(np_col[0], np_op[0]), 0, 60, 70, 60, -1);
    np_pad(np_add(np_col[0], np_op[1]), 70, 60, 0, 60, -1);
    np_pad(np_add(np_top, np_col[0]), 0, 0, 0, 0, 2);
    uint8_t* const put[2][4] = {{b[0], b[1], b[2], NULL}, {b[3], np_bb, b[4], b[5]}};
    for (int c = 0; c < 2; c++)
    {
        uint8_t* l = np_col[c + 1] = np_box("VerticalBox", tree);
        if (!l)
            return;
        np_pad(np_add(l, np_text(tree, like, c ? "Manage" : "Play")), 0, 0, 0, 20, 2);
        for (int i = 0; i < 4 && put[c][i]; i++)
            np_pad(np_add(l, put[c][i]), 0, 0, 0, 14, 2);
        np_pad(np_add(np_top, l), 0, 0, 0, 0, 2);
    }
    np_pad(np_add(end, np_real), 0, 0, 0, 0, 2);
    np_pad(np_add(end, np_bk), 0, 0, 0, 0, 2);
    np_pad(np_add(np_top, end), 0, 40, 0, 0, 2);
    np_see(row, 1);
    np_see(pb_child(vb, 2), 1);
    np_pad(np_add(vb, np_top), 0, 0, 0, 0, 2);
    np_turn(0);
}

static void np_logos(int hide)
{
    if (hide == np_hid)
        return;
    if (hide)
    {
        np_ln = 0;
        int i = 0;
        uint8_t* o;
        uint8_t* w = actor_world(gu_pc());
        while (np_ln < 6 && (o = gx_next(&i, CX("PrimitiveComponent", 1))))
        {
            if (!obj_alive(o))
                continue;
            uint8_t* own = *(uint8_t**)(o + 0x20);
            if (!own || !cb_is(own, "Actor") || actor_world(own) != w)
                continue;
            uint8_t q[32] = {0};
            char a[80] = "-", c[80], d[80];
            if (!de_call(o, "GetMaterial", q))
                continue;
            uint8_t* m = *(uint8_t**)(q + 8);
            if (m && obj_alive(m))
                cb_name(m, a);
            if (!strcasestr_(a, "logo_TWD"))
                continue;
            if (kb_ask(o, "IsVisible"))
                np_logo[np_ln++] = o;
        }
    }
    for (int i = 0; i < np_ln; i++)
        if (obj_alive(np_logo[i]))
            ob_flag(np_logo[i], "SetVisibility", !hide);
    np_hid = hide;
}

static int np_build(uint8_t* f, uint8_t* pg)
{
    uint8_t* pc = gu_pc();
    if (!pc)
        return 0;
    np_f = f;
    np_w = np_row = np_bb = np_top = np_bk = np_real = np_col[0] = np_col[1] = np_col[2] = np_op[0] = np_op[1] = NULL;
    np_two = 0;
    np_w = np_make("/Game/TWDMP/WBP_MPNet.WBP_MPNet_C", pc);
    if (!np_w)
        return 0;
    np_sw = de_member(np_w, "NetPages");
    if (!np_sw)
    {
        np_w = NULL;
        return 0;
    }
    uint8_t* s = np_add(pg, np_w);
    if (s)
    {
        uint8_t v[16] = {0};
        v[0] = 2;
        de_call(s, "SetHorizontalAlignment", v);
        de_call(s, "SetVerticalAlignment", v);
    }
    np_bb = np_make("/Game/TWDMP/WBP_MPBansBtn.WBP_MPBansBtn_C", pc);
    np_home(f);
    np_row = np_make("/Game/TWDMP/WBP_MPNetRow.WBP_MPNetRow_C", pc);
    uint8_t* rows = np_up(np_up(de_member(f, "ChkFF")));
    np_slot(np_add(rows, np_row), 0, 8, 0);
    return 1;
}

static void np_bans(void)
{
    np_bn = 0;
    wchar_t p[MAX_PATH];
    bans_path(p);
    FILE* f = _wfopen(p, L"rb");
    if (!f)
        return;
    char ln[96];
    int two = 0;
    while (fgets(ln, sizeof ln, f))
    {
        ln[strcspn(ln, "\r\n")] = 0;
        char* t = strchr(ln, ' ');
        if (t)
            *t++ = 0;
        if (!valid_id(ln))
            continue;
        int pu = !strncmp(ln, "0002", 4) && strlen(ln) == 32, at = -1;
        if (t && t[0])
        {
            for (int i = 0; i < np_bn; i++)
                if (!strcmp(np_b[i].tag, t))
                    at = i;
        }
        else if (pu && two && np_bn && !np_b[np_bn - 1].tag[0])
            at = np_bn - 1;
        two = !t && !pu;
        if (at < 0)
        {
            if (np_bn >= 64)
                continue;
            at = np_bn++;
            memset(&np_b[at], 0, sizeof np_b[at]);
            snprintf(np_b[at].tag, 48, "%s", t ? t : "");
        }
        if (np_b[at].n < 4)
            snprintf(np_b[at].id[np_b[at].n++], 48, "%s", ln);
    }
    fclose(f);
}

static void np_unban(int k)
{
    if (k < 0 || k >= np_bn)
        return;
    wchar_t p[MAX_PATH], n[MAX_PATH + 8];
    bans_path(p);
    _snwprintf(n, MAX_PATH + 8, L"%ls.new", p);
    FILE *f = _wfopen(p, L"rb"), *o = f ? _wfopen(n, L"wb") : NULL;
    if (!o)
    {
        if (f)
            fclose(f);
        return;
    }
    char ln[96], id[96];
    int gone = 0;
    while (fgets(ln, sizeof ln, f))
    {
        snprintf(id, sizeof id, "%s", ln);
        id[strcspn(id, "\r\n ")] = 0;
        int hit = 0;
        for (int i = 0; i < np_b[k].n; i++)
            if (!strcmp(np_b[k].id[i], id))
                hit = 1;
        if (hit)
            gone++;
        else
            fputs(ln, o);
    }
    fclose(f);
    fclose(o);
    if (!MoveFileExW(n, p, MOVEFILE_REPLACE_EXISTING))
    {
        return;
    }
    char* s = strchr(np_b[k].tag, ' ');
    plog("%s is not banned anymore", s ? s + 1 : "A player");
}

static void np_list(void)
{
    if (np_first >= np_bn)
        np_first = np_bn ? (np_bn - 1) / 5 * 5 : 0;
    hm_vis(np_w, "TxtBanNone", np_bn ? 1 : 3);
    hm_vis(np_w, "BtnBanMore", np_bn > 5 ? 0 : 2);
    for (int i = 0; i < 7; i++)
    {
        char r[16], t[16];
        snprintf(r, 16, "BanRow%d", i);
        snprintf(t, 16, "TxtBan%d", i);
        int k = np_first + i;
        int on = k < np_bn && i < 5;
        hm_vis(np_w, r, on ? 4 : 1);
        if (!on)
            continue;
        char* s = strchr(np_b[k].tag, ' ');
        hm_text(de_member(np_w, t), s && s[1] ? s + 1 : "Unknown Player");
    }
}

static int np_say;

static void np_words(const char* a, const char* b, const char* c, const char* d, int ok)
{
    uint8_t* vb = np_up(np_up(np_up(de_member(np_w, "BtnNjNo"))));
    if (!vb)
        return;
    {
        static const float ht[3] = {210, 70, 130};
        for (int i = 0; i < 3; i++)
        {
            uint8_t* x = pb_child(vb, i + 1);
            uint8_t q[16] = {0};
            float h = ok && i ? 10 : ht[i];
            memcpy(q, &h, 4);
            if (x)
            {
                de_call(x, "SetMinDesiredHeight", q);
                de_call(x, "SetMaxDesiredHeight", q);
            }
        }
    }
    hm_text(pb_child(vb, 0), a);
    hm_text(pb_child(pb_child(vb, 1), 0), b);
    hm_text(pb_child(pb_child(vb, 2), 0), c);
    hm_text(pb_child(pb_child(vb, 3), 0), d);
    hm_btn(np_w, "BtnNjNo", ok ? "OK" : "Cancel");
    np_see(np_up(de_member(np_w, "BtnNjYes")), ok ? 1 : 4);
    np_see(np_up(de_member(np_w, "BtnNjRelay")), ok ? 1 : 4);
}

static void np_settings(int came)
{
    static DWORD t;
    static int box = -1, shut = -1;
    DWORD now = GetTickCount();
    if (!np_row || !obj_alive(np_row) || g_slot < 1 || g_slot > 6)
        return;
    uint8_t* c = de_member(np_row, "ChkP2P");
    if (came && c)
        hm_vis(c, "Text", 1);
    if (c && obj_alive(c))
    {
        uint8_t* x = de_member(c, "CheckBox_0");
        c = x ? x : de_member(c, "CheckBox");
    }
    else
        c = NULL;
    if (!c || !obj_alive(c))
    {
        return;
    }
    int lock = ss_locked();
    uint8_t q[16] = {0};
    if (came || lock != shut)
    {
        shut = lock;
        box = g_ss[g_slot].net;
        q[0] = (uint8_t)box;
        de_call(c, "SetIsChecked", q);
        q[0] = !lock;
        de_call(c, "SetIsEnabled", q);
        float o = lock ? .45f : 1;
        memset(q, 0, 16);
        memcpy(q, &o, 4);
        de_call(np_row, "SetRenderOpacity", q);
        hm_text(de_member(np_row, "LblP2P"), lock ? "P2P (only before the server starts)" : "P2P (players can find out IP addresses)");
        t = now;
        return;
    }
    int on = kb_ask(c, "IsChecked");
    if (on != box && !lock)
    {
        box = on;
        ss_net(on);
    }
}

static void np_low(char** f)
{
    uint8_t* me = gu_pawn();
    if (!g_client || !me)
        return;
    uint8_t* o = ni_get(actor_world(me), (uint32_t)strtoul(f[2], NULL, 10));
    if (!o || !obj_alive(o) || !cb_is(o, "BP_Flashlight_C"))
        return;
    static int rb;
    if (!rb)
        rb = cb_prop(o, "bRechargable");
    if (rb <= 0)
        return;
    static int pw, on;
    if (!pw)
    {
        pw = cb_prop(o, "bPowered");
        on = cb_prop(o, "bSwitchedOn");
    }
    int v = atoi(f[3]) & 7, was = o[rb] != 0;
    o[rb] = v & 1;
    if (pw > 0)
        o[pw] = v >> 1 & 1;
    if (on > 0)
        o[on] = v >> 2 & 1;
    if (was != (v & 1) && wk_owner(o) == me)
        plog("Your flashlight %s", v & 1 ? "ran out, shake it" : "is charged");
}

static void np_lows(void)
{
    static struct
    {
        uint8_t* o;
        int v;
        DWORD t;
    } l[8];

    static DWORD t;
    static int rb;
    DWORD now = GetTickCount();
    if (!g_hosting || g_solo || !cb_names || now - t < 250)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("BP_Flashlight_C", 1))))
    {
        if (!obj_alive(o) || actor_world(o) != actor_world(me))
            continue;
        uint8_t* w = wk_owner(o);
        if (!w || w == me || !obj_alive(w) || !cb_is(w, "TWDPlayerCharacter"))
            continue;
        if (!rb)
            rb = cb_prop(o, "bRechargable");
        if (rb <= 0)
            return;
        int k = -1, f = -1;
        for (int j = 0; j < 8; j++)
        {
            if (l[j].o == o)
                k = j;
            else if (!l[j].o || !obj_alive(l[j].o))
                f = j;
        }
        if (k < 0)
        {
            if (f < 0)
                continue;
            k = f;
            l[k].o = o;
            l[k].v = 2;
            l[k].t = now;
        }
        int v = (o[rb] != 0) | (fo_flag(o, "IsPowered") == 1) << 1 | (fo_flag(o, "IsSwitchedOn") == 1) << 2;
        if (v == l[k].v && !(v & 1 && now - l[k].t > 3000))
            continue;
        uint32_t id = ni_of(o);
        if (!id)
            continue;
        l[k].v = v;
        l[k].t = now;
        char m[60];
        snprintf(m, 60, "V|b|%u|%d|0", id, v);
        tk_post(m);
    }
}

static int np_tw;
static int fx_on;
static int nu_on, nd_on;

static void np_busy(void)
{
    static DWORD t;
    static int was;
    DWORD now = GetTickCount();
    if (now - t < 100)
        return;
    t = now;
    int in = join_busy() && g_join_state != 1, open = in ? 9 : g_code[0] ? g_lb_slot : 0;
    if (!open && !was)
        return;
    was = open;
    static const char* const n[5] = {"BtnSlot1", "BtnSlot2", "BtnSlot3", "BtnTrial", "BtnServers"};
    for (int i = 0; i < 5; i++)
    {
        uint8_t* b = de_member(np_f, n[i]);
        if (!b || !obj_alive(b))
            continue;
        int ok = !open || (!in && (i == 4 || (i < 3 ? open == i + 1 : open > 3)));
        uint8_t q[16] = {0};
        q[0] = (uint8_t)ok;
        de_call(b, "SetIsEnabled", q);
        float o = ok ? 1.f : .4f;
        memset(q, 0, 16);
        memcpy(q, &o, 4);
        de_call(b, "SetRenderOpacity", q);
    }
}

static void np_veil(int on)
{
    static uint8_t* w;
    static int was;
    uint8_t* f = on ? np_f : w;
    if (!on && !was)
        return;
    if (f && obj_alive(f) && (on != was || f != w))
    {
        float v = on ? 0.f : 1.f;
        uint8_t q[16] = {0};
        memcpy(q, &v, 4);
        de_call(f, "SetRenderOpacity", q);
    }
    w = on ? f : NULL;
    was = on;
}

static void np_open(void)
{
    if (!cb_names || g_hosting || g_client || g_solo)
        return;
    uint8_t* g = kb_front();
    if (!g || !obj_alive(g))
        return;
    if (g != np_f)
    {
        np_f = g;
        np_w = NULL;
    }
    if (!np_w || !obj_alive(np_w))
        np_veil(1);
}

static void gf_tick(void);

static void np_tick(void)
{
    gf_tick();

    np_lows();
    static int last = -1, tries;
    static DWORD ft;
    if (!g_mp_open || !cb_names || kb_mode || g_hosting || g_client || g_solo)
    {
        last = -1;
        if (g_hosting || g_client || g_solo)
            np_hid = 0, np_f = np_w = np_row = np_bb = NULL;
        return;
    }
    DWORD now = GetTickCount();
    if (now - g_mp_open_t > 1500)
        np_veil(0);
    if (!np_f || !obj_alive(np_f) || now - ft > ((!np_w || !obj_alive(np_w)) && now - g_mp_open_t < 1500 ? 0u : 1000u))
    {
        ft = now;
        uint8_t* g = kb_front();
        if (g != np_f)
        {
            np_f = g;
            np_w = NULL;
            last = -1;
            tries = 0;
        }
        if (!np_f)
            return;
        if ((!np_w || !obj_alive(np_w)) && now - g_mp_open_t < 1500)
            np_veil(1);
    }
    uint8_t* pg = de_member(np_f, "Pages");
    if (!pg || !obj_alive(pg))
        return;
    if (!np_w || !obj_alive(np_w))
    {
        if (tries >= 3 || now - g_mp_open_t < 200)
            return;
        tries++;
        if (!np_build(np_f, pg))
        {
            np_veil(0);
            return;
        }
    }
    {
        uint8_t* up = np_up(np_f);
        uint8_t q[32] = {0};
        int shown = up && de_call(up, "GetActiveWidget", q) ? *(uint8_t**)q == np_f : up != NULL && kb_ask(np_f, "IsVisible");
        np_logos(shown);
        if (!shown && np_two)
            np_turn(0);
    }
    np_busy();
    int ix = kb_index(pg), came = ix != last, was = last;
    last = ix;
    uint8_t q[32] = {0};
    de_call(pg, "GetActiveWidget", q);
    int mine = *(uint8_t**)q == np_w;
    if (g_np_msg && ix >= 0 && !(mine && np_index() == 1))
    {
        static const char* const t[4] = {"The host has closed the server.", "You were banned from the server.",
                                         "You were kicked from the server.", "Your server is saved. Continue it to try again."};
        int m = (int)InterlockedExchange(&g_np_msg, 0);
        np_words(m > 3 ? "The story did not load" : m > 1 ? "You left the server" : "Server Closed", t[m - 1], " ", " ", 1);
        np_say = 1;
        np_show(pg, 1, 0);
        last = kb_index(pg);
        return;
    }
    if (g_np_ask == 1 && !(mine && np_index() == 1 && !np_say))
    {
        np_say = 0;
        np_words("This server uses P2P",
                 "Joining directly connects you straight to the host. It can be smoother, but the host can find out your IP address and "
                 "you can find out theirs.",
                 "Only join directly if you trust the host.", "Use Relay keeps your IP address hidden. You can still play in this server.",
                 0);
        InterlockedExchange(&g_np_ask, 2);
        np_show(pg, 1, 3);
        last = kb_index(pg);
        return;
    }
    if (!mine)
    {
        if (came && ((was == 1 && ix == 6) || (was == 0 && ix == 16)) && g_slot >= 1 && g_slot <= 6)
        {
            np_show(pg, 0, ix);
            last = kb_index(pg);
            return;
        }
        if (ix == 0 && np_bk)
        {
            static int lab;
            if (came || !lab)
            {
                lab = 1;
                hm_btn(np_bk, "BtnBans", "Back");
                hm_btn(np_op[0], "BtnBans", "Play");
                hm_btn(np_op[1], "BtnBans", "Manage");
                np_veil(0);
            }
            static int mem = -1;
            int im = join_busy() && g_join_state != 1;
            if (came || im != mem)
            {
                mem = im;
                hm_btn(np_f, "BtnJoin", im ? "Rejoin or Leave" : "Join Game");
            }
            if (np_two)
            {
                if (np_hit(np_bk, "BtnBans"))
                    np_turn(0);
            }
            else
                for (int i = 0; i < 2; i++)
                    if (np_hit(np_op[i], "BtnBans"))
                    {
                        np_turn(i + 1);
                        break;
                    }
        }
        if (ix == 0 && np_bb && np_hit(np_bb, "BtnBans"))
        {
            np_first = 0;
            np_bans();
            np_list();
            np_show(pg, 2, 0);
            last = kb_index(pg);
            return;
        }
        if (ix == 10)
            np_settings(came);
        return;
    }
    int sub = np_index();
    if (sub == 0)
    {
        int r = np_hit(np_w, "BtnNetRelay"), d = np_hit(np_w, "BtnNetP2P");
        if (r || d)
        {
            ss_net(d);
            np_page(pg, np_back);
            last = np_back;
        }
        else if (np_hit(np_w, "BtnNetBack"))
        {
            np_page(pg, np_back == 16 ? 0 : 1);
        }
    }
    else if (sub == 1 && np_say)
    {
        if (np_hit(np_w, "BtnNjNo"))
        {
            np_say = 0;
            np_page(pg, 0);
        }
    }
    else if (sub == 1)
    {
        int y = np_hit(np_w, "BtnNjYes"), r = np_hit(np_w, "BtnNjRelay"), n = np_hit(np_w, "BtnNjNo");
        if (y || r)
        {
            InterlockedExchange(&ev_cl_yes, y != 0);
            InterlockedExchange(&g_np_ask, 3);
            np_page(pg, 3);
        }
        else if (n || !join_busy())
        {
            if (n)
                join_leave();
            InterlockedExchange(&g_np_ask, 0);
            np_page(pg, 3);
        }
    }
    else if (sub == 2)
    {
        for (int i = 0; i < 7; i++)
        {
            char b[16];
            snprintf(b, 16, "BtnUnban%d", i);
            if (np_first + i < np_bn && np_hit(np_w, b))
            {
                np_unban(np_first + i);
                np_bans();
                np_list();
                return;
            }
        }
        if (np_hit(np_w, "BtnBanMore"))
        {
            np_first = np_first + 5 < np_bn ? np_first + 5 : 0;
            np_list();
        }
        else if (np_hit(np_w, "BtnBanBack"))
            np_page(pg, 0);
    }
}
