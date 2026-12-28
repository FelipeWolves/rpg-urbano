"""Diagnóstico local de alertas da P2-08C. Sem alteração dos ativos."""
from pathlib import Path
import importlib.util
import sys
import json
import numpy as np
import bpy

sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import contatos_malha as contacts
from anatomia_corrida import tracks
spec=importlib.util.spec_from_file_location("skin",here/"validar-malhas-atlas.py")
skin=importlib.util.module_from_spec(spec)
spec.loader.exec_module(skin)
base=here.parents[1]
out=base/"build/qa-p2/pve08/triagem"
read=lambda p:json.loads(p.read_text(encoding="utf8"))
from anatomia_corrida import check_run
skin.root=out.parent/'ombro'
d=read(skin.root/'LoboJovem.json')
f=d['clips']['AN_LoboJovem_Run'][1]
assert len(f)==257
result=contacts.evaluate(d,f,skin.mat,"LoboJovem")
print("CONTACT",result,flush=True)
print("ANATOMY",check_run(d["names"],f),flush=True)
skin.audit_young_wolf()
print("ATLAS",skin.report,flush=True)
if any(r["hits"] for r in result.values()) or skin.report['AN_LoboJovem_Run']['warnings']:
    raise RuntimeError('Rever clipe')
