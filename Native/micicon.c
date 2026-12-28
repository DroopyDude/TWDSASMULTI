// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static uint8_t *ic_wid, *ic_img, *ic_comp, *ic_world, *ic_tex[5];
static int ic_shown = -1, ic_vr = -1;

static int ic_state(void)
{
    static float peak;
    static int last;
    if (!vo_up || vo_sending != 1 || g_dead_me || g_me.mic <= 0)
    {
        peak = 0;
        last = 0;
        return 0;
    }
    float v = g_mic_lvl * g_me.mic / 100.f;
    peak = v > peak * .8f ? v : peak * .8f;
    static const float up[3] = {170, 1200, 4000};
    int s = 1;
    for (int i = 0; i < 3; i++)
        if (peak > up[i] * (last > i + 1 ? .75f : 1.f))
            s = i + 2;
    last = s;
    return s;
}

static void ic_drop(void)
{
    uint8_t q[16] = {0};
    if (ic_wid && obj_alive(ic_wid))
        de_call(ic_wid, "RemoveFromParent", q);
    if (ic_comp && obj_alive(ic_comp))
        ob_flag(ic_comp, "SetVisibility", 0);
    ic_wid = ic_img = ic_comp = NULL;
    ic_shown = -1;
}

static int ic_widget(uint8_t* pc)
{
    uint8_t *lib = de_object("Default__WidgetBlueprintLibrary"), *gs = de_object("Default__GameplayStatics"), *im = de_object("Image"),
            *cls = de_load("/Game/TWDMP/WBP_MPTag.WBP_MPTag_C");
    uint8_t *cr = lib ? ob_fn(lib, "Create") : NULL, *so = gs ? ob_fn(gs, "SpawnObject") : NULL;
    if (!cr || !so || !im || !cls)
    {
        return 0;
    }
    uint8_t p[256] = {0};
    memcpy(p + ob_at(cr, "WorldContextObject"), &pc, 8);
    memcpy(p + ob_at(cr, "WidgetType"), &cls, 8);
    memcpy(p + ob_at(cr, "OwningPlayer"), &pc, 8);
    o_PE(lib, cr, p);
    ic_wid = *(uint8_t**)(p + ob_at(cr, "ReturnValue"));
    uint8_t* tree = ic_wid ? de_member(ic_wid, "WidgetTree") : NULL;
    int ro = tree ? cb_prop(tree, "RootWidget") : 0;
    if (!ro)
    {
        return 0;
    }
    memset(p, 0, 256);
    memcpy(p + ob_at(so, "ObjectClass"), &im, 8);
    memcpy(p + ob_at(so, "Outer"), &tree, 8);
    o_PE(gs, so, p);
    ic_img = *(uint8_t**)(p + ob_at(so, "ReturnValue"));
    if (!ic_img)
    {
        return 0;
    }
    *(uint8_t**)(tree + ro) = ic_img;
    float o = .75f;
    memset(p, 0, 256);
    memcpy(p, &o, 4);
    de_call(ic_img, "SetRenderOpacity", p);
    return 1;
}

static void ic_paint(int s)
{
    char n[60];
    snprintf(n, 60, "/Game/TWDMP/T_MPMic%d.T_MPMic%d", s, s);
    static int tries;
    if ((!ic_tex[s] || !obj_alive(ic_tex[s])) && tries++ < 15)
        ic_tex[s] = de_load_asset(n);
    if (!ic_tex[s] || !obj_alive(ic_tex[s]))
        return;
    uint8_t q[32] = {0};
    memcpy(q, &ic_tex[s], 8);
    de_call(ic_img, "SetBrushFromTexture", q);
}

static int ic_flat(void)
{
    uint8_t q[32] = {0};
    *(int32_t*)q = 3;
    int r = de_call(ic_wid, "AddToViewport", q);
    float at[2] = {-26, -22}, sz[2] = {76, 76}, an[4] = {1, 1, 1, 1}, al[2] = {1, 1};
    memset(q, 0, 32);
    memcpy(q, at, 8);
    de_call(ic_wid, "SetPositionInViewport", q);
    memset(q, 0, 32);
    memcpy(q, sz, 8);
    de_call(ic_wid, "SetDesiredSizeInViewport", q);
    memset(q, 0, 32);
    memcpy(q, an, 16);
    de_call(ic_wid, "SetAnchorsInViewport", q);
    memset(q, 0, 32);
    memcpy(q, al, 8);
    de_call(ic_wid, "SetAlignmentInViewport", q);
    return r;
}

static int ic_head(uint8_t* pc)
{
    uint8_t* f = de_method(pc, "GetHMDCamera");
    if (!f)
        return 0;
    uint8_t h0[64] = {0};
    o_PE(pc, f, h0);
    uint8_t* h = *(uint8_t**)(h0 + *(uint16_t*)(f + 0xB8));
    if (!h || !obj_alive(h))
        return 0;
    static const char* cn[] = {"CameraComponent", "Camera", "RootComponent"};
    uint8_t* cam = NULL;
    int k = 0;
    for (; k < 3; k++)
    {
        cam = de_member(h, cn[k]);
        if (cam && obj_alive(cam) && cb_is(cam, k < 2 ? "CameraComponent" : "SceneComponent"))
            break;
        cam = NULL;
    }
    if (!cam)
    {
        return 0;
    }
    uint8_t *wc = de_object("WidgetComponent"), *fn = ob_fn(h, "AddComponentByClass");
    if (!wc || !fn)
        return 0;
    __attribute__((aligned(16))) uint8_t p[512] = {0};
    ObT id = {{0, 0, 0, 1}, {0}, {1, 1, 1, 0}};
    memcpy(p + ob_at(fn, "Class"), &wc, 8);
    p[ob_at(fn, "bManualAttachment")] = 1;
    memcpy(p + ob_at(fn, "RelativeTransform"), &id, 48);
    o_PE(h, fn, p);
    ic_comp = *(uint8_t**)(p + ob_at(fn, "ReturnValue"));
    if (!ic_comp || !obj_alive(ic_comp))
        return 0;
    uint8_t q[64] = {0};
    de_call(ic_comp, "SetCollisionEnabled", q);
    int bm = cb_prop(ic_comp, "BlendMode");
    if (bm)
        ic_comp[bm] = 2;
    float ds[2] = {128, 128};
    memcpy(q, ds, 8);
    de_call(ic_comp, "SetDrawSize", q);
    ob_flag(ic_comp, "SetCastShadow", 0);
    ob_flag(ic_comp, "SetTwoSided", 1);
    memset(q, 0, 64);
    memcpy(q, &ic_wid, 8);
    de_call(ic_comp, "SetWidget", q);
    uint8_t* at = ob_fn(ic_comp, "K2_AttachToComponent");
    if (!at)
        return 0;
    memset(p, 0, 512);
    memcpy(p + ob_at(at, "Parent"), &cam, 8);
    o_PE(ic_comp, at, p);
    uint8_t* mv = ob_fn(ic_comp, "K2_SetRelativeLocationAndRotation");
    if (!mv)
        return 0;
    memset(p, 0, 512);
    float loc[3] = {45, 20, -16}, rot[3] = {0, 180, 0}, sc[4] = {.026f, .026f, .026f, 0};
    memcpy(p + ob_at(mv, "NewLocation"), loc, 12);
    memcpy(p + ob_at(mv, "NewRotation"), rot, 12);
    p[ob_at(mv, "bTeleport")] = 1;
    o_PE(ic_comp, mv, p);
    de_call(ic_comp, "SetRelativeScale3D", sc);
    return 1;
}

static void ic_tick(void)
{
    static DWORD t, bad;
    DWORD now = GetTickCount();
    if (now - t < 100)
        return;
    t = now;
    uint8_t *me = gu_pawn(), *pc = gu_pc();
    int want = me && pc && (g_solo == 1 || (!g_solo && (g_hosting || g_client)));
    if (!want)
    {
        if (ic_wid)
            ic_drop();
        return;
    }
    if (ic_wid && (!obj_alive(ic_wid) || !obj_alive(ic_img) || ic_world != actor_world(pc) || (ic_vr && (!ic_comp || !obj_alive(ic_comp)))))
        ic_drop();
    if (!ic_wid)
    {
        if (now - bad < 3000)
            return;
        bad = now;
        de_vr_check(pc);
        ic_vr = !g_is_flat;
        ic_world = actor_world(pc);
        if (!ic_widget(pc))
        {
            ic_wid = NULL;
            return;
        }
        ic_paint(0);
        ic_shown = 0;
        int r = ic_vr ? ic_head(pc) : ic_flat();
        uint8_t q[16] = {0};
        q[0] = 3;
        de_call(ic_wid, "SetVisibility", q);
        if (!r)
        {
            ic_drop();
            return;
        }
    }
    int s = ic_state();
    if (s != ic_shown)
    {
        ic_shown = s;
        ic_paint(s);
    }
}
