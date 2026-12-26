"""Local NT4 SP1 driver experiment: permit 800-byte scanlines in VGA256.
Requires an exact user-provided DLL. Produces a private disposable test copy,
not a redistributable driver and not proof of banking correctness.
"""
from pathlib import Path
import hashlib, struct, sys
if len(sys.argv) != 3: raise SystemExit(f"Usage: {sys.argv[0]} ORIGINAL OUTPUT")
src, out = map(Path,sys.argv[1:3])
p=bytearray(src.read_bytes())
if hashlib.sha256(p).hexdigest()!="a7c3e080105bbedddb72d87953e2c6335f763283ff194514f9895e9743767931": raise SystemExit("Unsupported driver version (SHA-256 mismatch). No output written.")
if p[0xa7f6:0xa803]!=bytes.fromhex('8b420c0fafc13d000001007602'): raise SystemExit("Unexpected instruction bytes. No output written.")
# Preserve earlier positive power-of-two check. On otherwise rejected
# strides allow exactly 800 bytes, then jump to original success path.
# Other non-power-of-two strides are rejected in this isolated experiment.
p[0xa7f6:0xa803]=bytes.fromhex('81f9200300007407')+b'\x90'*5
# je at a7fc -> a805 (correct target for successful mode)
pe=struct.unpack_from('<I',p,0x3c)[0]
checksum=pe+24+64
struct.pack_into('<I',p,checksum,0)
total=0
for i in range(0,len(p),2):
 total+=int.from_bytes(p[i:i+2],'little')
 total=(total&0xffff)+(total>>16)
total=(total&0xffff)+(total>>16)
struct.pack_into('<I',p,checksum,total+len(p))
with out.open("xb") as f: f.write(p)  # Never overwrite an existing file.
print(f"Created {out}; SHA-256: {hashlib.sha256(p).hexdigest()}")
