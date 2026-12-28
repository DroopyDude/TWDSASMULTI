// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static wchar_t c1_dir[MAX_PATH];

static int c1_has(const wchar_t* n)
{
    wchar_t p[MAX_PATH + 80];
    _snwprintf(p, MAX_PATH + 80, L"%ls\\..\\..\\Content\\Paks\\pakchunk%ls-WindowsNoEditor.pak", c1_dir, n);
    return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
}

static int c1_is(HINSTANCE h)
{
    wchar_t e[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, e, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return 0;
    wchar_t* s = wcsrchr(e, L'\\');
    if (!s || _wcsicmp(s + 1, L"TWD-Win64-Shipping.exe"))
        return 0;
    n = GetModuleFileNameW(h, c1_dir, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return 0;
    s = wcsrchr(c1_dir, L'\\');
    if (!s)
        return 0;
    *s = 0;
    size_t l = wcslen(c1_dir);
    if (l < 19 || _wcsicmp(c1_dir + l - 19, L"\\TWD\\Binaries\\Win64"))
        return 0;
    return c1_has(L"12") && c1_has(L"13") && c1_has(L"14") && !c1_has(L"17") && !c1_has(L"18") && !c1_has(L"19");
}

static void c1_del(const wchar_t* rel)
{
    wchar_t p[MAX_PATH + 80];
    _snwprintf(p, MAX_PATH + 80, L"%ls\\%ls", c1_dir, rel);
    DeleteFileW(p);
}

static void WINAPI c1_main(void)
{
    static const wchar_t* f[] = {L"..\\..\\Content\\Paks\\TWDMP_P.pak",
                                 L"EOSSDK-Win64-Shipping.dll",
                                 L"TWDMP_EOS.dat",
                                 L"..\\..\\..\\TWDSASMULTI\\TWDSASMULTI.ini",
                                 L"..\\..\\..\\TWDSASMULTI\\TWDSASMULTI.log",
                                 L"..\\..\\..\\TWDSASMULTI\\Uninstall.exe",
                                 L"..\\..\\..\\TWDSASMULTI\\Setup.exe",
                                 L"..\\..\\..\\TWDSASMULTI\\LICENSE.txt"};
    for (int i = 0; i < 8; i++)
        c1_del(f[i]);
    wchar_t p[MAX_PATH + 80];
    _snwprintf(p, MAX_PATH + 80, L"%ls\\..\\..\\..\\TWDSASMULTI", c1_dir);
    RemoveDirectoryW(p);
    static wchar_t cmd[2400];
    _snwprintf(cmd, 2400,
               L"cmd.exe /d /q /c \"cd /d \"%ls\" & for /l %%i in (1,1,43200) do (if exist XINPUT1_3.dll (del /f /q XINPUT1_3.dll 2>nul & "
               L"if exist XINPUT1_3.dll ping -n 2 127.0.0.1 >nul) else (del /q TWDMP*.log 2>nul & if exist "
               L"XINPUT1_3.dll.before_twdsasmulti ren XINPUT1_3.dll.before_twdsasmulti XINPUT1_3.dll & exit))\"",
               c1_dir);
    cmd[2399] = 0;
    STARTUPINFOW si;
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    memset(&pi, 0, sizeof pi);
    if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW | CREATE_BREAKAWAY_FROM_JOB, NULL, NULL, &si, &pi) ||
        CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
    {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    MessageBoxW(
        NULL,
        L"TWDSASMULTI is built for Chapter 2: Retribution. We have removed it from your PC. Please install it in your Chapter 2 directory.",
        L"TWDSASMULTI", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST);
    ExitProcess(0);
}

static int c1_guard(HINSTANCE h)
{
    if (!c1_is(h))
        return 0;
    uint8_t* b = (uint8_t*)GetModuleHandleW(NULL);
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew);
    uint8_t* ep = b + nt->OptionalHeader.AddressOfEntryPoint;
    DWORD old;
    if (!VirtualProtect(ep, 16, PAGE_EXECUTE_READWRITE, &old))
        TerminateProcess(GetCurrentProcess(), 0);
    static const uint8_t j[6] = {0xFF, 0x25, 0, 0, 0, 0};
    void* to = (void*)c1_main;
    memcpy(ep, j, 6);
    memcpy(ep + 6, &to, 8);
    VirtualProtect(ep, 16, old, &old);
    FlushInstructionCache(GetCurrentProcess(), ep, 16);
    return 1;
}

static DWORD WINAPI sx_say(LPVOID a)
{
    (void)a;
    MessageBoxW(NULL,
                L"This copy of the game isn't supported. TWDSASMULTI needs the up to date PC version of Chapter 2: Retribution, from Steam "
                L"or Oculus.\n\nThe game will start without multiplayer.",
                L"TWDSASMULTI", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST);
    return 0;
}

static int sx_guard(void)
{
    uint8_t* b = (uint8_t*)GetModuleHandleW(NULL);
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp == 0x64659E8F && nt->OptionalHeader.SizeOfImage == 0x730F000)
        return 0;
    wchar_t e[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, e, MAX_PATH);
    wchar_t* s = n && n < MAX_PATH ? wcsrchr(e, L'\\') : NULL;
    if (s && !_wcsicmp(s + 1, L"TWD-Win64-Shipping.exe"))
    {
        HANDLE t = CreateThread(NULL, 0, sx_say, NULL, 0, NULL);
        if (t)
            CloseHandle(t);
    }
    return 1;
}
