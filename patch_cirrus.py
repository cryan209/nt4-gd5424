"""Experimental local NT4 CL-GD5424 packed-bank overlap patch.
Requires original user-owned miniport. This is for disposable guest tests.
"""
from pathlib import Path
import hashlib, struct, sys
if len(sys.argv) != 3: raise SystemExit(f"Usage: {sys.argv[0]} ORIGINAL OUTPUT")
src,out=map(Path,sys.argv[1:3]); p=bytearray(src.read_bytes())
if hashlib.sha256(p).hexdigest()!="302fae675590565371e46c21aa737edb3405c628fa2b0705c085c5fea1d28a8d": raise SystemExit("Unsupported driver version (SHA-256 mismatch). No output written.")
pe=struct.unpack_from('<I',p,0x3c)[0]
n=struct.unpack_from('<H',p,pe+6)[0]
opt=struct.unpack_from('<H',p,pe+20)[0]
imagebase=struct.unpack_from('<I',p,pe+24+28)[0]
def patch(va,old,new):
 old,new=bytes.fromhex(old),bytes.fromhex(new)
 if len(old)!=len(new): raise ValueError("Patch length mismatch")
 for i in range(n):
  off=pe+24+opt+40*i
  vs,rva,size,raw=struct.unpack_from('<IIII',p,off+8)
  if rva<=va-imagebase<rva+size:
   k=raw+va-imagebase-rva
   if p[k:k+len(old)]!=old: raise ValueError(f"Unexpected bytes at {va:#x}")
   p[k:k+len(old)]=new;return
 raise ValueError(hex(va))
# Only packed mode advertised: use original dual 32KiB aperture and switch
# its bank base in smaller 16KiB steps so 800-byte lines never span banks.
# Disable optional planar code for this experiment; do not corrupt scanlines
# by merely bypassing the display driver's bank boundary validation.
patch(0x129e6,'c7460801000000','e99a0000009090')
patch(0x12a8c,'c7461c00800000','c7461c00400000')
patch(0x102c0,'c1e003c1e203','c1e002c1e202')
patch(0x10331,'c1e003c1e203','c1e002c1e202')
patch(0x1037e,'d1e0d1e2','90909090')
checksum=pe+24+64;struct.pack_into('<I',p,checksum,0)
total=0
for i in range(0,len(p),2):
 total+=int.from_bytes(p[i:i+2],'little');total=(total&0xffff)+(total>>16)
total=(total&0xffff)+(total>>16);struct.pack_into('<I',p,checksum,total+len(p))
with out.open("xb") as f: f.write(p)  # Never overwrite an existing file.
print(f"Created {out}; SHA-256: {hashlib.sha256(p).hexdigest()}")
