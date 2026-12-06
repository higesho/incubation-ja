/*
 * Battle Isle: Incubation 用の audio.dll / sound.dll
 *
 * ゲームは CD の音楽を MCI（cdaudio）で鳴らす。この DLL は cdaudio の命令だけを受け持ち、
 * ゲームのフォルダの music\ にある曲（audio.dll なら ArackNN.ogg、sound.dll なら TrackNN.ogg）を
 * libvorbisfile-3.dll で読んで waveOut で鳴らす。それ以外の関数はすべて Windows の winmm.dll へ渡す。
 *
 * MIT License
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>

/* ---------------- 本物の winmm へ渡す ---------------- */
static HMODULE g_real;
static FARPROC g_fn[256];

#define FWD(name, i) \
    __declspec(naked) void fwd_##name(void) { __asm { call ensure } __asm { jmp dword ptr [g_fn + i * 4] } }

static void load_real(void);

static __declspec(naked) void ensure(void)
{
    __asm {
        cmp g_real, 0
        jne done
        pushad
        call load_real
        popad
    done:
        ret
    }
}

#include "exports.h"

static void load_real(void)
{
    char p[MAX_PATH];
    UINT n = GetSystemDirectoryA(p, MAX_PATH - 16);
    if (!n || n >= MAX_PATH - 16) return;
    lstrcatA(p, "\\winmm.dll");
    HMODULE h = LoadLibraryA(p);
    if (!h) return;
    for (int i = 0; i < N_FWD; i++) g_fn[i] = GetProcAddress(h, g_fwd_names[i]);
    g_real = h;
}

typedef MCIERROR (WINAPI *SendCmd)(MCIDEVICEID, UINT, DWORD_PTR, DWORD_PTR);
static SendCmd real_send(void)
{
    if (!g_real) load_real();
    return g_real ? (SendCmd)GetProcAddress(g_real, "mciSendCommandA") : NULL;
}

/* ---------------- Ogg Vorbis ---------------- */
typedef struct { int version, channels; long rate; } VorbisInfo;
static int (__cdecl *ov_fopen)(const char *, void *);
static int (__cdecl *ov_clear)(void *);
static VorbisInfo *(__cdecl *ov_info)(void *, int);
static long (__cdecl *ov_read)(void *, char *, int, int, int, int, int *);
static double (__cdecl *ov_time_total)(void *, int);
#define OV_SIZE 4096    /* OggVorbis_File より大きく取る */

static HMODULE g_self;
static char g_dir[MAX_PATH];      /* ゲームのフォルダ（末尾 \） */
static const char *g_prefix = "Arack";

static int load_vorbis(void)
{
    static int tried;
    if (ov_fopen) return 1;
    if (tried) return 0;
    tried = 1;
    char p[MAX_PATH * 2];
    wsprintfA(p, "%slibvorbisfile-3.dll", g_dir);
    HMODULE h = LoadLibraryA(p);
    if (!h) return 0;
    ov_clear = (void *)GetProcAddress(h, "ov_clear");
    ov_info = (void *)GetProcAddress(h, "ov_info");
    ov_read = (void *)GetProcAddress(h, "ov_read");
    ov_time_total = (void *)GetProcAddress(h, "ov_time_total");
    *(FARPROC *)&ov_fopen = GetProcAddress(h, "ov_fopen");
    if (!ov_clear || !ov_info || !ov_read || !ov_time_total) ov_fopen = NULL;
    return ov_fopen != NULL;
}

/* 曲のフォルダ: DLL の隣の music\。無ければ作業フォルダの music\ */
static char g_music[MAX_PATH];
static void track_path(int track, char *p)
{
    if (!g_music[0]) {
        char t[MAX_PATH * 2];
        wsprintfA(t, "%smusic", g_dir);
        DWORD a = GetFileAttributesA(t);
        if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) {
            wsprintfA(g_music, "%smusic\\", g_dir);
        } else {
            DWORD n = GetCurrentDirectoryA(MAX_PATH - 16, t);
            if (n && n < MAX_PATH - 16) wsprintfA(g_music, "%s\\music\\", t);
            else lstrcpyA(g_music, "music\\");
        }
    }
    wsprintfA(p, "%s%s%02d.ogg", g_music, g_prefix, track);
}

static int track_exists(int track)
{
    char p[MAX_PATH * 2];
    track_path(track, p);
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

/* 曲の長さ（秒）。読めなければ 0 */
static int track_seconds(int track)
{
    char p[MAX_PATH * 2];
    if (!load_vorbis() || !track_exists(track)) return 0;
    track_path(track, p);
    void *vf = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, OV_SIZE);
    int s = 0;
    if (vf && ov_fopen(p, vf) == 0) {
        double t = ov_time_total(vf, -1);
        s = t > 0 ? (int)(t + 0.5) : 0;
        ov_clear(vf);
    }
    if (vf) HeapFree(GetProcessHeap(), 0, vf);
    return s;
}

/* ---------------- 鳴らす ---------------- */
#define DEV_ID 0x0CDA
static CRITICAL_SECTION g_cs;
static HANDLE g_thread;
static volatile LONG g_stop;
static int g_cur_track;
static int g_playing;
static DWORD g_time_format = MCI_FORMAT_MSF;
static int g_open_count;

typedef struct { int track; HWND notify; } PlayReq;

#define NBUF 4
#define BUFSZ 32768

static DWORD WINAPI play_thread(LPVOID arg)
{
    PlayReq req = *(PlayReq *)arg;
    HeapFree(GetProcessHeap(), 0, arg);
    char p[MAX_PATH * 2];
    track_path(req.track, p);
    void *vf = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, OV_SIZE);
    if (!vf || !load_vorbis() || ov_fopen(p, vf) != 0) {
        if (vf) HeapFree(GetProcessHeap(), 0, vf);
        g_playing = 0;
        return 0;
    }
    VorbisInfo *vi = ov_info(vf, -1);
    WAVEFORMATEX wf = { 0 };
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = (WORD)(vi ? vi->channels : 2);
    wf.nSamplesPerSec = vi ? vi->rate : 44100;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = wf.nChannels * 2;
    wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;
    HANDLE ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    HWAVEOUT wo = NULL;
    int finished = 0;
    if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) == MMSYSERR_NOERROR) {
        WAVEHDR hdr[NBUF];
        char *mem = (char *)HeapAlloc(GetProcessHeap(), 0, NBUF * BUFSZ);
        memset(hdr, 0, sizeof hdr);
        int eof = 0;
        for (;;) {
            int busy = 0;
            for (int i = 0; i < NBUF; i++) {
                if (hdr[i].dwFlags & WHDR_PREPARED) {
                    if (!(hdr[i].dwFlags & WHDR_DONE)) { busy++; continue; }
                    waveOutUnprepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
                }
                if (eof || g_stop) continue;
                int got = 0, bs;
                while (got < BUFSZ) {
                    long r = ov_read(vf, mem + i * BUFSZ + got, BUFSZ - got, 0, 2, 1, &bs);
                    if (r == 0) { eof = 1; break; }
                    if (r < 0) continue;    /* 傷んだ所は飛ばす */
                    got += r;
                }
                if (got > 0) {
                    memset(&hdr[i], 0, sizeof(WAVEHDR));
                    hdr[i].lpData = mem + i * BUFSZ;
                    hdr[i].dwBufferLength = got;
                    waveOutPrepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
                    waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR));
                    busy++;
                }
            }
            if (g_stop) break;
            if (eof && !busy) { finished = 1; break; }
            WaitForSingleObject(ev, 200);
        }
        waveOutReset(wo);
        for (int i = 0; i < NBUF; i++)
            if (hdr[i].dwFlags & WHDR_PREPARED) waveOutUnprepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
        waveOutClose(wo);
        HeapFree(GetProcessHeap(), 0, mem);
    }
    CloseHandle(ev);
    ov_clear(vf);
    HeapFree(GetProcessHeap(), 0, vf);
    g_playing = 0;
    /* 最後まで鳴ったときだけ知らせる（ゲームは次の曲へ進む） */
    if (finished && !g_stop && req.notify)
        PostMessageA(req.notify, MM_MCINOTIFY, MCI_NOTIFY_SUCCESSFUL, DEV_ID);
    return 0;
}

static void stop_play(void)
{
    if (g_thread) {
        g_stop = 1;
        WaitForSingleObject(g_thread, 5000);
        CloseHandle(g_thread);
        g_thread = NULL;
    }
    g_stop = 0;
    g_playing = 0;
}

static void start_play(int track, HWND notify)
{
    stop_play();
    if (!track_exists(track)) return;
    PlayReq *r = (PlayReq *)HeapAlloc(GetProcessHeap(), 0, sizeof(PlayReq));
    if (!r) return;
    r->track = track;
    r->notify = notify;
    g_cur_track = track;
    g_playing = 1;
    g_thread = CreateThread(NULL, 0, play_thread, r, 0, NULL);
    if (!g_thread) { HeapFree(GetProcessHeap(), 0, r); g_playing = 0; }
}

/* 位置の値から曲の番号を取り出す */
static int pos_track(DWORD v)
{
    if (g_time_format == MCI_FORMAT_TMSF) return MCI_TMSF_TRACK(v);
    return 0;
}

static int num_tracks(void)
{
    int n = 1;
    for (int t = 2; t < 100; t++) if (track_exists(t)) n = t;
    return n;
}

static int is_cd_open(DWORD flags, MCI_OPEN_PARMSA *op)
{
    if (!op) return 0;
    if (flags & MCI_OPEN_TYPE_ID) return LOWORD((DWORD_PTR)op->lpstrDeviceType) == MCI_DEVTYPE_CD_AUDIO;
    if (flags & MCI_OPEN_TYPE) return op->lpstrDeviceType && lstrcmpiA(op->lpstrDeviceType, "cdaudio") == 0;
    return 0;
}

static MCIERROR cd_command(UINT msg, DWORD_PTR flags, DWORD_PTR param)
{
    MCIERROR ret = 0;
    EnterCriticalSection(&g_cs);
    switch (msg) {
    case MCI_OPEN:
        ((MCI_OPEN_PARMSA *)param)->wDeviceID = DEV_ID;
        g_open_count++;
        break;
    case MCI_CLOSE:
        stop_play();
        if (g_open_count > 0) g_open_count--;
        break;
    case MCI_SET:
        if (param && (flags & MCI_SET_TIME_FORMAT)) g_time_format = ((MCI_SET_PARMS *)param)->dwTimeFormat;
        break;
    case MCI_PLAY: {
        MCI_PLAY_PARMS *pp = (MCI_PLAY_PARMS *)param;
        int track = g_cur_track ? g_cur_track : 2;
        if (pp && (flags & MCI_FROM)) {
            int t = pos_track(pp->dwFrom);
            if (t) track = t;
        }
        start_play(track, (pp && (flags & MCI_NOTIFY)) ? (HWND)pp->dwCallback : NULL);
        break;
    }
    case MCI_STOP:
    case MCI_PAUSE:
        stop_play();
        break;
    case MCI_STATUS: {
        MCI_STATUS_PARMS *sp = (MCI_STATUS_PARMS *)param;
        if (!sp || !(flags & MCI_STATUS_ITEM)) break;
        switch (sp->dwItem) {
        case MCI_STATUS_NUMBER_OF_TRACKS: sp->dwReturn = num_tracks(); break;
        case MCI_STATUS_LENGTH: {
            int s = 0;
            if (flags & MCI_TRACK) s = track_seconds((int)sp->dwTrack);
            else for (int t = 2; t <= num_tracks(); t++) s += track_seconds(t);
            sp->dwReturn = g_time_format == MCI_FORMAT_MILLISECONDS ? (DWORD)s * 1000 : MCI_MAKE_MSF(s / 60, s % 60, 0);
            break;
        }
        case MCI_STATUS_POSITION:
            sp->dwReturn = g_time_format == MCI_FORMAT_TMSF ? MCI_MAKE_TMSF(g_cur_track, 0, 0, 0) : 0;
            break;
        case MCI_STATUS_MODE: sp->dwReturn = g_playing ? MCI_MODE_PLAY : MCI_MODE_STOP; break;
        case MCI_STATUS_MEDIA_PRESENT: sp->dwReturn = TRUE; break;
        case MCI_STATUS_READY: sp->dwReturn = TRUE; break;
        case MCI_STATUS_TIME_FORMAT: sp->dwReturn = g_time_format; break;
        case MCI_STATUS_CURRENT_TRACK: sp->dwReturn = g_cur_track; break;
        case MCI_CDA_STATUS_TYPE_TRACK:
            sp->dwReturn = sp->dwTrack <= 1 ? MCI_CDA_TRACK_OTHER : MCI_CDA_TRACK_AUDIO;
            break;
        default: sp->dwReturn = 0; break;
        }
        break;
    }
    default:
        break;
    }
    LeaveCriticalSection(&g_cs);
    return ret;
}

MCIERROR WINAPI my_mciSendCommandA(MCIDEVICEID id, UINT msg, DWORD_PTR flags, DWORD_PTR param)
{
    if (msg == MCI_OPEN && is_cd_open((DWORD)flags, (MCI_OPEN_PARMSA *)param))
        return cd_command(msg, flags, param);
    if (id == DEV_ID)
        return cd_command(msg, flags, param);
    SendCmd f = real_send();
    return f ? f(id, msg, flags, param) : MCIERR_INTERNAL;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = h;
        DisableThreadLibraryCalls(h);
        InitializeCriticalSection(&g_cs);
        char p[MAX_PATH];
        DWORD n = GetModuleFileNameA(h, p, MAX_PATH);
        if (n && n < MAX_PATH) {
            char *s = strrchr(p, '\\');
            const char *name = s ? s + 1 : p;
            /* sound.dll は本編の曲、audio.dll は追加作戦の曲 */
            if (_strnicmp(name, "sound", 5) == 0) g_prefix = "Track";
            if (s) { s[1] = 0; lstrcpynA(g_dir, p, MAX_PATH); }
        }
    } else if (reason == DLL_PROCESS_DETACH && !r) {
        stop_play();
    }
    return TRUE;
}
