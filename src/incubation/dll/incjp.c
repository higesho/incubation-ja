/* Incubation 日本語化 DLL（DPLAYX.dll の代理）
 *
 * - 本物の DirectPlay（system の dplayx.dll）へはすべて素通しする（使われたときに読む）。
 * - 起動時に言語の分岐表の「English」の行き先を「Japanese」へ向ける。
 *   ゲームは日本語モードで Shift-JIS の文を exe 内蔵の 12 ドット漢字で描く。
 * - 文書ファイル（TXT\Japanese\...、DATA\Info.lcl）を開く呼び出しを横取りし、
 *   DLL に埋め込んだ訳文を書き出したフォルダへ振り替える。
 * - DLL を消せば元の英語のまま動く。
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define VERSION_STR "1.1"

/* ---------------- 本物の dplayx への素通し ---------------- */
static HMODULE g_real;
static FARPROC g_fn[11];
static const char *g_names[11] = {
    "DirectPlayCreate", "DirectPlayEnumerateA", "DirectPlayEnumerateW", "DirectPlayLobbyCreateA",
    "DirectPlayLobbyCreateW", "DllCanUnloadNow", "DllGetClassObject", "DllRegisterServer",
    "DirectPlayEnumerate", "DllUnregisterServer", NULL
};
DWORD gdwDPlaySPRefCount_ = 0;

static void __stdcall load_real(void)
{
    if (g_real) return;
    char path[MAX_PATH];
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    if (!n || n > MAX_PATH - 20) return;
    strcat(path, "\\dplayx.dll");
    g_real = LoadLibraryA(path);
    if (!g_real) return;
    for (int i = 0; i < 10; i++) g_fn[i] = GetProcAddress(g_real, g_names[i]);
}

static __declspec(naked) void ensure(void)
{
    __asm {
        pushad
        call load_real
        popad
        ret
    }
}

#define FWD(name, i) \
    __declspec(naked) void fwd_##name(void) { __asm { call ensure } __asm { jmp dword ptr [g_fn + i * 4] } }
FWD(DirectPlayCreate, 0)
FWD(DirectPlayEnumerateA, 1)
FWD(DirectPlayEnumerateW, 2)
FWD(DirectPlayLobbyCreateA, 3)
FWD(DirectPlayLobbyCreateW, 4)
FWD(DllCanUnloadNow, 5)
FWD(DllGetClassObject, 6)
FWD(DllRegisterServer, 7)
FWD(DirectPlayEnumerate, 8)
FWD(DllUnregisterServer, 9)

/* ---------------- 訳文のフォルダ ---------------- */
static char g_data[MAX_PATH];   /* 末尾は \ */
static int g_active;
static HMODULE g_self;

static int file_exists(const char *p)
{
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static void make_dirs(const char *path)
{
    char tmp[MAX_PATH];
    lstrcpynA(tmp, path, MAX_PATH);
    for (char *p = tmp + 3; *p; p++) {
        if (*p == '\\') { *p = 0; CreateDirectoryA(tmp, NULL); *p = '\\'; }
    }
}

/* 埋め込みの束: "IJP1" u32 数 { u16 名前長 名前 u32 大きさ 中身 }... */
static int extract_pack(void)
{
    HRSRC r = FindResourceA(g_self, MAKEINTRESOURCEA(1), (LPCSTR)RT_RCDATA);
    if (!r) return 0;
    HGLOBAL h = LoadResource(g_self, r);
    const BYTE *p = (const BYTE *)LockResource(h);
    DWORD size = SizeofResource(g_self, r);
    if (!p || size < 8 || memcmp(p, "IJP1", 4)) return 0;
    /* 束の中身ごとの印（大きさと簡単な和）でフォルダ名を決める */
    DWORD sum = 0;
    for (DWORD i = 0; i < size; i++) sum = sum * 31 + p[i];
    char base[MAX_PATH];
    DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", base, MAX_PATH);
    if (!n || n > MAX_PATH - 60) {
        n = GetTempPathA(MAX_PATH, base);
        if (!n || n > MAX_PATH - 60) return 0;
        if (base[n - 1] == '\\') base[n - 1] = 0;
    }
    wsprintfA(g_data, "%s\\IncubationJP\\%s-%08X\\", base, VERSION_STR, sum);
    char mark[MAX_PATH];
    wsprintfA(mark, "%sok.txt", g_data);
    if (file_exists(mark)) return 1;
    DWORD cnt = *(const DWORD *)(p + 4);
    const BYTE *q = p + 8, *end = p + size;
    for (DWORD i = 0; i < cnt; i++) {
        if (q + 2 > end) return 0;
        WORD nl = *(const WORD *)q; q += 2;
        if (q + nl + 4 > end || nl >= MAX_PATH - 1) return 0;
        char rel[MAX_PATH];
        memcpy(rel, q, nl); rel[nl] = 0; q += nl;
        DWORD fs = *(const DWORD *)q; q += 4;
        if (q + fs > end) return 0;
        char full[MAX_PATH * 2];
        wsprintfA(full, "%s%s", g_data, rel);
        make_dirs(full);
        HANDLE f = CreateFileA(full, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f == INVALID_HANDLE_VALUE) return 0;
        DWORD w;
        WriteFile(f, q, fs, &w, NULL);
        CloseHandle(f);
        if (w != fs) return 0;
        q += fs;
    }
    HANDLE f = CreateFileA(mark, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) { DWORD w; WriteFile(f, "ok\r\n", 4, &w, NULL); CloseHandle(f); }
    return 1;
}

static const char *stristr_(const char *s, const char *t)
{
    size_t n = strlen(t);
    for (; *s; s++) if (_strnicmp(s, t, n) == 0) return s;
    return NULL;
}

/* ---------------- 作戦ファイルの名前 ---------------- */
/* 作戦ファイル（Missions\*.lev）の兵・敵・物の名前と、作戦の台本（Missions\*.lcl）の名前を
   names.txt（英語<TAB>日本語、Shift-JIS）で置き換えた写しを作り、そちらを開かせる */
#define MAX_NAMES 128
static struct { char en[32]; char ja[32]; int enlen, jalen; } g_nm[MAX_NAMES];
static int g_nnames;
static HANDLE (WINAPI *real_CreateFileA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);

static BYTE *read_all(const char *path, DWORD *size)
{
    HANDLE f = real_CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    DWORD n = GetFileSize(f, NULL), r = 0;
    BYTE *b = (n != INVALID_FILE_SIZE && n < 64 * 1024 * 1024) ? (BYTE *)HeapAlloc(GetProcessHeap(), 0, n + 1) : NULL;
    if (b && (!ReadFile(f, b, n, &r, NULL) || r != n)) { HeapFree(GetProcessHeap(), 0, b); b = NULL; }
    CloseHandle(f);
    if (b) { b[n] = 0; *size = n; }
    return b;
}

static int write_all(const char *path, const BYTE *b, DWORD n)
{
    char tmp[MAX_PATH * 2];
    wsprintfA(tmp, "%s.tmp", path);
    make_dirs(path);
    HANDLE f = real_CreateFileA(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    DWORD w = 0;
    WriteFile(f, b, n, &w, NULL);
    CloseHandle(f);
    if (w != n) { DeleteFileA(tmp); return 0; }
    return MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING);
}

static void load_names(void)
{
    char p[MAX_PATH * 2];
    DWORD n;
    wsprintfA(p, "%snames.txt", g_data);
    char *t = (char *)read_all(p, &n);
    if (!t) return;
    for (char *line = t; line && *line && g_nnames < MAX_NAMES; ) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        char *tab = strchr(line, '\t');
        size_t ll = strlen(line);
        if (ll && line[ll - 1] == '\r') line[--ll] = 0;
        if (tab && line[0] != '#') {
            *tab = 0;
            int el = lstrlenA(line), jl = lstrlenA(tab + 1);
            if (el > 0 && el < 32 && jl > 0 && jl < 18) {
                lstrcpyA(g_nm[g_nnames].en, line);
                lstrcpyA(g_nm[g_nnames].ja, tab + 1);
                g_nm[g_nnames].enlen = el;
                g_nm[g_nnames].jalen = jl;
                g_nnames++;
            }
        }
        line = nl ? nl + 1 : NULL;
    }
    HeapFree(GetProcessHeap(), 0, t);
}

/* .lev: 名前の欄（前に 0 か 0xCD が 4 バイト、名前、0）。欄は 18 バイト以上ある */
static void patch_lev(BYTE *b, DWORD n)
{
    for (int i = 0; i < g_nnames; i++) {
        int el = g_nm[i].enlen;
        for (DWORD p = 4; p + el + 1 <= n; p++) {
            if (b[p] != (BYTE)g_nm[i].en[0] || b[p + el] != 0) continue;
            if (memcmp(b + p, g_nm[i].en, el)) continue;
            int ok = 1;
            for (int k = 1; k <= 4; k++) if (b[p - k] != 0 && b[p - k] != 0xCD) ok = 0;
            if (!ok || p + 18 > n) continue;
            memcpy(b + p, g_nm[i].ja, g_nm[i].jalen + 1);
            p += el;
        }
    }
}

/* 台本 .lcl（先頭 0xFE なら全バイト反転）: "名前" を置き換える */
static BYTE *patch_lcl(BYTE *b, DWORD n, DWORD *outn)
{
    int inv = n && b[0] == 0xFE;
    if (inv) for (DWORD i = 0; i < n; i++) b[i] = 255 - b[i];
    BYTE *o = (BYTE *)HeapAlloc(GetProcessHeap(), 0, n * 2 + 16);
    DWORD m = 0;
    if (!o) return NULL;
    for (DWORD p = 0; p < n; ) {
        int hit = -1;
        if (b[p] == '"') {
            for (int i = 0; i < g_nnames; i++) {
                int el = g_nm[i].enlen;
                if (p + el + 1 < n && b[p + el + 1] == '"' && !memcmp(b + p + 1, g_nm[i].en, el)) { hit = i; break; }
            }
        }
        if (hit >= 0) {
            o[m++] = '"';
            memcpy(o + m, g_nm[hit].ja, g_nm[hit].jalen); m += g_nm[hit].jalen;
            o[m++] = '"';
            p += g_nm[hit].enlen + 2;
        } else {
            o[m++] = b[p++];
        }
    }
    if (inv) for (DWORD i = 0; i < m; i++) o[i] = 255 - o[i];
    *outn = m;
    return o;
}

/* Missions\ の .lev / .lcl なら名前を置き換えた写しの道を buf に入れて返す */
static const char *mission_copy(const char *path, char *buf, int buflen)
{
    const char *name = strrchr(path, '\\');
    name = name ? name + 1 : path;
    size_t len = strlen(name);
    if (len < 5 || strpbrk(name, "*?")) return NULL;
    int lev = _stricmp(name + len - 4, ".lev") == 0;
    int lcl = _stricmp(name + len - 4, ".lcl") == 0 && stristr_(path, "Missions\\");
    if (!lev && !lcl) return NULL;
    if (!g_nnames || !file_exists(path)) return NULL;
    _snprintf(buf, buflen, "%sMissions\\%s", g_data, name);
    buf[buflen - 1] = 0;
    if (file_exists(buf)) return buf;
    DWORD n;
    BYTE *b = read_all(path, &n);
    if (!b) return NULL;
    int ok;
    if (lev) {
        patch_lev(b, n);
        ok = write_all(buf, b, n);
    } else {
        DWORD m;
        BYTE *o = patch_lcl(b, n, &m);
        ok = o && write_all(buf, o, m);
        if (o) HeapFree(GetProcessHeap(), 0, o);
    }
    HeapFree(GetProcessHeap(), 0, b);
    return ok ? buf : NULL;
}

/* 道の振り替え。振り替えないときは元の道を返す */
static const char *redirect(const char *path, char *buf, int buflen)
{
    if (!g_active || !path) return path;
    const char *mc = mission_copy(path, buf, buflen);
    if (mc) return mc;
    const char *p = stristr_(path, "TXT\\Japanese\\");
    if (p) {
        const char *rest = p + 13;
        _snprintf(buf, buflen, "%sTXT\\%s", g_data, rest);
        buf[buflen - 1] = 0;
        if (strchr(rest, '*') || strchr(rest, '?') || file_exists(buf)) return buf;
        /* 訳の無いファイルは英語のものを使う */
        _snprintf(buf, buflen, "%.*sTXT\\English\\%s", (int)(p - path), path, rest);
        buf[buflen - 1] = 0;
        return buf;
    }
    /* 言語によらないファイルのうち、訳を持っているもの */
    static const char *const extra[] = { "Info.lcl", NULL };
    const char *name = strrchr(path, '\\');
    name = name ? name + 1 : path;
    for (int i = 0; extra[i]; i++) {
        if (_stricmp(name, extra[i]) == 0) {
            _snprintf(buf, buflen, "%s%s", g_data, extra[i]);
            buf[buflen - 1] = 0;
            if (file_exists(buf)) return buf;
        }
    }
    return path;
}

/* ---------------- 横取りする関数 ---------------- */
static HFILE (WINAPI *real_OpenFile)(LPCSTR, LPOFSTRUCT, UINT);
static HANDLE (WINAPI *real_FindFirstFileA)(LPCSTR, LPWIN32_FIND_DATAA);
static int (__cdecl *real_sopen)(const char *, int, int, int);
static FILE *(__cdecl *real_fopen)(const char *, const char *);

static HANDLE WINAPI my_CreateFileA(LPCSTR n, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD f, HANDLE t)
{
    char buf[MAX_PATH * 2];
    /* 書き込みは振り替えない（ゲームが訳文を書き換えることはないが念のため） */
    if (!(a & GENERIC_WRITE)) n = redirect(n, buf, sizeof buf);
    return real_CreateFileA(n, a, s, sa, c, f, t);
}
static HFILE WINAPI my_OpenFile(LPCSTR n, LPOFSTRUCT o, UINT st)
{
    char buf[MAX_PATH * 2];
    if (!(st & (OF_WRITE | OF_READWRITE | OF_CREATE | OF_DELETE))) n = redirect(n, buf, sizeof buf);
    return real_OpenFile(n, o, st);
}
static HANDLE WINAPI my_FindFirstFileA(LPCSTR n, LPWIN32_FIND_DATAA d)
{
    char buf[MAX_PATH * 2];
    return real_FindFirstFileA(redirect(n, buf, sizeof buf), d);
}
static int __cdecl my_sopen(const char *n, int fl, int sh, int pm)
{
    char buf[MAX_PATH * 2];
    if (!(fl & 3)) n = redirect(n, buf, sizeof buf);   /* _O_RDONLY のときだけ */
    return real_sopen(n, fl, sh, pm);
}
static FILE *__cdecl my_fopen(const char *n, const char *m)
{
    char buf[MAX_PATH * 2];
    if (m && !strpbrk(m, "wa+")) n = redirect(n, buf, sizeof buf);
    return real_fopen(n, m);
}

static void *hook_iat(HMODULE mod, const char *dll, const char *func, void *repl)
{
    BYTE *b = (BYTE *)mod;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dd.VirtualAddress) return NULL;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd.VirtualAddress); d->Name; d++) {
        if (_stricmp((char *)(b + d->Name), dll)) continue;
        IMAGE_THUNK_DATA *ot = (IMAGE_THUNK_DATA *)(b + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        IMAGE_THUNK_DATA *ft = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        for (; ot->u1.AddressOfData; ot++, ft++) {
            if (IMAGE_SNAP_BY_ORDINAL(ot->u1.Ordinal)) continue;
            IMAGE_IMPORT_BY_NAME *ibn = (IMAGE_IMPORT_BY_NAME *)(b + ot->u1.AddressOfData);
            if (strcmp((char *)ibn->Name, func)) continue;
            DWORD old;
            void *prev = (void *)ft->u1.Function;
            VirtualProtect(&ft->u1.Function, 4, PAGE_READWRITE, &old);
            ft->u1.Function = (DWORD)repl;
            VirtualProtect(&ft->u1.Function, 4, old, &old);
            return prev;
        }
    }
    return NULL;
}

static int patch_bytes(DWORD addr, const void *data, int n)
{
    DWORD old;
    if (!VirtualProtect((void *)addr, n, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memcpy((void *)addr, data, n);
    VirtualProtect((void *)addr, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)addr, n);
    return 1;
}

/* GOG 版 Incubation.exe（Ver.1.52）か確かめる */
static int is_known_exe(void)
{
    __try {
        if (memcmp((void *)0x4c4144, "Japanese", 9)) return 0;
        if (*(DWORD *)0x44a4d8 != 0x4498b8) return 0;      /* 分岐表: English */
        if (*(DWORD *)0x44a4f0 != 0x44a44b) return 0;      /* 分岐表: Japanese */
        if (memcmp((void *)0x4c605c, "English", 8)) return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    return 1;
}

/* 0x43df1b: ブリーフィングの絵の説明などの値を @ | # の手前まで写す所。
   元は 1 バイトずつ見るので、2 バイト文字の後ろのバイトが | や @ だとそこで切れる。
   ここへ飛んで、2 バイト文字は丸ごと写す。
   入り: esi=文の頭, edx=位置（[esp+8] にも置く）, ecx=写した数, 写し先は esp+0xc（200 バイト） */
static __declspec(naked) void desc_copy(void)
{
    __asm {
    next:
        mov al, byte ptr [edx + esi]
        cmp al, 0x81
        jb single
        cmp al, 0x9f
        jbe dbcs
        cmp al, 0xe0
        jb single
        cmp al, 0xfc
        ja single
    dbcs:
        mov byte ptr [esp + ecx + 0xc], al
        inc edx
        inc ecx
        mov dword ptr [esp + 8], edx
        cmp ecx, 0xc8
        je overflow
        mov al, byte ptr [edx + esi]
        test al, al
        je single
        mov byte ptr [esp + ecx + 0xc], al
        inc edx
        inc ecx
        mov dword ptr [esp + 8], edx
        cmp ecx, 0xc8
        je overflow
        jmp next
    single:
        cmp al, 0x40
        je stop
        cmp al, 0x7c
        je stop
        cmp al, 0x23
        je stop
        mov byte ptr [esp + ecx + 0xc], al
        inc edx
        inc ecx
        mov dword ptr [esp + 8], edx
        cmp ecx, 0xc8
        je overflow
        jmp next
    stop:
        mov edi, 1
        push 0x43df47
        ret
    overflow:
        push 0x43df74
        ret
    }
}

/* 行頭に置かない字（前の行にぶら下げる）。Shift-JIS の 2 バイトの値 */
static int __cdecl no_line_start(unsigned code)
{
    switch (code) {
    case 0x8141: /* 、 */ case 0x8142: /* 。 */ case 0x8143: /* ， */ case 0x8144: /* ． */
    case 0x8145: /* ・ */ case 0x8148: /* ？ */ case 0x8149: /* ！ */ case 0x815b: /* ー */
    case 0x8163: /* … */ case 0x816a: /* ） */ case 0x8176: /* 」 */ case 0x8178: /* 』 */
    case 0x816e: /* ］ */ case 0x8172: /* 〉 */ case 0x8174: /* 》 */ case 0x817a: /* 】 */
    case 0x8146: /* ： */
        return 1;
    }
    return 0;
}

/* 0x43db7a: 2 バイト文字を足すと行の幅を超える所。
   元: sub edx,8 / cmp eax,edx / jbe 0x43dbb0（収まる） / 0x43db81（次の行へ）
   行頭に置かない字なら収まったことにして今の行に残す。
   esi=文の中の位置, edi=文の番号の場所, 文の頭は [番号*0x4a + 0x50de54] */
static __declspec(naked) void wrap_kinsoku(void)
{
    __asm {
        sub edx, 8
        cmp eax, edx
        jbe fits
        push eax
        push ecx
        push edx
        mov eax, dword ptr [edi]
        lea ecx, [eax + eax * 8]
        lea eax, [eax + ecx * 4]
        mov eax, dword ptr [eax * 2 + 0x50de54]
        movzx ecx, byte ptr [eax + esi]
        shl ecx, 8
        movzx eax, byte ptr [eax + esi + 1]
        or ecx, eax
        push ecx
        call no_line_start
        add esp, 4
        test eax, eax
        pop edx
        pop ecx
        pop eax
        jnz fits
        push 0x43db81
        ret
    fits:
        push 0x43dbb0
        ret
    }
}

static void patch_wrap(void)
{
    static const BYTE orig[] = { 0x83, 0xea, 0x08, 0x3b, 0xc2, 0x76, 0x2f };
    BYTE j[5];
    if (memcmp((void *)0x43db7a, orig, sizeof(orig))) return;
    j[0] = 0xe9;
    *(DWORD *)(j + 1) = (DWORD)wrap_kinsoku - (0x43db7a + 5);
    patch_bytes(0x43db7a, j, 5);
}

static void patch_desc(void)
{
    static const BYTE orig[] = { 0x8a, 0x04, 0x32, 0x3c, 0x40, 0x74, 0x1c, 0x3c, 0x7c };
    BYTE j[5];
    if (memcmp((void *)0x43df1b, orig, sizeof(orig))) return;
    j[0] = 0xe9;
    *(DWORD *)(j + 1) = (DWORD)desc_copy - (0x43df1b + 5);
    patch_bytes(0x43df1b, j, 5);
}

#ifdef INCJP_TEST
/* 試験用: マウスの位置を共有メモリ Local\IncJP_Test から与える（本物のカーソルは使わない） */
typedef struct { LONG magic, x, y; } TestMem;
static TestMem *g_tm;
static BOOL WINAPI test_GetCursorPos(LPPOINT pt)
{
    if (!g_tm) {
        HANDLE h = OpenFileMappingA(FILE_MAP_READ, FALSE, "Local\\IncJP_Test");
        if (h) g_tm = (TestMem *)MapViewOfFile(h, FILE_MAP_READ, 0, 0, sizeof(TestMem));
    }
    if (g_tm && g_tm->magic == 0x4A434E49) { pt->x = g_tm->x; pt->y = g_tm->y; return TRUE; }
    return GetCursorPos(pt);
}
static void *g_pGetCursor = (void *)test_GetCursorPos;
static void test_setup(void)
{
    /* 0x45ef55 / 0x45efb5: call dword ptr [GetCursorPos] → call dword ptr [g_pGetCursor] */
    DWORD a = (DWORD)&g_pGetCursor;
    patch_bytes(0x45ef57, &a, 4);
    patch_bytes(0x45efb7, &a, 4);
}
#endif

static void setup(void)
{
    if (!is_known_exe()) return;
    char env[MAX_PATH];
    DWORD n = GetEnvironmentVariableA("INCJP_DATA", env, MAX_PATH);
    if (n && n < MAX_PATH - 2) {
        lstrcpyA(g_data, env);
        if (g_data[n - 1] != '\\') lstrcatA(g_data, "\\");
    } else if (!extract_pack()) {
        return;
    }
    HMODULE exe = GetModuleHandleA(NULL);
    real_CreateFileA = hook_iat(exe, "KERNEL32.dll", "CreateFileA", my_CreateFileA);
    real_OpenFile = hook_iat(exe, "KERNEL32.dll", "OpenFile", my_OpenFile);
    real_FindFirstFileA = hook_iat(exe, "KERNEL32.dll", "FindFirstFileA", my_FindFirstFileA);
    real_sopen = hook_iat(exe, "MSVCRT.dll", "_sopen", my_sopen);
    real_fopen = hook_iat(exe, "MSVCRT.dll", "fopen", my_fopen);
    if (!real_CreateFileA) real_CreateFileA = CreateFileA;
    if (!real_OpenFile) real_OpenFile = OpenFile;
    if (!real_FindFirstFileA) real_FindFirstFileA = FindFirstFileA;
    load_names();
    /* 分岐表の English の行き先を Japanese へ */
    DWORD jp = 0x44a44b;
    if (!patch_bytes(0x44a4d8, &jp, 4)) return;
    patch_desc();
    patch_wrap();
    /* 採用した兵の仮の名前 "Soldier %d"（11 バイトの欄）→ 「兵士 %d」 */
    if (!memcmp((void *)0x4ccc8c, "Soldier %d", 11)) patch_bytes(0x4ccc8c, "\x95\xba\x8e\x6d %d", 8);
    g_active = 1;
#ifdef INCJP_TEST
    test_setup();
#endif
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = h;
        DisableThreadLibraryCalls(h);
        setup();
    }
    return TRUE;
}
