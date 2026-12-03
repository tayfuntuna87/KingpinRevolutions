/* Kingpin Revolutions kurulum programi (Windows, konsol).
   Oyunun kendi dosyalarini (main klasoru, ref_gl.dll, kingpin.exe) oyuncunun KENDI Kingpin
   kurulumundan alir; dagitimdaki PAK dosyalarini dogrular; kingpin.exe'yi 33 baytlik
   yama ile kingpinrevolutions.exe'ye cevirir; ilk ayar dosyasini ve kisayollari olusturur.
   Orijinal Kingpin kurulumuna HICBIR sey yazmaz.
   kur_veri.h dagitim_olustur.py tarafindan uretilir (hash'ler, yama tablosu, ayar sablonu). */
#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define COBJMACROS
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <objbase.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <stdarg.h>
#include "kur_veri.h"

#define GAME_DIR L"kingpinrevolutions"
#define GAME_EXE L"kingpinrevolutions.exe"

static int g_sessiz = 0, g_kisayol = 1;
static const wchar_t *g_kisayol_dizin = NULL; /* yalnizca testler icin: kisayolu bu klasore yazar */
static wchar_t g_root[MAX_PATH];

/* ------------------------------------------------------------------ konsol */
static void out(const wchar_t *fmt, ...) {
    wchar_t buf[2048]; va_list ap; DWORD n, mode; HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    va_start(ap, fmt); _vsnwprintf(buf, 2047, fmt, ap); va_end(ap); buf[2047] = 0;
    if (GetConsoleMode(h, &mode)) WriteConsoleW(h, buf, (DWORD)wcslen(buf), &n, NULL);
    else {
        char u8[6200]; int len = WideCharToMultiByte(CP_UTF8, 0, buf, -1, u8, sizeof(u8), NULL, NULL);
        if (len > 1) WriteFile(h, u8, len - 1, &n, NULL);
    }
}
static void bekle(void) {
    if (g_sessiz) return;
    out(L"\nÇıkmak için Enter'a basın...");
    getchar();
}
static void hata(const wchar_t *fmt, ...) {
    wchar_t buf[1536]; va_list ap; va_start(ap, fmt); _vsnwprintf(buf, 1535, fmt, ap); va_end(ap); buf[1535] = 0;
    out(L"\n  HATA: %ls\n", buf);
    bekle();
    ExitProcess(1);
}

/* ------------------------------------------------------------------ yardimcilar */
static int var_mi(const wchar_t *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
static int klasor_mu(const wchar_t *p) { DWORD a = GetFileAttributesW(p); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY); }
static void yol(wchar_t *dst, const wchar_t *a, const wchar_t *b) { _snwprintf(dst, MAX_PATH - 1, L"%ls\\%ls", a, b); dst[MAX_PATH - 1] = 0; }
static int icerir(const wchar_t *s, const wchar_t *sub) {
    size_t n = wcslen(sub), i, j;
    for (i = 0; s[i]; i++) { for (j = 0; j < n && s[i + j] && towlower(s[i + j]) == towlower(sub[j]); j++) { }
        if (j == n) return 1; }
    return 0;
}

/* SHA-256 (Windows CNG) */
typedef struct { BCRYPT_ALG_HANDLE a; BCRYPT_HASH_HANDLE h; } sha_t;
static void sha_basla(sha_t *s) {
    if (BCryptOpenAlgorithmProvider(&s->a, BCRYPT_SHA256_ALGORITHM, NULL, 0) || BCryptCreateHash(s->a, &s->h, NULL, 0, NULL, 0, 0))
        hata(L"SHA-256 başlatılamadı.");
}
static void sha_bitir(sha_t *s, char hex[65]) {
    unsigned char d[32]; int i;
    BCryptFinishHash(s->h, d, 32, 0); BCryptDestroyHash(s->h); BCryptCloseAlgorithmProvider(s->a, 0);
    for (i = 0; i < 32; i++) sprintf(hex + i * 2, "%02x", d[i]);
    hex[64] = 0;
}
static void sha_buf(const unsigned char *b, size_t n, char hex[65]) {
    sha_t s; sha_basla(&s); BCryptHashData(s.h, (PUCHAR)b, (ULONG)n, 0); sha_bitir(&s, hex);
}
static int sha_dosya(const wchar_t *path, char hex[65], const wchar_t *etiket) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    LARGE_INTEGER sz; sha_t s; static unsigned char buf[1 << 20]; DWORD n; unsigned long long done = 0; int last = -1;
    if (f == INVALID_HANDLE_VALUE) return 0;
    GetFileSizeEx(f, &sz); sha_basla(&s);
    while (ReadFile(f, buf, sizeof(buf), &n, NULL) && n) {
        BCryptHashData(s.h, buf, n, 0); done += n;
        if (etiket && sz.QuadPart) { int p = (int)(done * 100 / sz.QuadPart); if (p != last) { last = p; out(L"\r  %ls %3d%%", etiket, p); } }
    }
    CloseHandle(f); sha_bitir(&s, hex);
    return 1;
}
static unsigned char *dosya_oku(const wchar_t *path, DWORD *len) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    LARGE_INTEGER sz; unsigned char *b; DWORD n;
    if (f == INVALID_HANDLE_VALUE) return NULL;
    GetFileSizeEx(f, &sz);
    if (sz.QuadPart > 64 * 1024 * 1024) { CloseHandle(f); return NULL; }
    b = (unsigned char *)malloc((size_t)sz.QuadPart + 1);
    if (!b || !ReadFile(f, b, (DWORD)sz.QuadPart, &n, NULL) || n != sz.QuadPart) { free(b); CloseHandle(f); return NULL; }
    CloseHandle(f); b[n] = 0; *len = n; return b;
}
static int dosya_yaz(const wchar_t *path, const void *data, DWORD len) {
    HANDLE f; DWORD n;
    SetFileAttributesW(path, FILE_ATTRIBUTE_NORMAL);
    f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    if (!WriteFile(f, data, len, &n, NULL) || n != len) { CloseHandle(f); return 0; }
    CloseHandle(f); return 1;
}

/* ------------------------------------------------------------------ Kingpin kurulumunu bul */
static int gecerli_kingpin(const wchar_t *dir) {
    wchar_t p[MAX_PATH];
    yol(p, dir, L"kingpin.exe"); if (!var_mi(p)) return 0;
    yol(p, dir, L"main\\Pak0.pak"); if (!var_mi(p)) return 0;
    return 1;
}
static int kayit_oku(HKEY root, const wchar_t *sub, const wchar_t *name, REGSAM view, wchar_t *buf, DWORD cch) {
    HKEY k; DWORD bytes = cch * sizeof(wchar_t), type = 0; LONG r;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | view, &k)) return 0;
    r = RegQueryValueExW(k, name, NULL, &type, (LPBYTE)buf, &bytes); RegCloseKey(k);
    if (r || type != REG_SZ) return 0;
    buf[cch - 1] = 0; return 1;
}
static int steam_kutuphane_ara(const wchar_t *lib, wchar_t *found) {
    wchar_t pat[MAX_PATH], common[MAX_PATH], cand[MAX_PATH]; WIN32_FIND_DATAW fd; HANDLE h;
    yol(common, lib, L"steamapps\\common");
    _snwprintf(pat, MAX_PATH - 1, L"%ls\\*", common); pat[MAX_PATH - 1] = 0;
    h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && icerir(fd.cFileName, L"kingpin")) {
            yol(cand, common, fd.cFileName);
            if (gecerli_kingpin(cand)) { wcscpy(found, cand); FindClose(h); return 1; }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h); return 0;
}
static int steam_ara_dizin(wchar_t *steam, wchar_t *found) {
    wchar_t vdf[MAX_PATH], lib[MAX_PATH]; DWORD len = 0; unsigned char *b; char *p;
    { wchar_t *c; for (c = steam; *c; c++) if (*c == L'/') *c = L'\\'; }
    if (steam_kutuphane_ara(steam, found)) return 1;
    yol(vdf, steam, L"steamapps\\libraryfolders.vdf");
    b = dosya_oku(vdf, &len);
    if (!b) return 0;
    for (p = (char *)b; (p = strstr(p, "\"path\"")) != NULL; p += 6) {
        char *q = strchr(p + 6, '"'), *e; char u8[MAX_PATH * 3]; size_t i = 0;
        if (!q) break;
        for (e = q + 1; *e && *e != '"' && i + 1 < sizeof(u8); e++) { if (*e == '\\' && e[1] == '\\') e++; u8[i++] = *e; }
        u8[i] = 0;
        MultiByteToWideChar(CP_UTF8, 0, u8, -1, lib, MAX_PATH);
        if (steam_kutuphane_ara(lib, found)) { free(b); return 1; }
    }
    free(b); return 0;
}
static int steam_ara(wchar_t *found) {
    wchar_t steam[MAX_PATH];
    if (!kayit_oku(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", 0, steam, MAX_PATH)) return 0;
    return steam_ara_dizin(steam, found);
}
static int gog_ara(wchar_t *found) {
    HKEY k; DWORD i; wchar_t sub[128], full[256], name[256], path[MAX_PATH];
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\GOG.com\\Games", 0, KEY_READ | KEY_WOW64_32KEY, &k)) return 0;
    for (i = 0; ; i++) {
        DWORD n = 128;
        if (RegEnumKeyExW(k, i, sub, &n, NULL, NULL, NULL, NULL)) break;
        _snwprintf(full, 255, L"SOFTWARE\\GOG.com\\Games\\%ls", sub);
        if (kayit_oku(HKEY_LOCAL_MACHINE, full, L"gameName", KEY_WOW64_32KEY, name, 256) && icerir(name, L"kingpin") &&
            kayit_oku(HKEY_LOCAL_MACHINE, full, L"path", KEY_WOW64_32KEY, path, MAX_PATH) && gecerli_kingpin(path)) {
            wcscpy(found, path); RegCloseKey(k); return 1;
        }
    }
    RegCloseKey(k); return 0;
}
static int klasor_sec(wchar_t *dst) {
    BROWSEINFOW bi; PIDLIST_ABSOLUTE pidl; wchar_t disp[MAX_PATH];
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    memset(&bi, 0, sizeof(bi)); bi.pszDisplayName = disp;
    bi.lpszTitle = L"Kingpin: Life of Crime kurulum klasörünü seçin (içinde kingpin.exe ve main klasörü olan klasör)";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return 0;
    SHGetPathFromIDListW(pidl, dst); CoTaskMemFree(pidl);
    return 1;
}
static void kingpin_bul(const wchar_t *arg, wchar_t *kdir) {
    wchar_t found[MAX_PATH];
    if (arg) {
        if (!gecerli_kingpin(arg)) hata(L"'%ls' içinde kingpin.exe ve main\\Pak0.pak bulunamadı.", arg);
        wcscpy(kdir, arg); return;
    }
    if (steam_ara(found)) out(L"  Steam'de bulundu: %ls\n", found);
    else if (gog_ara(found)) out(L"  GOG'da bulundu: %ls\n", found);
    else found[0] = 0;
    if (found[0]) {
        if (g_sessiz) { wcscpy(kdir, found); return; }
        out(L"  Bu kurulum kullanılsın mı? [Enter = evet, H = başka klasör seç] ");
        { char l[32] = {0}; fgets(l, sizeof(l), stdin); if (l[0] != 'h' && l[0] != 'H') { wcscpy(kdir, found); return; } }
    } else out(L"  Kingpin kurulumu otomatik bulunamadı. Klasörü kendiniz seçin.\n");
    for (;;) {
        if (!klasor_sec(found)) hata(L"Klasör seçilmedi. Kurulum iptal edildi.");
        if (gecerli_kingpin(found)) { wcscpy(kdir, found); return; }
        out(L"  Seçilen klasörde kingpin.exe ve main\\Pak0.pak yok. Tekrar deneyin.\n");
    }
}

/* ------------------------------------------------------------------ main klasorunu kopyala */
typedef struct { unsigned long long total, done; int count, last; } cstat_t;
static const wchar_t *HARIC_KLASOR[] = { L"save", L"scrnshot", L"hires", L"wetlights", L"wetnorm", NULL };
static const wchar_t *HARIC_DOSYA[] = { L"config.cfg", L"autoexec.cfg", L"gamex86.dll", L"qconsole.log", NULL };
static int haric(const wchar_t *name, int klasor) {
    const wchar_t **l = klasor ? HARIC_KLASOR : HARIC_DOSYA;
    for (; *l; l++) if (!_wcsicmp(name, *l)) return 1;
    return 0;
}
static void kopyala(const wchar_t *src, const wchar_t *dst, int top, int gercek, cstat_t *st) {
    wchar_t pat[MAX_PATH]; WIN32_FIND_DATAW fd; HANDLE h;
    _snwprintf(pat, MAX_PATH - 1, L"%ls\\*", src); pat[MAX_PATH - 1] = 0;
    h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) { if (top) hata(L"'%ls' okunamadı.", src); return; }
    if (gercek) CreateDirectoryW(dst, NULL);
    do {
        wchar_t s[MAX_PATH], d[MAX_PATH]; int klasor = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (top && haric(fd.cFileName, klasor)) continue;
        yol(s, src, fd.cFileName); yol(d, dst, fd.cFileName);
        if (klasor) { kopyala(s, d, 0, gercek, st); continue; }
        {
            unsigned long long size = ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
            if (!gercek) { st->total += size; st->count++; continue; }
            {
                WIN32_FILE_ATTRIBUTE_DATA ad; int atla = 0;
                if (GetFileAttributesExW(d, GetFileExInfoStandard, &ad)) {
                    unsigned long long dsz = ((unsigned long long)ad.nFileSizeHigh << 32) | ad.nFileSizeLow;
                    atla = dsz == size && CompareFileTime(&ad.ftLastWriteTime, &fd.ftLastWriteTime) == 0;
                }
                if (!atla) {
                    SetFileAttributesW(d, FILE_ATTRIBUTE_NORMAL);
                    if (!CopyFileW(s, d, FALSE)) { FindClose(h); hata(L"Kopyalanamadı: %ls (hata %lu). Disk dolu olabilir.", d, GetLastError()); }
                    SetFileAttributesW(d, FILE_ATTRIBUTE_NORMAL);
                }
                st->done += size;
                if (st->total) {
                    int p = (int)(st->done * 100 / st->total);
                    if (p != st->last) { st->last = p; out(L"\r  Kopyalanıyor... %3d%%  (%lu / %lu MB)", p, (unsigned long)(st->done >> 20), (unsigned long)(st->total >> 20)); }
                }
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

/* ------------------------------------------------------------------ kisayol */
static int kisayol_yap(const wchar_t *lnk, const wchar_t *exe, const wchar_t *wd) {
    IShellLinkW *sl = NULL; IPersistFile *pf = NULL; int ok = 0;
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&sl))) return 0;
    IShellLinkW_SetPath(sl, exe);
    IShellLinkW_SetArguments(sl, L"+set game " GAME_DIR);
    IShellLinkW_SetWorkingDirectory(sl, wd);
    IShellLinkW_SetIconLocation(sl, exe, 0);
    IShellLinkW_SetDescription(sl, L"Kingpin Revolutions");
    if (SUCCEEDED(IShellLinkW_QueryInterface(sl, &IID_IPersistFile, (void **)&pf))) {
        ok = SUCCEEDED(IPersistFile_Save(pf, lnk, TRUE)); IPersistFile_Release(pf);
    }
    IShellLinkW_Release(sl); return ok;
}
static void kisayollar(const wchar_t *exe) {
    PWSTR dir = NULL; wchar_t lnk[MAX_PATH]; int n = 0;
    if (g_kisayol_dizin) {
        yol(lnk, g_kisayol_dizin, L"Kingpin Revolutions.lnk");
        out(kisayol_yap(lnk, exe, g_root) ? L"  Kısayol oluşturuldu: %ls\n" : L"  Kısayol oluşturulamadı: %ls\n", lnk);
        return;
    }
    if (SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_Desktop, 0, NULL, &dir)) && dir) {
        yol(lnk, dir, L"Kingpin Revolutions.lnk"); if (kisayol_yap(lnk, exe, g_root)) { out(L"  Masaüstü kısayolu oluşturuldu.\n"); n++; }
        CoTaskMemFree(dir); dir = NULL;
    }
    if (SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_Programs, 0, NULL, &dir)) && dir) {
        yol(lnk, dir, L"Kingpin Revolutions.lnk"); if (kisayol_yap(lnk, exe, g_root)) { out(L"  Başlat menüsü kısayolu oluşturuldu.\n"); n++; }
        CoTaskMemFree(dir);
    }
    if (!n) out(L"  Kısayol oluşturulamadı; Baslat.cmd dosyasını kullanabilirsiniz.\n");
}

/* ------------------------------------------------------------------ ana akis */
#ifndef KUR_TEST
int wmain(int argc, wchar_t **argv) {
#else
int kur_wmain(int argc, wchar_t **argv) { /* birim testi icin: test programi kendi wmain'ini tanimlar */
#endif
    wchar_t kdir[MAX_PATH], p[MAX_PATH], q[MAX_PATH], exe_yolu[MAX_PATH]; const wchar_t *arg_k = NULL; int i;
    wchar_t *c; DWORD len = 0; unsigned char *b; char hx[65]; cstat_t st;
    for (i = 1; i < argc; i++) {
        if (!wcscmp(argv[i], L"--sessiz")) g_sessiz = 1;
        else if (!wcscmp(argv[i], L"--kisayol-yok")) g_kisayol = 0;
        else if (!wcscmp(argv[i], L"--kingpin") && i + 1 < argc) arg_k = argv[++i];
        else if (!wcscmp(argv[i], L"--kisayol-dizin") && i + 1 < argc) g_kisayol_dizin = argv[++i];
    }
    SetConsoleTitleW(L"Kingpin Revolutions Kurulum");
    GetModuleFileNameW(NULL, g_root, MAX_PATH);
    c = wcsrchr(g_root, L'\\'); if (c) *c = 0;
    out(L"\n  ==============================================\n   KINGPIN REVOLUTIONS - Kurulum\n  ==============================================\n\n");

    /* 1. paket tam mi */
    out(L"[1/5] Oyun dosyaları doğrulanıyor\n");
    yol(p, g_root, GAME_DIR L"\\gamex86.dll"); if (!var_mi(p)) hata(L"%ls bulunamadı. Klasörün tamamını kopyaladınız mı?", p);
    yol(p, g_root, L"opengl32.dll"); if (!var_mi(p)) hata(L"opengl32.dll bulunamadı. Klasörün tamamını kopyaladınız mı?");
    yol(p, g_root, L"wsock32.dll"); if (!var_mi(p)) hata(L"wsock32.dll bulunamadı. Klasörün tamamını kopyaladınız mı?");
    for (i = 0; i < PAK_SAYISI; i++) {
        wchar_t ad[64], et[96]; MultiByteToWideChar(CP_ACP, 0, PAKLAR[i].ad, -1, ad, 64);
        _snwprintf(q, MAX_PATH - 1, GAME_DIR L"\\%ls", ad); yol(p, g_root, q);
        _snwprintf(et, 95, L"%ls", ad);
        if (!sha_dosya(p, hx, et)) hata(L"%ls bulunamadı. Klasörün tamamını kopyaladınız mı?", ad);
        if (strcmp(hx, PAKLAR[i].sha)) hata(L"%ls bozuk (kopyalama sırasında hasar görmüş olabilir). Klasörü yeniden kopyalayın.", ad);
        out(L"\r  %ls tamam.        \n", ad);
    }

    /* 2. yazma izni */
    yol(p, g_root, GAME_DIR L"\\yazma_testi.tmp");
    if (!dosya_yaz(p, "x", 1)) hata(L"Bu klasöre yazılamıyor: %ls\n  Klasörü Belgelerim, Masaüstü veya D:\\Oyunlar gibi bir yere taşıyıp tekrar deneyin (Program Files olmaz).", g_root);
    DeleteFileW(p);

    /* 3. Kingpin'i bul ve dogrula */
    out(L"\n[2/5] Kingpin: Life of Crime kurulumu aranıyor\n");
    kingpin_bul(arg_k, kdir);
    out(L"  Kullanılacak kurulum: %ls\n", kdir);
    yol(p, kdir, L"kingpin.exe"); b = dosya_oku(p, &len);
    if (!b) hata(L"kingpin.exe okunamadı.");
    sha_buf(b, len, hx);
    if (strcmp(hx, KAYNAK_EXE_SHA)) hata(L"Bu kingpin.exe, Kingpin v1.21 değil.\n  Resmî 1.21 yamasını kurup tekrar deneyin. (Steam ve GOG sürümleri zaten 1.21'dir.)");
    {   /* yama */
        int k; DWORD off;
        for (k = 0; k < EXE_YAMA_N; k++) {
            off = EXE_YAMA[k].off;
            if (off >= len || b[off] != EXE_YAMA[k].eski) hata(L"kingpin.exe yama noktası beklenenden farklı (%d).", k);
            b[off] = EXE_YAMA[k].yeni;
        }
        sha_buf(b, len, hx);
        if (strcmp(hx, HEDEF_EXE_SHA)) hata(L"Yamalanan exe doğrulanamadı.");
        yol(exe_yolu, g_root, GAME_EXE);
        if (!dosya_yaz(exe_yolu, b, len)) hata(L"%ls yazılamadı.", exe_yolu);
        free(b);
    }
    yol(p, kdir, L"ref_gl.dll"); b = dosya_oku(p, &len);
    if (!b) hata(L"ref_gl.dll okunamadı.");
    sha_buf(b, len, hx);
    if (strcmp(hx, REFGL_SHA)) hata(L"ref_gl.dll beklenen v1.21 sürümü değil.");
    yol(p, g_root, L"ref_gl.dll"); if (!dosya_yaz(p, b, len)) hata(L"ref_gl.dll yazılamadı.");
    free(b);
    out(L"  kingpin.exe doğrulandı ve %ls oluşturuldu.\n", GAME_EXE);

    /* 4. main */
    out(L"\n[3/5] Oyunun orijinal dosyaları kopyalanıyor (main klasörü)\n");
    yol(p, kdir, L"main"); yol(q, g_root, L"main");
    if (!_wcsicmp(p, q)) out(L"  main zaten bu klasörde, atlanıyor.\n");
    else {
        ULARGE_INTEGER free_b, tot, tot2; memset(&st, 0, sizeof(st)); st.last = -1;
        kopyala(p, q, 1, 0, &st);
        if (GetDiskFreeSpaceExW(g_root, &free_b, &tot, &tot2) && free_b.QuadPart < st.total + (500ull << 20))
            hata(L"Diskte yeterli yer yok: %lu MB gerekli, %lu MB boş.", (unsigned long)((st.total >> 20) + 500), (unsigned long)(free_b.QuadPart >> 20));
        kopyala(p, q, 1, 1, &st);
        out(L"\r  Kopyalanıyor... 100%%  (%d dosya)                    \n", st.count);
    }

    /* 5. ayarlar */
    out(L"\n[4/5] Ayarlar hazırlanıyor\n");
    yol(p, g_root, L"kingpin.ini"); if (!var_mi(p)) dosya_yaz(p, "skipintro=1", 11);
    yol(p, g_root, GAME_DIR L"\\config.cfg");
    if (!var_mi(p)) { dosya_yaz(p, CONFIG_SABLON, (DWORD)strlen(CONFIG_SABLON)); out(L"  İlk ayar dosyası yazıldı.\n"); }
    else out(L"  Mevcut ayarlarınız korundu.\n");

    /* 6. kisayol */
    out(L"\n[5/5] Kısayollar\n");
    if (g_kisayol) kisayollar(exe_yolu); else out(L"  Atlandı.\n");

    out(L"\n  KURULUM TAMAM.\n  Oyunu masaüstündeki 'Kingpin Revolutions' kısayolundan veya Baslat.cmd ile başlatın.\n");
    bekle();
    return 0;
}
