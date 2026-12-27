"""Experimental authenticated X11 relay. Little-endian TrueColor fast path."""
import array,collections,contextlib,mmap,os,socket,struct,tempfile,threading,time
from struct import unpack_from as u,pack
LIMIT=8*1024*1024
pool=threading.BoundedSemaphore(4)
def read(s,n):
    out=bytearray(n)
    fill(s,memoryview(out))
    return out
def fill(s,b):
    while b:
        n=s.recv_into(b)
        if not n:raise EOFError
        b=b[n:]
def copy(s,d,n):
    while n:
        b=s.recv(min(131072,n))
        if not b:raise EOFError
        d.sendall(b)
        n-=len(b)
def run(c,s,stack):
    h=read(s,8)
    if h[0]!=1:
        c.sendall(h+read(s,u('<H',h,6)[0]*4))
        return
    h+=read(s,u('<H',h,6)[0]*4)
    base,mask=u('<II',h,12)
    start=40+((u('<H',h,24)[0]+3)&~3)
    fmt=any(h[j:j+3]==bytes([24,32,32]) for j in range(start,start+h[29]*8,8))
    # No private requests after setup. One guest request maps to one wire request.
    shift=0
    ready=False
    if fmt and mask>=65535 and mask&(mask+1)==0 and pool.acquire(False):
        stack.callback(pool.release)
        bit=(mask+1)//2
        seg=base|bit|1
        s.sendall(pack('<BBHHH8s',98,0,4,7,0,b'MIT-SHM'))
        r=read(s,32)
        shift=1
        if r[0]==1 and r[8]:
            op,ev=r[9:11]
            f=stack.enter_context(tempfile.TemporaryFile())
            f.truncate(2*LIMIT)
            mem=stack.enter_context(mmap.mmap(f.fileno(),2*LIMIT))
            req=pack('<BBHIB3x',op,6,3,seg,1)
            k=s.sendmsg([req],[(socket.SOL_SOCKET,socket.SCM_RIGHTS,array.array('i',[f.fileno()]))])
            s.sendall(req[k:]+pack('<BBH',43,0,1))
            shift=3
            r=read(s,32)
            if r[0]==0 and u('<H',r,2)[0]==2:
                print('attach error',r[1],flush=True)
                r=read(s,32)
            else:
                ready=True
                struct.pack_into('<I',h,16,bit-1)
            if r[0]!=1 or u('<H',r,2)[0]!=3:raise ValueError('setup sync')
    print('proxy fd',ready,'shift',shift,'mask',hex(mask),flush=True)
    c.sendall(h)
    cv=threading.Condition()
    slots=[0,LIMIT]
    pending={}
    stats=collections.Counter()
    ages=[]
    closed=False
    def replies():
        nonlocal closed
        try:
            while True:
                b=read(s,32)
                kind=b[0]&127
                seq=u('<H',b,2)[0]
                if ready and b[0]==ev and u('<I',b,12)[0]==seg:
                    with cv:
                        off,t=pending.pop(seq)
                        if u('<I',b,16)[0]!=off:raise ValueError('completion offset')
                        slots.append(off)
                        ages.append(round((time.monotonic()-t)*1e3,3))
                        if len(ages)==256:
                            print('ack-ms',sorted(ages)[128],sorted(ages)[243],flush=True)
                            ages.clear()
                        cv.notify_all()
                    continue
                if kind==0:
                    stats['errors']+=1
                    if stats["errors"]<=10:print("XError code major minor",b[1],b[10],u("<H",b,8)[0],flush=True)
                    if ready and b[10]==op and u('<H',b,8)[0]==3:
                        with cv:
                            if seq in pending:
                                slots.append(pending.pop(seq)[0])
                                cv.notify_all()
                                b[10]=72
                                struct.pack_into('<H',b,8,0)
                if kind!=11:struct.pack_into('<H',b,2,(seq-shift)&65535)
                c.sendall(b)
                if kind in (1,35):copy(s,c,u('<I',b,4)[0]*4)
        except (OSError,EOFError):pass
        finally:
            with cv:
                closed=True
                cv.notify_all()
            with contextlib.suppress(OSError):c.shutdown(socket.SHUT_RDWR)
    th=threading.Thread(target=replies,daemon=True)
    th.start()
    seq=shift
    try:
        while True:
            b=read(c,4)
            seq=(seq+1)&65535
            size=u('<H',b,2)[0]*4
            if not size:
                b+=read(c,4)
                size=u('<I',b,4)[0]*4
            if size<len(b) or size>64*1024*1024:raise ValueError('request length')
            left=size-len(b)
            if b[0]==72:
                stats['put']+=1
                stats['bytes']+=size
                if stats['put']<=4:print('put bytes',size,flush=True)
            if ready and b[:2]==b'\x48\x02' and 20<left<=LIMIT+20:
                a=read(c,20)
                left-=20
                drawable,gc,w,hgt,x,y,pad,depth=u('<IIHHhhBB',a)
                if w*hgt*4==left and depth==24 and not pad and drawable and gc:
                    with cv:
                        if not cv.wait_for(lambda:closed or (slots and seq not in pending),10) or closed:raise EOFError
                        off=slots.pop()
                    with memoryview(mem)[off:off+left] as buf:fill(c,buf)
                    req=pack('<BBHIIHHHHHHhhBBBBII',op,3,10,drawable,gc,w,hgt,0,0,w,hgt,x,y,depth,2,1,0,seg,off)
                    with cv:pending[seq]=(off,time.monotonic())
                    s.sendall(req)
                    stats['shm']+=1
                    continue
                b+=a
            if left<=4096:s.sendall(b+read(c,left))
            else:
                s.sendall(b)
                copy(c,s,left)
    finally:
        for sock in (s,c):
            with contextlib.suppress(OSError):sock.shutdown(socket.SHUT_RDWR)
        th.join()
        print('proxy',dict(stats),'outstanding',len(pending),flush=True)
