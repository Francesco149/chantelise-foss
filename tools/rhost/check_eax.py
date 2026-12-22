#!/usr/bin/env python3
"""check_eax.py — every .noeax row of rh_hooks.c: does a retail caller read EAX after the call? (seconds; run it before a corpus gate)

A .noeax row hands the caller its old EAX back and is not compared there: wrong for a function whose value somebody uses (2026-12-19:
text_at, worldmap_music; the shadow stayed silent, a replaced run split). "returned": only passed on by a caller that ends there, listed, not judged.
"""
import os,re,subprocess,sys
T=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); h=open(T+'/tools/rhost/rh_hooks.c').read()
rows={int(v,16):n for n,v,r in re.findall(r'\{ "(\w+)", 0x([0-9a-f]+)u,([^}]*)\}',h) if '.noeax = 1' in r and '.fret' not in r}
sys.path.insert(0,T+'/tools/rhost'); import portreg
rows.update({f.va:f.name for f in portreg.functions() if f.noeax and not f.fret})
d=subprocess.run(['objdump','-d','-M','intel','--no-show-raw-insn',os.environ.get('CHF_EPHE','/mnt/ephemeral/chantelise-foss')+'/game/chantelise.unpacked.exe'],capture_output=True,text=True).stdout
I=[(int(a,16),t.strip()) for a,t in re.findall(r'^\s*([0-9a-f]+):\s+(.*)$',d,re.M)]; at={a:i for i,(a,_) in enumerate(I)}
A=re.compile(r'\b(eax|ax|al|ah)\b')
def verdict(i):
    for _ in range(40):
        if i>=len(I): return None
        a,t=I[i]; p=t.split(None,1); op=p[0]; arg=p[1].split('#')[0] if len(p)>1 else ''
        if op=='call': return 'read' if A.search(arg) else None
        if op.startswith('ret'): return 'returned'
        if op=='jmp':
            m=re.match(r'0x([0-9a-f]+)',arg)
            if not m or int(m[1],16) not in at: return None
            i=at[int(m[1],16)]; continue
        if A.search(arg):
            s=arg.split(',',1); dst=s[0].strip(); src=s[1].strip() if len(s)>1 else ''
            if op in('xor','sub') and dst==src: return None
            if op in('mov','lea','movzx','movsx','pop') and dst=='eax' and not A.search(src): return None
            if op=='fnstsw' or (op=='or' and src=='0xffffffff'): return None
            if op=='mov' and dst in('al','ax','ah') and not A.search(src): return None   # overwritten in part: the old value is not what it wants
            return 'read: %x %s'%(a,t)
        if op in('cdq','rep','repz','repnz','stos','lods') : return 'read: %x %s'%(a,t)
        i+=1
out={}
for i,(a,t) in enumerate(I):
    m=re.match(r'call\s+0x([0-9a-f]+)',t)
    if m and int(m[1],16) in rows:
        v=verdict(i+1)
        if v: out.setdefault(int(m[1],16),[]).append((hex(a),v))
bad={v:[x for x in l if x[1]!='returned'] for v,l in out.items()}; bad={v:l for v,l in bad.items() if l}
for v,l in sorted(bad.items()): print('BAD ',rows[v],hex(v),len(l),'sites, e.g.',l[:2])
if not I or not rows: sys.exit('check_eax: nothing read')
print('check_eax: %d noeax rows, %d with a caller that reads EAX, %d only passed on'%(len(rows),len(bad),len(out)-len(bad))); sys.exit(1 if bad else 0)
