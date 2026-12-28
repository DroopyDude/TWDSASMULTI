// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

#define COBJMACROS
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <propsys.h>
static const CLSID ad_enum_c = {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
static const IID ad_enum_i = {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
static const IID ad_mgr_i = {0x77AA99A0, 0x1BD6, 0x484F, {0x8B, 0xC7, 0x2C, 0x65, 0x4C, 0x9A, 0x9B, 0x6F}};
static const IID ad_ctl_i = {0xbfb7ff88, 0x7239, 0x4fc9, {0x8f, 0xa2, 0x07, 0xc9, 0x50, 0xbe, 0x9c, 0x6d}};
static const PROPERTYKEY ad_name_k = {{0x026e516e, 0xb814, 0x414b, {0x83, 0xcd, 0x85, 0x6d, 0x6f, 0xef, 0x48, 0x22}}, 2};

static int ad_sessions(IMMDevice* d)
{
    IAudioSessionManager2* m = NULL;
    IAudioSessionEnumerator* e = NULL;
    int n = 0, best = 0;
    DWORD me = GetCurrentProcessId();
    if (FAILED(IMMDevice_Activate(d, &ad_mgr_i, CLSCTX_ALL, NULL, (void**)&m)) || !m)
        return 0;
    if (SUCCEEDED(IAudioSessionManager2_GetSessionEnumerator(m, &e)) && e)
    {
        IAudioSessionEnumerator_GetCount(e, &n);
        for (int i = 0; i < n; i++)
        {
            IAudioSessionControl* c = NULL;
            IAudioSessionControl2* c2 = NULL;
            DWORD pid = 0;
            AudioSessionState st = AudioSessionStateInactive;
            if (FAILED(IAudioSessionEnumerator_GetSession(e, i, &c)) || !c)
                continue;
            if (SUCCEEDED(IAudioSessionControl_QueryInterface(c, &ad_ctl_i, (void**)&c2)) && c2)
            {
                IAudioSessionControl2_GetProcessId(c2, &pid);
                IAudioSessionControl2_GetState(c2, &st);
                if (pid == me)
                {
                    int s = st == AudioSessionStateActive ? 2 : 1;
                    if (s > best)
                        best = s;
                }
                IAudioSessionControl2_Release(c2);
            }
            IAudioSessionControl_Release(c);
        }
        IAudioSessionEnumerator_Release(e);
    }
    IAudioSessionManager2_Release(m);
    return best;
}

static int ad_find(const wchar_t* cur, wchar_t* id, char* name, size_t nn, int* is_def)
{
    HRESULT ci = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* e = NULL;
    IMMDeviceCollection* l = NULL;
    int found = 0;
    wchar_t def[256] = L"";
    id[0] = 0;
    name[0] = 0;
    *is_def = 1;
    if (SUCCEEDED(CoCreateInstance(&ad_enum_c, NULL, CLSCTX_ALL, &ad_enum_i, (void**)&e)) && e)
    {
        IMMDevice* dd = NULL;
        LPWSTR s = NULL;
        if (SUCCEEDED(IMMDeviceEnumerator_GetDefaultAudioEndpoint(e, eRender, eConsole, &dd)) && dd)
        {
            if (SUCCEEDED(IMMDevice_GetId(dd, &s)) && s)
            {
                wcsncpy(def, s, 255);
                CoTaskMemFree(s);
            }
            IMMDevice_Release(dd);
        }
        UINT n = 0;
        int best = 0;
        if (SUCCEEDED(IMMDeviceEnumerator_EnumAudioEndpoints(e, eRender, DEVICE_STATE_ACTIVE, &l)) && l)
            IMMDeviceCollection_GetCount(l, &n);
        for (UINT i = 0; i < n; i++)
        {
            IMMDevice* d = NULL;
            s = NULL;
            if (FAILED(IMMDeviceCollection_Item(l, i, &d)) || !d)
                continue;
            int r = ad_sessions(d);
            IMMDevice_GetId(d, &s);
            if (r && s && cur[0] && !wcscmp(cur, s))
                r = r * 2 - 1;
            else if (r)
                r = r * 2;
            if (r > best && s)
            {
                best = r;
                found = 1;
                wcsncpy(id, s, 255);
                id[255] = 0;
                name[0] = 0;
                IPropertyStore* p = NULL;
                PROPVARIANT v;
                memset(&v, 0, sizeof v);
                if (SUCCEEDED(IMMDevice_OpenPropertyStore(d, STGM_READ, &p)) && p)
                {
                    if (SUCCEEDED(p->lpVtbl->GetValue(p, &ad_name_k, &v)) && v.vt == VT_LPWSTR)
                    {
                        WideCharToMultiByte(CP_UTF8, 0, v.pwszVal, -1, name, (int)nn, NULL, NULL);
                        CoTaskMemFree(v.pwszVal);
                    }
                    p->lpVtbl->Release(p);
                }
            }
            if (s)
                CoTaskMemFree(s);
            IMMDevice_Release(d);
        }
        if (l)
            IMMDeviceCollection_Release(l);
        IMMDeviceEnumerator_Release(e);
    }
    if (SUCCEEDED(ci))
        CoUninitialize();
    if (found)
        *is_def = !wcscmp(id, def);
    return found;
}

static UINT ad_wave(const wchar_t* id)
{
    UINT n = waveOutGetNumDevs();
    for (UINT i = 0; i < n; i++)
    {
        size_t b = 0;
        wchar_t t[256] = L"";
        if (waveOutMessage((HWAVEOUT)(UINT_PTR)i, 0x800 + 18, (DWORD_PTR)&b, 0) || b < 2 || b > sizeof t)
            continue;
        if (!waveOutMessage((HWAVEOUT)(UINT_PTR)i, 0x800 + 17, (DWORD_PTR)t, b) && !wcscmp(t, id))
            return i;
    }
    return WAVE_MAPPER;
}

typedef struct
{
    wchar_t id[256];
    char name[64];
} AdDev;

static int ad_list(EDataFlow flow, AdDev* out, int max)
{
    HRESULT ci = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* e = NULL;
    IMMDeviceCollection* l = NULL;
    UINT n = 0;
    int k = 0;
    if (SUCCEEDED(CoCreateInstance(&ad_enum_c, NULL, CLSCTX_ALL, &ad_enum_i, (void**)&e)) && e)
    {
        if (SUCCEEDED(IMMDeviceEnumerator_EnumAudioEndpoints(e, flow, DEVICE_STATE_ACTIVE, &l)) && l)
            IMMDeviceCollection_GetCount(l, &n);
        for (UINT i = 0; i < n && k < max; i++)
        {
            IMMDevice* d = NULL;
            LPWSTR s = NULL;
            if (FAILED(IMMDeviceCollection_Item(l, i, &d)) || !d)
                continue;
            IPropertyStore* p = NULL;
            PROPVARIANT v;
            memset(&v, 0, sizeof v);
            if (SUCCEEDED(IMMDevice_GetId(d, &s)) && s && SUCCEEDED(IMMDevice_OpenPropertyStore(d, STGM_READ, &p)) && p)
            {
                if (SUCCEEDED(p->lpVtbl->GetValue(p, &ad_name_k, &v)) && v.vt == VT_LPWSTR)
                {
                    wcsncpy(out[k].id, s, 255);
                    out[k].id[255] = 0;
                    int j = 0;
                    for (const wchar_t* q = v.pwszVal; *q && j < 60; q++)
                        if (*q >= 32 && *q < 127 && *q != ';' && *q != '|' && *q != '"')
                            out[k].name[j++] = (char)*q;
                    out[k].name[j] = 0;
                    if (j)
                        k++;
                    CoTaskMemFree(v.pwszVal);
                }
                p->lpVtbl->Release(p);
            }
            if (s)
                CoTaskMemFree(s);
            IMMDevice_Release(d);
        }
        if (l)
            IMMDeviceCollection_Release(l);
        IMMDeviceEnumerator_Release(e);
    }
    if (SUCCEEDED(ci))
        CoUninitialize();
    return k;
}
