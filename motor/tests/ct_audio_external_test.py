import os, pathlib, struct, subprocess, sys, tempfile, wave, math
with tempfile.TemporaryDirectory() as t:
    root=pathlib.Path(t); installed=root/"installed"; mod=installed/"audio_x"; mod.mkdir(parents=True)
    wav=mod/"tone.wav"
    with wave.open(str(wav),"wb") as w:
        w.setparams((1,2,48000,0,"NONE",""))
        w.writeframes(b"".join(struct.pack("<h",int(12000*math.sin(i*2*math.pi*440/48000))) for i in range(4800)))
    mp3=mod/"tone.mp3"
    subprocess.run(["ffmpeg","-v","error","-i",str(wav),str(mp3)],check=True)
    (mod/"bad.wav").write_bytes(b"not audio")
    (mod/"link.wav").symlink_to(wav)
    mapfile=root/"map.txt"
    env=dict(os.environ,CT_VOZ_MAPA=str(mapfile),CT_VOZ_RAIZ=str(installed),CT_VOZES="1")
    def ck(rows,enabled,decoded,**extra):
        mapfile.write_text(rows,encoding="utf-8")
        subprocess.run([sys.argv[1],str(enabled),str(decoded)],check=True,env=dict(env,**extra))
    good="crono\tataque\t1\taudio_x/tone.wav\n"
    ck(good,1,1)
    ck(good,0,1,CT_VOZES="0")
    ck(good,0,0,CT_VOZ_MAPA="")
    ck(good,0,0,CT_VOZ_RAIZ="")
    ck(good+good,0,0)
    ck(good+"crono\tataque\t1\t../tone.wav\n",0,0)
    ck("crono\tataque\t1\taudio_x/link.wav\n",0,0)
    ck("crono\tataque\t1\taudio_x/missing.wav\n",0,0)
    ck("crono\tataque\t1\taudio_x/bad.wav\n",1,0)
    ck("crono\tataque\t1\taudio_x/tone.mp3\n",1,1)
    ck(good+"crono\tataque\t-1\taudio_x/tone.wav\n",0,0)
    ck(good.rstrip("\n"),0,0)
print("12 controles de audio externo: OK")
