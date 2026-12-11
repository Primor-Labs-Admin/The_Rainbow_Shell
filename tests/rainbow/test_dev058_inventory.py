#!/usr/bin/env python3
"""Fail if new battle members are silently omitted or a pointer enters the wire inventory."""
import json,re,subprocess,sys
from pathlib import Path
src=Path(sys.argv[1]); header=src/'src/battle.h'
a=json.loads(subprocess.check_output(['clang','-x','c','-std=c11','-Xclang','-ast-dump=json','-fsyntax-only',str(header)]))
r=next(x for x in a['inner'] if x.get('name')=='CtBattleHost' and x.get('kind')=='RecordDecl')
fields={y['name']:y['type']['qualType'] for y in r['inner'] if y['kind']=='FieldDecl'}
refs={'mem','glb','frame','ctx'}
assert {k for k,v in fields.items() if '*' in v}==refs
expected=[]
for k,v in fields.items():
    if k in refs: continue
    if k in ['fxObjCmp','fxObjShown']: n,subs=8,['on','frame','attr','x','y','ox','oy']
    elif k in ['brkOam','brkOamShown','handOam','handOamShown']: n,subs=4,['x','y','name' if k.startswith('brk') else 'cmb','attr']
    elif k=='popups': n,subs=11,['active','value','centerX','restY','age','kind','romKind','rise']
    else:
        assert 'struct' not in v and 'Ct' not in v, (k,v)
        expected.append(k);continue
    expected.extend(f'{k}[{i}].{sub}' for i in range(n) for sub in subs)
actual=re.findall(r'^CT_DYN_FIELD\((.*?)\)$',(src/'src/ct_te_battle_fields.inc').read_text(),re.M)
assert actual==expected and len(actual)==len(set(actual)), 'wire inventory differs'
print(f'PASS: {len(fields)-len(refs)} pointer-free top-level members; {len(actual)} wire entries; {len(refs)} references excluded')
