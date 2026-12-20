"""fold.py VA: straight-line symbolic folding of one retail function: registers, the x87 stack and stack arguments become expressions,
each call one line. Stack slots are named by their true offset from the frame (pushes and stdcall pops are counted). Where ways
join, what differs is printed once (a | b) and named after the place (eax@1234); a loop's head renames everything. After a jump the flags'
compare stands just above it. Arguments of the D3DX matrix calls and of the device's are folded in; other stdcall callees: VA=COUNT.
A reading aid only: the shadow and the replaced runs judge the port."""
import os,re,struct,subprocess,sys
ROOT=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VA=sys.argv[1]; EXE=os.environ.get('CHF_EPHE','/mnt/ephemeral/chantelise-foss')+'/game/chantelise.unpacked.exe'
raw=subprocess.run(['python3','tools/ida/show.py',VA,'--raw'],capture_output=True,text=True,cwd=ROOT).stdout
ins=[]
for l in raw.split('\n'):
    m=re.match(r'\s*([0-9a-f]{6}):\t?(?:\s*[0-9a-f]{2}\b)+\s+(\S.*)$',l)
    if m and not re.fullmatch(r'[0-9a-f]{2}( [0-9a-f]{2})*',m[2].strip()): ins.append((int(m[1],16),re.sub(r'\s+',' ',m[2]).strip()))
d=open(EXE,'rb').read(); pe=struct.unpack_from('<I',d,0x3c)[0]; n=struct.unpack_from('<H',d,pe+6)[0]; o=pe+24+struct.unpack_from('<H',d,pe+20)[0]
S=[struct.unpack_from('<4I',d,o+40*i+8) for i in range(n)]
def f32(v):
    r=v-0x400000
    for vs,va,rs,ro in S:
        if va<=r<va+rs: return '%.9g'%struct.unpack_from('<f',d,ro+r-va)[0]
STD={0x4806e0:('mul',3),0x480fb3:('scale',4),0x481043:('move',4),0x4811fa:('rotz',2),0x48115d:('roty',2),0x4810c1:('rotx',2),0x4815eb:('lookat',4),0x480bf2:('inverse',3),0x481733:('persp',5)}
CDE={0x410ee0:('tex',1),0x431690:('model',1),0x40b880:('shade',2)}
COM={0x94:('SetTransform',3),0x120:('DrawPrimitiveUP',5),0xc8:('SetRenderState',3),0xfc:('SetTextureStageState',4),0xb8:('LightEnable',3),0x130:('SetVertexShader',2),0xb0:('SetLight',3),0xf4:('SetTexture',3)}
extra=dict(a.split('=') for a in sys.argv[2:]); 
for k,v in extra.items(): STD[int(k,16)]=(STD.get(int(k,16),('f'+k,0))[0],int(v))
tg={}                                    # a jump target -> is it reached from below (a loop's head)
for a,t in ins:
    m=re.match(r'j\w+ 0x([0-9a-f]+)',t)
    if m: tg[int(m[1],16)]=tg.get(int(m[1],16),False) or int(m[1],16)<=a
IN={}; live=True                         # states carried by forward jumps; does the line above fall through
def snap(): return dict(R),list(st),list(args)
def join(a,states):
    """values that agree are kept; others are shown once, with what each way brings, and named after the join"""
    global R,st,args
    if not states: reset(); return
    k=min(len(x[2]) for x in states); args=[]; names={}
    for i in range(k):                   # an argument pushed before the ways join: each way's
        v=list(dict.fromkeys(x[2][i] for x in states)); args.append(v[0] if len(v)==1 else '{'+' | '.join(v)+'}')
    for r in states[0][0]:
        v=[x[0].get(r,'?'+r) for x in states]
        if len(set(v))==1 and not tg[a]: names[r]=v[0]; continue
        names[r]='%s@%x'%(r.replace('b:','')+('.b' if r.startswith('b:') else ''),a&0xffff)
        w=[x for x in dict.fromkeys(v) if not x.startswith('?')]
        if [x for x in w if not re.fullmatch(r'e\w\w(\.b)?@\w+',x)]: out.append('    %s = %s'%(names[r],'  |  '.join(w)))
    k=min(len(x[1]) for x in states); fl=[]
    for i in range(k):
        v=[x[1][i] for x in states]
        if len(set(v))==1 and not tg[a]: fl.append(v[0]); continue
        fl.append('st%d@%x'%(i,a&0xffff)); out.append('    %s = %s'%(fl[-1],'  |  '.join(dict.fromkeys(v))))
    R=names; st=fl
R8={'al':'eax','cl':'ecx','dl':'edx','bl':'ebx','ax':'eax','cx':'ecx','dx':'edx','bx':'ebx','si':'esi','di':'edi'}
R={}; st=[]; args=[]; base=0; out=[]
def reset():
    global R,st; R={r:'?'+r for r in('eax','ecx','edx','ebx','esi','edi','ebp')}; st=[]
reset()
def pop():
    return st.pop(0) if st else '?st'
def peek(i):
    while len(st)<=i: st.append('?st%d'%len(st))
    return st[i]
def imm(v):
    if v>=0x3a000000 and v<0x4b000000 or v>=0xba000000 and v<0xcb000000:
        f=struct.unpack('<f',struct.pack('<I',v))[0]; return '%.9g'%f if len('%.9g'%f)<13 else '0x%x'%v
    return str(v) if v<4096 else '0x%x'%v
def mem(t):
    m=re.search(r'\[(.*)\]|ds:0x([0-9a-f]+)',t)
    if m[2]: a=int(m[2],16); return None,a
    return m[1],None
def ea(t,isf=False):
    e,a=mem(t)
    if a is not None:
        if isf and 0x4d0000<=a<0x4e0000: return f32(a)
        return 'g%x'%a
    if e.startswith('esp'):
        m=re.match(r'esp(?:\+0x([0-9a-f]+))?$',e)
        if m:
            off=int(m[1],16) if m[1] else 0; k=off//4
            if k<len(args): return ('arg',len(args)-1-k)
            return 's%x'%(off-4*len(args))
        m=re.match(r'esp\+(\w+)\*(\d)\+0x([0-9a-f]+)$',e)
        if m: return 's%x[%s*%s]'%(int(m[3],16)-4*len(args),R.get(m[1],m[1]),m[2])
    e=re.sub(r'\b(e[a-ds][xip]|ebp)\b',lambda m:R.get(m[1],m[1]),e); e=re.sub(r'0x([0-9a-f]{6,})',r'g\1',e)
    return '['+e+']'
def val(t):
    if t in R: return R[t]
    if t in R8: return R.get('b:'+R8[t],R.get(R8[t],'?')+'.b')
    if re.match(r'0x[0-9a-f]+$',t): return imm(int(t,16))
    if 'PTR' in t or t.startswith('['): v=ea(t); return args[v[1]] if isinstance(v,tuple) else v
    return t
def emit(s): out.append('    '+s)
for i,(a,t) in enumerate(ins):
    if a in tg:
        out.append('L%x:%s'%(a,'   (loop)' if tg[a] else '')); join(a,IN.pop(a,[])+([snap()] if live else [])); live=True
    op,_,r=t.partition(' '); r=r.strip(); p=[x.strip() for x in r.split(',')] if r else []
    if op=='push': args.append(val(p[0])); continue
    if op in('mov','movzx','movsx') and (p[0] in R8 or p[0] in R):
        src=p[1]
        if src in R8: v=R.get('b:'+R8[src],R.get(R8[src],'?')+'.b')
        else: v=val(src); v=('b:' if 'BYTE' in src else 'h:' if 'WORD PTR' in src and 'DWORD' not in src else '')+v
        if p[0] in R: R[p[0]]=v
        else: R['b:'+R8[p[0]]]=v
        continue
    if op=='mov':
        v=R.get('b:'+R8[p[1]],R.get(R8[p[1]],'?')+'.b') if p[1] in R8 else val(p[1])
        if p[0] in R: R[p[0]]=v
        else:
            e=ea(p[0])
            if isinstance(e,tuple): args[e[1]]=v
            else: emit('%s%s = %s'%('b:' if 'BYTE' in p[0] else '',e,v))
        continue
    if op=='lea':
        e=ea(p[1]); R[p[0]]=('&'+e if not isinstance(e,tuple) else '&arg') if not e[0]=='[' else '('+e[1:-1]+')'; continue
    if op in('add','sub') and p[0]=='esp':
        k=int(p[1],16)//4
        if op=='add': del args[len(args)-k:]
        continue
    if op=='xor' and p[0]==p[1]: R[p[0]]='0'; continue
    if op in('inc','dec') and p[0] in R: R[p[0]]='(%s%s1)'%(R[p[0]],'+' if op=='inc' else '-'); continue
    if op in('add','sub','and','or','shl','sar','shr','imul','xor') and p[0] in R and len(p)==2: R[p[0]]='(%s %s %s)'%(R[p[0]],{'add':'+','sub':'-','and':'&','or':'|','shl':'<<','sar':'>>','shr':'>>u','imul':'*','xor':'^'}[op],val(p[1])); continue
    if op=='call':
        m=re.match(r'0x([0-9a-f]+)$',r)
        if m:
            v=int(m[1],16)
            if v in STD:
                nm,k=STD[v]; k=len(args) if k is None else k
                emit('<%x> %s(%s)'%(a,nm,', '.join(reversed(args[len(args)-k:])))); del args[len(args)-k:]
            elif v==0x4c23e4: e=pop(); R['eax']='ftol(%s)'%e; continue
            else:
                nm,k=CDE.get(v,('f%x'%v,0)); emit('<%x> %s(%s)'%(a,nm,', '.join(reversed(args[len(args)-k:])) if k else ''))
        else:
            m=re.search(r'\[\w+(?:\+0x([0-9a-f]+))?\]',r); nm,k=COM.get(int(m[1] or '0',16),('com_%s'%m[1],0))
            emit('%s(%s)'%(nm,', '.join(list(reversed(args[len(args)-k:]))[1:]))); del args[len(args)-k:]
        R['eax']='?ret%x'%a; R['ecx']='?ecx'; R['edx']='?edx'; continue
    if op in('fld','fild'):
        if p[0].startswith('st'): k=int(re.search(r'\((\d)\)',p[0])[1]) if '(' in p[0] else 0; st.insert(0,peek(k))
        else: e=ea(p[0],True); st.insert(0,(('(int)' if op=='fild' else '')+(args[e[1]] if isinstance(e,tuple) else e)))
        continue
    if op in('fld1','fldz'): st.insert(0,'1' if op=='fld1' else '0'); continue
    if op in('fst','fstp'):
        if p[0].startswith('st'):
            k=int(re.search(r'\((\d)\)',p[0])[1]) if '(' in p[0] else 0; peek(k); st[k]=st[0]
        else:
            e=ea(p[0]); v=peek(0)
            if isinstance(e,tuple): args[e[1]]='(f)'+v
            else: emit('%s = (f)%s'%(e,v)); 
            if op=='fst' : pass
        if op=='fstp': pop()
        continue
    if op=='fxch': k=int(re.search(r'\((\d)\)',p[0])[1]) if p and '(' in p[0] else 1; peek(k); st[0],st[k]=st[k],st[0]; continue
    if op in('fchs','fabs','fsin','fcos','fsqrt'): st[0:1]=[{'fchs':'-(%s)'}.get(op,op[1:]+'(%s)')%peek(0)]; continue
    if op=='fpatan': x=peek(0); y=peek(1); st[0:2]=['atan2(%s, %s)'%(y,x)]; continue
    m=re.match(r'f(i?)(add|sub|mul|div)(r?)(p?)$',op)
    if m:
        sg={'add':'+','sub':'-','mul':'*','div':'/'}[m[2]]
        if len(p)==2 or m[4]:
            ks=[int(x) for x in re.findall(r'\((\d)\)',r)]; D=0 if p[0]=='st' else ks[0]; Sx=ks[-1] if D==0 else 0
            if m[4] and not p: D,Sx=1,0
            x=peek(max(D,Sx)) and st[D]; y=st[Sx]; st[D]='(%s %s %s)'%((y,sg,x) if m[3] else (x,sg,y))
            if m[4]: pop()
        else:
            e=ea(p[0],True); y=('(int)' if m[1] else '')+(args[e[1]] if isinstance(e,tuple) else e); x=peek(0); st[0]='(%s %s %s)'%((y,sg,x) if m[3] else (x,sg,y))
        continue
    if op in('fcom','fcomp','fcompp','fucompp'):
        y=ea(p[0],True) if p and not p[0].startswith('st') else peek(int(re.search(r'\((\d)\)',p[0])[1]) if p and '(' in p[0] else 1); emit('fcmp %s ? %s'%(peek(0),args[y[1]] if isinstance(y,tuple) else y))
        if op!='fcom': pop()
        if op in('fcompp','fucompp'): pop()
        continue
    if op=='fnstsw': continue
    if op in('cmp','test'):
        if p[0]=='ah': emit('ah&%s'%p[1]); continue
        emit('%s %s %s'%(op,val(p[0]),val(p[1]))); continue
    if op.startswith('j'):
        m=re.match(r'0x([0-9a-f]+)$',p[0])
        if m and int(m[1],16)>a: IN.setdefault(int(m[1],16),[]).append(snap())
        emit('%s %s'%(op,re.sub(r'^0x','L',p[0]))); live=op!='jmp'; continue
    if op.startswith('ret'): emit('ret'); live=False; continue
    if op in('idiv','div') and p and p[0] in R: n_,k_=R['eax'],R[p[0]]; R['eax'],R['edx']='(%s / %s)'%(n_,k_),'(%s %% %s)'%(n_,k_); continue
    if op=='imul' and len(p)==1 and p[0] in R: R['edx']='hi(%s * %s)'%(R['eax'],R[p[0]]); R['eax']='(%s * %s)'%(R['eax'],R[p[0]]); continue
    if op in('neg','not') and p[0] in R: R[p[0]]='%s(%s)'%('-' if op=='neg' else '~',R[p[0]]); continue
    if op.startswith('set'): emit('%s %s'%(op,p[0])); continue
    if op=='cdq': R['edx']='sgn(%s)'%R['eax']; continue
    if op=='pop': continue
    emit('!! '+t)
    if p and p[0] in R: R[p[0]]='?'+p[0]
text='\n'.join(out); print(text)
