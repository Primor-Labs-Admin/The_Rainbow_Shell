#!/usr/bin/env python3
"""Variante `amplo` dos diálogos (interface Abalone): só troca textos que existem em `dialogos`. Dados sintéticos."""
import importlib.util,pathlib,struct,sys
spec=importlib.util.spec_from_file_location("pt",pathlib.Path(__file__).resolve().parents[1]/"abalone/project/preparar_texto.py")
pt=importlib.util.module_from_spec(spec);spec.loader.exec_module(pt)
def lst(n): return pt.pack([b"en%d"%i for i in range(n)])
H="a"*64
entries={(9,0x100):lst(4),(14,0):bytes(95*49),(8,3):lst(112),(8,2):lst(6)}
prof={"formato":"trs-text/1","base_sha256":H,"dialogos":{"256":{"0":"Achou uma Dose Poder!","1":"Oi"}},"fonte":[[84,"07"*11]],"locais":{}}
def texto(new,i): return pt.strings(new[(9,0x100)])[i].decode()
assert texto(pt.compose(entries,prof,H),0)=="Achou uma Dose Poder!"
prof["dialogos_amplo"]={"256":{"0":"Achou uma Dose de Poder!"}}
assert texto(pt.compose(entries,prof,H),0)=="Achou uma Dose Poder!"          # sem a variante: o texto curto
n=pt.compose(entries,prof,H,True)
assert texto(n,0)=="Achou uma Dose de Poder!" and texto(n,1)=="Oi"            # com ela: só o que foi trocado
for ruim in ({"999":{"0":"x"}},{"256":{"7":"x"}}):                           # banco ou índice que não existe
    prof["dialogos_amplo"]=ruim
    try: pt.compose(entries,prof,H,True); sys.exit("deveria recusar")
    except ValueError: pass
print("ok")
