import sys,os,struct
src,dst=sys.argv[1],sys.argv[2]; os.makedirs(dst,exist_ok=True)
for f in sorted(os.listdir(src)):
    if not f.startswith('big'): continue
    b=open(os.path.join(src,f),'rb').read()
    n=struct.unpack('>I',b[:4])[0]//4
    offs=list(struct.unpack('>%dI'%n,b[:4*n]))+[len(b)]
    sizes=[offs[i+1]-offs[i] for i in range(n)]
    for i in range(n): open(os.path.join(dst,f'{f}_{i:02d}'),'wb').write(b[offs[i]:offs[i+1]])
    print(f,n,sizes)
