/* 本物の winmm へ渡す関数（自動生成） */
#define N_FWD 191
static const char *const g_fwd_names[N_FWD] = {
    "CloseDriver",
    "DefDriverProc",
    "DriverCallback",
    "DrvGetModuleHandle",
    "GetDriverModuleHandle",
    "NotifyCallbackData",
    "OpenDriver",
    "PlaySound",
    "PlaySoundA",
    "PlaySoundW",
    "SendDriverMessage",
    "WOW32DriverCallback",
    "WOW32ResolveMultiMediaHandle",
    "WOWAppExit",
    "aux32Message",
    "auxGetDevCapsA",
    "auxGetDevCapsW",
    "auxGetNumDevs",
    "auxGetVolume",
    "auxOutMessage",
    "auxSetVolume",
    "joy32Message",
    "joyConfigChanged",
    "joyGetDevCapsA",
    "joyGetDevCapsW",
    "joyGetNumDevs",
    "joyGetPos",
    "joyGetPosEx",
    "joyGetThreshold",
    "joyReleaseCapture",
    "joySetCapture",
    "joySetThreshold",
    "mci32Message",
    "mciDriverNotify",
    "mciDriverYield",
    "mciExecute",
    "mciFreeCommandResource",
    "mciGetCreatorTask",
    "mciGetDeviceIDA",
    "mciGetDeviceIDFromElementIDA",
    "mciGetDeviceIDFromElementIDW",
    "mciGetDeviceIDW",
    "mciGetDriverData",
    "mciGetErrorStringA",
    "mciGetErrorStringW",
    "mciGetYieldProc",
    "mciLoadCommandResource",
    "mciSendCommandW",
    "mciSendStringA",
    "mciSendStringW",
    "mciSetDriverData",
    "mciSetYieldProc",
    "mid32Message",
    "midiConnect",
    "midiDisconnect",
    "midiInAddBuffer",
    "midiInClose",
    "midiInGetDevCapsA",
    "midiInGetDevCapsW",
    "midiInGetErrorTextA",
    "midiInGetErrorTextW",
    "midiInGetID",
    "midiInGetNumDevs",
    "midiInMessage",
    "midiInOpen",
    "midiInPrepareHeader",
    "midiInReset",
    "midiInStart",
    "midiInStop",
    "midiInUnprepareHeader",
    "midiOutCacheDrumPatches",
    "midiOutCachePatches",
    "midiOutClose",
    "midiOutGetDevCapsA",
    "midiOutGetDevCapsW",
    "midiOutGetErrorTextA",
    "midiOutGetErrorTextW",
    "midiOutGetID",
    "midiOutGetNumDevs",
    "midiOutGetVolume",
    "midiOutLongMsg",
    "midiOutMessage",
    "midiOutOpen",
    "midiOutPrepareHeader",
    "midiOutReset",
    "midiOutSetVolume",
    "midiOutShortMsg",
    "midiOutUnprepareHeader",
    "midiStreamClose",
    "midiStreamOpen",
    "midiStreamOut",
    "midiStreamPause",
    "midiStreamPosition",
    "midiStreamProperty",
    "midiStreamRestart",
    "midiStreamStop",
    "mixerClose",
    "mixerGetControlDetailsA",
    "mixerGetControlDetailsW",
    "mixerGetDevCapsA",
    "mixerGetDevCapsW",
    "mixerGetID",
    "mixerGetLineControlsA",
    "mixerGetLineControlsW",
    "mixerGetLineInfoA",
    "mixerGetLineInfoW",
    "mixerGetNumDevs",
    "mixerMessage",
    "mixerOpen",
    "mixerSetControlDetails",
    "mmDrvInstall",
    "mmGetCurrentTask",
    "mmTaskBlock",
    "mmTaskCreate",
    "mmTaskSignal",
    "mmTaskYield",
    "mmioAdvance",
    "mmioAscend",
    "mmioClose",
    "mmioCreateChunk",
    "mmioDescend",
    "mmioFlush",
    "mmioGetInfo",
    "mmioInstallIOProcA",
    "mmioInstallIOProcW",
    "mmioOpenA",
    "mmioOpenW",
    "mmioRead",
    "mmioRenameA",
    "mmioRenameW",
    "mmioSeek",
    "mmioSendMessage",
    "mmioSetBuffer",
    "mmioSetInfo",
    "mmioStringToFOURCCA",
    "mmioStringToFOURCCW",
    "mmioWrite",
    "mmsystemGetVersion",
    "mod32Message",
    "mxd32Message",
    "sndPlaySoundA",
    "sndPlaySoundW",
    "tid32Message",
    "timeBeginPeriod",
    "timeEndPeriod",
    "timeGetDevCaps",
    "timeGetSystemTime",
    "timeGetTime",
    "timeKillEvent",
    "timeSetEvent",
    "waveInAddBuffer",
    "waveInClose",
    "waveInGetDevCapsA",
    "waveInGetDevCapsW",
    "waveInGetErrorTextA",
    "waveInGetErrorTextW",
    "waveInGetID",
    "waveInGetNumDevs",
    "waveInGetPosition",
    "waveInMessage",
    "waveInOpen",
    "waveInPrepareHeader",
    "waveInReset",
    "waveInStart",
    "waveInStop",
    "waveInUnprepareHeader",
    "waveOutBreakLoop",
    "waveOutClose",
    "waveOutGetDevCapsA",
    "waveOutGetDevCapsW",
    "waveOutGetErrorTextA",
    "waveOutGetErrorTextW",
    "waveOutGetID",
    "waveOutGetNumDevs",
    "waveOutGetPitch",
    "waveOutGetPlaybackRate",
    "waveOutGetPosition",
    "waveOutGetVolume",
    "waveOutMessage",
    "waveOutOpen",
    "waveOutPause",
    "waveOutPrepareHeader",
    "waveOutReset",
    "waveOutRestart",
    "waveOutSetPitch",
    "waveOutSetPlaybackRate",
    "waveOutSetVolume",
    "waveOutUnprepareHeader",
    "waveOutWrite",
    "wid32Message",
    "wod32Message",
};
FWD(CloseDriver, 0)
FWD(DefDriverProc, 1)
FWD(DriverCallback, 2)
FWD(DrvGetModuleHandle, 3)
FWD(GetDriverModuleHandle, 4)
FWD(NotifyCallbackData, 5)
FWD(OpenDriver, 6)
FWD(PlaySound, 7)
FWD(PlaySoundA, 8)
FWD(PlaySoundW, 9)
FWD(SendDriverMessage, 10)
FWD(WOW32DriverCallback, 11)
FWD(WOW32ResolveMultiMediaHandle, 12)
FWD(WOWAppExit, 13)
FWD(aux32Message, 14)
FWD(auxGetDevCapsA, 15)
FWD(auxGetDevCapsW, 16)
FWD(auxGetNumDevs, 17)
FWD(auxGetVolume, 18)
FWD(auxOutMessage, 19)
FWD(auxSetVolume, 20)
FWD(joy32Message, 21)
FWD(joyConfigChanged, 22)
FWD(joyGetDevCapsA, 23)
FWD(joyGetDevCapsW, 24)
FWD(joyGetNumDevs, 25)
FWD(joyGetPos, 26)
FWD(joyGetPosEx, 27)
FWD(joyGetThreshold, 28)
FWD(joyReleaseCapture, 29)
FWD(joySetCapture, 30)
FWD(joySetThreshold, 31)
FWD(mci32Message, 32)
FWD(mciDriverNotify, 33)
FWD(mciDriverYield, 34)
FWD(mciExecute, 35)
FWD(mciFreeCommandResource, 36)
FWD(mciGetCreatorTask, 37)
FWD(mciGetDeviceIDA, 38)
FWD(mciGetDeviceIDFromElementIDA, 39)
FWD(mciGetDeviceIDFromElementIDW, 40)
FWD(mciGetDeviceIDW, 41)
FWD(mciGetDriverData, 42)
FWD(mciGetErrorStringA, 43)
FWD(mciGetErrorStringW, 44)
FWD(mciGetYieldProc, 45)
FWD(mciLoadCommandResource, 46)
FWD(mciSendCommandW, 47)
FWD(mciSendStringA, 48)
FWD(mciSendStringW, 49)
FWD(mciSetDriverData, 50)
FWD(mciSetYieldProc, 51)
FWD(mid32Message, 52)
FWD(midiConnect, 53)
FWD(midiDisconnect, 54)
FWD(midiInAddBuffer, 55)
FWD(midiInClose, 56)
FWD(midiInGetDevCapsA, 57)
FWD(midiInGetDevCapsW, 58)
FWD(midiInGetErrorTextA, 59)
FWD(midiInGetErrorTextW, 60)
FWD(midiInGetID, 61)
FWD(midiInGetNumDevs, 62)
FWD(midiInMessage, 63)
FWD(midiInOpen, 64)
FWD(midiInPrepareHeader, 65)
FWD(midiInReset, 66)
FWD(midiInStart, 67)
FWD(midiInStop, 68)
FWD(midiInUnprepareHeader, 69)
FWD(midiOutCacheDrumPatches, 70)
FWD(midiOutCachePatches, 71)
FWD(midiOutClose, 72)
FWD(midiOutGetDevCapsA, 73)
FWD(midiOutGetDevCapsW, 74)
FWD(midiOutGetErrorTextA, 75)
FWD(midiOutGetErrorTextW, 76)
FWD(midiOutGetID, 77)
FWD(midiOutGetNumDevs, 78)
FWD(midiOutGetVolume, 79)
FWD(midiOutLongMsg, 80)
FWD(midiOutMessage, 81)
FWD(midiOutOpen, 82)
FWD(midiOutPrepareHeader, 83)
FWD(midiOutReset, 84)
FWD(midiOutSetVolume, 85)
FWD(midiOutShortMsg, 86)
FWD(midiOutUnprepareHeader, 87)
FWD(midiStreamClose, 88)
FWD(midiStreamOpen, 89)
FWD(midiStreamOut, 90)
FWD(midiStreamPause, 91)
FWD(midiStreamPosition, 92)
FWD(midiStreamProperty, 93)
FWD(midiStreamRestart, 94)
FWD(midiStreamStop, 95)
FWD(mixerClose, 96)
FWD(mixerGetControlDetailsA, 97)
FWD(mixerGetControlDetailsW, 98)
FWD(mixerGetDevCapsA, 99)
FWD(mixerGetDevCapsW, 100)
FWD(mixerGetID, 101)
FWD(mixerGetLineControlsA, 102)
FWD(mixerGetLineControlsW, 103)
FWD(mixerGetLineInfoA, 104)
FWD(mixerGetLineInfoW, 105)
FWD(mixerGetNumDevs, 106)
FWD(mixerMessage, 107)
FWD(mixerOpen, 108)
FWD(mixerSetControlDetails, 109)
FWD(mmDrvInstall, 110)
FWD(mmGetCurrentTask, 111)
FWD(mmTaskBlock, 112)
FWD(mmTaskCreate, 113)
FWD(mmTaskSignal, 114)
FWD(mmTaskYield, 115)
FWD(mmioAdvance, 116)
FWD(mmioAscend, 117)
FWD(mmioClose, 118)
FWD(mmioCreateChunk, 119)
FWD(mmioDescend, 120)
FWD(mmioFlush, 121)
FWD(mmioGetInfo, 122)
FWD(mmioInstallIOProcA, 123)
FWD(mmioInstallIOProcW, 124)
FWD(mmioOpenA, 125)
FWD(mmioOpenW, 126)
FWD(mmioRead, 127)
FWD(mmioRenameA, 128)
FWD(mmioRenameW, 129)
FWD(mmioSeek, 130)
FWD(mmioSendMessage, 131)
FWD(mmioSetBuffer, 132)
FWD(mmioSetInfo, 133)
FWD(mmioStringToFOURCCA, 134)
FWD(mmioStringToFOURCCW, 135)
FWD(mmioWrite, 136)
FWD(mmsystemGetVersion, 137)
FWD(mod32Message, 138)
FWD(mxd32Message, 139)
FWD(sndPlaySoundA, 140)
FWD(sndPlaySoundW, 141)
FWD(tid32Message, 142)
FWD(timeBeginPeriod, 143)
FWD(timeEndPeriod, 144)
FWD(timeGetDevCaps, 145)
FWD(timeGetSystemTime, 146)
FWD(timeGetTime, 147)
FWD(timeKillEvent, 148)
FWD(timeSetEvent, 149)
FWD(waveInAddBuffer, 150)
FWD(waveInClose, 151)
FWD(waveInGetDevCapsA, 152)
FWD(waveInGetDevCapsW, 153)
FWD(waveInGetErrorTextA, 154)
FWD(waveInGetErrorTextW, 155)
FWD(waveInGetID, 156)
FWD(waveInGetNumDevs, 157)
FWD(waveInGetPosition, 158)
FWD(waveInMessage, 159)
FWD(waveInOpen, 160)
FWD(waveInPrepareHeader, 161)
FWD(waveInReset, 162)
FWD(waveInStart, 163)
FWD(waveInStop, 164)
FWD(waveInUnprepareHeader, 165)
FWD(waveOutBreakLoop, 166)
FWD(waveOutClose, 167)
FWD(waveOutGetDevCapsA, 168)
FWD(waveOutGetDevCapsW, 169)
FWD(waveOutGetErrorTextA, 170)
FWD(waveOutGetErrorTextW, 171)
FWD(waveOutGetID, 172)
FWD(waveOutGetNumDevs, 173)
FWD(waveOutGetPitch, 174)
FWD(waveOutGetPlaybackRate, 175)
FWD(waveOutGetPosition, 176)
FWD(waveOutGetVolume, 177)
FWD(waveOutMessage, 178)
FWD(waveOutOpen, 179)
FWD(waveOutPause, 180)
FWD(waveOutPrepareHeader, 181)
FWD(waveOutReset, 182)
FWD(waveOutRestart, 183)
FWD(waveOutSetPitch, 184)
FWD(waveOutSetPlaybackRate, 185)
FWD(waveOutSetVolume, 186)
FWD(waveOutUnprepareHeader, 187)
FWD(waveOutWrite, 188)
FWD(wid32Message, 189)
FWD(wod32Message, 190)
