"""Prints the nets of the socket, the jumpers, U4 and the transistors of a
KiCad board file: python3 tools/kicad_nets.py < RURP.kicad_pcb"""

import re,sys
t=sys.stdin.read()
# split footprints
fps=re.split(r'\n\s*\(footprint ',t)[1:]
nets={}
fd={}
for f in fps:
    ref=(re.search(r'fp_text reference "([^"]+)"',f) or re.search(r'property "Reference" "([^"]+)"',f))
    ref=ref.group(1) if ref else '?'
    pads={}
    for m in re.finditer(r'\(pad "([^"]*)"(.*?)(?=\n\s*\(pad |\Z)',f,re.S):
        n=re.search(r'\(net \d+ "([^"]*)"\)',m.group(2)); pads[m.group(1)]=n.group(1) if n else '-'
    fd[ref]=pads
sock=[r for r,p in fd.items() if len(p)>=32 and '32' in p]
for s in sock: print(s,{k:fd[s][k] for k in ('1','2','3','24','25','26','28','30','31','32')})
for r,p in sorted(fd.items()):
    if r.startswith(('JP','U4','Q')) : print(r,p)
