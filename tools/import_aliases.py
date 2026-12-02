#!/usr/bin/env python3
"""Capture upstream typed aliases; input is pinned gladio/src/gl_calls.c."""
import json,re,sys
from pathlib import Path
s=Path(sys.argv[1]).read_text();entries={}
for m in re.finditer(r'^([\w *]+?)\s+(gl\w+)\(([^)]*)\)\s*\{',s,re.M):
 depth=1;pos=m.end()
 while depth and pos<len(s):
  if s[pos]=='{':depth+=1
  elif s[pos]=='}':depth-=1
  pos+=1
 body=s[m.end():pos-1]
 alias=re.fullmatch(r'\s*(return\s+)?(gl\w+)\(([^;]*)\);\s*',body)
 entries[m[2]]={'ret':m[1].strip(),'params':m[3].strip() or 'void'}
 if alias:entries[m[2]]['alias']={'target':alias[2],'body':body.strip()}
root=Path(__file__).resolve().parents[1]
(root/'tools/upstream_api.json').write_text(json.dumps({'source':'brunodev85/gladio@3861b0a6ed290adce2658d01d07db3532d4641e2','commands':entries},indent=2)+'\n')
