#!/usr/bin/env python3
"""Verify candidate archive, entire internal manifest, exact font, license and isolated smoke.
No ROM is needed. Do not run against a player's profile."""
import argparse, hashlib, os, pathlib, re, subprocess, sys, tarfile, zipfile
P=pathlib.Path
MODS={"Extensoes.trsmod":"6b3f14d6ff1514dab8d938d56223b94114bfc17550b0128b99c45cdaeffce72d",
"Idioma.trsmod":"8728800347cecf06be4d063b096168fdda0d3bc16c469244d0e75876bac44499",
"Vozes.trsmod":"98dde596ed1eadc3eeeadc0f9a3736e345ce0df6379d8b8e8d03530cd6127eb1",
"Widescreen.trsmod":"9cc31655975de0ce6631e3e3d208b26910ca89169af41ff2e2686106d45b0d18"}
def digest(p):
    with p.open("rb") as f: return hashlib.file_digest(f,"sha256").hexdigest()
def safe(name):
    p=pathlib.PurePosixPath(name)
    assert not p.is_absolute() and ".." not in p.parts and "\\" not in name and ":" not in name, name
    assert p.parts and p.parts[0]=="TheRainbowShell", name
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("archive",type=P)
    ap.add_argument("output",type=P)
    ap.add_argument("--commit",required=True)
    ap.add_argument("--smoke",action="store_true")
    ap.add_argument("--no-mods",action="store_true")
    a=ap.parse_args()
    archive=a.archive.resolve()
    windows=archive.suffix==".zip"
    expected=(P(str(archive)+".sha256")).read_text().split()[0]
    assert digest(archive)==expected,"archive SHA256"
    a.output.mkdir(parents=True,exist_ok=False)
    if windows:
        with zipfile.ZipFile(archive) as z:
            for m in z.infolist():
                safe(m.filename)
                assert (m.external_attr>>16)&0o170000!=0o120000,"symlink"
            assert z.testzip() is None
            z.extractall(a.output)
    else:
        with tarfile.open(archive,"r:gz") as z:
            for m in z.getmembers():
                safe(m.name)
                assert m.isfile() or m.isdir(),m.name
            z.extractall(a.output,filter="data")
    root=(a.output/"TheRainbowShell").resolve()
    files={p.relative_to(root).as_posix() for p in root.rglob("*") if p.is_file()}
    seen=set()
    for line in (root/"SHA256SUMS.txt").read_text().splitlines():
        h,n=line.split("  ",1)
        n=n.removeprefix("./")
        safe("TheRainbowShell/"+n)
        assert n not in seen and n in files and digest(root/n)==h,n
        seen.add(n)
    assert seen==files-{"SHA256SUMS.txt"},"manifest coverage"
    bad={".sfc",".smc",".srm",".state",".ctmd",".rsave"}
    assert not any(P(n).suffix.lower() in bad or P(n).name in {"ct_assets.dat","ct_tables.dat"} for n in files)
    assert not any(P(n).name.startswith("test_") and P(n).suffix==".gd" for n in files)
    assert a.commit in (root/"VERSAO.txt").read_text(encoding="utf-8")
    assert "1.0.8" in (root/"VERSAO.txt").read_text(encoding="utf-8")
    font=root/"abalone/project/madreperola/fonts/CrimsonPro.ttf"
    raw=font.read_bytes()
    assert hashlib.sha1(b"blob "+str(len(raw)).encode()+b"\0"+raw).hexdigest()=="b8c1f6da0acbf2cb6d0af49ce89557288c829daa"
    ofl=font.with_name("OFL.txt").read_text(encoding="utf-8")
    assert "SIL OPEN FONT LICENSE" in ofl and ofl==(root/"LICENCAS/LICENSE.CrimsonPro.OFL.txt").read_text(encoding="utf-8")
    assert (root/"MADREPEROLA.txt").is_file()
    expected_mods={} if a.no_mods else MODS
    assert {p.name for p in (root/"mods").glob("*.trsmod")}==set(expected_mods)
    for n,h in expected_mods.items(): assert digest(root/"mods"/n)==h,n
    if a.no_mods: assert not any(P(n).suffix.lower()==".trsmod" for n in files),"no bundled mods"
    for n in ["runtime/godot.exe","motor/TheRainbowShell-motor.exe","JOGAR.exe","kit/setup/oraculo/ct.exe"] if windows else ["runtime/godot","motor/TheRainbowShell-motor","JOGAR","iniciar.sh"]:
        assert n in files,n
        if not windows: assert os.access(root/n,os.X_OK),n
    print(f"PACKAGE_AUDIT platform={'Windows' if windows else 'Linux'} files={len(files)} sha256={expected} bytes={archive.stat().st_size}",flush=True)
    if a.smoke:
        assert windows==(os.name=="nt"),"native OS required"
        env=os.environ.copy()
        profile=(a.output/"isolated").resolve()
        profile.mkdir()
        data=profile/"dados";data.mkdir()
        (data/"interface-tema.json").write_text('{"versao":1,"tema":"madreperola"}',encoding="utf-8")
        env.update(TRS_DADOS=str(data),HOME=str(profile),XDG_DATA_HOME=str(profile/"xdg-data"),XDG_STATE_HOME=str(profile/"xdg-state"),XDG_CONFIG_HOME=str(profile/"xdg-config"),APPDATA=str(profile/"appdata"),LOCALAPPDATA=str(profile/"localappdata"))
        for k in ["TRS_SESSION_DIR","TRS_UI_ABALONE","TRS_EMBEDDED","TRS_UI_THEME"]:env.pop(k,None)
        motor=root/("motor/TheRainbowShell-motor.exe" if windows else "motor/TheRainbowShell-motor")
        godot=root/("runtime/godot.exe" if windows else "runtime/godot")
        env["TRS_MOTOR"]=str(motor)
        env["TRS_EXTRATOR"]=str(root/"kit/setup/kit/tools/primeira_execucao.py")
        env["TRS_PYTHON"]=str(root/"kit/setup/python/python.exe") if windows else sys.executable
        log=profile/"godot.log"
        cmd=[str(godot),"--headless","--audio-driver","Dummy","--path",str(root/"abalone/project"),"--quit-after","60","--log-file",str(log)]
        p=subprocess.run(cmd,env=env,cwd=root,timeout=90,capture_output=True,text=True,errors="replace")
        text=p.stdout+"\n"+p.stderr+"\n"+(log.read_text(encoding="utf-8",errors="replace") if log.exists() else "")
        print(text[-12000:],flush=True)
        assert p.returncode==0 and log.exists() and "SCRIPT ERROR" not in text and "Parse Error" not in text and "Failed to load script" not in text,"launcher smoke"
        assert (data/"interface-tema.json").exists()
        print("PACKAGE_SMOKE packaged Godot startup without ROM: PASS",flush=True)
if __name__=="__main__":main()
