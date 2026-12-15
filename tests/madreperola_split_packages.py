#!/usr/bin/env python3
"""Derive clean archives and independent modules from the verified R08 binary artifacts.
Does not compile or modify the executables, nor access a player profile."""
import hashlib, pathlib, shutil, subprocess, sys, tarfile, zipfile
from madreperola_package_audit import digest, MODS
P=pathlib.Path
BASE="79944f4854aa003056ef4b2d76698810ed1048cf"
HASHES={"Linux":"0bc6be39fbf10ff4a63a73d003af752e9fa4cfc11e536ad6ffe7e41d0a87dac5",
"Windows":"c220007c229d912643f6d16f9af97826da1601bbdb11029591f52255677a8427"}
def audit(archive,out,*flags):
    subprocess.run([sys.executable,str(P(__file__).with_name("madreperola_package_audit.py")),str(archive),str(out),"--commit",BASE,*flags],check=True)
def manifest(root):
    lines=[f"{digest(p)}  ./{p.relative_to(root).as_posix()}\n" for p in sorted(root.rglob("*")) if p.is_file() and p.name!="SHA256SUMS.txt"]
    (root/"SHA256SUMS.txt").write_text("".join(lines),encoding="utf-8")
def checksum(archive):
    P(str(archive)+".sha256").write_text(f"{digest(archive)}  {archive.name}\n",encoding="ascii")
def main():
    src,out,work=map(P,sys.argv[1:4])
    out.mkdir(parents=True,exist_ok=False);work.mkdir(parents=True,exist_ok=False)
    mods=work/"mods";mods.mkdir()
    for osname,ext in [("Linux","tar.gz"),("Windows","zip")]:
        arc=src/f"TheRainbowShell-{osname}-x86_64.{ext}"
        assert digest(arc)==HASHES[osname],"R08 immutable source hash"
        audit(arc,work/osname)
        root=work/osname/"TheRainbowShell"
        before={p.relative_to(root).as_posix():digest(p) for p in root.rglob("*") if p.is_file()}
        for n,h in MODS.items():
            p=root/"mods"/n
            assert digest(p)==h
            if osname=="Linux":shutil.copy2(p,mods/n)
            else:assert digest(mods/n)==h
            p.unlink()
        version=root/"VERSAO.txt"
        lines=version.read_text(encoding="utf-8").splitlines()
        lines=[l for l in lines if not any(l.startswith(n+" sha256:") for n in MODS)]
        lines.append("Distribuição derivada R09: motor limpo, sem módulos incluídos. Binários R08 intactos.")
        version.write_text(("\r\n" if osname=="Windows" else "\n").join(lines)+("\r\n" if osname=="Windows" else "\n"),encoding="utf-8",newline="")
        manifest(root)
        after={p.relative_to(root).as_posix():digest(p) for p in root.rglob("*") if p.is_file()}
        assert set(before)-set(after)=={"mods/"+n for n in MODS}
        assert set(after)-set(before)==set()
        assert {n for n in after if after[n]!=before[n]}=={"VERSAO.txt","SHA256SUMS.txt"}
        dest=out/f"TheRainbowShell-1.0.8-Madreperola-R09-{osname}-x86_64-clean.{ext}"
        if osname=="Linux":
            with tarfile.open(dest,"w:gz",compresslevel=6) as z:z.add(root,arcname="TheRainbowShell")
        else:
            with zipfile.ZipFile(dest,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
                for p in sorted(root.rglob("*")):z.write(p,"TheRainbowShell/"+p.relative_to(root).as_posix())
        checksum(dest)
        audit(dest,work/(osname+"-verified"),"--no-mods")
        print("CLEAN_BINARY_IDENTITY",osname,len(after),"files; only modules and manifests changed",flush=True)
    dest=out/"TheRainbowShell-1.0.8-mods-independentes.zip"
    with zipfile.ZipFile(dest,"w",compression=zipfile.ZIP_DEFLATED) as z:
        for n,h in MODS.items():z.write(mods/n,n)
        z.writestr("SHA256SUMS.txt","".join(f"{h}  {n}\n" for n,h in MODS.items()))
    checksum(dest)
    with zipfile.ZipFile(dest) as z:
        assert z.testzip() is None
        for n,h in MODS.items():assert hashlib.sha256(z.read(n)).hexdigest()==h
    print("MODS_INDEPENDENTES 4/4",flush=True)
if __name__=="__main__":main()
