"""Extract only the supported player-supplied SWOS LIVE package, with hash checks."""
import argparse,hashlib,json
from pathlib import Path,PurePosixPath
ROM_SHA256='51bf38f8fd0f2bcc9a048f7facf761ba91906beb97aefda55c26aed3c4e2887d'
def extract(package):
 b=Path(package).read_bytes()
 if hashlib.sha256(b).hexdigest()!=ROM_SHA256:raise ValueError('Select the unmodified SWOS World LIVE package (58410869).')
 if b[:4]!=b'LIVE' or not b[0x37b]&1:raise ValueError('Unsupported STFS layout')
 u=lambda at,size:int.from_bytes(b[at:at+size],'big')
 base=((u(0x340,4)+4095)//4096)*4096+4096;allocated=u(0x395,4)
 if allocated>=28900:raise ValueError('Unsupported STFS block count')
 def block(n):
  if n<0 or n>=allocated:raise ValueError('Invalid STFS block')
  physical=n+n//170+(1 if n>=170 else 0);at=base+physical*4096;h=base+(physical-n%170-1)*4096+(n%170)*24;data=b[at:at+4096]
  if len(data)!=4096 or hashlib.sha1(data).digest()!=b[h:h+20]:raise ValueError('STFS block verification failed')
  return data,u(h+21,3)
 n=int.from_bytes(b[0x37e:0x381],'little');table=[];seen=set()
 for _ in range(int.from_bytes(b[0x37c:0x37e],'little')):
  if n in seen:raise ValueError('File-table cycle')
  seen.add(n);chunk,n=block(n);table.append(chunk)
 t=b''.join(table);entries={}
 for at in range(0,len(t),64):
  length=t[at+40]&63
  if not length:continue
  name=t[at:at+length].decode('utf-8')
  if name in ('.','..') or any(c in name for c in '\\/:\0'):raise ValueError('Unsafe STFS name')
  entries[at//64]=(name,bool(t[at+40]&128),bool(t[at+40]&64),int.from_bytes(t[at+47:at+50],'little'),int.from_bytes(t[at+50:at+52],'big'),int.from_bytes(t[at+52:at+56],'big'))
 def relative(i,chain=()):
  if i in chain:raise ValueError('Directory cycle')
  name,directory,contiguous,start,parent,size=entries[i]
  if parent==65535:return name
  if parent not in entries or not entries[parent][1]:raise ValueError('Invalid parent')
  return relative(parent,chain+(i,))+'/'+name
 result={}
 for i,(name,directory,contiguous,start,parent,size) in entries.items():
  if directory:continue
  output=bytearray();n=start;seen=set()
  while len(output)<size:
   if n in seen:raise ValueError('File block cycle')
   seen.add(n);chunk,next_n=block(n);output.extend(chunk[:min(4096,size-len(output))]);n=n+1 if contiguous else next_n
  rel=relative(i)
  if rel in result:raise ValueError('Duplicate file')
  result[rel]=bytes(output)
 return result
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--game',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();files=extract(a.game);root=a.output.resolve()
 # An existing output is usable only if every original file still agrees.
 for name,data in files.items():
  dest=root.joinpath(*PurePosixPath(name).parts)
  if dest.exists() and dest.read_bytes()!=data:raise ValueError('Output contains a different file: '+name)
 for name,data in files.items():
  dest=root.joinpath(*PurePosixPath(name).parts);dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
 print('Verified and extracted '+str(len(files))+' files from your local copy. Do not publish this output.')
if __name__=='__main__':main()
