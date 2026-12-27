"""Simulated XQuartz. No desktop or real credentials needed."""
import array,contextlib,mmap,socket,struct,threading,unittest
import proxy
P=struct.pack
class Proxy(unittest.TestCase):
 def setUp(self):
    self.app,c=socket.socketpair()
    s,self.server=socket.socketpair()
    self.app.settimeout(4)
    self.server.settimeout(4)
    self.errors=[]
    def runner():
        try:
            with c,s,contextlib.ExitStack() as stack:proxy.run(c,s,stack)
        except (EOFError,ConnectionError):pass
        except Exception as e:self.errors.append(e)
    self.worker=threading.Thread(target=runner,daemon=True)
    self.worker.start()
    setup=bytearray(48)
    struct.pack_into('<BxHHH',setup,0,1,11,0,10)
    struct.pack_into('<II',setup,12,0x400000,0x1fffff)
    setup[29]=1
    setup[40:43]=bytes([24,32,32])
    self.server.sendall(setup)
    self.assertEqual(proxy.read(self.server,16)[8:15],b'MIT-SHM')
    self.server.sendall(P('<BxHI4B20x',1,1,0,1,133,72,132))
    a,anc,_,_=self.server.recvmsg(12,128)
    self.assertEqual(len(a),12)
    self.seg=struct.unpack_from('<I',a,4)[0]
    fd=struct.unpack('i',anc[0][2])[0]
    import os
    self.mem=mmap.mmap(fd,2*proxy.LIMIT,access=mmap.ACCESS_READ)
    os.close(fd)
    self.assertEqual(proxy.read(self.server,4),P('<BBH',43,0,1))
    self.server.sendall(P('<BxH28x',1,3))
    reply=proxy.read(self.app,48)
    self.assertEqual(struct.unpack_from('<I',reply,16)[0],0xfffff)
 def tearDown(self):
    self.app.close()
    self.server.close()
    self.worker.join(3)
    self.mem.close()
    self.assertFalse(self.worker.is_alive())
    self.assertFalse(self.errors)
 def test_transfer(self):
    a=P('<IIHHhhBBxx',19,21,2,2,-3,13,0,24)+bytes(range(16))
    for j in range(3):
        self.app.sendall((P('<BBH',72,2,10) if j==0 else P('<BBHI',72,2,0,11))+a)
        b=proxy.read(self.server,40)
        off=struct.unpack_from('<I',b,36)[0]
        self.assertEqual(b[:36],P('<BBHIIHHHHHHhhBBBBI',133,3,10,19,21,2,2,0,0,2,2,-3,13,24,2,1,0,self.seg))
        self.assertEqual(self.mem[off:off+16],a[20:])
        self.server.sendall(P('<BxHIHBxII12x',72,j+4,19,3,133,self.seg,off))
    self.server.sendall(P('<BxHI24x4s',1,6,1,b'done'))
    self.assertEqual(proxy.read(self.app,36),P('<BxHI24x4s',1,3,1,b'done'))
 def test_passthrough(self):
    payload=P('<BBHIIHHhhBBxxI',72,2,7,12,21,1,1,0,0,0,8,7)
    self.app.sendall(payload)
    self.assertEqual(proxy.read(self.server,len(payload)),payload)
    for k in [1,11,35,0,22]:
        b=P('<BBHI24x',k,0,1,0)
        self.server.sendall(b)
        self.assertEqual(proxy.read(self.app,32),b if k==11 else P('<BBHI24x',k,0,65534,0))
 def test_partial_disconnect(self):
    self.app.sendall(P('<BBHIIHHhhBBxx',72,2,7,12,21,1,1,0,0,0,24))
    self.app.shutdown(socket.SHUT_WR)
    self.worker.join(2)
    self.assertFalse(self.worker.is_alive())
 def test_bad_length(self):
    self.app.sendall(P('<BBHI',72,2,0,1))
    self.worker.join(2)
    self.assertIsInstance(self.errors.pop(),ValueError)
if __name__=='__main__':unittest.main()
