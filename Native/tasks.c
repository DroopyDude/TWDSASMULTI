// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

typedef void (*fnCxB)(uint8_t*, FStr*, uint8_t);
typedef void (*fnCxI)(uint8_t*, FStr*, int32_t);
typedef void (*fnCxF)(uint8_t*, FStr*, float);
typedef void (*fnCxS)(uint8_t*, FStr*, FStr*);
static fnCxB o_CxB;
static fnCxI o_CxI;
static fnCxF o_CxF;
static fnCxS o_CxS;

static struct
{
    char k[96], v[112];
    char t;
    DWORD at;
} tj_c[1024];

static int tj_cn, tj_ci = -1, tj_ti = -1;
static int ps_got;
static void ps_load(void);
static int tj_asked;
static DWORD tj_from;

static int tj_mp(void)
{
    return (g_hosting || g_client) && !g_solo;
}

static int tj_bp(void* ra)
{
    uintptr_t r = (uintptr_t)ra - (uintptr_t)g_base;
    return r > 0x221b400 && r < 0x221c100;
}

static int tj_plain(const char* s)
{
    for (; *s; s++)
        if (*s == '|' || (unsigned char)*s < 32 || (unsigned char)*s > 126)
            return 0;
    return 1;
}

static int tj_key(FStr* s, char* out, int n)
{
    const wchar_t* w = *(const wchar_t**)s;
    int l = *(int32_t*)((uint8_t*)s + 8);
    out[0] = 0;
    if (!w || l < 2 || l > n)
        return 0;
    for (int i = 0; i < l; i++)
    {
        if (w[i] > 126)
            return 0;
        out[i] = (char)w[i];
    }
    out[l - 1] = 0;
    return tj_plain(out);
}

static int tj_store(char t, const char* k, const char* v)
{
    int f = -1;
    for (int i = 0; i < tj_cn; i++)
        if (tj_c[i].t == t && !strcmp(tj_c[i].k, k))
        {
            f = i;
            break;
        }
    if (f >= 0 && !strcmp(tj_c[f].v, v))
        return 0;
    if (f < 0)
    {
        if (tj_cn >= 1024)
            return 0;
        f = tj_cn++;
    }
    snprintf(tj_c[f].k, 96, "%s", k);
    snprintf(tj_c[f].v, 112, "%s", v);
    tj_c[f].t = t;
    tj_c[f].at = GetTickCount();
    return 1;
}

static void tj_note(char t, const char* k, const char* v)
{
    if (g_client && (!tj_asked || GetTickCount() - tj_from < (v[0] == '0' ? 40000u : 14000u)))
        return;
    if (!tj_mp() || !k[0] || !tj_plain(v) || !tj_store(t, k, v))
        return;
    char m[260];
    snprintf(m, sizeof m, "C|%c|%s|%s", t, k, v);
    tk_post(m);
}

static __attribute__((noinline)) void h_CxB(uint8_t* p, FStr* k, uint8_t v)
{
    int b = tj_bp(__builtin_return_address(0));
    char n[96];
    if (b)
        tj_key(k, n, 96);
    o_CxB(p, k, v);
    if (b)
        tj_note('b', n, v ? "1" : "0");
}

static __attribute__((noinline)) void h_CxI(uint8_t* p, FStr* k, int32_t v)
{
    int b = tj_bp(__builtin_return_address(0));
    char n[96];
    if (b)
        tj_key(k, n, 96);
    o_CxI(p, k, v);
    if (b)
    {
        char s[20];
        snprintf(s, 20, "%d", v);
        tj_note('i', n, s);
    }
}

static __attribute__((noinline)) void h_CxF(uint8_t* p, FStr* k, float v)
{
    int b = tj_bp(__builtin_return_address(0));
    char n[96];
    if (b)
        tj_key(k, n, 96);
    o_CxF(p, k, v);
    if (b)
    {
        char s[40];
        snprintf(s, 40, "%.4f", v);
        tj_note('f', n, s);
    }
}

static __attribute__((noinline)) void h_CxS(uint8_t* p, FStr* k, FStr* v)
{
    int b = tj_bp(__builtin_return_address(0));
    char n[96], s[112];
    int ok = b && tj_key(k, n, 96) && tj_key(v, s, 112);
    o_CxS(p, k, v);
    if (ok)
        tj_note('s', n, s);
}

static int tj_bkey(const char* key)
{
    static char nm[256][64];
    static int n = -1;
    static DWORD t;
    if (n < 0)
    {
        DWORD now = GetTickCount();
        if (t && now - t < 5000)
            return 0;
        t = now;
        uint8_t* e = de_load_asset("/Game/Blueprints/Progression/TWDStoryBools.TWDStoryBools");
        uint8_t* k = de_object("Default__KismetNodeHelperLibrary");
        uint8_t* f = k ? de_method(k, "GetEnumeratorUserFriendlyName") : NULL;
        if (!e || !f)
        {
            return 0;
        }
        n = 0;
        for (int i = 1; i < 255; i++)
        {
            uint8_t p[64] = {0};
            memcpy(p + ob_at(f, "Enum"), &e, 8);
            p[ob_at(f, "EnumeratorValue")] = (uint8_t)i;
            o_PE(k, f, p);
            char a[96];
            if (tj_key((FStr*)(p + ob_at(f, "ReturnValue")), a, 64))
            {
                snprintf(nm[i], 64, "%s", a);
                n++;
            }
        };
        {
            static const int q[] = {1, 7, 35, 39, 64, 67, 72, 82, 83, 110, 111, 115, 122, 127, 128, 146, 151, 152};
        }
    }
    for (int i = 1; i < 255; i++)
        if (nm[i][0] && !strcmp(nm[i], key))
            return i;
    return 0;
}

static void tj_set(uint8_t* pr, char t, const char* key, const char* val)
{
    if (t == 'b')
    {
        int k = tj_bkey(key);
        uint8_t* sf = k ? de_method(pr, "SetStoryBool") : NULL;
        if (sf)
        {
            uint8_t z[64] = {0};
            z[ob_at(sf, "StoryKey")] = (uint8_t)k;
            z[ob_at(sf, "Value")] = val[0] == '1';
            o_PE(pr, sf, z);
            return;
        }
    }
    static const char* fn[4] = {"SetContextBool", "SetContextInt", "SetContextFloat", "SetContextString"};
    static const char* pn[4] = {"BoolValue", "IntValue", "FloatValue", "StringValue"};
    int i = t == 'b' ? 0 : t == 'i' ? 1 : t == 'f' ? 2 : t == 's' ? 3 : -1;
    uint8_t* f = i < 0 ? NULL : de_method(pr, fn[i]);
    if (!f)
        return;
    static wchar_t k[96], v[112];
    _snwprintf(k, 96, L"%hs", key);
    _snwprintf(v, 112, L"%hs", val);
    k[95] = v[111] = 0;
    FStr a = {k, (int32_t)wcslen(k) + 1, (int32_t)wcslen(k) + 1}, b = {v, (int32_t)wcslen(v) + 1, (int32_t)wcslen(v) + 1};
    uint8_t p[128] = {0};
    int o = ob_parm(f, "ContextKey"), q = ob_parm(f, pn[i]);
    if (o < 0 || q < 0)
    {
        return;
    }
    memcpy(p + o, &a, sizeof a);
    if (i == 0)
        p[q] = val[0] == '1';
    else if (i == 1)
    {
        int32_t x = atoi(val);
        memcpy(p + q, &x, 4);
    }
    else if (i == 2)
    {
        float x = (float)atof(val);
        memcpy(p + q, &x, 4);
    }
    else
        memcpy(p + q, &b, sizeof b);
    o_PE(pr, f, p);
}

#define TJ_S 40

typedef struct
{
    uint8_t* cls;
    char path[220];
    int n, seen;
    uint8_t* sc[TJ_S];
    uint8_t st[TJ_S];
    int32_t v[TJ_S];
} TjTask;

static TjTask tj_t[80];
static int tj_tn;
static uint8_t *tj_world, *tj_save;
static int tj_base;

static uint8_t* tj_list(int* n)
{
    uint8_t* pr = sl_prog();
    *n = 0;
    if (!pr || !obj_alive(pr))
        return NULL;
    uint8_t* s = ((uint8_t * (*)(uint8_t*))(g_base + 0x202CCB0))(pr);
    if (!s || !obj_alive(s))
        return NULL;
    int c = *(int32_t*)(s + 0x398);
    if (c < 0 || c > 200)
        return NULL;
    *n = c;
    tj_save = s;
    return *(uint8_t**)(s + 0x390);
}

static int tj_subs(uint8_t* task, uint8_t*** d)
{
    static int o;
    if (!o)
        o = cb_prop(task, "Subtasks");
    *d = NULL;
    if (!o)
        return 0;
    int n = *(int32_t*)(task + o + 8);
    *d = *(uint8_t***)(task + o);
    return !*d || n < 0 ? 0 : n > TJ_S ? TJ_S : n;
}

static TjTask* tj_find(uint8_t* cls)
{
    for (int i = 0; i < tj_tn; i++)
        if (tj_t[i].cls == cls)
            return &tj_t[i];
    return NULL;
}

static void tj_send(TjTask* s, const uint8_t* was)
{
    char m[1090], c[80];
    int l = snprintf(m, sizeof m, "J|%s|", s->path), h = l, k = 0;
    for (int i = 0; i < s->n; i++)
    {
        if (!s->st[i] || !s->sc[i])
            continue;
        int st = was && was[i] >= 2 && s->st[i] == 1 ? 4 : s->st[i];
        l += snprintf(m + l, sizeof m - l, "%s,%d,%d;", cb_name(s->sc[i], c), st, s->v[i]);
        k++;
        if (l > 960)
        {
            tk_post(m);
            l = h;
            m[l] = 0;
            k = 0;
        }
    }
    if (k || l == h)
        tk_post(m);
}

static int tj_take(TjTask* s, uint8_t* task)
{
    uint8_t** d;
    int n = tj_subs(task, &d), ch = n != s->n;
    s->n = n;
    for (int i = 0; i < n; i++)
    {
        uint8_t* q = d[i];
        uint8_t* c = q && obj_alive(q) ? *(uint8_t**)(q + 0x10) : NULL;
        uint8_t st = c ? q[0x58] : 0;
        int32_t v = c ? *(int32_t*)(q + 0x5C) : 0;
        if (s->sc[i] != c || s->st[i] != st || s->v[i] != v)
            ch = 1;
        s->sc[i] = c;
        s->st[i] = st;
        s->v[i] = v;
    }
    return ch;
}

static void tj_scan(int quiet)
{
    int n;
    uint8_t** a = (uint8_t**)tj_list(&n);
    static uint8_t* ls;
    if (!a && n)
        return;
    if (tj_save != ls)
    {
        ls = tj_save;
        quiet = 1;
    }
    if (n == 0 && tj_tn > 1)
        quiet = 1;
    for (int i = 0; i < tj_tn; i++)
        tj_t[i].seen = 0;
    for (int i = 0; a && i < n; i++)
    {
        uint8_t* t = a[i];
        if (!t || !obj_alive(t))
            continue;
        uint8_t* c = *(uint8_t**)(t + 0x10);
        TjTask* s = tj_find(c);
        int fresh = 0;
        if (!s)
        {
            if (tj_tn >= 80)
                continue;
            s = &tj_t[tj_tn++];
            memset(s, 0, sizeof *s);
            s->cls = c;
            tk_path(c, s->path, sizeof s->path);
            fresh = 1;
        }
        uint8_t was[TJ_S];
        memcpy(was, s->st, TJ_S);
        int ch = tj_take(s, t);
        s->seen = 1;
        if (!quiet && (fresh || ch) && s->path[0])
        {
            tj_send(s, was);
        }
    }
    for (int i = 0; i < tj_tn; i++)
        if (!tj_t[i].seen)
        {
            if (!quiet && tj_t[i].path[0])
            {
                char m[260];
                snprintf(m, sizeof m, "R|%s", tj_t[i].path);
                tk_post(m);
            }
            tj_t[i--] = tj_t[--tj_tn];
        }
}

static uint8_t* tj_class(const char* p)
{
    if (strncmp(p, "/Game/", 6) || strstr(p, "..") || strlen(p) > 200)
        return NULL;
    for (int i = 0; i < tj_tn; i++)
        if (!strcmp(tj_t[i].path, p))
            return tj_t[i].cls;
    uint8_t* c = de_load(p);
    char a[80];
    int ok = 0;
    uint8_t* q = c;
    for (int i = 0; q && i < 20; i++, q = *(uint8_t**)(q + 0x40))
        if (!strcmp(cb_name(q, a), "TWDTask"))
            ok = 1;
    return ok ? c : NULL;
}

static uint8_t* tj_local(uint8_t* cls)
{
    int n;
    uint8_t** a = (uint8_t**)tj_list(&n);
    for (int i = 0; a && i < n; i++)
        if (a[i] && obj_alive(a[i]) && *(uint8_t**)(a[i] + 0x10) == cls)
            return a[i];
    return NULL;
}

static void tj_pc(const char* fn, uint8_t* t, uint8_t* s, int v)
{
    uint8_t* pc = gu_pc();
    uint8_t* f = pc ? de_method(pc, fn) : NULL;
    if (!f)
    {
        return;
    }
    uint8_t p[64] = {0};
    int o = ob_parm(f, "Task");
    memcpy(p + o, &t, 8);
    o = ob_parm(f, "Subtask");
    if (o > 0)
        memcpy(p + o, &s, 8);
    o = ob_parm(f, "Value");
    if (o > 0)
        memcpy(p + o, &v, 4);
    o = ob_parm(f, "bNotifyPlayer");
    if (o > 0)
        p[o] = 1;
    o_PE(pc, f, p);
}

static uint8_t* ab_make(uint8_t* task);

static void tj_apply(const char* path, char* subs)
{
    uint8_t* c = tj_class(path);
    if (!c)
    {
        return;
    }
    uint8_t* t = tj_local(c);
    if (!t)
    {
        tj_pc("AddTask", c, NULL, 0);
        t = tj_local(c);
    }
    if (!t)
        return;
    char nm[80];
    for (char* s = strtok(subs, ";"); s; s = strtok(NULL, ";"))
    {
        char* c1 = strchr(s, ',');
        char* c2 = c1 ? strchr(c1 + 1, ',') : NULL;
        if (!c2)
            continue;
        *c1 = *c2 = 0;
        int st = atoi(c1 + 1), v = atoi(c2 + 1);
        if (!obj_alive(t))
            break;
        uint8_t** d;
        int n = tj_subs(t, &d);
        uint8_t* q = NULL;
        for (int i = 0; i < n; i++)
            if (d[i] && obj_alive(d[i]) && !strcmp(cb_name(*(uint8_t**)(d[i] + 0x10), nm), s))
                q = d[i];
        if (!q && !strcmp(s, "BP_Tower_03_Subtask_J_C"))
            q = ab_make(t);
        if (!q)
            continue;
        uint8_t* qc = *(uint8_t**)(q + 0x10);
        int cur = q[0x58], cv = *(int32_t*)(q + 0x5C);
        uint8_t z[32] = {0};
        if (st == 1 && cur == 0)
            de_call(q, "Start", z);
        if ((st == 1 && cur < 2) || (st == cur && cur == 1))
        {
            if (v > cv && v - cv < 1000)
                tj_pc("IncrementSubtaskValue", c, qc, v - cv);
        }
        else if (st == 4 && cur >= 2)
        {
            tj_pc("ResetSubtask", c, qc, 0);
            if (obj_alive(q) && q[0x58] == 0)
                de_call(q, "Start", z);
        }
        else if (st == 2 && cur != 2 && !(cur == 3 && g_hosting))
            tj_pc("CompleteSubtask", c, qc, 0);
        else if (st == 3 && cur != 3 && !(cur == 2 && g_hosting))
            tj_pc("FailSubtask", c, qc, 0);
        else
            continue;
    }
    t = tj_local(c);
    TjTask* s = tj_find(c);
    if (t && !s && tj_tn < 80)
    {
        s = &tj_t[tj_tn++];
        memset(s, 0, sizeof *s);
        s->cls = c;
        snprintf(s->path, sizeof s->path, "%s", path);
    }
    if (t && s)
        tj_take(s, t);
}

static fnExec o_GetB;

static void h_GetB(void* ctx, void* stack, void* res)
{
    int hit = 0;
    uint8_t* st = (uint8_t*)stack;
    if (tj_mp() || g_solo)
    {
        uint8_t* code = *(uint8_t**)(st + 0x20);
        uint8_t* loc = *(uint8_t**)(st + 0x28);
        if (code && loc && code[0] == 0)
        {
            uint8_t* pr = *(uint8_t**)(code + 1);
            if (pr)
            {
                FStr* k = (FStr*)(loc + *(int32_t*)(pr + 0x4C));
                if (k->d && k->n == 20 && !wcsncmp(k->d, L"ESB_SeenROTRMessage", 19))
                    hit = 1;
            }
        }
    }
    o_GetB(ctx, stack, res);
    if (hit && res)
    {
        *(uint8_t*)res = 1;
    }
}

static void nb_link(void)
{
    static uint8_t* f;
    if (f)
        return;
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 1500)
        return;
    t = now;
    f = de_find("GetContextBool", "TWDGameProgression");
    if (f && *(fnExec*)(f + 0xD8) != h_GetB)
    {
        o_GetB = *(fnExec*)(f + 0xD8);
        *(fnExec*)(f + 0xD8) = h_GetB;
    }
}

static struct
{
    uint8_t *pawn, *lvl;
    int back;
    DWORD t;
} rv_q[4];

static void rv_add(uint8_t* who, uint8_t* lvl, int back);
static int dc_dark;
static void dc_host(int on, int day, int nw);
static void dc_tick(DWORD now);
static void dc_move(const char* who, int k, int asleep);
static void dc_left(DWORD now);
static void tu_tick(DWORD now);
static uint8_t* dl_mm(uint8_t** gpo);
static int sl_day = -1, sl_new, sl_on;

static struct
{
    char who[40];
    DWORD t;
    int on;
} sh_z[8];

static struct
{
    uint8_t* y;
    DWORD t;
} sh_g[8];

static int sh_asleep(const char* who)
{
    for (int i = 0; i < 8; i++)
        if (sh_z[i].on && !strcmp(sh_z[i].who, who))
        {
            if (GetTickCount() - sh_z[i].t < 9000)
                return 1;
            sh_z[i].on = 0;
        }
    return 0;
}

static void sh_put(uint8_t* y, uint8_t* pw, int hide)
{
    static int yh, cc;
    if (!yh)
    {
        yh = ob_byte(y, "bHidden");
        cc = cb_prop(y, "Clones");
    }
    uint8_t q[16] = {0};
    if (ob_bool(y, yh) != hide)
    {
        q[0] = (uint8_t)hide;
        de_call(y, "SetActorHiddenInGame", q);
    }
    if (ob_bool(pw, yh) != hide)
    {
        memset(q, 0, 16);
        q[0] = (uint8_t)hide;
        de_call(pw, "SetActorHiddenInGame", q);
    }
    uint8_t** c = cc ? *(uint8_t***)(y + cc) : NULL;
    int n = cc ? *(int32_t*)(y + cc + 8) : 0;
    for (int i = 0; c && i < n && i < 24; i++)
        if (c[i] && obj_alive(c[i]) && ob_bool(c[i], yh) != hide)
        {
            memset(q, 0, 16);
            q[0] = (uint8_t)hide;
            de_call(c[i], "SetActorHiddenInGame", q);
        }
    for (int j = 0; j < 8; j++)
        if (g_tag[j].sync == y)
        {
            if (hide)
                nt_vis(&g_tag[j], 0);
            g_tag[j].bad = hide;
        }
}

static void sh_heard(const char* who, int on)
{
    int e = -1;
    for (int i = 0; i < 8; i++)
        if (!strcmp(sh_z[i].who, who))
            e = i;
    for (int i = 0; i < 8 && e < 0; i++)
        if (!sh_z[i].on)
            e = i;
    if (e < 0)
        e = 0;
    snprintf(sh_z[e].who, 40, "%s", who);
    sh_z[e].on = on;
    sh_z[e].t = GetTickCount();
}

static void sz_tick(DWORD now)
{
    static DWORD t;
    static int yh;
    if (now - t < 250 || en_on)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    for (int i = 0; i < g_skn[SK_SYNC]; i++)
    {
        uint8_t* y = g_sk[SK_SYNC][i];
        uint8_t* pw = obj_alive(y) && actor_world(y) == actor_world(me) ? de_member(y, "OwnerChar") : NULL;
        char nm[40] = "";
        if (!pw || pw == me || !obj_alive(pw) || !de_pawn_name(pw, nm))
            continue;
        if (!yh)
            yh = ob_byte(y, "bHidden");
        if (dc_dark || sh_asleep(nm))
        {
            sh_put(y, pw, 1);
            continue;
        }
        int k = -1;
        for (int j = 0; j < 8; j++)
            if (sh_g[j].y == y)
                k = j;
        if (!ob_bool(y, yh))
        {
            if (k >= 0)
                sh_g[k].y = NULL;
            continue;
        }
        for (int j = 0; j < 8 && k < 0; j++)
            if (!sh_g[j].y || !obj_alive(sh_g[j].y))
            {
                k = j;
                sh_g[j].y = y;
                sh_g[j].t = now;
            }
        if (k < 0 || now - sh_g[k].t < 700)
            continue;
        sh_g[k].y = NULL;
        sh_put(y, pw, 0);
        int slept = 0;
        for (int j = 0; j < 8; j++)
            if (!strcmp(sh_z[j].who, nm) && now - sh_z[j].t < 20000)
                slept = 1;
        if (!(slept))
            plog("%s could not be seen, shown again", nm);
    }
}

static void gr_do(char** f, int n);

static int tj_do(char* s)
{
    char ch = s[0];
    if (s[1] != '|' && s[1])
        return 0;
    if (ch != 'J' && ch != 'R' && ch != 'C' && ch != 'G' && ch != 'T' && ch != 'Z' && ch != 'V')
        return 0;
    if (ch == 'V')
    {
        char* v[24] = {0};
        int c = tk_split(s, v, 24);
        gr_do(v, c);
        return 1;
    }
    if (!tj_base)
        return 2;
    char keep[1100];
    snprintf(keep, sizeof keep, "%s", s);
    char* f[5];
    int n = tk_split(s, f, 5);
    if (ch == 'G')
    {
        if (g_hosting)
        {
            tj_ci = 0;
            tj_ti = 0;
        }
        return 1;
    }
    if (ch == 'Z')
    {
        if (g_client && n >= 3 && (f[2][0] == '0' || f[2][0] == '1'))
        {
            sh_heard(f[1], f[2][0] == '1');
            dc_host(f[2][0] == '1', n >= 5 ? atoi(f[3]) : -1, n >= 5 ? atoi(f[4]) : 0);
        }
        else if (g_hosting && n >= 3)
            dc_move(f[1], f[2][0] - '0', sl_on);
        return 1;
    }
    if (ch == 'T')
    {
        uint8_t *me = gu_pawn(), *l[8];
        int k = g_hosting && me && n >= 3 ? cb_players(me, l) : 0;
        char nm[40];
        for (int i = 0; i < k; i++)
            if (l[i] != me && de_pawn_name(l[i], nm) && !strcmp(nm, f[1]))
                rv_add(l[i], de_alive_of("CH2_Hub_Bus_DES_C"), f[2][0] == '1');
        return 1;
    }
    if (ch == 'J' && n >= 3)
        tj_apply(f[1], f[2]);
    if (ch == 'R' && n >= 2)
    {
        uint8_t* c = tj_class(f[1]);
        if (c && tj_local(c))
        {
            tj_pc("RemoveTask", c, NULL, 0);
        }
        for (int i = 0; i < tj_tn; i++)
            if (tj_t[i].cls == c)
            {
                tj_t[i] = tj_t[--tj_tn];
                break;
            }
    }
    if (ch == 'C' && n >= 4)
    {
        uint8_t* pr = sl_prog();
        if (!pr || strlen(f[2]) > 90 || strlen(f[3]) > 110)
            return 1;
        char t = f[1][0];
        if (!tj_store(t, f[2], f[3]))
            return 1;
        tj_set(pr, t, f[2], f[3]);
    }
    if (g_hosting)
        tk_post(keep);
    return 1;
}

static void rv_add(uint8_t* who, uint8_t* lvl, int back)
{
    DWORD now = GetTickCount();
    if (!lvl)
        return;
    for (int i = 0; i < 4; i++)
        if (rv_q[i].pawn == who && now - rv_q[i].t < 5000)
            return;
    for (int i = 0; i < 4; i++)
        if (!rv_q[i].pawn || now - rv_q[i].t > 5000)
        {
            rv_q[i].pawn = who;
            rv_q[i].lvl = lvl;
            rv_q[i].back = back;
            rv_q[i].t = now;
            char nm[40] = "";
            de_pawn_name(who, nm);
            break;
        }
}

static int rv_tele(uint8_t* o, uint8_t* f, uint8_t* parms)
{
    static uint64_t a, b;
    if (g_solo || !cb_names || f[0xB4] != 2)
        return 0;
    if (!a)
    {
        a = gu_name("BndEvt__CH2_Hub_Bus_DES_TriggerBox12_2_K2Node_ActorBoundEvent_8_ActorBeginOverlapSignature__DelegateSignature");
        b = gu_name("BndEvt__CH2_Hub_Bus_DES_TriggerBox13_5_K2Node_ActorBoundEvent_17_ActorBeginOverlapSignature__DelegateSignature");
    }
    uint64_t n = *(uint64_t*)(f + 0x18);
    if (n != a && n != b)
        return 0;
    uint8_t* who = *(uint8_t**)(parms + 8);
    uint8_t* me = gu_pawn();
    if (who == me)
    {
        if (g_client)
        {
            char nm[40] = "", m[60];
            de_pawn_name(me, nm);
            snprintf(m, sizeof m, "T|%s|%d", nm, n == b);
            tk_post(m);
        }
        return 0;
    }
    if (!g_hosting)
        return 1;
    uint8_t* l[8];
    int k = me ? cb_players(me, l) : 0;
    if (!cb_in(l, k, who))
        return 0;
    rv_add(who, o, n == b);
    return 1;
}

static void rv_tick(DWORD now)
{
    for (int i = 0; i < 4; i++)
        if (rv_q[i].pawn && rv_q[i].lvl && now - rv_q[i].t > 1450)
        {
            uint8_t *p = rv_q[i].pawn, *l = rv_q[i].lvl;
            rv_q[i].lvl = NULL;
            if (!obj_alive(p) || !obj_alive(l))
                continue;
            uint8_t* t = de_member(l, rv_q[i].back ? "ReturnToHubTarget_ExecuteUbergraph_CH2_Hub_Bus_DES_RefProperty"
                                                   : "ReserveBoatTargetPoint_ExecuteUbergraph_CH2_Hub_Bus_DES_RefProperty");
            float* c = t && obj_alive(t) ? wa_loc(t) : NULL;
            int r = c ? wa_put(p, c[0], c[1], c[2]) : -1;
        }
}

static uint8_t* sl_flask;

static void sl_say(int on)
{
    char nm[40] = "", m[90];
    if (!de_pawn_name(gu_pawn(), nm))
        return;
    if (on && sl_day >= 0)
        snprintf(m, sizeof m, "Z|%s|1|%d|%d", nm, sl_day, sl_new);
    else
        snprintf(m, sizeof m, "Z|%s|%d", nm, on);
    tk_post(m);
}

static int sl_clock(int* day)
{
    uint8_t* gp = NULL;
    uint8_t* mm = dl_mm(&gp);
    uint8_t r[16] = {0}, d[16] = {1};
    if (!mm || !gp || !de_call(mm, "GetTimeOfDay", r) || !de_call(gp, "GetCurrentDay", d))
        return -1;
    *day = *(int32_t*)(d + 4);
    return r[0];
}

static void sl_sleep(DWORD now)
{
    static DWORD t, st, rt;
    static uint8_t* sent;
    static int awayz, o, held, late, was, tod;
    static DWORD away;
    if (g_hosting)
        dc_left(now);
    if (!g_hosting || now - t < 200)
        return;
    t = now;
    uint8_t* me = gu_pawn();
    float* c = me ? wa_loc(me) : NULL;
    if (!c)
        return;
    if (sent)
    {
        if (c[0] > 40000.f && !awayz)
        {
            awayz = 1;
            away = now;
        }
        if (awayz && sl_day < 0)
        {
            int d = 0, q = sl_clock(&d);
            if (q >= 0 && (d != was || q != tod || now - away > 3000))
            {
                sl_day = d;
                sl_new = d != was;
                rt = 0;
            }
        }
        if (actor_world(me) != sent || (c[0] < 40000.f && ((awayz && now - st > 6000) || now - st > 25000)))
        {
            sent = NULL;
            sl_on = 0;
            sl_day = -1;
            late = 4;
            rt = 0;
        }
        else
        {
            if (now - rt > 2000)
            {
                rt = now;
                sl_say(1);
            }
            return;
        }
    }
    if (late && now - rt > 2000)
    {
        rt = now;
        late--;
        sl_say(0);
    }
    if (!sl_flask || !obj_alive(sl_flask) || actor_world(sl_flask) != tj_world)
    {
        static DWORD ft;
        if (now - ft < 4000)
            return;
        ft = now;
        sl_flask = de_alive_of("BP_Sleep_Flask_C");
        if (!sl_flask || actor_world(sl_flask) != tj_world)
        {
            sl_flask = NULL;
            return;
        }
    }
    if (!o)
        o = cb_prop(sl_flask, "bFinishedConsume");
    if (!o || !sl_flask[o])
    {
        held = 0;
        return;
    }
    if (held)
        return;
    held = 1;
    sent = actor_world(me);
    st = rt = now;
    awayz = late = 0;
    sl_day = -1;
    sl_on = 1;
    tod = sl_clock(&was);
    sl_say(1);
}

static void sv_tick(DWORD now);

static void tj_tick(void)
{
    static DWORD t;
    DWORD now = GetTickCount();
    if (now - t < 100)
        return;
    t = now;
    if (cb_names)
        nb_link();
    uint8_t* me = gu_pawn();
    if (!tj_mp())
    {
        tj_base = 0;
        tj_world = NULL;
        tj_tn = 0;
        tj_cn = 0;
        tj_ci = tj_ti = -1;
        return;
    }
    if (!me)
        return;
    rv_tick(now);
    sl_sleep(now);
    sz_tick(now);
    dc_tick(now);
    tu_tick(now);
    sv_tick(now);
    uint8_t* w = actor_world(me);
    if (w != tj_world)
    {
        tj_world = w;
        tj_base = 0;
        tj_from = now;
        tj_asked = 0;
        tj_tn = 0;
        ps_got = 0;
        int k = 0;
        for (int i = 0; i < tj_cn; i++)
            if (now - tj_c[i].at < 20000)
            {
                if (k != i)
                    tj_c[k] = tj_c[i];
                k++;
            }
        tj_cn = k;
        return;
    }
    if (g_client && !ps_got && now - tj_from > 900)
        ps_load();
    if (now - tj_from < 2500)
        return;
    if (!tj_base)
    {
        tj_tn = 0;
        tj_scan(1);
        tj_base = 1;
        return;
    }
    if (g_client && !tj_asked && now - tj_from > 5000)
    {
        tj_asked = 1;
        tk_post("G");
    }
    static DWORD st;
    if (now - st > 400)
    {
        st = now;
        tj_scan(0);
    }
    for (int i = 0; i < 4 && tk_oh - tk_ot < 12; i++)
    {
        if (tj_ti >= 0)
        {
            if (tj_ti < tj_tn)
            {
                tj_send(&tj_t[tj_ti++], NULL);
                continue;
            }
            tj_ti = -1;
        }
        if (tj_ci >= 0)
        {
            if (tj_ci < tj_cn)
            {
                char m[260];
                snprintf(m, sizeof m, "C|%c|%s|%s", tj_c[tj_ci].t, tj_c[tj_ci].k, tj_c[tj_ci].v);
                tj_ci++;
                tk_post(m);
                continue;
            }
            tj_ci = -1;
        }
        break;
    }
}

static void bd_sip(void);
static int bd_turn;
typedef void (*fnPsSave)(uint8_t*, uint8_t*);
static fnPsSave o_PsSave;
static uint8_t* ps_mine;

static void ps_note(void)
{
    if (g_solo || !(g_hosting || g_client) || !gu_pawn())
        return;
    uint8_t* pr = sl_prog();
    uint8_t* s = pr && obj_alive(pr) ? ((uint8_t * (*)(uint8_t*))(g_base + 0x202CCB0))(pr) : NULL;
    if (s && obj_alive(s))
        ps_mine = s;
}

static void ps_load(void)
{
    uint8_t* pr = sl_prog();
    uint8_t* s = pr && obj_alive(pr) ? ((uint8_t * (*)(uint8_t*))(g_base + 0x202CCB0))(pr) : NULL;
    uint8_t* f = pr ? de_method(pr, "InitializePlayerState") : NULL;
    if (!s || !obj_alive(s) || !f || !*(uint8_t**)(pr + 0x28))
        return;
    ps_got = 1;
    int was = *(int32_t*)(s + 0x408);
    uint8_t p[64] = {0};
    memcpy(p, &s, 8);
    o_PE(pr, f, p);
}

static void h_PsSave(uint8_t* ps, uint8_t* rec)
{
    if ((g_hosting || g_client) && !g_solo && ps_mine && ps != ps_mine)
    {
        return;
    }
    o_PsSave(ps, rec);
}

static void tj_hooks(void)
{
    static const uint8_t e[16] = {0x48, 0x89, 0x54, 0x24, 0x10, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x53, 0x56, 0x57, 0x41, 0x55};
    hook_fn("StoryKeep", 0x20D6BB0, e, 16, (void*)h_PsSave, (void**)&o_PsSave);
    static const uint8_t a[15] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x44, 0x88, 0x44, 0x24, 0x18, 0x48, 0x89, 0x4C, 0x24, 0x08},
                         b[15] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x44, 0x89, 0x44, 0x24, 0x18, 0x48, 0x89, 0x4C, 0x24, 0x08},
                         c[15] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20},
                         d[15] = {0x48, 0x89, 0x5C, 0x24, 0x20, 0x48, 0x89, 0x54, 0x24, 0x10, 0x48, 0x89, 0x4C, 0x24, 0x08};
    hook_fn("StoryBool", 0x2037290, a, 15, (void*)h_CxB, (void**)&o_CxB);
    hook_fn("StoryInt", 0x2037530, b, 15, (void*)h_CxI, (void**)&o_CxI);
    hook_fn("StoryFloat", 0x20377C0, c, 15, (void*)h_CxF, (void**)&o_CxF);
    hook_fn("StoryText", 0x2037A60, d, 15, (void*)h_CxS, (void**)&o_CxS);
}

static void st_stress(const char* a)
{
    static const char* m[] = {"CH2_Map_Master_GD_OldTown",
                              "CH2_Map_Master_GD_MVP",
                              "CH2_Map_Master_GD_Duplex",
                              "CH2_Map_Master_GD_BougieMafia",
                              "CH2_Map_Master_BY_School1",
                              "CH2_Map_Master_BY_Industrial1",
                              "CH2_Map_Master_BY_Industrial2",
                              "Map_Master_FQ_BourbonSt",
                              "Map_Master_DT_Approach",
                              "Map_Master_DT_Tower",
                              "CH2_Hub_MASTER",
                              "CH2_Map_Master_GD_Mansion"};
    static int on, i, n;
    static DWORD at;
    static int gap;
    if (a)
    {
        gap = 48;
        sscanf(a, "%d %d", &n, &gap);
        on = n > 0;
        i = 0;
        at = 0;
        return;
    }
    if (!on || !g_hosting || !gu_pawn())
        return;
    DWORD now = GetTickCount();
    if (at && now - at < (DWORD)gap * 1000)
        return;
    if (at)
    {
        uint8_t* l[8];
        int k = cb_players(gu_pawn(), l), w = 0;
        float far2 = 0;
        float* z = wa_loc(gu_pawn());
        for (int j = 0; j < k; j++)
        {
            float* c = wa_loc(l[j]);
            float d = c && z ? sqrtf((c[0] - z[0]) * (c[0] - z[0]) + (c[1] - z[1]) * (c[1] - z[1])) : -1;
            if (d > far2)
                far2 = d;
        }
        for (int j = 0; j < g_skn[SK_WALKER]; j++)
            if (obj_alive(g_sk[SK_WALKER][j]))
                w++;
    }
    if (i >= n)
    {
        on = 0;
        return;
    }
    at = now;
    de_mission(m[i++ % 12]);
}
