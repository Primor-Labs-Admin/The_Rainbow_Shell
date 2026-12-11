"""Generated PCM fixtures only; no game resources."""
import pathlib, struct, subprocess, sys, tempfile, wave
with tempfile.TemporaryDirectory() as tmp:
    root = pathlib.Path(tmp)
    for name in ('base','order','gain','loop','bytes','id'):
        dest = root/name/'audio'; dest.mkdir(parents=True)
        mid = '02' if name=='id' else '01'
        music = f'M {mid} {99 if name=="gain" else 100} {1 if name=="loop" else 0}\n'
        effect = 'F 03 100\n'
        (dest/'mapa.txt').write_text('TRSAUDIO/1\n'+(effect+music if name=='order' else music+effect))
        for fn, sample in [(mid+'.wav',1001 if name=='bytes' else 1000),('campo_03.wav',500)]:
            with wave.open(str(dest/fn),'wb') as w:
                w.setnchannels(2); w.setsampwidth(2); w.setframerate(32040)
                w.writeframes(struct.pack('<hh',sample,-sample)*4)
    subprocess.run([sys.argv[1],tmp],check=True)
