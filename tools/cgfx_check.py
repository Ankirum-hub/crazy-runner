# Usage: python tools/cgfx_check.py file.cgfx ... Checks that every entry of every DICT of a CGFX is found by name, the way the console searches.
import sys,struct
for f in sys.argv[1:]:
    d=open(f,'rb').read();u=lambda a:struct.unpack('<I',d[a:a+4])[0];s=lambda a:struct.unpack('<i',d[a:a+4])[0]
    st=lambda a:d[a:d.index(b'\0',a)]
    end=d.find(b'IMAG');k=-1;tot=bad=0
    while 0<=(k:=d.find(b'DICT',k+1))<end:
        n=u(k+8);nodes=[]
        for i in range(n+1):
            a=k+12+16*i;bit,l,r=struct.unpack('<IHH',d[a:a+8]);nodes.append((bit,l,r,st(a+8+s(a+8)) if s(a+8) else None))
        for i in range(1,n+1):
            nm=nodes[i][3];tot+=1
            def b(q): return 0 if q>>3>=len(nm) else nm[q>>3]>>(q&7)&1
            p,c,seen=0,nodes[0][1],0
            while nodes[p][0]==0xffffffff or nodes[c][0]<nodes[p][0]:
                p,c=c,nodes[c][1+b(nodes[c][0])];seen+=1
                if seen>50:break
            if c!=i: bad+=1;print(f,hex(k),nm,'found',c,nodes[c][3] if c<=n else '?')
    print(f,'entries',tot,'bad',bad)
    if bad: sys.exit(1)
