#!/usr/bin/env python3
"""Audit extension command ABI against Khronos, Bruno's list and Proton metadata.

This checks exports and resolver metadata, not full extension semantics or hardware
capability. Optional Gladio extensions remain conditional at runtime.
"""
import argparse, pathlib, re, subprocess, xml.etree.ElementTree as ET
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--library',required=True)
p.add_argument('--registry',required=True)
p.add_argument('--bruno-core',required=True)
p.add_argument('--proton-thunks',required=True)
a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1]
current=set(re.findall(r'"(GL_(?:ARB|EXT|SGIS|KHR)_\w+)"',(root/'src/core.c').read_text()))
bruno=set(re.findall(r'GL_(?:ARB|EXT|SGIS|KHR)_\w+',pathlib.Path(a.bruno_core).read_text()))
exports={line.split()[-1] for line in subprocess.check_output(['nm','-D','--defined-only',a.library],text=True).splitlines()}
metadata=dict(re.findall(r'\{ "(gl\w+)", "([^"]+)"',pathlib.Path(a.proton_thunks).read_text()))
exts={e.get('name'):e for e in ET.parse(a.registry).getroot().find('extensions')}
print('# Extension ABI comparison\n')
print('Static export/metadata audit only; optional capabilities are hardware-dependent.\n')
print('| Extension | Gladio candidate | Bruno list | Missing native commands | Absent from Proton registry |')
print('|---|---|---|---|---|')
failures=[]
for name in sorted(current|bruno):
 e=exts.get(name)
 if e is None:continue
 commands={c.get('name') for req in e.findall('require') if req.get('api') in (None,'gl') and req.get('profile') in (None,'compatibility') for c in req.findall('command')}
 missing=sorted(commands-exports)
 absent=sorted(commands-metadata.keys())
 if name in current and missing:failures.append((name,missing))
 print('| '+ ' | '.join([name,'yes' if name in current else 'no','yes' if name in bruno else 'no',', '.join(missing) or '—',', '.join(absent) or '—'])+' |')
print('\nAdvertised candidate extensions with missing exports:',len(failures))
raise SystemExit(bool(failures))
