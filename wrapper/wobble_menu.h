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
