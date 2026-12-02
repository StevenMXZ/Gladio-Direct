#!/usr/bin/env python3
from pathlib import Path
import json,re,sys,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
entries=json.loads((root/'tools/upstream_api.json').read_text())['commands']
existing=set()
for p in (root/'src').glob('*.c'):
 if p.name in ('direct_aliases.c','direct_stubs.c'):continue
 existing.update(re.findall(r'API\([^,]+,\s*(gl\w+)',p.read_text()))
aliases={}
changed=True
while changed:
 changed=False
 for name,e in entries.items():
  alias=e.get('alias')
  if name not in existing and name not in aliases and alias and (alias['target'] in existing or alias['target'] in aliases):
   aliases[name]=e;changed=True
lines=['/* Typed compatibility aliases from Gladio; see tools/upstream_api.json. */','#include "direct_api.h"','#include "desktop_types.h"']
for name,e in aliases.items():
 alias=e['alias'];target=alias['target'];t=entries.get(target)
 if not t:raise ValueError(target)
 lines += [f'{t["ret"]} alias_{target}({t["params"]}) __asm__("{target}");',f'API({e["ret"]},{name},({e["params"]}))'+'{'+alias['body'].replace(target+'(', 'alias_'+target+'(')+'}']
(root/'src/direct_aliases.c').write_text('\n'.join(lines)+'\n')
# Wine resolves every OpenGL 1.0/1.1 entry point at driver load. Keep that ABI
# complete, while unsupported operations explicitly produce an error.
api=ET.parse(sys.argv[1]).getroot()
commands={c.findtext('proto/name'):c for c in api.findall('commands/command') if c.find('proto') is not None}
required=set()
for feature in api.findall('feature'):
 if feature.get('api')=='gl' and feature.get('number') in ('1.0','1.1'):
  for c in feature.findall('require/command'):required.add(c.get('name'))
lines=['/* Required Wine OpenGL 1.0/1.1 ABI; unsupported calls report errors. */','#include "direct_api.h"','#include "desktop_types.h"']
for name in sorted(required-existing-set(aliases)):
 c=commands[name];ret=''.join(c.find('proto').itertext()).removesuffix(name).strip()
 params=','.join(''.join(p.itertext()).strip() for p in c.findall('param')) or 'void'
 fallback='' if ret=='void' else 'return 0;'
 lines += [f'API({ret},{name},({params}))'+'{gd_api_error(GL_INVALID_OPERATION);'+fallback+'}']
(root/'src/direct_stubs.c').write_text('\n'.join(lines)+'\n')
print(f'{len(aliases)} aliases; {len(required-existing-set(aliases))} required ABI error stubs')
