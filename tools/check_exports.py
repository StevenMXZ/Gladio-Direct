#!/usr/bin/env python3
"""Check the complete Wine core GL loading contract in the built library."""
from pathlib import Path
import subprocess,sys
required={s for s in (Path(__file__).with_name('required_exports.txt')).read_text().splitlines() if s and not s.startswith('#')}
output=subprocess.check_output(['readelf','--dyn-syms','--wide',sys.argv[1]],text=True)
exports={line.split()[-1].split('@')[0] for line in output.splitlines() if ' GLOBAL ' in line and ' DEFAULT ' in line and ' UND ' not in line}
missing=required-exports
if missing:sys.exit('Missing GL/GLX exports: '+', '.join(sorted(missing)))
print(f'{len(required)} required GL/GLX exports present')
