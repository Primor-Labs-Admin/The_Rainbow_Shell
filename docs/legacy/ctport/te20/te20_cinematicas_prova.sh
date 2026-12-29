#!/bin/bash
# Prova sem ROM. Gera todos os vídeos e pacotes na pasta temporária.
set -euo pipefail
cd "$(dirname "$0")/../.."
GODOT=${GODOT:?defina GODOT=/caminho/do/Godot_v4.4.1}
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/mod" "$T/xdg"
for sz in 256x224 1920x1080; do
    ffmpeg -v error -threads 1 -f lavfi -i "testsrc=size=$sz:rate=24" -f lavfi -i 'sine=frequency=440:sample_rate=48000' -t 2 -c:v libtheora -pix_fmt yuv420p -threads 1 -c:a libvorbis "$T/mod/$sz.ogv"
done
python3 - "$T" <<'PY'
import json, pathlib, stat, sys, zipfile
t = pathlib.Path(sys.argv[1])
data = (t/'mod/256x224.ogv').read_bytes()
(t/'mod/truncated.ogv').write_bytes(data[:-10])
(t/'mod/fake.ogv').write_bytes(b'not a video')
(t/'mod/empty.ogv').touch()
(t/'mod/link.ogv').symlink_to(t/'mod/256x224.ogv')
def package(name, declaration, filename='opening.ogv', payload=data, symlink=False):
    options = [{"id":"desligado","name":"Off","patches":[]}, {"id":"ligado","name":"On","patches":[]}]
    if declaration is not None:
        options[1]["cinematicas"] = {"abertura": declaration}
    with zipfile.ZipFile(t/(name+'.trsmod'),'w') as z:
        z.writestr('pacote.json', json.dumps({"formato":"trsmod/1","nome":name,"mods":["intro"]}))
        z.writestr('intro/mod.json',json.dumps({"id":"intro","name":"Intro","options":options}))
        if filename:
            info = zipfile.ZipInfo(filename if filename.startswith('/') else 'intro/'+filename)
            if symlink:
                info.create_system=3
                info.external_attr=(stat.S_IFLNK | 0o777)<<16
            z.writestr(info,payload)
package('valid','opening.ogv')
package('loose',None)
package('missing','opening.ogv',filename=None)
package('empty','opening.ogv',payload=b'')
package('escape','../opening.ogv')
package('nested','sub/opening.ogv',filename='sub/opening.ogv')
package('link','opening.ogv',symlink=True)
package('mp4',None,filename='opening.mp4')
package('exe',None,filename='opening.exe')
PY
python3 -I tools/trsmod.py conferir "$T/valid.trsmod"
for bad in loose missing empty escape nested link mp4 exe; do
    if python3 -I tools/trsmod.py conferir "$T/$bad.trsmod"; then
        echo "FAIL: Python aceitou $bad"; exit 1
    fi
done
echo "Python: 9 controles de pacote"
cp -a abalone/project "$T/proj"; rm -rf "$T/proj/.godot"
XDG_DATA_HOME="$T/xdg" timeout 300 "$GODOT" --headless --path "$T/proj" --import
MODO=(); [ -n "${DISPLAY:-}" ] || MODO=(--headless)
XDG_DATA_HOME="$T/xdg" TRS_TE20_FIXTURES="$T" timeout 90 "$GODOT" "${MODO[@]}" --path "$T/proj" -s res://test_te20_cinematicas.gd
