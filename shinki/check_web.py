"""Load an actual candidate ZIP through the unmodified Manager 0.7.0 Worker loader."""
from pathlib import Path
import hashlib,json,subprocess,zipfile,threading,sys
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from playwright.sync_api import sync_playwright

root=Path(__file__).resolve().parents[1]
manager=Path(sys.argv[1])
files={'/':b'<!doctype html><title>Core ABI check</title>',
       '/loader.js':subprocess.check_output(['git','show','0.7.0:Platforms/Web/core-loader.js'],cwd=manager)}
with zipfile.ZipFile(root/'out/v2/onscripter-yuri-web.zip') as z:
    manifest=json.loads(z.read('core.json'))
    assert manifest['schema']=='shinki.emu.core_package.v2'
    assert manifest['runtime']['target']=='wasm32-unknown-emscripten'
    assert manifest['plugin_id']=='onscripter-yuri' and manifest['library']=='shinki_emu_core.wasm'
    assert z.read('source-commit.txt')==subprocess.check_output(['git','rev-parse','HEAD'],cwd=root).strip()
    assert set(z.namelist())=={'core.json',*(f['path'] for f in manifest['files'])}
    for item in manifest['files']:
        data=z.read(item['path'])
        assert hashlib.sha256(data).hexdigest()==item['sha256']
        files['/'+item['path']]=data
assert json.loads(files['/web.json'])['requiresSharedMemory'] is True
dist=root/'web-build/ShinkiEMU-Manager-0.7.0-web.zip'
receipt=json.loads((root/'web-build/manager-web.json').read_bytes())
assert receipt['commit']=='7adbee3900d7bdc53e78d1cd34730be0cc73b5e2'
assert hashlib.sha256(dist.read_bytes()).hexdigest()==receipt['sha256']
with zipfile.ZipFile(dist) as z:
    for name in z.namelist():
        if name.startswith('pkg/') or name.endswith('.js'):
            files['/'+name]=z.read(name)
assert files['/loader.js']==files['/core-loader.js']
archive=(root/'out/v2/onscripter-yuri-web.zip').read_bytes()
files['/favicon.ico']=b''
files['/candidate.zip']=archive
entry={key:manifest[key] for key in ['plugin_id','version','abi','runtime']}
entry.update(platform='web-wasm32',license=json.loads(files['/web.json'])['license'],release_tag=manifest['version'],
             size=len(archive),sha256=hashlib.sha256(archive).hexdigest())
files['/entry.json']=json.dumps(entry).encode()
files['/media-probe.js']=(root/'web-build/media-probe.mjs').read_bytes()
files['/movie_check.js']=(root/'shinki/movie_check.js').read_bytes()
for name in ('media-probe.wasm','tone.mp4','silent.mp4','tone441.mp4'):
    files['/'+name]=(root/'web-build'/name).read_bytes()
files['/worker.js']=b"""
import {instantiate} from './core-loader.js'
import init from './pkg/shinki_emu_manager_web.js'
import {install} from './catalog.js'
try {
 await init()
 const entry=await (await fetch('/entry.json')).json()
 entry.url=new URL('/candidate.zip',location.href).href
 const core=await install({id:'candidate',url:location.origin+'/',official:false},entry)
 const {module,query,adapter}=await instantiate(core)
 const m=module.instance()
 if(typeof query!=='function'||typeof adapter.open!=='function'||!m.FS||
   !(m.HEAPU8.buffer instanceof SharedArrayBuffer))throw Error('Missing ABI, FS or SAB')
 const {exercise}=await import('./movie_check.js')
 const result=await exercise(adapter,m)
 postMessage('Manager query 4 layout 2, SAB and adapter loaded '+result)
} catch(e) {postMessage(String(e)+' '+e.stack)}
"""
class Handler(BaseHTTPRequestHandler):
    isolated=False
    def log_message(self,*args): pass
    def do_GET(self):
        if self.path not in files: print("404",self.path); return self.send_error(404)
        self.send_response(200)
        if self.isolated:
            self.send_header('Cross-Origin-Opener-Policy','same-origin')
            self.send_header('Cross-Origin-Embedder-Policy','require-corp')
        self.send_header('Content-Type','text/javascript' if self.path.endswith('.js') else 'text/html' if self.path=='/' else 'application/wasm' if self.path.endswith('.wasm') else 'application/octet-stream')
        self.end_headers()
        self.wfile.write(files[self.path])
with ThreadingHTTPServer(('127.0.0.1',0),Handler) as server,sync_playwright() as pw:
    threading.Thread(target=server.serve_forever,daemon=True).start()
    browser=pw.chromium.launch(channel='chrome',headless=True,args=['--mute-audio'])
    for isolated in [False,True]:
        Handler.isolated=isolated
        page=browser.new_page()
        page.on("console",lambda msg: print(msg.text[:250]))
        page.on("pageerror",lambda error:print(error))
        page.goto('http://127.0.0.1:'+str(server.server_port))
        assert page.evaluate('crossOriginIsolated')==isolated
        message=page.evaluate("""() => new Promise(resolve=>{
          const worker=new Worker('/worker.js',{type:'module'})
          worker.onmessage=e=>resolve(e.data)
          worker.onerror=e=>resolve(e.message)
          setTimeout(()=>resolve('timeout'),60000)
        })""")
        print(isolated,message)
        page.close()
        assert isinstance(message,str) and ('Manager query 4' if isolated else 'requires cross-origin isolation') in message
    browser.close()
    server.shutdown()
