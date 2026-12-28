"""Compare PE section fingerprints without disassembling or publishing game code."""
import argparse,hashlib,json,struct
from pathlib import Path
def sections(b):
 pe=struct.unpack_from('<I',b,60)[0];count=struct.unpack_from('<H',b,pe+6)[0];table=pe+24+struct.unpack_from('<H',b,pe+20)[0]
 out={}
 for at in range(table,table+40*count,40):
  name=b[at:at+8].rstrip(b'\0').decode();size,offset=struct.unpack_from('<II',b,at+16);out[name]=b[offset:offset+size]
 return out
def compare(a,b):
 x,y=sections(a),sections(b)
 rows={}
 for n in x:
  other=y.get(n,b'');rows[n]={'same':x[n]==other,'leftBytes':len(x[n]),'rightBytes':len(other),'differentBytes':sum(v!=w for v,w in zip(x[n],other))}
 def imports(data):
  pe=struct.unpack_from('<I',data,60)[0];table=pe+24+struct.unpack_from('<H',data,pe+20)[0];count=struct.unpack_from('<H',data,pe+6)[0]
  def offset(rva):
   for at in range(table,table+40*count,40):
    size,va,raw,ptr=struct.unpack_from('<IIII',data,at+8)
    if va<=rva<va+max(size,raw):return ptr+rva-va
   raise ValueError('Unmapped RVA')
  def string(at):return data[at:data.index(0,at)].decode('ascii')
  directory=struct.unpack_from('<I',data,pe+24+112+8)[0];out={};clean=bytearray(data)
  if not directory:return out,bytes(clean)
  descriptor=offset(directory)
  while any(data[descriptor:descriptor+20]):
   lookup,_,_,name,thunk=struct.unpack_from('<IIIII',data,descriptor);dll=string(offset(name));entry=offset(lookup or thunk)
   while True:
    value=struct.unpack_from('<Q',data,entry)[0]
    if not value:break
    if value&(1<<63):out[(dll,'ordinal:'+str(value&65535))]=None
    else:
     at=offset(value);out[(dll,string(at+2))]=struct.unpack_from('<H',data,at)[0];clean[at:at+2]=b'\0\0'
    entry+=8
   descriptor+=20
  return out,bytes(clean)
 ia,na=imports(a);ib,nb=imports(b);sa,sb=sections(na),sections(nb)
 return {'leftSha256':hashlib.sha256(a).hexdigest(),'rightSha256':hashlib.sha256(b).hexdigest(),'byteIdentical':a==b,'sections':rows,'importNamesMatch':set(ia)==set(ib),'allSectionsIdenticalAfterImportHintNormalization':sa==sb,'changedImportHints':[{'dll':dll,'name':name,'left':v,'right':ib.get((dll,name))} for (dll,name),v in ia.items() if v!=ib.get((dll,name))]}
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('left',type=Path);p.add_argument('right',type=Path);p.add_argument('--report',type=Path);a=p.parse_args();text=json.dumps(compare(a.left.read_bytes(),a.right.read_bytes()),indent=2);print(text)
 if a.report:a.report.write_text(text+'\n')
