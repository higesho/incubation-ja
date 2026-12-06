/*
 * Battle Isle: Incubation 用の Launcher.exe（GOG の Launcher.exe の代わり）
 *
 * GOG の Launcher.exe は、本編・追加作戦を切り替えるために Incubation.exe のファイルを
 * 書き換えてから起動する。そのとき GOG の登録を書き込みの権限で開くので、管理者でないと
 * 「File not found」などで止まることがある。
 * この Launcher.exe はファイルを書き換えず、Incubation.exe に -addon（追加作戦）か
 * -base（本編）を付けて起動する。切り替えは audio.dll / sound.dll がメモリ上で行う。
 * 起動の引数は GOG の登録の LAUNCHPARAM（読むだけ）を使い、無ければ -english -directx。
 *
 * MIT License
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

static int has_arg(const char *cl, const char *word)
{
    size_t n = strlen(word);
    for (const char *p = cl; *p; p++) {
        if ((p == cl || p[-1] == ' ' || p[-1] == '\t') && _strnicmp(p, word, n) == 0 &&
            (p[n] == 0 || p[n] == ' ' || p[n] == '\t'))
            return 1;
    }
    return 0;
}

static void read_param(char *out, DWORD size)
{
    HKEY k;
    lstrcpynA(out, "-english -directx", size);
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\GOG.com\\Games\\1207661123", 0,
                      KEY_READ | KEY_WOW64_32KEY, &k) != ERROR_SUCCESS)
        return;
    char v[256];
    DWORD type, n = sizeof v - 1;
    if (RegQueryValueExA(k, "LAUNCHPARAM", NULL, &type, (BYTE *)v, &n) == ERROR_SUCCESS &&
        type == REG_SZ && n > 1) {
        v[n] = 0;
        lstrcpynA(out, v, size);
    }
    RegCloseKey(k);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR args, int show)
{
    char dir[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, dir, MAX_PATH);
    if (!n || n >= MAX_PATH) return 1;
    char *s = strrchr(dir, '\\');
    if (s) *s = 0;
    char exe[MAX_PATH + 32];
    wsprintfA(exe, "%s\\Incubation.exe", dir);
    char param[256];
    read_param(param, sizeof param);
    const char *mode = has_arg(args ? args : "", "-addon") ? "-addon" : "-base";
    char cmd[MAX_PATH + 512];
    wsprintfA(cmd, "\"%s\" %s %s", exe, param, mode);

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    if (!CreateProcessA(exe, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
        MessageBoxA(NULL, "Incubation.exe could not be started.", "Incubation", MB_OK | MB_ICONERROR);
        return 1;
    }
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    return (int)code;
}
