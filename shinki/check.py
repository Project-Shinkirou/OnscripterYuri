"""Validate an actual native DLL without opening a game or audio device."""
from ctypes import CDLL, Structure, POINTER, c_uint32, c_uint64, byref, c_int, c_void_p, sizeof
from pathlib import Path
import sys
class Api(Structure):
    _fields_ = [('size',c_uint32), ('version',c_uint32), ('layout',c_uint64), ('callbacks', c_void_p*7)]
dll = CDLL(str(Path(sys.argv[1]).resolve()))
query = dll.shinki_emu_query
query.argtypes = [c_uint32, POINTER(POINTER(Api))]
query.restype = c_int
api = POINTER(Api)()
assert query(4,byref(api)) == 0 and api
header = api.contents
print(header.size, header.version, hex(header.layout))
assert header.size >= sizeof(Api) and header.version == 4
assert header.layout == 0x53484b4900040002

assert all(header.callbacks)
from ctypes import CFUNCTYPE,c_char_p,c_size_t
class Bytes(Structure):
    _fields_=[('ptr',c_char_p),('len',c_size_t)]
extension=CFUNCTYPE(c_int,Bytes,c_uint32,POINTER(c_void_p))(header.callbacks[6])
for key in (b'shinki.emu.probe',b'shinki.emu.cpu_frame',b'shinki.emu.session_control'):
    table=c_void_p()
    assert extension(Bytes(key,len(key)),1,byref(table)) == 0 and table.value
    print(key.decode(), 'v1')
