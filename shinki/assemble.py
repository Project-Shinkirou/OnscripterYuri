"""Assemble native and browser outputs from the same CoreKit checkout."""
import json,sys,subprocess,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sdk=Path(sys.argv[1]).resolve()/'Source/SDK'
bridge=sdk/'shinki-emu-libretro'
out=root/'out'
name='shinki_emu_onscripter_yuri'
if sys.argv[2]=='web':
    web=Path(sys.argv[4]).resolve() if len(sys.argv)>4 else root/'web-build'
    out.mkdir(exist_ok=True)
    js=(web/(name+'.mjs')).read_text(encoding='utf8')
    bindings=(sdk/'shinki-emu-browser/bindings.js').read_text(encoding='utf8')
    # Manager imports bindings from a transient blob URL. A sibling mjs URL
    # cannot be resolved from it. Keep a private worker URL for this module.
    sibling = 'new URL("'+name+'.mjs", import.meta.url)'
    if js.count(sibling) != 1:
        raise RuntimeError("Review Emscripten pthread worker bootstrap")
    worker = 'const yuriWorkerURL=URL.createObjectURL(new Blob(['+json.dumps(js)+'],{type:"text/javascript"}));\n'
    js = js.replace(sibling,'yuriWorkerURL')
    # Pthreads imports its shared memory. Expose the same object to checkedQuery.
    anchor = 'const inst = new WebAssembly.Instance(mod, imports)'
    if bindings.count(anchor)!=1 or bindings.count('exports.memory ?? runtime.wasmMemory')!=1:
        raise RuntimeError("Review CoreKit shared-memory bootstrap")
    bindings=bindings.replace('let exports','let exports, importedMemory').replace(
        anchor, 'importedMemory=Object.values(imports).flatMap(x=>Object.values(x)).find(x=>x instanceof WebAssembly.Memory)\n        '+anchor
    ).replace('exports.memory ?? runtime.wasmMemory','exports.memory ?? importedMemory ?? runtime.wasmMemory')
    glue=worker+js.replace('export default createCore;','')+'\n'+bindings+'\n'+(bridge/'bindings.js').read_text()
    (out/'core.js').write_text(glue,encoding='utf8')
    (out/'core_bg.wasm').write_bytes((web/(name+'.wasm')).read_bytes())
    import runpy
    manager=Path(sys.argv[3])
    writer=manager/'Platforms/Web/web.py'
    runpy.run_path(str(writer))['package_core'](root, root/'shinki/web.json',out,out,'')
elif sys.argv[2] in ('native','linux'):
    linux=sys.argv[2]=='linux'
    dll=out/'linux'/(name+'.so') if linux else out/(name+'.dll')
    if linux and sys.platform=='win32':
        subprocess.run(['wsl.exe','-d','Arch','--','python3','shinki/check.py',
                        dll.relative_to(root).as_posix()],cwd=root,check=True)
    else:
        subprocess.run([sys.executable,str(root/'shinki/check.py'),str(dll)],check=True)
    if linux:
        elf=dll.read_bytes()[:20]
        assert elf[:6]==b'\x7fELF\x02\x01' and elf[18:20]==b'\x3e\x00'
        out=dll.parent
    sys.path.insert(0,str(bridge))
    from package import package
    deps=root/'src/onsyuri_libretro/deps'
    notices={p:(root/p).read_bytes() for p in ['LICENSE','shinki/MODIFICATIONS.md']}
    for license_name in ['LICENSE-GPL-3.0','LICENSE-APACHE','LICENSE-MIT','SOURCES.md']:
        notices['licenses/'+license_name]=(root/'shinki/licenses'/license_name).read_bytes()
    for p in ['SDL/LICENSE.txt','SDL_ttf/LICENSE.txt','SDL_image/LICENSE.txt','SDL_mixer/LICENSE.txt',
              'SDL_ttf/external/freetype/docs/FTL.TXT','bzip2/COPYING','lua/lua.h']:
        notices['licenses/'+p]=(deps/p).read_bytes()
    archive=out/'onscripter-yuri.zip'
    package(root,dll,archive,plugin='onscripter-yuri',family='onscripter',name='ONScripter Yuri',
            version='0.7.6-shinki-2',files=notices)
    if linux:
        # CoreKit's local writer currently defaults to the Windows target.
        with zipfile.ZipFile(archive) as z:
            entries={n:z.read(n) for n in z.namelist()}
        manifest=json.loads(entries['core.json'])
        manifest['runtime']['target']='x86_64-unknown-linux-gnu'
        entries['core.json']=json.dumps(manifest)
        with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
            for path,data in entries.items():
                z.writestr(path,data)
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        (out/'core.json').write_bytes(z.read('core.json'))
else:
    raise ValueError('expected native, linux or web')
