"""Assemble native and browser outputs from the same CoreKit checkout."""
import json,sys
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
else:
    raise ValueError("For native packages use .shinki/local-native.py with the full pinned CoreKit checkout")
