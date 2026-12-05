"""Kingpin Revolutions dagitim paketini uretir (proje klasorune HICBIR sey yazmaz).

Cikti (varsayilan C:\\AntigravityPlayground\\KingpinRev):
  Kurulum.exe  Baslat.cmd  BENI-OKU.txt  opengl32.dll  wsock32.dll
  kingpinrevolutions\\pak1.pak (cekirdek) pak2.pak (hires dokular) pak3.pak (hires modeller) gamex86.dll
  belgeler\\mh-patch.txt

Kullanim:  python dagitim_olustur.py [cikti_klasoru]
"""
import hashlib, os, shutil, struct, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
PROJ = HERE.parent
GAME = PROJ / "genisekran-oyun"
MOD = GAME / "kingpinrevolutions"
CLANG = PROJ / "tools/llvm-mingw-20261104-msvcrt-x86_64/bin/i686-w64-mingw32-clang.exe"
WINDRES = CLANG.parent / "i686-w64-mingw32-windres.exe"
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(r"C:\AntigravityPlayground\KingpinRev")
TMP = Path(os.environ.get("TEMP", ".")) / "kingpinrev_build"
MARK = ".kingpinrev-uretim"


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for blk in iter(lambda: f.read(1 << 20), b""):
            h.update(blk)
    return h.hexdigest()


# ---------------------------------------------------------------- PAK (Quake II "PACK")
def pak_yaz(dst, dosyalar):
    """dosyalar: [(pak_ici_ad, kaynak_yol)] -> PACK dosyasi. Dogrulamali yazar."""
    adlar = [a for a, _ in dosyalar]
    assert len(set(x.lower() for x in adlar)) == len(adlar), "tekrar eden pak adi"
    for a in adlar:
        assert len(a.encode("ascii")) <= 55 and "\\" not in a and a == a.lower(), f"gecersiz pak adi: {a}"
    girdiler = []
    with open(dst, "wb") as f:
        f.write(b"PACK" + b"\0" * 8)
        for ad, src in dosyalar:
            off = f.tell()
            with open(src, "rb") as s:
                shutil.copyfileobj(s, f, 1 << 20)
            girdiler.append((ad, off, f.tell() - off))
        dir_ofs = f.tell()
        assert dir_ofs < 2**31, "pak 2 GB'i asti"
        for ad, off, ln in girdiler:
            f.write(ad.encode("ascii").ljust(56, b"\0") + struct.pack("<ii", off, ln))
        end = f.tell()
        f.seek(4)
        f.write(struct.pack("<ii", dir_ofs, len(girdiler) * 64))
    assert end < 2**31
    # dogrulama: dizini geri oku, her girdiyi kaynakla bayt bayt karsilastir
    with open(dst, "rb") as f:
        ident, dofs, dlen = struct.unpack("<4sii", f.read(12))
        assert ident == b"PACK" and dlen == 64 * len(dosyalar)
        f.seek(dofs)
        d = f.read(dlen)
        for i, (ad, src) in enumerate(dosyalar):
            name, off, ln = struct.unpack("<56sii", d[i * 64:(i + 1) * 64])
            assert name.rstrip(b"\0").decode() == ad
            f.seek(off)
            h1 = hashlib.sha1(f.read(ln)).digest()
            h2 = hashlib.sha1(Path(src).read_bytes()).digest()
            assert ln == Path(src).stat().st_size and h1 == h2, f"pak dogrulama hatasi: {ad}"


def topla(kokler):
    """kokler: [(MOD'a gore klasor ya da dosya)] -> [(pak_adi, yol)], sirali."""
    out = []
    for k in kokler:
        p = MOD / k
        if p.is_file():
            out.append((k.replace("\\", "/").lower(), p))
        else:
            for f in sorted(p.rglob("*")):
                if f.is_file():
                    out.append((f.relative_to(MOD).as_posix().lower(), f))
    return out


def main():
    if OUT.exists():
        if not (OUT / MARK).exists() and any(OUT.iterdir()):
            sys.exit(f"{OUT} dolu ve bu betigin uretimi degil; elle bosaltin ya da baska klasor verin.")
        shutil.rmtree(OUT)
    (OUT / "kingpinrevolutions").mkdir(parents=True)
    (OUT / "docs").mkdir()
    (OUT / MARK).write_text("Bu klasor dagitim_olustur.py tarafindan uretilir; elle duzenlemeyin.\n")
    try:
        import ctypes
        ctypes.windll.kernel32.SetFileAttributesW(str(OUT / MARK), 0x2)  # gizli
    except Exception:
        pass
    shutil.rmtree(TMP, ignore_errors=True)
    TMP.mkdir(parents=True)

    # ---- PAK'lar --------------------------------------------------------------
    core = topla(["autoexec.cfg", "modern_fps.cfg", "gamepad.cfg", "pics", "models", "hires/pics", "wetlights", "wetnorm"])
    tex = topla(["hires/textures"])
    mdl = topla(["hires/models"])
    # kapsam kontrolu: pak'a girmeyenler yalnizca bilinen proje/oyuncu verisi olmali
    girenler = {str(p) for _, p in core + tex + mdl}
    haric = []
    for f in sorted(MOD.rglob("*")):
        if f.is_file() and str(f) not in girenler:
            haric.append(f.relative_to(MOD).as_posix())
    bilinen = ("maps/", "save/", "scrnshot/", "textures/arka_mahalle/")
    bilinmeyen = [x for x in haric if not x.startswith(bilinen) and x not in ("config.cfg", "gamex86.dll", "qconsole.log")]
    assert not bilinmeyen, f"siniflandirilmamis dosyalar: {bilinmeyen[:10]}"
    print(f"pak disinda kalanlar (bilerek): {len(haric)} dosya (harita/save/ekran goruntusu/atolye dokusu/ayar/log + gamex86.dll ayri kopyalanir)")

    paklar = []
    for no, (ad, liste) in enumerate([("cekirdek", core), ("hires dokular", tex), ("hires modeller", mdl)], start=1):
        dst = OUT / "kingpinrevolutions" / f"pak{no}.pak"
        pak_yaz(dst, liste)
        sha = sha256(dst)
        paklar.append((dst.name, dst.stat().st_size, sha))
        print(f"pak{no}.pak ({ad}): {len(liste)} dosya, {dst.stat().st_size / 1e6:.1f} MB")

    # ---- program dosyalari ------------------------------------------------------
    shutil.copy2(MOD / "gamex86.dll", OUT / "kingpinrevolutions" / "gamex86.dll")
    shutil.copy2(GAME / "wsock32.dll", OUT / "wsock32.dll")
    shutil.copy2(GAME / "patch.txt", OUT / "docs" / "mh-patch.txt")
    shutil.copy2(HERE / "Launch.cmd", OUT / "Launch.cmd")
    (OUT / "README.txt").write_bytes(b"\xef\xbb\xbf" + (HERE / "README.txt").read_text(encoding="utf-8").replace("\r\n", "\n").replace("\n", "\r\n").encode("utf-8"))
    r = subprocess.run([str(CLANG), "-shared", "-O2", "wrapper.c", "opengl32.def", "-o", str(OUT / "opengl32.dll")],
                       cwd=PROJ / "kingpin-gl-wrapper", capture_output=True, text=True)
    assert r.returncode == 0, r.stderr[-2000:]
    print("opengl32.dll derlendi (wrapper.c)")

    # ---- kur_veri.h --------------------------------------------------------------
    v121 = PROJ / "tools/kingpin-v121"
    a = (v121 / "kingpin.exe").read_bytes()
    b = (MOD.parent / "kingpinrevolutions.exe").read_bytes()
    assert len(a) == len(b)
    fark = [(i, a[i], b[i]) for i in range(len(a)) if a[i] != b[i]]
    assert (GAME / "ref_gl.dll").read_bytes() == (v121 / "ref_gl.dll").read_bytes(), "ref_gl.dll v1.21'den farkli"
    cfg_atla = ("set adr", "set vid_size", "set vid_xpos", "set vid_ypos", "set hostname", "set name ", "set skin ")
    cfg = [l for l in (MOD / "config.cfg").read_text(errors="ignore").splitlines() if not l.startswith(cfg_atla)]
    cfg_text = "\n".join(cfg) + "\n"
    (OUT / "kingpin.ini").write_text("skipintro=1", encoding="ascii")
    (OUT / "kingpinrevolutions" / "config.cfg").write_text(cfg_text, encoding="ascii")

    def c_str(s):
        return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'

    h = ["/* dagitim_olustur.py tarafindan uretildi */",
         f'static const char *KAYNAK_EXE_SHA = "{sha256(v121 / "kingpin.exe")}";',
         f'static const char *HEDEF_EXE_SHA = "{sha256(MOD.parent / "kingpinrevolutions.exe")}";',
         f'static const char *REFGL_SHA = "{sha256(v121 / "ref_gl.dll")}";',
         f"#define EXE_YAMA_N {len(fark)}",
         "static const struct { unsigned off; unsigned char eski, yeni; } EXE_YAMA[EXE_YAMA_N] = {",
         ",".join(f"{{0x{o:X},0x{x:02X},0x{y:02X}}}" for o, x, y in fark), "};",
         f"#define PAK_SAYISI {len(paklar)}",
         "static const struct { const char *ad; unsigned long long boyut; const char *sha; } PAKLAR[PAK_SAYISI] = {",
         ",".join(f'{{"{n}",{s}ULL,"{sh}"}}' for n, s, sh in paklar), "};",
         "static const char CONFIG_SABLON[] =",
         "\n".join(c_str(l + "\n") for l in cfg) + ";"]
    (TMP / "kur_veri.h").write_text("\n".join(h) + "\n")

    # ---- Setup.exe ----------------------------------------------------------------
    for f in ("kurulum.c", "kurulum.manifest", "kurulum.rc"):
        shutil.copy2(HERE / f, TMP / f)
    r = subprocess.run([str(WINDRES), "kurulum.rc", "-O", "coff", "-o", "kurulum_res.o"], cwd=TMP, capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    r = subprocess.run([str(CLANG), "-O2", "-s", "-municode", "-static", "-Wall", "-Wno-unused-function", "kurulum.c", "kurulum_res.o",
                        "-o", str(OUT / "Setup.exe"), "-lbcrypt", "-lole32", "-luuid", "-lshell32", "-ladvapi32"],
                       cwd=TMP, capture_output=True, text=True)
    print(r.stderr[-3000:] if r.stderr.strip() else "", end="")
    assert r.returncode == 0, "Setup.exe derlenemedi"
    print("Setup.exe derlendi")

    toplam = sum(f.stat().st_size for f in OUT.rglob("*") if f.is_file())
    print(f"\nHazir: {OUT}  ({toplam / 1e6:.0f} MB)")
    for f in sorted(OUT.rglob("*")):
        if f.is_file():
            print(f"  {f.relative_to(OUT).as_posix():38} {f.stat().st_size:>12,}")
    shutil.rmtree(TMP, ignore_errors=True)


main()
