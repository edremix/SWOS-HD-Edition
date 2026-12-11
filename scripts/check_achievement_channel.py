"""Windows-only integration test against a private fake launcher pipe, never a live account.
Run with a prepared SWOS native build and a new test directory. Imported game metadata
and simulated unlocks stay in that disposable directory, not the public repository.
"""
import argparse, ctypes, json, os, subprocess, threading, uuid
from ctypes import wintypes as W
from pathlib import Path

def check(program, work, require_quiet=True):
    assert os.name=='nt'
    assert not work.exists(), 'Choose a new test folder'
    data=work/'achievement-engine-test';data.mkdir(parents=True)
    name='swos-ach-test-'+uuid.uuid4().hex
    k=ctypes.WinDLL('kernel32',use_last_error=True)
    k.CreateNamedPipeW.argtypes=[W.LPCWSTR,W.DWORD,W.DWORD,W.DWORD,W.DWORD,W.DWORD,W.DWORD,W.LPVOID];k.CreateNamedPipeW.restype=W.HANDLE
    k.ConnectNamedPipe.argtypes=[W.HANDLE,W.LPVOID];k.ConnectNamedPipe.restype=W.BOOL
    k.ReadFile.argtypes=[W.HANDLE,W.LPVOID,W.DWORD,ctypes.POINTER(W.DWORD),W.LPVOID];k.ReadFile.restype=W.BOOL
    k.WriteFile.argtypes=[W.HANDLE,W.LPVOID,W.DWORD,ctypes.POINTER(W.DWORD),W.LPVOID];k.WriteFile.restype=W.BOOL
    k.CloseHandle.argtypes=[W.HANDLE]
    pipe=k.CreateNamedPipeW('\\\\.\\pipe\\'+name,3,0,1,65536,65536,0,None)
    assert pipe not in [None,ctypes.c_void_p(-1).value],ctypes.get_last_error()
    messages=[];errors=[]
    def server():
        try:
            ok=k.ConnectNamedPipe(pipe,None)
            assert ok or ctypes.get_last_error()==535
            pending=b''
            while True:
                buf=ctypes.create_string_buffer(65536);n=W.DWORD()
                if not k.ReadFile(pipe,buf,len(buf),ctypes.byref(n),None) or not n.value:break
                pending+=buf.raw[:n.value]
                while b'\n' in pending:
                    line,pending=pending.split(b'\n',1)
                    message=json.loads(line);messages.append(message)
                    if message['t'] in ['hello','native_list']:
                        payload=b'{"t":"quiet"}\n';w=W.DWORD()
                        assert k.WriteFile(pipe,payload,len(payload),ctypes.byref(w),None)
                        assert w.value==len(payload)
        except Exception as e:errors.append(str(e))
    t=threading.Thread(target=server,daemon=True);t.start()
    env=dict(os.environ,RL_SESSION=name,RL_ACH_TEST='1')
    env.pop('RECOMPLAUNCHER',None)
    args=[str(program),'--swos_mod=2026-27','--swos_hd=true','--swos_menu_test=true','--gpu_plugin=swos-hd','--swos_achievement_test=true','--user_data_root='+str(data),'--cache_root='+str(data/'cache'),'--log_file='+str(data/'swos.log')]
    try:
        p=subprocess.run(args,cwd=data,env=env,capture_output=True,timeout=60)
        (work/'stderr.txt').write_bytes(p.stderr)
        t.join(timeout=5)
        assert p.returncode==0,(p.returncode,p.stderr[-1000:])
        assert not errors,errors
        catalog=next(m['achievements'] for m in messages if m['t']=='native_list')
        assert len(catalog)==12 and len({a['id'] for a in catalog})==12
        assert sum(a['gamerscore'] for a in catalog)==200
        assert all(a['title'] and a['description'] for a in catalog)
        native=[m for m in messages if m['t']=='native']
        assert len(native)==2,native
        assert native[0].get('earlier') is True
        assert not native[1].get('earlier',False)
        assert any(m['t']=='save_loaded' for m in messages)
        assert any(m['t']=='casual' for m in messages)
        result=json.loads((data/'achievement-bridge.json').read_text())
        (work/'messages.json').write_text(json.dumps(messages,indent=2),encoding='utf-8')
        if require_quiet: assert result['quietToasts'] is True, 'Launcher quiet acknowledgement was not observed'
        result.update(nativeCatalogMessages=True,nativeIds=[a['id'] for a in catalog],earlierAndLiveMessages=True,noDuplicateUnlock=True,privateFakePipeOnly=True)
        (work/'result.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
        return result
    finally:k.CloseHandle(pipe)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--program',type=Path,required=True);p.add_argument('--work',type=Path,required=True)
    p.add_argument('--outbound-only',action='store_true',help='Report outbound checks without claiming the quiet acknowledgement passed')
    a=p.parse_args();print(json.dumps(check(a.program.resolve(),a.work.resolve(),not a.outbound_only),indent=2))
