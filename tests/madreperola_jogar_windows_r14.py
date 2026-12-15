"""Native Windows entrypoint test; only extracted candidates and isolated profiles."""
import argparse, hashlib, json, os, pathlib, subprocess, sys
P=pathlib.Path
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("root",type=P)
    ap.add_argument("scratch",type=P)
    a=ap.parse_args()
    assert os.name=="nt"
    root=a.root.resolve()
    scratch=a.scratch.resolve()
    scratch.mkdir(parents=True,exist_ok=False)
    env=os.environ.copy()
    for key in list(env):
        if key.startswith("TRS_") or key.startswith("CT_"): env.pop(key)
    for name in ("APPDATA","LOCALAPPDATA","USERPROFILE","HOME","TEMP","TMP"):
        p=scratch/name;p.mkdir();env[name]=str(p)
    data=scratch/"dados";data.mkdir()
    env.update(TRS_DADOS=data.as_posix(),TRS_SEM_DIALOGO="1")
    pref=data/"interface-tema.json"
    access=data/"abalone_acessibilidade.json"
    pref.write_text('{"versao":1,"tema":"madreperola"}',encoding="utf-8")
    access.write_text('{"versao":1,"reduzir_efeitos":true,"escala_texto":125}',encoding="utf-8")
    expected={p:p.read_bytes() for p in (pref,access)}
    log=P(env["LOCALAPPDATA"])/"the-rainbow-shell"/"inicializacao.log"
    def run(*args,ok=True):
        p=subprocess.run([str(root/"JOGAR.exe"),*args],cwd=scratch,env=env,timeout=150)
        assert (p.returncode==0)==ok,p.returncode
        t=log.read_text(encoding="utf-8-sig",errors="replace")
        print(t[-12000:],flush=True)
        return t
    t=run("--so-conferir")
    assert t.count("conferido:")==6 and "--so-conferir" in t
    for i in range(2):
        godotlog=scratch/f"godot-{i}.log"
        t=run("--headless","--audio-driver","Dummy","--quit-after","90","--log-file",str(godotlog))
        assert "Godot terminou com código 0" in t and "Abrindo:" in t
        g=godotlog.read_text(encoding="utf-8",errors="replace")
        assert "Godot Engine v4.4.1" in g and not any(x in g for x in ("SCRIPT ERROR","Parse Error","Failed to load script"))
        assert all(p.read_bytes()==b for p,b in expected.items())
    # Corrupt a small verified file in the disposable extraction; always restore.
    target=root/"motor"/"BUILD.txt"
    original=target.read_bytes()
    try:
        target.write_bytes(original+b"\nR14 negative control\n")
        t=run("--so-conferir",ok=False)
        assert "SHA256SUMS" in t and "diferente ou faltando" in t
    finally: target.write_bytes(original)
    run("--so-conferir")
    assert all(p.read_bytes()==b for p,b in expected.items())
    assert not list(data.rglob("*.srm")) and not list(data.rglob("*.sfc"))
    print("R14 JOGAR PASS: six manifests, two native launches, preferences retained, corruption rejected, restored package, isolated profile")
if __name__=="__main__":main()
