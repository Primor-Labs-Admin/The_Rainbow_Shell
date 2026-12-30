#!/usr/bin/env python3
"""Build an external The Rainbow Shell audio package from locally owned/authorized PCM WAVs."""
import argparse
import json
import pathlib
import re
import struct
import subprocess
import tempfile
import wave
import zipfile

HZ = 32040
LIMIT = 64 * 1024 * 1024
MAX_ROWS = 255 + 256 + 256   # every music id and every field and battle effect id (the engine took 128 until 2026-12-12)

def canonical_wav(path):
    if path.is_symlink() or not path.is_file() or path.stat().st_size > 32*1024*1024:
        raise ValueError("Invalid input file: "+str(path))
    with wave.open(str(path), "rb") as w:
        if w.getsampwidth()!=2 or w.getnchannels() not in (1,2) or not 8000<=w.getframerate()<=192000:
            raise ValueError("Expected PCM16 mono/stereo WAV")
        ch,hz,n=w.getnchannels(),w.getframerate(),w.getnframes()
        frames=n*HZ//hz
        if not 0<frames<=300*HZ:
            raise ValueError("Invalid duration")
        pcm=w.readframes(n)
        if len(pcm)!=n*ch*2:
            raise ValueError("Truncated PCM")
    # Canonical RIFF layout matches the native decoder, not extensible WAV headers.
    align=ch*2
    raw=b"RIFF"+struct.pack("<I",36+len(pcm))+b"WAVEfmt "+struct.pack("<IHHIIHH",16,1,ch,hz,hz*align,align,16)+b"data"+struct.pack("<I",len(pcm))+pcm
    if len(raw)>32*1024*1024:
        raise ValueError("WAV too large")
    return raw,frames

def source_wav(source, file):
    candidates=[source/(pathlib.Path(file).stem+ext) for ext in (".wav",".mp3",".ogg",".flac")]
    existing=[p for p in candidates if p.exists() or p.is_symlink()]
    if len(existing)!=1:
        raise ValueError("Expected exactly one source for "+file)
    path=existing[0]
    if path.is_symlink() or not path.is_file() or path.stat().st_size>64*1024*1024:
        raise ValueError("Unsafe or oversized audio source")
    if path.suffix==".wav":
        return canonical_wav(path)
    with tempfile.TemporaryDirectory() as tmp:
        out=pathlib.Path(tmp)/"decoded.wav"
        subprocess.run(["ffmpeg","-nostdin","-v","error","-protocol_whitelist","file,pipe","-i",str(path.resolve()),"-map","0:a:0","-vn","-t","301","-ac","2","-ar",str(HZ),"-c:a","pcm_s16le","-fflags","+bitexact","-flags:a","+bitexact",str(out)],check=True,timeout=120)
        return canonical_wav(out)

def build(source, output, ident, name):
    source=pathlib.Path(source)
    output=pathlib.Path(output)
    if not re.fullmatch(r"[a-z0-9_]{1,40}",ident) or not name.strip() or output.suffix!=".trsmod" or output.exists():
        raise ValueError("Invalid ID, name, or output already exists")
    if source.is_symlink() or not source.is_dir():
        raise ValueError("Invalid source directory")
    mapping=source/"mapa.txt"
    if mapping.is_symlink() or not mapping.is_file() or mapping.stat().st_size>16384:
        raise ValueError("Invalid map")
    rows=mapping.read_text(encoding="ascii").splitlines()
    if not rows or rows[0]!="TRSAUDIO/1" or not 1<=len(rows)-1<=MAX_ROWS:
        raise ValueError("Invalid map header/count")
    files={}
    normalized=[]
    used=0
    for line in rows[1:]:
        p=line.split()
        if len(p) not in (3,4) or not re.fullmatch(r"[0-9A-F]{2}",p[1]) or not re.fullmatch(r"[0-9]{1,9}",p[2]) or int(p[2])>200:
            raise ValueError("Invalid row: "+line)
        kind,idx,gain=p[:3]
        loop=0
        if kind=="M" and len(p)==4 and idx!="FF" and re.fullmatch(r"[0-9]{1,9}",p[3]):
            file=idx+".wav"
            loop=int(p[3])
        elif kind in ("F","B") and (len(p)==3 or re.fullmatch(r"[0-9]{1,9}",p[3])):
            file=("campo_" if kind=="F" else "batalha_")+idx+".wav"
            loop=int(p[3]) if len(p)==4 else 0     # 4ª coluna: efeito que repete (volta a `loop` no fim enquanto o original toca)
        else:
            raise ValueError("Invalid track type/loop")
        if file in files:
            raise ValueError("Duplicate track")
        raw,frames=source_wav(source,file)
        used+=frames*4
        if used>LIMIT or loop>=frames:
            raise ValueError("Decoded memory limit or loop outside track")
        files[file]=raw
        normalized.append(" ".join([kind,idx,str(int(gain))]+([str(loop)] if kind=="M" or len(p)==4 else [])))
    manifest={"id":ident,"name":name,"options":[{"id":"off","name":"Original","patches":[]},{"id":"on","name":"Alternativo","patches":[],"audio_externo":"audio"}]}
    # Never replace an existing output.
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        target=pathlib.Path(tmp)/"audio.zip"
        with zipfile.ZipFile(target,"w",zipfile.ZIP_DEFLATED) as z:
            # The same pacote.json tools/trsmod.py writes, so `trsmod.py conferir` accepts the package too (the game reads only "nome").
            z.writestr("pacote.json",json.dumps({"formato":"trsmod/1","nome":name,"versao":1,"mods":[ident]},ensure_ascii=False,indent=1)+"\n")
            z.writestr(ident+"/mod.json",json.dumps(manifest,ensure_ascii=False))
            z.writestr(ident+"/audio/mapa.txt","TRSAUDIO/1\n"+"\n".join(normalized)+"\n")
            for file,raw in files.items():
                z.writestr(ident+"/audio/"+file,raw)
        with zipfile.ZipFile(target) as z:
            if z.testzip() is not None:
                raise ValueError("ZIP validation failed")
        with output.open("xb") as f:
            f.write(target.read_bytes())

def selftest():
    with tempfile.TemporaryDirectory() as tmp:
        root=pathlib.Path(tmp)
        source=root/"source";source.mkdir()
        with wave.open(str(source/"01.wav"),"wb") as w:
            w.setparams((1,2,HZ,0,"NONE","not compressed"))
            w.writeframes(struct.pack("<hhhh",0,100,-100,0))
        (source/"mapa.txt").write_text("TRSAUDIO/1\nM 01 100 1\n")
        out=root/"valid.trsmod"
        build(source,out,"test_audio","Synthetic test")
        with zipfile.ZipFile(out) as z:
            assert z.testzip() is None
            assert json.loads(z.read("test_audio/mod.json"))["options"][1]["audio_externo"]=="audio"
            assert z.read("test_audio/audio/mapa.txt")==b"TRSAUDIO/1\nM 01 100 1\n"
        for bad in ("M 01 100 4","M 01 201 0","M 01 100 0\nM 01 100 0","M 02 100 0"):
            (source/"mapa.txt").write_text("TRSAUDIO/1\n"+bad+"\n")
            try: build(source,root/"bad.trsmod","test_audio","Bad")
            except (ValueError,wave.Error): pass
            else: raise AssertionError(bad)
            assert not (root/"bad.trsmod").exists()
        for ext in ("mp3","ogg","flac"):
            folder=root/ext
            folder.mkdir()
            subprocess.run(["ffmpeg","-nostdin","-v","error","-f","lavfi","-i","sine=frequency=440:duration=0.25",str(folder/("01."+ext))],check=True,timeout=30)
            (folder/"mapa.txt").write_text("TRSAUDIO/1\nM 01 100 0\n")
            package=root/(ext+".trsmod")
            build(folder,package,"test_audio","Synthetic "+ext)
            with zipfile.ZipFile(package) as z:
                assert z.testzip() is None
                import io
                with wave.open(io.BytesIO(z.read("test_audio/audio/01.wav")),"rb") as w:
                    assert w.getframerate()==HZ and w.getnchannels()==2 and w.getsampwidth()==2 and w.getnframes()>0
        print("TE AUDIO PACKAGE SELFTEST PASS")

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--selftest",action="store_true")
    p.add_argument("--source")
    p.add_argument("--output")
    p.add_argument("--id",default="trilha_alternativa")
    p.add_argument("--name",default="Trilha alternativa")
    a=p.parse_args()
    if a.selftest: selftest()
    elif a.source and a.output: build(a.source,a.output,a.id,a.name)
    else: p.error("--source and --output required")
