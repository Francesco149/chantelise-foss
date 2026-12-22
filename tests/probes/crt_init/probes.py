"""crt_init's probes: what the CRT sets up before WinMain, over a made-up system (system.c: code pages, environment, start-up info, time zone).
Not probed: the roads that end in __amsg_exit (no memory at start-up); they do not return."""
import os, struct

from probelib import *

FAKE = Fakes(ctype=(0x4C80DB, 2), free=(0x4C2140, 1), exit=(0x4C2FBF, 1), realloc=(0x4C7DCC, 2), calloc=(0x4C453F, 2), wtomb=(0x4CFE60, 0), setmbcp=(0x4C8DAE, 1),
             mbctable=(0x4C9172, 0), tzset=(0x4CE591, 0), malloc=(0x4C22AD, 1))
SLOTS = dict(GetOEMCP=0x4d10c0, GetACP=0x4d10c4, GetCPInfo=0x4d10c8,
             WideCharToMultiByte=0x4d1180, GetEnvironmentStringsW=0x4d10ac, GetEnvironmentStrings=0x4d10b0, FreeEnvironmentStringsW=0x4d10b4, FreeEnvironmentStringsA=0x4d10b8,
             GetStartupInfoA=0x4d1138, GetFileType=0x4d10d4, GetStdHandle=0x4d10d8, SetHandleCount=0x4d10dc, GetModuleFileNameA=0x4d110c,
             GetTimeZoneInformation=0x4d114c)


def make(build):
    """build: a directory for the compiled system → Probes"""
    P = Probes(105)
    R, add, fake = P.random, P.add, FAKE
    system = System(os.path.join(os.path.dirname(os.path.abspath(__file__)), "system.c"), build)
    OS = system.imports(**SLOTS)
    JMP = {**jump(0x4ce08d, system.sym["c_StringType"]), **jump(0x4ce32d, system.sym["c_LCMap"])}

    def mem(**k):                                          # mem(S1=b"..", ..)
        d = {}
        for n, b in k.items():
            put(d, globals()[n], b)
        return d

    def fos(cpi=b'',mod=b'C:\\g\\x.exe\0',**f):   # fields by number: F(k)
        d={H:'0',**OS}; v={28:437,29:1252,30:1,31:0,32:0,33:0x10,34:0x11,35:0x12,36:0x11111111,37:0,38:0,39:0,40:0,41:0,42:2,43:1}; v.update({int(k[1:]):x for k,x in f.items()})
        for k,x in v.items(): d[FS+4*k]=i(x)
        put(d,FS+0xc0,(cpi or W(1)+b'?\0').ljust(20,b'\0')); put(d,FS+0xe0,mod.ljust(16,b'\0')); return d
    DBCS=W(2)+b'?\0'+b'\x81\x9f\xe0\xfc\0\0'; KIND=lambda b: put({},0x9ea13c0,b)
    sj=bytes([0]+[4 if 0x81<=c<=0x9f or 0xe0<=c<=0xfc else 0 for c in range(255)])
    for c in (-1,0,0x41,0xff,0x100,0x101,0x141,0x8140,0x7f80,0x12345,0x81234,0xffffff41,0x30081):
        for m in (0x103,4,0xffff,8):
            add(0x4c80db,'%x,%x'%(c&0xffffffff,m),{**fos(F43=R.choice([1,1,1,0])),**JMP}); c>0xff and add(0x4c80db,'%x,%x'%(c&0xffffffff,m),{**fos(),**JMP,0x5373ec:'8000'})
    for c in (0xfffffffe,0xfffffffd,0xfffffffc,0xffffffff,0,932,1252,0xfffffffb): add(0x4c8f47,i(c),{**fos(),0x9ea00c8:'4e4',0x9e9ff78:'7'})
    for c in (0,932,936,949,950,1252,1361,935): add(0x4c8f91,i(c))
    add(0x4c8fc4,'-',{**KIND(b'\x77'*0x104),0x9ea12a4:'1',0x9ea12bc:'2',0x9ea12b0:'3',0x9ea12b4:'4',0x9ea12b8:'5'})
    for cpi,r in ((b'',1),(DBCS,1),(DBCS,0),(W(2)+b'?\0\x41\x43\x61\x61\0\0',1),(W(2)+b'?\0\x90\x80\xff\xff\0\0',1),(b'',2)):
        for base in (b'\0'*0x104,sj.ljust(0x104,b'\0')): add(0x4c8fed,'-',{**fos(cpi=cpi,F30=r),**JMP,**KIND(base),0x9ea12a4:'3a4',0x9ea14c4:'411'})
    for cp in (932,936,949,950,1361,1252,0,0xfffffffd,0xfffffffe,0xfffffffc,437,0xffffffff,1):
        for cpi,r in ((b'',1),(DBCS,1),(DBCS,0),(W(2)+b'?\0\x81\x81\x83\0\x90\x91',1)):
            for cur in (0,0x4e4,1): add(0x4c8dae,i(cp),{**fos(cpi=cpi,F30=r),**JMP,**KIND(b'\x40'*0x104),0x9ea12a4:i(cur),0x9ea12bc:'9',0x9ea14c4:'9',0x9ea12b0:'9',0x9ea12b4:'9',0x9ea12b8:'9',0x9ea00c8:R.choice(['3a4','4e4','0'])})
    for s in (0,1): add(0x4c9172,'-',{0x9ea1608:i(s),**fake(setmbcp=0)})
    CL=[b'"C:\\a b\\x.exe" one two',b'C:\\x.exe',b'x.exe  a\tb ',b'"x',b'""',b'x "a b" c',b'x a\\\\b a\\\\"q r" "s\\"t"',b'x "a""b" ""',b'x \\\\\\"a \\"',b'x "a""" b',b'x\ty',b'x ',b'',b' a',b'\x81\x22x y',b'"\x81\x22x" \x81\x20z',b'x \x81\x5c"a b"',b'"a\x82" b',b'x a"b c"d',b'x "\\\\" y',b'"p\x81q r" s',b'x \x81',b'a!b !c']
    for t in CL:
        for mb in (0,1):
            k=KIND(sj if mb else bytes(256)); w=mem(S1=t+b'\0\0',S3=b'\x55'*16)
            add(0x4c9608,'%x,%x,%x,%x,%x'%(S1,S2,S4,S3,S3+4),{**w,**k,**mem(S2=b'\x66'*40,S4=b'\x77'*60)}); add(0x4c9608,'%x,0,0,%x,%x'%(S1,S3,S3+4),{**w,**k})
            add(0x4c945e,'-',{**w,**k,0x9ea1600:i(S1),0x9ea1608:'1'}); add(0x4c956f,'-',{**w,**k,**fos(),0x9ea1600:i(S1),0x9ea1608:'1',**(fake(malloc=BUF) if R.random()<.5 else {})})
    add(0x4c945e,'-',{**mem(S1=b'x y\0'),0x9ea1600:i(S1),0x9ea1608:'0',**fake(mbctable=0)}); add(0x4c956f,'-',{**mem(S1=b'x y\0'),**fos(),0x9ea1600:i(S1),0x9ea1608:'0',**fake(mbctable=0)})
    add(0x4c956f,'-',{**mem(S1=b'x y\0'),**fos(),0x9ea1600:i(S1),0x9ea1608:'1',**fake(malloc=BUF)})
    ENV=[b'=C:=C:\\g\0A=1\0PATH=c:\\x;d:\\y\0TZ=PST8PDT\0\0',b'\0\0',b'=D:=x\0\0',b'A=1\0\0',b'AB=2\0A=3\0\0']
    for e in ENV:
        for init in (0,1): add(0x4c94b6,'-',{**mem(S1=e+b'\0'),0x9e9ff18:i(S1),0x9ea1608:i(init),**fake(mbctable=0,free=0)})
        w=e.decode('latin1').encode('utf-16le')
        for had in (0,1,2,3):
            for f in (dict(F39=S2,F40=S1),dict(F39=0,F40=S1),dict(F39=0,F40=0),dict(F39=S2,F40=S1,F37=1),dict(F39=S2,F40=S1,F37=2)): add(0x4c97bc,'-',{**mem(S1=e+b'\0',S2=w+b'\0\0'),**fos(**f),0x9ea0084:i(had),**(fake(free=0) if R.random()<.5 else {})})
        add(0x4c97bc,'-',{**mem(S1=e+b'\0',S2=w+b'\0\0'),**fos(F39=S2),0x9ea0084:'0',**fake(malloc=0,free=0)}); add(0x4c97bc,'-',{**mem(S1=e+b'\0'),**fos(F40=S1),0x9ea0084:'0',**fake(malloc=0)})
    for n in (b'Z',b'A',b'TZ',b'PATH',b'B',b'',b'a',b'AB',b'TZX',b'T'):
        es=[b'Z=',b'A=1',b'AB=2',b'PATHX=3',b'path=4',b'TZ=PST8',b'B']; d=mem(S1=n+b'\0'); [put(d,S2+0x20*k,x+b'\0') for k,x in enumerate(es)]; put(d,S3,W(*[S2+0x20*k for k in range(len(es))],0))
        add(0x4cfafd,i(S1),{**d,0x9e9fed8:i(S3),0x9ea1604:'1'}); add(0x4cfafd,i(S1),{**d,0x9e9fed8:i(S3),0x9ea1604:'0'}); add(0x4cfafd,i(S1),{**d,0x9e9fed8:'0',0x9ea1604:'1',0x9e9fee0:'1',**fake(wtomb=R.choice([0,1]))}); add(0x4cfafd,i(S1),{**d,0x9e9fed8:'0',0x9ea1604:'1',0x9e9fee0:'0'})
    add(0x4cfafd,'0',{**mem(S3=W(0)),0x9e9fed8:i(S3),0x9ea1604:'1'})
    def given(hs): return mem(S1=(A4(len(hs))+bytes(f for h,f in hs)+b''.join(A4(h) for h,f in hs)))
    HS=[(0x20,1),(0xffffffff,1),(0x22,0x41),(0x23,0),(0x24,9),(0x25,1),(0x26,0x81)]
    for g in (None,HS,HS[:2],[(0x21,1)],[(0xffffffff,1)]*3+HS*5,HS*10):
        for kinds in (0x11111111,0x32132032,0x03030303,0,0x02220222):
            for std in ((0x10,0x11,0x12),(0xffffffff,0x13,0),(1,2,3)):
                x={**fos(F31=len(g)*5+4 if g else 0,F32=S1 if g else 0,F33=std[0],F34=std[1],F35=std[2],F36=kinds),**(given(g) if g else {}),**{0x9ea14e0+4*k:'0' for k in range(4)}}; add(0x4c7aa7,'-',x)
    add(0x4c7aa7,'-',{**fos(F31=4,F32=S1),**given([]),0x9ea14e4:'0'}); big={**mem(S1=A4(0x900)),**fos(F31=4,F32=S1)}; put(big,S1+4,b'\x09'*0x10); add(0x4c7aa7,'-',{**big,**{0x9ea14e0+4*k:'0' for k in range(64)},**fake(malloc=BUF)})
    ONCE={RET+60:i(BUF)}; put(ONCE,0x4c22ad,b'\xa1'+A4(RET+60)+b'\x83\x25'+A4(RET+60)+b'\0\xc3')   # a block once, then none
    for hs in (HS*10,HS*4+[(0x31,9)]*9): add(0x4c7aa7,'-',{**fos(F31=99,F32=S1),**given(hs),**ONCE,0x9ea14e4:'0'})
    for k in range(3): add(0x4c7aa7,'-',{**fos(F31=99,F32=S1),**given(HS*10),**fake(malloc=BUF),0x9ea14e4:'0',0x9ea14e8:'0',S5:i(k)})
    for n in (0,5,19,20,21,512,1):
        for hh in ((0x10,0x11,0x12),(0xffffffff,0,1),(1,0xffffffff,0)):
            t={**mem(S1=b''.join(W(h,0) for h in hh)),0x9ea14e0:i(S1),0x9ea12a0:i(n),**{0x5381d8+0x20*k:i(k) for k in range(3)}}; add(0x4cd66f,'-',t); R.random()<.4 and add(0x4cd66f,'-',{**t,**fake(calloc=BUF)})
    for fn in (0x401000,0,0x4c2000):
        for va in (0x4c2671,0x4c26de): add(va,i(fn)); add(va,i(fn),{**fake(realloc=0)}); add(va,i(fn),fake(realloc=BUF))
    def lst(used,size): # __msize faked
        d=mem(S1=W(*range(1,40))); d.update({0x9ea1610:i(S1),0x9ea160c:i(S1+used)}); put(d,0x4c7eec,b'\xb8'+A4(size)+b'\xc3\x90\x90'); return d
    for used,size in ((0,0x80),(0x7c,0x80),(0x80,0x80),(0x7d,0x80),(0x84,0x80),(0x90,0x90)):
        for r in (0,BUF,S1):
            for va in (0x4c2671,0x4c26de): add(va,'401230',{**lst(used,size),**fake(realloc=r)})
    add(0x4c26f0,'-'); add(0x4c26f0,'-',fake(malloc=BUF))
    for s in (0,1,5): add(0x4ce57c,'-',{0x9ea0210:i(s),**fake(tzset=0)})
    def tz(bias=0,sm=10,sb=0,dm=3,db=-60,sn='W. Europe Standard Time',dn='W. Europe Summer Time',sd=(0,10,0,5,3,0,0,0),dd=(0,3,0,5,2,0,0,0)):
        sd=(sd[0],sm)+sd[2:]; dd=(dd[0],dm)+dd[2:]; return struct.pack('<i',bias)+sn.encode('utf-16le').ljust(64,b'\0')+struct.pack('<8Hi',*sd,sb)+dn.encode('utf-16le').ljust(64,b'\0')+struct.pack('<8Hi',*dd,db)
    ENV0=lambda t: (lambda d: (put(d,S3,W(S2,0)),put(d,S2,b'TZ='+t+b'\0'),d)[2])({0x9e9fed8:i(S3),0x9ea1604:'1'}) if t is not None else {0x9ea1604:'0'}
    TZA={}; NB=lambda d:{**d,0x5384dc:i(S4),0x5384e0:i(S4+0x80),**mem(S4=b'\x55'*0x100)}
    for z in (tz(),tz(bias=-60),tz(bias=300,sb=15),tz(sm=0,sb=15,bias=60),tz(dm=0),tz(db=0),tz(db=60),tz(sn='X'*31),tz(bias=480,sb=-30,db=-90),tz(sd=(0,0,3,5,3,0,0,0),sm=0,sb=20)):
        for f in (dict(),dict(F38=1),dict(F37=2),dict(F42=0xffffffff),dict(F42=0)): d=NB({**fos(**f),**mem(FDATA=z),**ENV0(None)}); add(0x4ce591,'-',d)
    for t in (b'PST8PDT',b'CET-1CES',b'GMT0',b'EST5:30',b'ABC-5:30:15XYZ',b'XYZ+3DST',b'',b'UTC',b'AB',b'IST-05:30',b'A+B12:5:7Q',b'QQQ1:2:3',b'PST8:PDT',b'ZZZ12+3DDD'):
        for old in (0,S5):
            for o in (b'PST8PDT',b'GMT0'): add(0x4ce591,'-',NB({**fos(),**mem(FDATA=tz(),S5=o+b'\0'),**ENV0(t),0x9ea020c:i(old),**fake(free=0)}))
        add(0x4ce591,'-',NB({**fos(),**ENV0(t),0x9ea020c:'0',**fake(free=0,malloc=0)}))
    for y in (70,99,100,104,111,126,127,138):
        for mo in (1,3,4,10,12):
            for wk,wd in ((1,0),(2,3),(5,0),(5,6),(4,1)):
                R.random()<.5 and add(0x4ce99b,','.join(i(q) for q in (R.randrange(2),1,y,mo,wk,wd,0,R.choice([0,2,23]),R.choice([0,30]),0,0)),{0x538458:R.choice(['0',i(-3600)])})
        for st in (0,1): add(0x4ce99b,','.join(i(q) for q in (st,0,y,R.randrange(1,13),0,0,R.randrange(1,29),3,4,5,6)),{0x538458:i(-3600)})
    for h,m,s,ms,b in ((0,30,0,0,-3600),(23,30,0,0,3600),(1,0,0,0,-3600),(0,59,59,999,-3600),(23,0,0,0,3600),(22,59,59,999,3600),(0,0,0,1,0),(0,0,0,0,0),(1,0,0,1,-3600)):
        for st in (0,1): add(0x4ce99b,','.join(i(q) for q in (st,0,111,5,0,0,7,h,m,s,ms)),{0x538458:i(b)})
    def tmv(sec,mi,hr,y,yd): return mem(S1=W(sec,mi,hr,0,0,y,0,yd,0))
    ZN=lambda z: (lambda d:(put(d,0x9ea0160,z),d)[1])({})
    for api in (0,1):
        for z in (tz(),tz(sm=3,dm=10),tz(sd=(2011,10,0,30,3,0,0,0),dd=(2011,3,0,27,2,0,0,0)),tz(dd=(2011,3,0,27,2,0,0,0))):
            for y in (111,126):
                for yd in (10,85,86,87,88,200,298,299,300,301,302,350): add(0x4ce7ef,i(S1),{**ZN(z),**tmv(R.randrange(60),R.randrange(60),R.choice([0,1,2,3,4]),y,yd),0x9ea0158:i(api),0x538454:'1',0x538458:i(-3600),0x5384e8:i(R.choice([y,0])),0x5384f8:i(R.choice([y,0]))})
    for fr,to in ((100,200),(200,100),(150,150)):
        for yd in (99,100,101,150,199,200,201):
            for hr,sec in ((1,59),(2,0),(2,1),(1,0)): add(0x4ce7ef,i(S1),{**tmv(sec,0 if sec<59 else 59,hr,111,yd),0x9ea0158:'1',0x538454:'1',0x5384e8:i(111),0x5384f8:i(111),0x5384ec:i(fr),0x5384fc:i(to),0x5384f0:i(7200000),0x538500:i(7200000)})
    add(0x4ce7ef,i(S1),{**tmv(0,0,0,111,100),0x538454:'0'})
    return P
