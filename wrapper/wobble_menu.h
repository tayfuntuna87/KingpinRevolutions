/* Arka Mahalle - "Wobble Effect" gorsel menu secenegi.
 *
 * 1.21 yamasi (wsock32.dll) visuals menusunde "dewobble models" secenegini
 * r_dewobble cvar'ina baglar (0/1, motorun "no/yes" listesi). Bu dosya,
 * yamanin menuyu kuran kodundaki iki anlik degeri calisma aninda degistirir:
 *   etiket  : "dewobble models" -> "Wobble Effect"
 *   liste   : {"no","yes"}      -> {"yes","no"}
 * Boylece r_dewobble 0 (titreme acik) "Wobble Effect: yes", 1 "no" gorunur.
 * Menunun uygula kodu secili indeksi r_dewobble'a aynen yazdigi icin ayarin
 * kendisi degismez; yalnizca gosterim terslenir. wsock32.dll dosyasina dokunulmaz.
 *
 * Kod imzasi tutmazsa (farkli yama surumu) hicbir sey yapilmaz.
 * ARKA_WOBBLE_MENU=0 bu degisikligi kapatir.
 */

#define WS_PREF_BASE          0x11000000u
#define WS_RVA_NAME_INSN      0x0001438eu  /* movl $label, item+4    */
#define WS_RVA_LIST_INSN      0x00014398u  /* movl $list,  item+0x44 */
#define WS_PREF_ITEM_NAME     0x1106bad4u
#define WS_PREF_ITEM_LIST     0x1106bb14u
#define WS_PREF_LABEL         0x1101c38cu
#define KP_YESNO_LIST         0x0045a6fcu  /* exe: {"no","yes",NULL} */

static const char k_wobble_label[] = "Wobble Effect";

static int WobbleCheckInsn(const unsigned char *p, DWORD dst, DWORD imm) {
    return p[0] == 0xc7 && p[1] == 0x05 && memcmp(p + 2, &dst, 4) == 0 && memcmp(p + 6, &imm, 4) == 0;
}

static void WobblePatchImm(unsigned char *insn, DWORD value) {
    DWORD old;
    if (VirtualProtect(insn + 6, 4, PAGE_EXECUTE_READWRITE, &old)) {
        memcpy(insn + 6, &value, 4);
        VirtualProtect(insn + 6, 4, old, &old);
        FlushInstructionCache(GetCurrentProcess(), insn + 6, 4);
    }
}

static void WobbleMenuInstall(void) {
    HMODULE ws; unsigned char *b, *ni, *li; DWORD delta, cur;
    char v[8];
    if (GetEnvironmentVariableA("ARKA_WOBBLE_MENU", v, sizeof(v)) > 0 && v[0] == '0') return;
    ws = GetModuleHandleA("wsock32.dll");
    if (!ws) return;
    b = (unsigned char*)ws; delta = (DWORD)(uintptr_t)ws - WS_PREF_BASE;
    ni = b + WS_RVA_NAME_INSN; li = b + WS_RVA_LIST_INSN;

    /* Daha once (onceki DLL yuklemesinde) degistirildiyse etiket bizim metnimizi gosterir. */
    if (ni[0] == 0xc7 && ni[1] == 0x05) {
        memcpy(&cur, ni + 6, 4);
        if (cur && !IsBadReadPtr((void*)(uintptr_t)cur, sizeof(k_wobble_label)) &&
            memcmp((void*)(uintptr_t)cur, k_wobble_label, sizeof(k_wobble_label)) == 0) {
            LogMsg("[WOBBLE] Visuals menu already shows 'Wobble Effect'\n");
            return;
        }
    }
    if (!WobbleCheckInsn(ni, WS_PREF_ITEM_NAME + delta, WS_PREF_LABEL + delta) ||
        !WobbleCheckInsn(li, WS_PREF_ITEM_LIST + delta, KP_YESNO_LIST) ||
        memcmp((void*)(uintptr_t)(WS_PREF_LABEL + delta), "dewobble models", 16) != 0) {
        LogMsg("[WOBBLE] wsock32 patch signature mismatch; menu left unchanged\n");
        return;
    }
    {
        /* Bu DLL vid_restart'ta bosaltilabilir: metinler kalici bellekte durmali. */
        char *mem = (char*)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        const char **list; char *s;
        if (!mem) return;
        list = (const char**)mem;
        s = mem + 64;
        memcpy(s, k_wobble_label, sizeof(k_wobble_label));
        memcpy(s + 32, "yes", 4);
        memcpy(s + 48, "no", 3);
        list[0] = s + 32; list[1] = s + 48; list[2] = NULL;
        WobblePatchImm(ni, (DWORD)(uintptr_t)s);
        WobblePatchImm(li, (DWORD)(uintptr_t)list);
        /* Menu zaten kurulduysa ogenin kendisini de guncelle (yalnizca orijinal degerdeyse). */
        {   DWORD *fname = (DWORD*)(uintptr_t)(WS_PREF_ITEM_NAME + delta);
            DWORD *flist = (DWORD*)(uintptr_t)(WS_PREF_ITEM_LIST + delta);
            if (*fname == WS_PREF_LABEL + delta) *fname = (DWORD)(uintptr_t)s;
            if (*flist == KP_YESNO_LIST) *flist = (DWORD)(uintptr_t)list; }
        LogMsg("[WOBBLE] Visuals menu: 'dewobble models' shown as 'Wobble Effect' (yes = r_dewobble 0)\n");
    }
}

/* ------------------------------------------------------------------
 * Runtime menu & raytrace label patch for kingpin.exe (replaces the
 * 33-byte static disk patch so unmodified Steam/GOG v1.21 EXEs work
 * both with Setup.exe and in portable mode).
 * ------------------------------------------------------------------ */
static int ExeWriteMem(void *dst, const void *src, size_t len) {
    DWORD old;
    if (!VirtualProtect(dst, len, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memcpy(dst, src, len);
    VirtualProtect(dst, len, old, &old);
    FlushInstructionCache(GetCurrentProcess(), dst, len);
    return 1;
}

static unsigned char *ExeFindMask(unsigned char *base, DWORD size, const unsigned char *pat, const char *mask, size_t plen) {
    unsigned char *end = base + size;
    unsigned char *cur = base;
    while (cur < end) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery(cur, &mbi, sizeof(mbi)) || mbi.RegionSize == 0) break;
        if (mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
            unsigned char *rstart = (unsigned char *)mbi.BaseAddress;
            unsigned char *rend = rstart + mbi.RegionSize;
            if (rstart < cur) rstart = cur;
            if (rend > end) rend = end;
            if ((size_t)(rend - rstart) >= plen) {
                size_t limit = (size_t)(rend - rstart) - plen;
                size_t i, j;
                for (i = 0; i <= limit; i++) {
                    for (j = 0; j < plen; j++) {
                        if (mask[j] == 'x' && rstart[i + j] != pat[j]) break;
                    }
                    if (j == plen) return rstart + i;
                }
            }
        }
        cur = (unsigned char *)mbi.BaseAddress + mbi.RegionSize;
    }
    return NULL;
}

static void ExeMenuPatchInstall(void) {
    HMODULE exe = GetModuleHandleA(NULL);
    IMAGE_DOS_HEADER *dos; IMAGE_NT_HEADERS *nt;
    unsigned char *base, *p; DWORD img_size;
    static const unsigned char nop6[6] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
    int count = 0;

    if (!exe) return;
    base = (unsigned char *)exe;
    dos = (IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    nt = (IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return;
    img_size = nt->OptionalHeader.SizeOfImage;

    /* 1. NOP call dword ptr [iat] before "leE" push in main menu draw */
    {
        static const unsigned char pat1[] = {
            0x50, 0x6A, 0x00, 0x6A, 0x00, 0xFF, 0x15, 0, 0, 0, 0, 0x8D, 0x44, 0x24, 0x4C, 0x68
        };
        p = ExeFindMask(base, img_size, pat1, "xxxxxxx????xxxxx", sizeof(pat1));
        if (p && ExeWriteMem(p + 5, nop6, 6)) count++;
    }

    /* 2. NOP conditional jump (0F 84 14 01 00 00) after test dl,dl */
    {
        static const unsigned char pat2[] = {
            0x0F, 0x84, 0x1E, 0x01, 0x00, 0x00, 0x8A, 0x13, 0x84, 0xD2, 0x0F, 0x84, 0x14, 0x01, 0x00, 0x00
        };
        p = ExeFindMask(base, img_size, pat2, "xxxxxxxxxxxxxxxx", sizeof(pat2));
        if (p && ExeWriteMem(p + 10, nop6, 6)) count++;
    }

    /* 3. Reposition 5 main menu items (table of 5 x 16-byte structs) */
    {
        static const unsigned char pat3[] = {
            0,0,0,0, 0x6C,0,0,0, 0x41,0,0,0, 0,0,0,0,
            0,0,0,0, 0x40,0,0,0, 0x69,0,0,0, 0,0,0,0,
            0,0,0,0, 0x38,0,0,0, 0x9B,0,0,0, 0,0,0,0,
            0,0,0,0, 0x64,0,0,0, 0xC9,0,0,0, 0,0,0,0,
            0,0,0,0, 0x62,0,0,0, 0xED,0,0,0, 0,0,0,0
        };
        p = ExeFindMask(base, img_size, pat3,
            "????xxxxxxxxxxxx????xxxxxxxxxxxx????xxxxxxxxxxxx????xxxxxxxxxxxx????xxxxxxxxxxxx",
            sizeof(pat3));
        if (p) {
            static const DWORD new_xy[5][2] = {
                { 0xDC, 0x0076 },
                { 0xDC, 0x00A8 },
                { 0xDC, 0x00DA },
                { 0xDC, 0x010C },
                { 0xDC, 0x013E }
            };
            unsigned char buf[80];
            int k;
            memcpy(buf, p, 80);
            for (k = 0; k < 5; k++) {
                *(DWORD *)(buf + k * 16 + 4) = new_xy[k][0];
                *(DWORD *)(buf + k * 16 + 8) = new_xy[k][1];
            }
            if (ExeWriteMem(p, buf, 80)) count++;
        }
    }

    /* 4. Rename "shadows\0s" -> "raytrace\0" in visuals menu strings */
    {
        static const unsigned char pat4[] = {
            'f','o','g',0,'s','h','a','d','o','w','s',0,'s','y','n','c',' ','e','v','e'
        };
        p = ExeFindMask(base, img_size, pat4, "xxxxxxxxxxxxxxxxxxxx", sizeof(pat4));
        if (p && ExeWriteMem(p + 4, "raytrace", 9)) count++;
    }

    LogMsg("[MENU] Runtime exe patch applied (%d/4 blocks)\n", count);
}
