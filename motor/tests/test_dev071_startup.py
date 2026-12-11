"""Early failures only; synthetic table registry, no commercial data or gameplay."""
import tempfile, pathlib, fcntl, subprocess, os, sys
exe, generator = sys.argv[1:3]
with tempfile.TemporaryDirectory(prefix='trs071-native-') as tmp:
    p=pathlib.Path(tmp);base=p/'ct_sram.srm';lock=p/'ct_sram.srm.lock';tables=p/'synthetic.dat'
    subprocess.run([generator,str(tables)],check=True)
    env=os.environ.copy()
    for k in ('CT_MODS','CT_MODS_DIR','CT_TABLES','CT_SRAM_FRESH','TRS_BOOT_SLOT_SHA'): env.pop(k,None)
    env.update({'CT_SRAM':str(base),'TRS_ABALONE_SESSION':'1','CT_TE_SAVE_PAGES':'1','TRS_BOOT_PICK':'new','SDL_VIDEODRIVER':'dummy','SDL_AUDIODRIVER':'dummy'})
    def run(expected, pack=True):
        args=[exe,'--assets',str(p/'absent.dat'),'--boot']
        if pack: args+=['--tables',str(tables)]
        r=subprocess.run(args,env=env,capture_output=True,text=True,cwd=tmp,timeout=10)
        print('exit',r.returncode,(r.stderr+r.stdout).strip()[-300:]);assert r.returncode==expected;assert not base.exists()
    run(75,False)
    with lock.open('w') as f:
        fcntl.flock(f,fcntl.LOCK_EX);run(73)
    env['TRS_BOOT_PICK']='invalid';run(74)
    env['TRS_BOOT_PICK']='5';env['TRS_BOOT_SLOT_SHA']='0'*64;run(74)
    env['TRS_BOOT_PICK']='new';run(75)
    print('DEV07.1 native startup: 5 early failure cases; no SRAM written')
