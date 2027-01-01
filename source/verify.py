"""Check the Win64 app manifest as embedded in the final executable."""
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
def read(fmt,offset):
    return struct.unpack_from('<'+fmt,data,offset)
data=Path('Luma.exe').read_bytes()
pe,=read('I',60)
assert data[pe:pe+4]==b'PE\x00\x00'
machine,count=read('HH',pe+4)
assert machine==0x8664
optional,=read('H',pe+20)
hdr=pe+24
assert read('H',hdr)[0]==523 and read('H',hdr+68)[0]==2
def file_offset(rva):
    for i in range(count):
        size,start,on_disk,pos=read('IIII',hdr+optional+40*i+8)
        if start<=rva<start+min(size,on_disk):
            return pos+rva-start
    raise AssertionError('resource outside file')
root=file_offset(read('I',hdr+112+2*8)[0])
def resource(keys):
    pos=root
    for level,key in enumerate(keys):
        names,ids=read('HH',pos+12)
        items=dict(read('II',pos+16+i*8) for i in range(names+ids))
        value=items[key]
        assert bool(value&0x80000000)==(level<2)
        pos=root+(value&0x7fffffff)
    rva,size=read('II',pos)
    start=file_offset(rva)
    return data[start:start+size]
manifest=resource([24,1,0])
assert manifest==Path('Luma.manifest').read_bytes()
tree=ET.fromstring(manifest)
ids=[node.attrib['Id'] for node in tree.findall('.//{urn:schemas-microsoft-com:compatibility.v1}supportedOS')]
assert '{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}' in ids and '{4a2f28e3-53b9-4441-ba9c-d69d4a4a6e38}' in ids
assert tree.find('.//{urn:schemas-microsoft-com:asm.v3}requestedExecutionLevel').attrib=={'level':'asInvoker','uiAccess':'false'}
assert len(resource([3,1,0]))==4264 and len(resource([14,1,0]))==20
print('Verified PE32+ x64 GUI, RT_MANIFEST #1, compatibility, asInvoker, icons')
