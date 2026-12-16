"""R17 acceptance tool regression; all operations in a temporary directory."""
import json, os, pathlib, subprocess, sys, tempfile
P=pathlib.Path
TOOL=P(__file__).with_name('homologar_r17.py')
def call(*args, ok=True):
    r=subprocess.run([sys.executable,str(TOOL),*map(str,args)],capture_output=True,text=True)
    if (r.returncode==0)!=ok: raise RuntimeError(r.stdout+r.stderr)
    return r.stdout.strip()
def main():
    archive=P(sys.argv[1]).resolve();checks=0
    with tempfile.TemporaryDirectory(prefix='r17-tool-') as tmp:
        d=P(tmp);bad=d/'bad.zip';bad.write_bytes(b'not a candidate')
        call('prepare',bad,'--parent',d,ok=False);assert not list(d.glob('TRS-R17-*'));checks+=1
        s=P(call('prepare',archive,'--parent',d));r=json.loads((s/'relatorio.json').read_text());assert set(r['manual'].values())=={'PENDENTE'};checks+=1
        original=(s/'TheRainbowShell'/'motor'/'BUILD.txt').read_bytes();target=s/'TheRainbowShell'/'motor'/'BUILD.txt'
        target.write_bytes(original+b'\nR17 tamper\n')
        call('run',s,'--smoke',ok=False);assert json.loads((s/'relatorio.json').read_text())['runs']==[];checks+=1
        target.write_bytes(original)
        (s/'homologacao.lock').write_text('active');call('mark',s,'H01','PASS',ok=False);(s/'homologacao.lock').unlink();checks+=1
        if os.name!='nt':
            alias=d/'alias';alias.symlink_to(s,target_is_directory=True);call('mark',alias,'H01','PASS',ok=False);checks+=1
            parent=d/'linked';parent.symlink_to(d,target_is_directory=True);call('prepare',archive,'--parent',parent,ok=False);checks+=1
        call('mark',s,'H07','FAIL');assert json.loads((s/'relatorio.json').read_text())['manual']['H07']=='FAIL';checks+=1
        call('metrics',s,'--fps','60','--frametime-ms','16.67','--ram-mib','128','--minutes','10');checks+=1
        call('metrics',s,'--fps','nan','--frametime-ms','16','--ram-mib','128','--minutes','10',ok=False);checks+=1
        call('run',s,'--smoke');call('run',s,'--smoke');r=json.loads((s/'relatorio.json').read_text());assert len(r['runs'])==2 and all(x['exit_code']==0 for x in r['runs']);checks+=1
        assert len(r['metrics'])==1 and r['metrics'][0]['source']=='manual' and str(s) not in json.dumps(r) and 'private' not in json.dumps(r);checks+=1
        assert r['manual']['H01']=='PENDENTE' and r['manual']['H07']=='FAIL';checks+=1
    print(f'R17 TOOL PASS {checks} checks (metrics and marks are synthetic test inputs)')
if __name__=='__main__':main()
