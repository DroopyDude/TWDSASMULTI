// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static wchar_t g_tu_self[MAX_PATH], g_tu_pak[MAX_PATH], g_tu_sdk[MAX_PATH], g_tu_dat[MAX_PATH], g_tu_box[MAX_PATH];

static DWORD WINAPI tu_thread(void* u)
{
    (void)u;
    Sleep(3000);
    MessageBoxW(NULL,
                L"We detected you tried to delete our mod, however you did not delete all of the files, so we decided to clean up for you! "
                L":)\n\nThe mod is now completely removed from your system.\nHave a great day, have fun!\n- Droopy (SASMultiMod Owner)",
                L"TWDSASMULTI", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST);
    return 0;
}

static int tu_gone(const wchar_t* p)
{
    return GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES && GetLastError() != ERROR_ACCESS_DENIED;
}

static int tu_check(void)
{
    HMODULE me = NULL;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)(void*)tu_check,
                       &me);
    DWORD n = GetModuleFileNameW(me, g_tu_self, MAX_PATH);
    if (!me || !n || n >= MAX_PATH - 60)
        return 0;
    wchar_t d[MAX_PATH];
    wcscpy(d, g_tu_self);
    wchar_t* s = wcsrchr(d, L'\\');
    if (!s || !wcsstr(d, L"\\TWD\\Binaries\\Win64\\"))
        return 0;
    *s = 0;
    _snwprintf(g_tu_pak, MAX_PATH, L"%ls\\..\\..\\Content\\Paks\\TWDMP_P.pak", d);
    _snwprintf(g_tu_sdk, MAX_PATH, L"%ls\\EOSSDK-Win64-Shipping.dll", d);
    _snwprintf(g_tu_dat, MAX_PATH, L"%ls\\TWDMP_EOS.dat", d);
    _snwprintf(g_tu_box, MAX_PATH, L"%ls\\..\\..\\..\\TWDSASMULTI", d);
    int a = tu_gone(g_tu_pak), b = tu_gone(g_tu_sdk), c = tu_gone(g_tu_dat);
    if (!a && !b)
        return 0;
    DeleteFileW(g_tu_pak);
    DeleteFileW(g_tu_sdk);
    DeleteFileW(g_tu_dat);
    wchar_t p[MAX_PATH];
    _snwprintf(p, MAX_PATH, L"%ls\\TWDSASMULTI.ini", g_tu_box);
    DeleteFileW(p);
    _snwprintf(p, MAX_PATH, L"%ls\\Uninstall.exe", g_tu_box);
    DeleteFileW(p);
    _snwprintf(p, MAX_PATH, L"%ls\\Setup.exe", g_tu_box);
    DeleteFileW(p);
    _snwprintf(p, MAX_PATH, L"%ls\\LICENSE.txt", g_tu_box);
    DeleteFileW(p);
    if (g_plf)
    {
        CloseHandle(g_plf);
        g_plf = NULL;
    }
    _snwprintf(p, MAX_PATH, L"%ls\\TWDSASMULTI.log", g_tu_box);
    DeleteFileW(p);
    RemoveDirectoryW(g_tu_box);
    wchar_t cmd[2400];
    _snwprintf(cmd, 2400,
               L"cmd.exe /d /q /c \"cd /d \"%ls\" & for /l %%i in (1,1,43200) do (if exist XINPUT1_3.dll (del /f /q XINPUT1_3.dll 2>nul & "
               L"if exist XINPUT1_3.dll ping -n 3 127.0.0.1 >nul) else (del /q TWDMP*.log 2>nul & if exist "
               L"XINPUT1_3.dll.before_twdsasmulti ren XINPUT1_3.dll.before_twdsasmulti XINPUT1_3.dll & exit))\"",
               d);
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
    HANDLE h = CreateThread(NULL, 0, tu_thread, NULL, 0, NULL);
    if (h)
        CloseHandle(h);
    return 1;
}
