// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define NS_B 32
#define NS_Y 10
#define NS_F 16
static const char* const ns_b[NS_B] = {"bIsRevolver",
                                       "bIsArmed",
                                       "bIsInCombat",
                                       "bEnableAO",
                                       "bShouldStrafe",
                                       "bIsCrouching",
                                       "bIsCover",
                                       "bIsCoverHigh",
                                       "bIsCoverRight",
                                       "bIsCoverStepOut",
                                       "bIsCoverReadyFire",
                                       "bIsProne",
                                       "bIsHeadTracking",
                                       "bEnableHeadLook",
                                       "bIsInIdleState",
                                       "EnableIkHandGunRotation",
                                       "bArmedHandsTogether",
                                       "bNotFiring",
                                       "bIsMobile",
                                       "bADS_to_Low",
                                       "bIsThreaten",
                                       "IsInFleeMovement",
                                       "bCowerCringeFace_Plus",
                                       "bNeedsTurn",
                                       "bIsExecutingAttackMove",
                                       "bIsTurnInPlaceA",
                                       "bTurning",
                                       "bReadyToFire",
                                       "bTargetIsPlayer",
                                       "bMovingBackwards",
                                       "bCurrentWeaponLowAnimStateRule",
                                       "bIsAnyMontagePlaying"};
static const char* const ns_y[NS_Y] = {"WeaponType",
                                       "Gender",
                                       "PistolLowIdleVariant",
                                       "RifleLowIdleVariant",
                                       "ShotgunLowIdleVariant",
                                       "DesiredStance",
                                       "GroundMovementType",
                                       "CurrentCharacterBehavior",
                                       "CharacterPose",
                                       "CharacterEmotion"};
static uint8_t* ns_cls;
static int ns_pb[NS_B], ns_mb[NS_B], ns_py[NS_Y], ns_pf[NS_F], ns_nf, ns_look, ns_po[2], ns_pd[4], ns_spd, ns_ab;
static uint8_t* ns_bf;

static int ns_be(uint8_t* o)
{
    static int at;
    if (!at)
        at = cb_prop(o, "CurrentBehavior");
    return at;
}

typedef struct
{
    uint8_t* o;
    uint32_t id, bits;
    uint8_t y[NS_Y];
    float f[NS_F], at[NS_F], look[3], d[4];
    uint8_t* tn[2];
    DWORD t;
    int fresh, beh;
    uint8_t* an;
} NsOne;

static NsOne ns[64];
static uint8_t* wj_find(const char* n);
static uint8_t* wj_anim(uint8_t* o);

static void ns_map(uint8_t* an)
{
    uint8_t* c = *(uint8_t**)(an + 0x10);
    if (c == ns_cls)
        return;
    ns_cls = c;
    ns_spd = -1;
    ns_ab = cb_prop(an, "CharacterBehavior");
    ns_bf = de_method(an, "BlueprintUpdateAnimation");
    memset(ns_pb, 0, sizeof ns_pb);
    memset(ns_py, 0, sizeof ns_py);
    ns_nf = ns_look = 0;
    ns_po[0] = cb_prop(an, "BP_TurnInPlace_A");
    ns_po[1] = cb_prop(an, "BP_TurnInPlace_B");
    ns_pd[0] = cb_prop(an, "BP_TurnInPlaceDegrees_A");
    ns_pd[1] = cb_prop(an, "BP_TurnInPlaceDegrees_B");
    ns_pd[2] = cb_prop(an, "BP_Direction");
    ns_pd[3] = cb_prop(an, "BP_StrafeDirection");
    char n[90], t[60], l[400] = "";
    int q = 0;
    for (; !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
    {
        if (!strcmp(cb_name(c, n), "AnimInstance"))
            break;
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
        {
            cb_name(p + 0x10, n);
            const char* s = !strncmp(n, "BP_", 3) ? n + 3 : n;
            uint64_t k = **(uint64_t**)(p + 8);
            uint8_t tt[0x20] = {0};
            memcpy(tt + 0x18, &k, 8);
            cb_name(tt, t);
            int at = *(int32_t*)(p + 0x4C);
            if (!strcmp(t, "BoolProperty"))
            {
                for (int i = 0; i < NS_B; i++)
                    if (!ns_pb[i] && !strcmp(s, ns_b[i]))
                    {
                        ns_pb[i] = at + p[0x79];
                        ns_mb[i] = p[0x7A];
                    }
            }
            else if (!strcmp(t, "ByteProperty") || !strcmp(t, "EnumProperty"))
            {
                for (int i = 0; i < NS_Y; i++)
                    if (!ns_py[i] && !strcmp(s, ns_y[i]))
                        ns_py[i] = at;
            }
            else if (!strcmp(t, "IntProperty"))
            {
                for (int i = 2; i < 5; i++)
                    if (!ns_py[i] && !strcmp(s, ns_y[i]))
                        ns_py[i] = at;
            }
            else if (!strcmp(t, "FloatProperty") && ns_nf < NS_F &&
                     ((strstr(s, "Aim") && (strstr(s, "Pitch") || strstr(s, "Yaw"))) || !strcmp(s, "TargetSpeed") ||
                      !strcmp(s, "HeadLookAtDirectionYaw") || !strcmp(s, "HeadLookAtDirectionPitch") ||
                      !strcmp(s, "AccelerationDirection") || !strcmp(s, "MovingDirectionOffset")) &&
                     (!strstr(s, "M") || !strcmp(s, "MovingDirectionOffset")))
            {
                if (!strcmp(s, "TargetSpeed"))
                    ns_spd = ns_nf;
                ns_pf[ns_nf++] = at;
                if (q < 330)
                    q += snprintf(l + q, 400 - q, "%s ", s);
            }
            else if (!strcmp(t, "StructProperty") && !strcmp(s, "CurrentLookAtLocation"))
                ns_look = at;
            else if (!strcmp(t, "StructProperty") && *(int32_t*)(p + 0x3C) == 12 && ns_nf < NS_F - 2 &&
                     (!strcmp(s, "AimOffset") || !strcmp(s, "IkHandGunRotation")))
            {
                for (int i = 0; i < 3; i++)
                    ns_pf[ns_nf++] = at + i * 4;
                if (q < 330)
                    q += snprintf(l + q, 400 - q, "%s(3) ", s);
            }
            else if (!strcmp(t, "StructProperty") && *(int32_t*)(p + 0x3C) == 8 && strstr(s, "Aim") && ns_nf < NS_F - 1)
            {
                ns_pf[ns_nf++] = at;
                ns_pf[ns_nf++] = at + 4;
                if (q < 330)
                    q += snprintf(l + q, 400 - q, "%s(2) ", s);
            }
        }
    }
    {
        uint64_t* vt = *(uint64_t**)an;
        uint8_t* wk = NULL;
        for (int i = 0; i < g_skn[SK_WALKER] && !wk; i++)
            wk = wj_anim(g_sk[SK_WALKER][i]);
        uint64_t* wv = wk ? *(uint64_t**)wk : NULL;
        int sl = -1;
        for (int i = 0; wv && i < 200; i++)
            if (wv[i] == (uint64_t)(uintptr_t)(g_base + 0x1F616A0))
                sl = i;
        char oc[80] = "-";
        if (ns_bf)
            cb_name(*(uint8_t**)(ns_bf + 0x20), oc);
    }
    int b = 0, y = 0;
    for (int i = 0; i < NS_B; i++)
        b += ns_pb[i] != 0;
    for (int i = 0; i < NS_Y; i++)
        y += ns_py[i] != 0;
}

static uint8_t* ns_anim(uint8_t* o)
{
    uint8_t* m = o && obj_alive(o) ? de_member(o, "Mesh") : NULL;
    uint8_t* a = m && obj_alive(m) ? de_member(m, "AnimScriptInstance") : NULL;
    char c[80];
    return a && obj_alive(a) && !strcmp(cb_name(*(uint8_t**)(a + 0x10), c), "ABP_Human_Male_C") ? a : NULL;
}

static void ns_read(uint8_t* a, NsOne* s)
{
    s->beh = s->o && ns_be(s->o) ? s->o[ns_be(s->o)] : 0;
    s->bits = 0;
    for (int i = 0; i < NS_B; i++)
        if (ns_pb[i] && (a[ns_pb[i]] & ns_mb[i]))
            s->bits |= 1u << i;
    for (int i = 0; i < NS_Y; i++)
        s->y[i] = ns_py[i] ? a[ns_py[i]] : 0;
    for (int i = 0; i < ns_nf; i++)
        s->f[i] = *(float*)(a + ns_pf[i]);
    if (ns_look)
        memcpy(s->look, a + ns_look, 12);
    for (int i = 0; i < 4; i++)
        s->d[i] = ns_pd[i] ? *(float*)(a + ns_pd[i]) : 0;
    for (int i = 0; i < 2; i++)
    {
        s->tn[i] = ns_po[i] ? *(uint8_t**)(a + ns_po[i]) : NULL;
    }
}

static NsOne* ns_slot(uint32_t id, uint8_t* o)
{
    int e = 0;
    for (int i = 0; i < 64; i++)
    {
        if (ns[i].id == id && ns[i].o == o)
            return &ns[i];
        if (!ns[i].o || !obj_alive(ns[i].o))
        {
            ns[i].o = NULL;
            e = i;
        }
        else if (ns[e].o && ns[i].t < ns[e].t)
            e = i;
    }
    memset(&ns[e], 0, sizeof ns[e]);
    ns[e].id = id;
    ns[e].o = o;
    return &ns[e];
}

static void ns_send(uint8_t* me, DWORD now)
{
    static DWORD t;
    static int part;
    if (now - t < 33)
        return;
    t = now;
    part = (part + 1) % 3;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 2)
        return;
    uint8_t* w = actor_world(me);
    int sent = 0;
    static int from[3];
    int cnt = (g_skn[SK_NPC] - part + 2) / 3, step = 0;
    for (; step < cnt && sent < 10; step++)
    {
        uint8_t* o = g_sk[SK_NPC][part + (from[part] + step) % cnt * 3];
        if (!obj_alive(o) || actor_world(o) != w || cb_is(o, "TWDPlayerCharacter") || wa_bit(o, "bHidden") == 1)
            continue;
        float *z = wa_loc(o), near1 = 1e9f;
        for (int j = 0; z && j < k; j++)
            if (l[j] != me)
            {
                float* c = wa_loc(l[j]);
                float d = c ? hn_gap(c, z) : 1e9f;
                if (d < near1)
                    near1 = d;
            }
        if (near1 > 7000 || tg_dead(o))
            continue;
        uint8_t* a = ns_anim(o);
        if (!a)
            continue;
        ns_map(a);
        uint32_t id = ni_of(o);
        if (!id)
            continue;
        NsOne *s = ns_slot(id, o), v = *s;
        ns_read(a, &v);
        int ch = v.bits != s->bits || v.beh != s->beh || memcmp(v.y, s->y, NS_Y);
        for (int f = 0; f < ns_nf && !ch; f++)
            if (fabsf(v.f[f] - s->f[f]) > 2.5f)
                ch = 1;
        if (!ch && (v.bits >> 12 & 3) && hn_gap(v.look, s->look) > 15)
            ch = 1;
        for (int j = 0; j < 2; j++)
            if (v.tn[j] != s->tn[j] || fabsf(v.d[j] - s->d[j]) > 8 || fabsf(v.d[j + 2] - s->d[j + 2]) > 8)
                ch = 1;
        if (!ch && s->t && now - s->t < 2500)
            continue;
        if (s->t && now - s->t < (near1 > 3000 ? 250 : 90))
            continue;
        *s = v;
        s->t = now;
        char m[460];
        int q = snprintf(m, 320, "V|n|%u|%X|", id, s->bits);
        for (int y = 0; y < NS_Y; y++)
            q += snprintf(m + q, 320 - q, "%02X", s->y[y]);
        q += snprintf(m + q, 320 - q, "|%.0f,%.0f,%.0f|", s->look[0], s->look[1], s->look[2]);
        for (int f = 0; f < ns_nf; f++)
            q += snprintf(m + q, 320 - q, f ? ",%.1f" : "%.1f", s->f[f]);
        q += snprintf(m + q, 460 - q, "|%.0f,%.0f,%.0f,%.0f", s->d[0], s->d[1], s->d[2], s->d[3]);
        for (int j = 0; j < 2; j++)
        {
            char tn[80] = "-";
            if (s->tn[j] && obj_alive(s->tn[j]))
                cb_name(s->tn[j], tn);
            q += snprintf(m + q, 460 - q, "|%.56s", tn);
        }
        snprintf(m + q, 460 - q, "|%d", s->beh);
        tk_post(m);
        sent++;
    }
    from[part] = cnt > 0 && step < cnt ? (from[part] + step) % cnt : 0;
}

static void ns_hear(char** f, int n)
{
    if (!g_client || n < 7)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint32_t id = (uint32_t)strtoul(f[2], NULL, 10);
    uint8_t* o = ni_get(actor_world(me), id);
    if (!o || !obj_alive(o) || cb_is(o, "TWDPlayerCharacter"))
        return;
    NsOne* s = ns_slot(id, o);
    int first = !s->t;
    uint32_t was = s->bits;
    uint8_t yo[NS_Y];
    memcpy(yo, s->y, NS_Y);
    s->bits = (uint32_t)strtoul(f[3], NULL, 16);
    for (int i = 0; i < NS_Y && f[4][i * 2] && f[4][i * 2 + 1]; i++)
    {
        char h[3] = {f[4][i * 2], f[4][i * 2 + 1], 0};
        s->y[i] = (uint8_t)strtoul(h, NULL, 16);
    }
    sscanf(f[5], "%f,%f,%f", &s->look[0], &s->look[1], &s->look[2]);
    char* p = f[6];
    for (int i = 0; i < NS_F && *p; i++)
    {
        s->f[i] = strtof(p, &p);
        if (*p == ',')
            p++;
    }
    if (n >= 10)
    {
        sscanf(f[7], "%f,%f,%f,%f", &s->d[0], &s->d[1], &s->d[2], &s->d[3]);
        for (int i = 0; i < 2; i++)
            s->tn[i] = wj_find(f[8 + i]);
    }
    s->beh = n >= 11 ? atoi(f[10]) : -1;
    s->t = GetTickCount();
    if (first || memcmp(yo, s->y, 5) || ((was ^ s->bits) & 3))
        s->fresh = 1;
}

static void ns_apply(uint8_t* me, DWORD now)
{
    uint8_t* w = actor_world(me);
    for (int i = 0; i < 64; i++)
    {
        NsOne* s = &ns[i];
        if (!s->o || !s->t || now - s->t > 8000)
            continue;
        if (!obj_alive(s->o) || actor_world(s->o) != w)
        {
            s->o = NULL;
            continue;
        }
        if (tg_dead(s->o))
            continue;
        uint8_t* a = ns_anim(s->o);
        if (!a)
            continue;
        ns_map(a);
        for (int b = 0; b < NS_B; b++)
            if (ns_pb[b])
            {
                if (s->bits >> b & 1)
                    a[ns_pb[b]] |= ns_mb[b];
                else
                    a[ns_pb[b]] &= ~ns_mb[b];
            }
        for (int y = 0; y < NS_Y; y++)
            if (ns_py[y])
                a[ns_py[y]] = s->y[y];
        if (s->beh >= 0 && ns_be(s->o))
            s->o[ns_be(s->o)] = (uint8_t)s->beh;
        for (int f = 0; f < ns_nf; f++)
        {
            float* q = &s->at[f];
            float d = s->f[f] - *q;
            if (f != ns_spd && fabsf(d) > 180)
                d -= d > 0 ? 360 : -360;
            *q += fabsf(d) > 120 ? d : d * .25f;
            if (*q != *q)
                *q = 0;
            if (f != ns_spd)
            {
                if (*q > 180)
                    *q -= 360;
                else if (*q < -180)
                    *q += 360;
            }
            *(float*)(a + ns_pf[f]) = *q;
        }
        s->an = a;
        if (ns_look)
            memcpy(a + ns_look, s->look, 12);
        for (int j = 0; j < 4; j++)
            if (ns_pd[j])
                *(float*)(a + ns_pd[j]) = s->d[j];
        for (int j = 0; j < 2; j++)
        {
            if (ns_po[j] && s->tn[j])
                *(uint8_t**)(a + ns_po[j]) = s->tn[j];
        }
        if (s->fresh)
        {
            s->fresh = 0;
            uint8_t z[16] = {0};
            int r = de_call(a, "ReassignAnimationsToVariables", z);
            static int said;
            uint8_t* id2 = de_member(a, "BP_CombatIdle");
            char c[80];
            if (said++ < 40)
            {
                if (id2 && obj_alive(id2))
                    cb_name(id2, c);
            }
        }
    }
}

static void ns_after(uint8_t* a)
{
    DWORD now = GetTickCount();
    NsOne* s = NULL;
    {
    }
    if (*(uint8_t**)(a + 0x10) != ns_cls)
        return;
    for (int i = 0; i < 64; i++)
        if (ns[i].an == a && ns[i].o)
        {
            s = &ns[i];
            break;
        }
    if (!s || !s->t || now - s->t > 8000 || !obj_alive(s->o) || tg_dead(s->o))
        return;
    if (ns_ab && s->beh >= 0)
        a[ns_ab] = (uint8_t)s->beh;
    for (int b = 0; b < NS_B; b++)
        if (ns_pb[b])
        {
            if (s->bits >> b & 1)
                a[ns_pb[b]] |= ns_mb[b];
            else
                a[ns_pb[b]] &= ~ns_mb[b];
        }
    for (int y = 0; y < NS_Y; y++)
        if (ns_py[y])
            a[ns_py[y]] = s->y[y];
    for (int f = 0; f < ns_nf; f++)
        *(float*)(a + ns_pf[f]) = s->at[f];
    for (int j = 0; j < 4; j++)
        if (ns_pd[j])
            *(float*)(a + ns_pd[j]) = s->d[j];
}

static void (*o_ManAnim)(uint8_t*, float);

static void h_ManAnim(uint8_t* a, float dt)
{
    o_ManAnim(a, dt);
    if (g_client && a && ns_cls && GetCurrentThreadId() == g_main_tid)
        ns_after(a);
}

static void ns_hook(void)
{
    static const uint8_t p[16] = {0x40, 0x55, 0x57, 0x48, 0x8D, 0xAC, 0x24, 0xB8, 0xE0, 0xFF, 0xFF, 0xB8, 0x48, 0x20, 0x00, 0x00};
    hook_fn("PeopleOfOthers", 0x1F3EFA0, p, 16, (void*)h_ManAnim, (void**)&o_ManAnim);
}

#define WN_B 15
#define WN_F 4
#define WN_O 5
static const char* const wj_nb[WN_B] = {"bIsFalling",   "bIsFallingOrLanded",     "bInLandingRecovery",  "bIsInAnyCombatRing",
                                        "bIsAggro",     "bIsFrustrated",          "bIsHeadTracking",     "bTurnInPlaceTrigger",
                                        "bTurnInPlace", "bIsFidgeting",           "bIsBreakingObstacle", "BP_bIsInCombatRing",
                                        "BP_bIsAggro",  "BP_bTurnInPlaceTrigger", "BP_bTurnInPlaceLeft"};
static const char* const wj_nf[WN_F] = {"BP_WalkAnimationBlendSpaceValue", "BP_TurnInPlaceAngle", "BP_AdditiveLeanAlpha",
                                        "BP_CurrentOuterRingAnimationStartPosition"};
static const char* const wj_no[WN_O] = {"BP_AdditiveLean", "BP_CurrentOuterRingAnimation", "BP_DoorBreakAnimation",
                                        "BP_CurrentEatingToIdleAnimation", "CurrentFidgetAnimation"};
static uint8_t* wj_cls;
static int wj_pb[WN_B], wj_mb[WN_B], wj_pf[WN_F], wj_po[WN_O], wj_set, wj_sex;

typedef struct
{
    uint8_t* o;
    uint32_t id, bits;
    uint8_t set, sex;
    float f[WN_F];
    uint8_t* an[WN_O];
    DWORD t, up;
    int vis, was;
} WnOne;

static WnOne wj[96];

static int wj_bool(uint8_t* c, const char* want, int* m)
{
    char n[90];
    for (; !CB_BAD(c); c = *(uint8_t**)(c + 0x40))
        for (uint8_t* p = *(uint8_t**)(c + 0x50); !CB_BAD(p); p = *(uint8_t**)(p + 0x20))
            if (!strcmp(cb_name(p + 0x10, n), want))
            {
                *m = p[0x7A];
                return *(int32_t*)(p + 0x4C) + p[0x79];
            }
    return 0;
}

static uint8_t* wj_anim(uint8_t* o)
{
    uint8_t* m = o && obj_alive(o) ? de_member(o, "Mesh") : NULL;
    uint8_t* a = m && obj_alive(m) ? de_member(m, "AnimScriptInstance") : NULL;
    if (!a || !obj_alive(a))
        return NULL;
    uint8_t* c = *(uint8_t**)(a + 0x10);
    if (c == wj_cls)
        return a;
    char n[80];
    if (strcmp(cb_name(c, n), "ABP_Walker_C"))
        return NULL;
    wj_cls = c;
    int b = 0, f = 0, k = 0;
    for (int i = 0; i < WN_B; i++)
    {
        wj_pb[i] = wj_bool(i < 3 ? *(uint8_t**)(o + 0x10) : c, wj_nb[i], &wj_mb[i]);
        b += wj_pb[i] != 0;
    }
    for (int i = 0; i < WN_F; i++)
        f += (wj_pf[i] = cb_prop(a, wj_nf[i])) != 0;
    for (int i = 0; i < WN_O; i++)
        k += (wj_po[i] = cb_prop(a, wj_no[i])) != 0;
    wj_set = cb_prop(a, "CurrentFallingAnimSet");
    wj_sex = cb_prop(a, "BP_Gender");
    return a;
}

static WnOne* wj_slot(uint32_t id, uint8_t* o)
{
    int e = 0;
    for (int i = 0; i < 96; i++)
    {
        if (wj[i].o == o && wj[i].id == id)
            return &wj[i];
        if (!wj[i].o || !obj_alive(wj[i].o))
        {
            wj[i].o = NULL;
            e = i;
        }
        else if (wj[e].o && wj[i].t < wj[e].t)
            e = i;
    }
    memset(&wj[e], 0, sizeof wj[e]);
    wj[e].o = o;
    wj[e].id = id;
    wj[e].vis = -1;
    return &wj[e];
}

static uint32_t wj_bits(uint8_t* o, uint8_t* a)
{
    uint32_t v = 0;
    for (int i = 0; i < WN_B; i++)
        if (wj_pb[i] && ((i < 3 ? o : a)[wj_pb[i]] & wj_mb[i]))
            v |= 1u << i;
    return v;
}

static uint8_t* wj_find(const char* n)
{
    static struct
    {
        char n[60];
        uint32_t h;
        uint8_t* o;
        DWORD t;
    } c[512];

    static int k;
    if (!n[0] || n[0] == '-')
        return NULL;
    DWORD now = GetTickCount();
    int e = -1;
    uint32_t h = 2166136261u;
    for (const char* q = n; *q; q++)
        h = (h ^ (uint8_t)*q) * 16777619u;
    for (int i = 0; i < 512; i++)
        if (c[i].h == h && !strcmp(c[i].n, n))
        {
            if (c[i].o ? obj_alive(c[i].o) : now - c[i].t < 20000)
                return c[i].o;
            e = i;
            break;
        }
    if (e < 0)
        e = k++ % 512;
    snprintf(c[e].n, 60, "%s", n);
    c[e].h = h;
    c[e].t = now;
    c[e].o = NULL;
    uint64_t want = gu_name(n);
    if (!want)
        return NULL;
    int i = 0;
    uint8_t* o;
    while ((o = gx_next(&i, CX("AnimationAsset", 1))))
        if (*(uint64_t*)(o + 0x18) == want && obj_alive(o))
        {
            c[e].o = o;
            break;
        }
    return c[e].o;
}

static uint8_t* bo_on[96];

static void bo_hook(void)
{
    static const uint8_t o[8] = {0x41, 0xC6, 0x80, 0x94, 0x0F, 0x00, 0x00, 0x01};
    uint32_t rva = 0x1FB8A8E;
    if (!verify("BonesFarAway", rva, o, 8))
        return;
    uint8_t* c = cave(80);
    int n = 0;
    memcpy(c, o, 8);
    n = 8;
    static const uint8_t a[7] = {0x57, 0x51, 0x48, 0x89, 0xF8, 0x48, 0xBF};
    memcpy(c + n, a, 7);
    n += 7;
    uint64_t t = (uint64_t)(uintptr_t)bo_on;
    memcpy(c + n, &t, 8);
    n += 8;
    static const uint8_t b[12] = {0xB9, 0x60, 0x00, 0x00, 0x00, 0xF2, 0x48, 0xAF, 0x59, 0x5F, 0x75, 0x08};
    memcpy(c + n, b, 12);
    n += 12;
    memcpy(c + n, o, 7);
    c[n + 7] = 0;
    n += 8;
    emit_absjmp(c + n, (uint64_t)(uintptr_t)(g_base + 0x1FB8AE8));
    int64_t d = c - (g_base + rva + 5);
    if (d > 0x7FFFFFFF || d < -0x7FFFFFFFLL)
        return;
    uint8_t j[8] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90};
    int32_t r = (int32_t)d;
    memcpy(j + 1, &r, 4);
    write_code(g_base + rva, j, 8);
}

static void bo_tick(uint8_t* me, DWORD now)
{
    static DWORD t;
    if (now - t < 200)
        return;
    t = now;
    uint8_t* l[8];
    int k = cb_players(me, l);
    uint8_t* w = actor_world(me);
    static uint8_t* near1[96];
    int n = 0;
    for (int s = 0; s < 2 && k > 1; s++)
        for (int i = 0; i < g_skn[s ? SK_WALKER : SK_NPC] && n < 96; i++)
        {
            uint8_t* o = g_sk[s ? SK_WALKER : SK_NPC][i];
            if (!obj_alive(o) || actor_world(o) != w || cb_is(o, "TWDPlayerCharacter") || tg_dead(o))
                continue;
            float* z = wa_loc(o);
            if (!z)
                continue;
            float far1 = s && !cb_is(o, "BP_TWD_Axeman_C") ? 500 : 3000;
            int ok = 0;
            for (int j = 0; j < k && !ok; j++)
                if (l[j] != me && obj_alive(l[j]) && hn_gap(wa_loc(l[j]), z) < far1)
                    ok = 1;
            if (ok)
                near1[n++] = o;
        }
    for (int i = 0; i < 96; i++)
    {
        int in = 0;
        for (int j = 0; j < n && !in; j++)
            in = near1[j] == bo_on[i];
        if (!in)
            bo_on[i] = NULL;
    }
    for (int j = 0; j < n; j++)
    {
        int e = -1;
        for (int i = 0; i < 96 && e < 0; i++)
            if (bo_on[i] == near1[j])
                e = i;
        for (int i = 0; i < 96 && e < 0; i++)
            if (!bo_on[i])
            {
                bo_on[i] = near1[j];
                e = i;
            }
    }
}

static void wj_see(uint8_t* o, WnOne* s, int on)
{
    uint8_t* m = de_member(o, "Mesh");
    static int at;
    if (m && !at)
        at = cb_prop(m, "VisibilityBasedAnimTickOption");
    if (!m || !at)
        return;
    if (on && s->vis < 0)
    {
        s->vis = m[at] ? m[at] : 1;
        if (m[at] > 1)
            m[at] = 1;
    }
    else if (!on && s->vis >= 0)
    {
        m[at] = (uint8_t)s->vis;
        s->vis = -1;
    }
}

static void wj_send(uint8_t* me, DWORD now)
{
    static DWORD t;
    static int part;
    if (now - t < 33)
        return;
    t = now;
    part = (part + 1) % 3;
    uint8_t* l[8];
    int k = cb_players(me, l);
    if (k < 2)
        return;
    uint8_t* w = actor_world(me);
    int sent = 0;
    for (int i = part; i < g_skn[SK_WALKER] && sent < 12; i += 3)
    {
        uint8_t* o = g_sk[SK_WALKER][i];
        if (!obj_alive(o) || actor_world(o) != w || wa_bit(o, "bHidden") == 1)
            continue;
        float *z = wa_loc(o), d1 = 1e9f;
        for (int j = 0; z && j < k; j++)
            if (l[j] != me)
            {
                float* c = wa_loc(l[j]);
                float d = c ? hn_gap(c, z) : 1e9f;
                if (d < d1)
                    d1 = d;
            }
        if (d1 > 6000)
            continue;
        uint32_t id = ni_of(o);
        uint8_t* a = id ? wj_anim(o) : NULL;
        if (!a)
            continue;
        WnOne* s = wj_slot(id, o);
        if (tg_dead(o))
        {
            wj_see(o, s, 0);
            continue;
        }
        uint32_t b = wj_bits(o, a);
        wj_see(o, s, (b & 7) != 0);
        if ((b & 6) != 6)
            s->up = 0;
        else if (!s->up)
            s->up = now;
        else if (now - s->up > 7000)
        {
            uint8_t q[16] = {0};
            de_call(o, "EndRecoverFromLanding", q);
            s->up = 0;
        }
        uint8_t set = wj_set ? a[wj_set] : 0, sex = wj_sex ? a[wj_sex] : 0;
        float f[WN_F];
        uint8_t* an[WN_O];
        for (int j = 0; j < WN_F; j++)
            f[j] = wj_pf[j] ? *(float*)(a + wj_pf[j]) : 0;
        for (int j = 0; j < WN_O; j++)
            an[j] = wj_po[j] ? *(uint8_t**)(a + wj_po[j]) : NULL;
        int fall = (b ^ s->bits) & 7, ring = b >> 3 & 1;
        int ch = !s->t || b != s->bits || set != s->set || sex != s->sex || fabsf(f[0] - s->f[0]) > .03f || an[0] != s->an[0] ||
                 (ring && an[1] != s->an[1]) || ((b >> 9 & 1) && an[4] != s->an[4]) || (b >> 7 & 3 && fabsf(f[1] - s->f[1]) > 8);
        if (!ch && now - s->t < 5000)
            continue;
        if (!fall && s->t && now - s->t < (d1 > 2500 ? 500 : 160))
            continue;
        s->bits = b;
        s->set = set;
        s->sex = sex;
        memcpy(s->f, f, sizeof f);
        memcpy(s->an, an, sizeof an);
        s->t = now;
        char m[420];
        int q = snprintf(m, 420, "V|K|%u|%X|%d,%d|", id, b, set, sex);
        for (int j = 0; j < WN_F; j++)
            q += snprintf(m + q, 420 - q, j ? ",%.2f" : "%.2f", f[j]);
        for (int j = 0; j < WN_O; j++)
        {
            char n[80] = "-";
            if (an[j] && obj_alive(an[j]))
                cb_name(an[j], n);
            q += snprintf(m + q, 420 - q, "|%.56s", n);
        }
        tk_post(m);
        sent++;
    }
}

static void wj_hear(char** f, int n)
{
    if (!g_client || n < 6 + WN_O)
        return;
    uint8_t* me = gu_pawn();
    if (!me)
        return;
    uint32_t id = (uint32_t)strtoul(f[2], NULL, 10);
    uint8_t* o = ni_get(actor_world(me), id);
    if (!o || !obj_alive(o) || !cb_is(o, "TWDWalkerAICharacter"))
        return;
    WnOne* s = wj_slot(id, o);
    int a = 0, b = 0;
    sscanf(f[4], "%d,%d", &a, &b);
    s->bits = (uint32_t)strtoul(f[3], NULL, 16);
    s->set = (uint8_t)a;
    s->sex = (uint8_t)b;
    sscanf(f[5], "%f,%f,%f,%f", &s->f[0], &s->f[1], &s->f[2], &s->f[3]);
    for (int i = 0; i < WN_O; i++)
        s->an[i] = wj_find(f[6 + i]);
    s->t = GetTickCount();
}

static void wj_put(WnOne* s, uint8_t* a)
{
    for (int i = 0; i < WN_B; i++)
        if (wj_pb[i])
        {
            uint8_t* q = (i < 3 ? s->o : a) + wj_pb[i];
            if (s->bits >> i & 1)
                *q |= wj_mb[i];
            else
                *q &= ~wj_mb[i];
        }
    if (wj_set)
        a[wj_set] = s->set;
    if (wj_sex)
        a[wj_sex] = s->sex;
    for (int i = 0; i < WN_F; i++)
        if (wj_pf[i])
            *(float*)(a + wj_pf[i]) = s->f[i];
    for (int i = 0; i < WN_O; i++)
        if (wj_po[i] && s->an[i])
            *(uint8_t**)(a + wj_po[i]) = s->an[i];
}

static void wj_after(uint8_t* a, uint8_t* o)
{
    if (!g_client || a == NULL || *(uint8_t**)(a + 0x10) != wj_cls)
        return;
    for (int i = 0; i < 96; i++)
        if (wj[i].o == o)
        {
            if (wj[i].t && GetTickCount() - wj[i].t < 12000)
                wj_put(&wj[i], a);
            return;
        }
}

static void wj_apply(uint8_t* me, DWORD now)
{
    uint8_t* w = actor_world(me);
    for (int i = 0; i < 96; i++)
    {
        WnOne* s = &wj[i];
        if (!s->o || !s->t || now - s->t > 12000)
            continue;
        if (!obj_alive(s->o) || actor_world(s->o) != w)
        {
            s->o = NULL;
            continue;
        }
        if (tg_dead(s->o))
            continue;
        uint8_t* a = wj_anim(s->o);
        if (a)
        {
            wj_put(s, a);
            wj_see(s->o, s, (s->bits & 7) != 0);
        }
    }
}

static void npm_tick(void);

static void ns_tick(void)
{
    npm_tick();
    uint8_t* me = gu_pawn();
    if (!cb_names || !me || g_solo)
        return;
    DWORD now = GetTickCount();
    if (g_hosting)
    {
        ns_send(me, now);
        wj_send(me, now);
        bo_tick(me, now);
    }
    else if (g_client)
    {
        ns_apply(me, now);
        wj_apply(me, now);
    }
}
