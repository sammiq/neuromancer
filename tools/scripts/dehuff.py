import sys,os,struct
def dehuff(b):
    n=struct.unpack('<I',b[:4])[0]; bits=b[4:]; pos=0
    def bit():
        nonlocal pos
        v=(bits[pos>>3]>>(7-(pos&7)))&1; pos+=1; return v
    def tree():
        if bit():
            s=0
            for _ in range(8): s=(s<<1)|bit()
            return s
        return (tree(),tree())
    t=tree(); out=bytearray()
    while len(out)<n:
        node=t
        while isinstance(node,tuple): node=node[bit()]
        out.append(node)
    return bytes(out)
if __name__=='__main__':
    src,dst=sys.argv[1],sys.argv[2]; os.makedirs(dst,exist_ok=True)
    for f in sorted(os.listdir(src)):
        if f.split('.')[1] in ('BIH','ANH','TXH'):
            b=open(os.path.join(src,f),'rb').read()
            try: open(os.path.join(dst,f),'wb').write(dehuff(b))
            except Exception as e: print('FAIL',f,e)
