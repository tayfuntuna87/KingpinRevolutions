/* Arka Mahalle - XInput gamepad katmani.
 *
 * Motor (kingpinrevolutions.exe / kingpin.exe) Quake II'nin winmm joystick kodunu
 * kullanir: joyGetNumDevs / joyGetDevCapsA / joyGetPosEx. Bu dosya exe'nin
 * import tablosundaki bu uc islevi yakalar ve XInput gamepad'i 6 eksenli,
 * 12 tuslu, POV'lu sanal bir joystick olarak sunar. Boylece analog hareket ve
 * bakis motorun kendi joy_advanced yolundan gelir; tuslar JOY1-4 / AUX5-12 /
 * AUX29-32 olarak config'ten atanir (gamepad.cfg).
 *
 * Menu acikken (cls.key_dest == key_menu) sanal joystick nötr kalir; gamepad
 * ok tuslari / Enter / ESC ve fare imleci olarak davranir.
 *
 * Ortam degiskenleri:
 *   ARKA_GAMEPAD=0          katmani tamamen kapatir (gercek winmm joystick kalir)
 *   ARKA_PAD_INVERT_Y=1     sag analog dikey ekseni ters cevirir
 *   ARKA_PAD_DEBUG=1        saniyede bir durum gunlugu
 *
 * Sanal joystick haritasi (wrapper icinde sabit):
 *   X ekseni  = sol analog yatay   (joy_advaxisx 3 = yan adim)
 *   Y ekseni  = sol analog dikey   (joy_advaxisy 1 = ileri/geri)
 *   R ekseni  = sag analog yatay   (joy_advaxisr 4 = donus)
 *   U ekseni  = sag analog dikey   (joy_advaxisu 2 = yukari/asagi bakis)
 *   Tus 0..3  = A B X Y            -> JOY1..JOY4
 *   Tus 4..5  = LB RB              -> AUX5 AUX6
 *   Tus 6     = Back/View          -> AUX7
 *   Tus 7     = (Start: motora gitmez, ESC olarak gonderilir)
 *   Tus 8     = L3 (sprint wrapper icinde; ayrica AUX9 olarak da gelir)
 *   Tus 9     = R3                 -> AUX10
 *   Tus 10    = LT                 -> AUX11
 *   Tus 11    = RT                 -> AUX12
 *   D-pad     = POV                -> AUX29 yukari, AUX30 sag, AUX31 asagi, AUX32 sol
 */

#include <mmsystem.h>

typedef struct {
    WORD wButtons; BYTE bLeftTrigger; BYTE bRightTrigger;
    SHORT sThumbLX; SHORT sThumbLY; SHORT sThumbRX; SHORT sThumbRY;
} arka_xgamepad_t;
typedef struct { DWORD dwPacketNumber; arka_xgamepad_t Gamepad; } arka_xstate_t;
typedef DWORD (WINAPI *arka_xinput_get_t)(DWORD, arka_xstate_t*);

#define XPAD_DPAD_UP        0x0001
#define XPAD_DPAD_DOWN      0x0002
#define XPAD_DPAD_LEFT      0x0004
#define XPAD_DPAD_RIGHT     0x0008
#define XPAD_START          0x0010
#define XPAD_BACK           0x0020
#define XPAD_LTHUMB         0x0040
#define XPAD_RTHUMB         0x0080
#define XPAD_LSHOULDER      0x0100
#define XPAD_RSHOULDER      0x0200
#define XPAD_A              0x1000
#define XPAD_B              0x2000
#define XPAD_X              0x4000
#define XPAD_Y              0x8000

/* Motorun cls.key_dest adresi (kingpinrevolutions.exe 1.21 tabani). Imza dogrulanir. */
#define KP_KEYDEST_ADDR     0x0127a184u
#define KP_KEYDEST_SIG_ADDR 0x0042a612u
static const unsigned char k_keydest_sig[] = {0x83,0x3d,0x84,0xa1,0x27,0x01,0x00};

static arka_xinput_get_t g_pad_xget = NULL;
static int   g_pad_enabled = 0, g_pad_slot = -1, g_pad_connected = 0;
static DWORD g_pad_rescan_time = 0;
static arka_xgamepad_t g_pad_cur;
static int   g_pad_sprint = 0;
static WORD  g_pad_prev_buttons = 0;     /* oyun icindeki kenar algilama (L3 / Start) */
static int   g_pad_keydest_ok = -1;
static HWND  g_pad_hwnd = NULL;
static int   g_pad_invert_y = 0, g_pad_debug = 0;
static int   g_pad_hooked = 0;
static void **g_pad_iat_numdevs = NULL, **g_pad_iat_caps = NULL, **g_pad_iat_pos = NULL;
static void  *g_pad_orig_numdevs = NULL, *g_pad_orig_caps = NULL, *g_pad_orig_pos = NULL;

static int PadEnvFlag(const char *name, int def) {
    char v[8];
    if (GetEnvironmentVariableA(name, v, sizeof(v)) > 0) return v[0] == '1';
    return def;
}

static int PadKeyDest(void) {
    /* -1: bilinmiyor (imza tutmadi) */
    if (g_pad_keydest_ok < 0) {
        HMODULE exe = GetModuleHandleA(NULL);
        g_pad_keydest_ok = 0;
        if (exe == (HMODULE)0x00400000 &&
            memcmp((const void*)KP_KEYDEST_SIG_ADDR, k_keydest_sig, sizeof(k_keydest_sig)) == 0) {
            g_pad_keydest_ok = 1;
            LogMsg("[GAMEPAD] Menu state (key_dest) found\n");
        } else LogMsg("[GAMEPAD] Menu state signature mismatch; menu navigation disabled\n");
    }
    if (!g_pad_keydest_ok) return -1;
    return *(volatile int*)KP_KEYDEST_ADDR;
}

static void PadLoadXInput(void) {
    static const char *dlls[] = {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"};
    int i;
    for (i = 0; i < 3 && !g_pad_xget; i++) {
        HMODULE h = LoadLibraryA(dlls[i]);
        if (h) {
            g_pad_xget = (arka_xinput_get_t)GetProcAddress(h, "XInputGetState");
            if (g_pad_xget) LogMsg("[GAMEPAD] %s loaded\n", dlls[i]);
        }
    }
    if (!g_pad_xget) LogMsg("[GAMEPAD] XInput not available\n");
}

/* Bagli kolu okur; bagli degilse en fazla 1.5 sn'de bir yeniden tarar
   (bagli olmayan yuvalari her karede sorgulamak yavastir). */
static void PadPoll(void) {
    arka_xstate_t st; DWORD now = GetTickCount(); int i;
    static int loaded = 0;
    if (!loaded) { loaded = 1; PadLoadXInput(); }
    if (!g_pad_xget) { memset(&g_pad_cur, 0, sizeof(g_pad_cur)); g_pad_connected = 0; return; }
    if (g_pad_slot >= 0) {
        memset(&st, 0, sizeof(st));
        if (g_pad_xget((DWORD)g_pad_slot, &st) == 0) { g_pad_cur = st.Gamepad; g_pad_connected = 1; return; }
        LogMsg("[GAMEPAD] Controller %d disconnected\n", g_pad_slot);
        g_pad_slot = -1; g_pad_rescan_time = now;
    }
    memset(&g_pad_cur, 0, sizeof(g_pad_cur)); g_pad_connected = 0;
    if (g_pad_rescan_time && now - g_pad_rescan_time < 1500) return;
    g_pad_rescan_time = now ? now : 1;
    for (i = 0; i < 4; i++) {
        memset(&st, 0, sizeof(st));
        if (g_pad_xget((DWORD)i, &st) == 0) {
            g_pad_slot = i; g_pad_cur = st.Gamepad; g_pad_connected = 1;
            LogMsg("[GAMEPAD] Controller connected on slot %d\n", i);
            return;
        }
    }
}

/* Radyal olu bolge + yeniden olcekleme; cikis yonu korunur, buyukluk 0..1. */
static void PadStick(SHORT sx, SHORT sy, float dead, float expo, float *ox, float *oy) {
    float x = (float)sx / 32767.0f, y = (float)sy / 32767.0f;
    float m = sqrtf(x * x + y * y), k;
    if (x < -1) x = -1; if (y < -1) y = -1;
    if (m <= dead) { *ox = *oy = 0.0f; return; }
    k = (m - dead) / (1.0f - dead); if (k > 1.0f) k = 1.0f;
    if (expo != 1.0f) k = powf(k, expo);
    *ox = x / m * k; *oy = y / m * k;
}

static DWORD PadAxisRaw(float v) {
    int r = 32768 + (int)(v * 32767.0f);
    if (r < 0) r = 0; if (r > 65535) r = 65535;
    return (DWORD)r;
}

static MMRESULT WINAPI Pad_joyGetNumDevs_hook(void) { return 1; }

static MMRESULT WINAPI Pad_joyGetDevCapsA_hook(UINT_PTR id, LPJOYCAPSA pjc, UINT cbjc) {
    if (id != 0) return JOYERR_UNPLUGGED;
    if (!pjc || cbjc < sizeof(JOYCAPSA)) return MMSYSERR_INVALPARAM;
    memset(pjc, 0, cbjc);
    pjc->wMid = 1; pjc->wPid = 1;
    lstrcpynA(pjc->szPname, "Arka Mahalle Gamepad", MAXPNAMELEN);
    pjc->wXmax = pjc->wYmax = pjc->wZmax = 65535;
    pjc->wRmax = pjc->wUmax = pjc->wVmax = 65535;
    pjc->wNumButtons = 12; pjc->wMaxButtons = 32;
    pjc->wPeriodMin = 10; pjc->wPeriodMax = 1000;
    pjc->wNumAxes = 6; pjc->wMaxAxes = 6;
    pjc->wCaps = JOYCAPS_HASZ | JOYCAPS_HASR | JOYCAPS_HASU | JOYCAPS_HASV | JOYCAPS_HASPOV | JOYCAPS_POV4DIR;
    return JOYERR_NOERROR;
}

static MMRESULT WINAPI Pad_joyGetPosEx_hook(UINT id, LPJOYINFOEX pji) {
    float lx, ly, rx, ry, scale; WORD b; DWORD buttons = 0; int kd;
    if (id != 0) return JOYERR_UNPLUGGED;
    if (!pji || pji->dwSize < sizeof(JOYINFOEX)) return MMSYSERR_INVALPARAM;
    PadPoll();
    {   DWORD size = pji->dwSize, flags = pji->dwFlags;
        memset(pji, 0, sizeof(JOYINFOEX)); pji->dwSize = size; pji->dwFlags = flags; }
    pji->dwXpos = pji->dwYpos = pji->dwZpos = pji->dwRpos = pji->dwUpos = pji->dwVpos = 32768;
    pji->dwPOV = JOY_POVCENTERED;
    kd = PadKeyDest();
    if (!g_pad_connected || (kd != 0 && kd != -1)) {
        /* Menu, konsol veya mesaj yaziminda oyuna hicbir sey gitmez. */
        g_pad_sprint = 0;
        return JOYERR_NOERROR;
    }
    b = g_pad_cur.wButtons;

    /* L3: sprint (modern davranis: basinca acilir, cubuk birakilinca kapanir). */
    if ((b & XPAD_LTHUMB) && !(g_pad_prev_buttons & XPAD_LTHUMB)) g_pad_sprint = !g_pad_sprint;
    g_pad_prev_buttons = b;

    PadStick(g_pad_cur.sThumbLX, g_pad_cur.sThumbLY, 0.16f, 1.0f, &lx, &ly);
    if (sqrtf(lx * lx + ly * ly) < 0.30f || ly < -0.2f) g_pad_sprint = 0;
    scale = g_pad_sprint ? 1.0f : 0.62f;
    lx *= scale; ly *= scale;

    PadStick(g_pad_cur.sThumbRX, g_pad_cur.sThumbRY, 0.12f, 1.8f, &rx, &ry);
    if (g_pad_cur.bLeftTrigger > 40) { rx *= 0.50f; ry *= 0.50f; }   /* ADS'de hassas nisan */
    if (g_pad_invert_y) ry = -ry;

    pji->dwXpos = PadAxisRaw(lx);        /* sag pozitif: yan adim saga */
    pji->dwYpos = PadAxisRaw(ly);        /* yukari pozitif: ileri */
    pji->dwRpos = PadAxisRaw(-rx);       /* saga: yaw azalir = saga don */
    pji->dwUpos = PadAxisRaw(-ry);       /* yukari: pitch azalir = yukari bak */

    if (b & XPAD_A) buttons |= 1u << 0;
    if (b & XPAD_B) buttons |= 1u << 1;
    if (b & XPAD_X) buttons |= 1u << 2;
    if (b & XPAD_Y) buttons |= 1u << 3;
    if (b & XPAD_LSHOULDER) buttons |= 1u << 4;
    if (b & XPAD_RSHOULDER) buttons |= 1u << 5;
    if (b & XPAD_BACK) buttons |= 1u << 6;
    if (b & XPAD_LTHUMB) buttons |= 1u << 8;
    if (b & XPAD_RTHUMB) buttons |= 1u << 9;
    if (g_pad_cur.bLeftTrigger > 40) buttons |= 1u << 10;
    if (g_pad_cur.bRightTrigger > 40) buttons |= 1u << 11;
    pji->dwButtons = buttons;
    {   int n = 0; DWORD bit; for (bit = buttons; bit; bit &= bit - 1) n++; pji->dwButtonNumber = (DWORD)n; }

    if (b & XPAD_DPAD_UP) pji->dwPOV = JOY_POVFORWARD;
    else if (b & XPAD_DPAD_DOWN) pji->dwPOV = JOY_POVBACKWARD;
    else if (b & XPAD_DPAD_LEFT) pji->dwPOV = JOY_POVLEFT;
    else if (b & XPAD_DPAD_RIGHT) pji->dwPOV = JOY_POVRIGHT;
    return JOYERR_NOERROR;
}

/* ---- Menu ve Start: klavye / fare olaylari ---- */
static void PadPostKey(UINT vk, UINT scan, int extended, int down) {
    LPARAM lp = 1 | ((LPARAM)scan << 16) | (extended ? (1 << 24) : 0);
    if (!down) lp |= (LPARAM)((1u << 30) | (1u << 31));
    if (g_pad_hwnd) PostMessageA(g_pad_hwnd, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
}
static void PadTapKey(UINT vk, UINT scan, int extended) { PadPostKey(vk, scan, extended, 1); PadPostKey(vk, scan, extended, 0); }

/* Motor joystick'i renderer'dan (bu DLL'den) once arar; kancalar kurulduktan
   sonra motorun kendi IN_StartupJoystick'ini bir kez yeniden calistir. */
#define KP_IN_STARTUPJOYSTICK 0x00428acdu
static const unsigned char k_startjoy_sig[] = {0x55,0x8b,0xec,0x81,0xec,0xa0,0x01,0x00,0x00,0xc7,0x05,0xc4,0xfd,0x69,0x00,0x00};
static void PadRestartEngineJoystick(void) {
    static int done = 0;
    if (done || !g_pad_hooked) return;
    done = 1;
    if (GetModuleHandleA(NULL) == (HMODULE)0x00400000 &&
        memcmp((const void*)KP_IN_STARTUPJOYSTICK, k_startjoy_sig, sizeof(k_startjoy_sig)) == 0) {
        ((void (*)(void))KP_IN_STARTUPJOYSTICK)();
        LogMsg("[GAMEPAD] Engine joystick re-initialised on virtual device\n");
    } else LogMsg("[GAMEPAD] IN_StartupJoystick signature mismatch; use 'in_initjoy'/restart if no joystick\n");
}

static void PadFrame(HDC hdc) {
    static WORD prev = 0; static int last_kd = -2, dir_prev = 0;
    static DWORD dir_next = 0, last_time = 0, debug_time = 0;
    static float cur_ax = 0.0f, cur_ay = 0.0f;
    WORD b, pressed; int kd, dir = 0; DWORD now = GetTickCount(); float dt;
    if (!g_pad_enabled) return;
    PadRestartEngineJoystick();
    if (hdc) { HWND w = WindowFromDC(hdc); if (w) g_pad_hwnd = w; }
    if (!g_pad_hwnd || GetForegroundWindow() != g_pad_hwnd) { prev = 0; last_time = now; return; }
    PadPoll();
    if (!g_pad_connected) { prev = 0; last_time = now; return; }
    dt = last_time ? (float)(now - last_time) * 0.001f : 0.0f; if (dt > 0.1f) dt = 0.1f; last_time = now;
    b = g_pad_cur.wButtons; kd = PadKeyDest();
    if (kd != last_kd) { prev = b; last_kd = kd; dir_prev = 0; }   /* gecis anindaki basili tuslari yut */
    pressed = (WORD)(b & ~prev);

    if (g_pad_debug && now - debug_time > 1000) {
        LogMsg("[PAD DEBUG] slot=%d keydest=%d buttons=%04x L=(%d,%d) R=(%d,%d) LT=%d RT=%d sprint=%d\n",
            g_pad_slot, kd, b, g_pad_cur.sThumbLX, g_pad_cur.sThumbLY, g_pad_cur.sThumbRX, g_pad_cur.sThumbRY,
            g_pad_cur.bLeftTrigger, g_pad_cur.bRightTrigger, g_pad_sprint);
        debug_time = now;
    }

    if (pressed & XPAD_START) PadTapKey(VK_ESCAPE, 0x01, 0);   /* oyunda menu ac, menude geri/kapat */

    if (kd == 3) {
        float lx, ly, rx, ry;
        if (pressed & XPAD_A) PadTapKey(VK_RETURN, 0x1c, 0);
        if (pressed & XPAD_B) PadTapKey(VK_ESCAPE, 0x01, 0);
        PadStick(g_pad_cur.sThumbLX, g_pad_cur.sThumbLY, 0.5f, 1.0f, &lx, &ly);
        if ((b & XPAD_DPAD_UP) || ly > 0.4f) dir = 1;
        else if ((b & XPAD_DPAD_DOWN) || ly < -0.4f) dir = 2;
        else if ((b & XPAD_DPAD_LEFT) || lx < -0.4f) dir = 3;
        else if ((b & XPAD_DPAD_RIGHT) || lx > 0.4f) dir = 4;
        if (dir && (dir != dir_prev || now >= dir_next)) {
            static const UINT vk[5] = {0, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT};
            static const UINT sc[5] = {0, 0x48, 0x50, 0x4b, 0x4d};
            PadTapKey(vk[dir], sc[dir], 1);
            dir_next = now + (dir != dir_prev ? 380 : 110);
        }
        dir_prev = dir;
        /* Sag analog: fare imleci; RT: sol tik (fareyle calisan menu ogeleri icin). */
        PadStick(g_pad_cur.sThumbRX, g_pad_cur.sThumbRY, 0.15f, 1.6f, &rx, &ry);
        cur_ax += rx * 1100.0f * dt; cur_ay -= ry * 1100.0f * dt;
        if (cur_ax >= 1.0f || cur_ax <= -1.0f || cur_ay >= 1.0f || cur_ay <= -1.0f) {
            POINT p; int mx = (int)cur_ax, my = (int)cur_ay;
            cur_ax -= (float)mx; cur_ay -= (float)my;
            if (GetCursorPos(&p)) SetCursorPos(p.x + mx, p.y + my);
        }
        {   static int rt_prev = 0; int rt = g_pad_cur.bRightTrigger > 40;
            if (rt != rt_prev && g_pad_hwnd) PostMessageA(g_pad_hwnd, rt ? WM_LBUTTONDOWN : WM_LBUTTONUP, rt ? MK_LBUTTON : 0, 0);
            rt_prev = rt; }
    } else { cur_ax = cur_ay = 0.0f; dir_prev = 0; }
    prev = b;
}

/* ---- exe import tablosu kancasi ---- */
static void **PadFindImport(HMODULE mod, const char *dll, const char *name) {
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER*)mod; IMAGE_NT_HEADERS *nt; IMAGE_IMPORT_DESCRIPTOR *imp; DWORD rva;
    if (!mod || dos->e_magic != IMAGE_DOS_SIGNATURE) return NULL;
    nt = (IMAGE_NT_HEADERS*)((BYTE*)mod + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return NULL;
    rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!rva) return NULL;
    for (imp = (IMAGE_IMPORT_DESCRIPTOR*)((BYTE*)mod + rva); imp->Name; imp++) {
        IMAGE_THUNK_DATA *orig, *thunk;
        if (_stricmp((const char*)mod + imp->Name, dll) != 0) continue;
        if (!imp->OriginalFirstThunk) continue;
        orig = (IMAGE_THUNK_DATA*)((BYTE*)mod + imp->OriginalFirstThunk);
        thunk = (IMAGE_THUNK_DATA*)((BYTE*)mod + imp->FirstThunk);
        for (; orig->u1.AddressOfData; orig++, thunk++) {
            IMAGE_IMPORT_BY_NAME *ibn;
            if (orig->u1.Ordinal & IMAGE_ORDINAL_FLAG) continue;
            ibn = (IMAGE_IMPORT_BY_NAME*)((BYTE*)mod + orig->u1.AddressOfData);
            if (strcmp((const char*)ibn->Name, name) == 0) return (void**)&thunk->u1.Function;
        }
    }
    return NULL;
}

static void PadWriteSlot(void **slot, void *value) {
    DWORD old;
    if (slot && VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) {
        *slot = value; VirtualProtect(slot, sizeof(void*), old, &old);
    }
}

static void PadInstall(void) {
    HMODULE exe = GetModuleHandleA(NULL);
    if (!PadEnvFlag("ARKA_GAMEPAD", 1)) { LogMsg("[GAMEPAD] Disabled by ARKA_GAMEPAD=0\n"); return; }
    g_pad_iat_numdevs = PadFindImport(exe, "WINMM.dll", "joyGetNumDevs");
    g_pad_iat_caps    = PadFindImport(exe, "WINMM.dll", "joyGetDevCapsA");
    g_pad_iat_pos     = PadFindImport(exe, "WINMM.dll", "joyGetPosEx");
    if (!g_pad_iat_numdevs || !g_pad_iat_caps || !g_pad_iat_pos) { LogMsg("[GAMEPAD] Host has no winmm joystick imports\n"); return; }
    g_pad_invert_y = PadEnvFlag("ARKA_PAD_INVERT_Y", 0);
    g_pad_debug = PadEnvFlag("ARKA_PAD_DEBUG", 0);
    g_pad_orig_numdevs = *g_pad_iat_numdevs; g_pad_orig_caps = *g_pad_iat_caps; g_pad_orig_pos = *g_pad_iat_pos;
    PadWriteSlot(g_pad_iat_numdevs, (void*)Pad_joyGetNumDevs_hook);
    PadWriteSlot(g_pad_iat_caps, (void*)Pad_joyGetDevCapsA_hook);
    PadWriteSlot(g_pad_iat_pos, (void*)Pad_joyGetPosEx_hook);
    g_pad_hooked = 1; g_pad_enabled = 1;
    LogMsg("[GAMEPAD] Virtual joystick installed (winmm imports hooked)\n");
}

/* vid_restart'ta bu DLL bosaltilir: exe'yi bosaltilmis koda yonlendirme. */
static void PadUninstall(void) {
    if (!g_pad_hooked) return;
    PadWriteSlot(g_pad_iat_numdevs, g_pad_orig_numdevs);
    PadWriteSlot(g_pad_iat_caps, g_pad_orig_caps);
    PadWriteSlot(g_pad_iat_pos, g_pad_orig_pos);
    g_pad_hooked = 0; g_pad_enabled = 0;
}
