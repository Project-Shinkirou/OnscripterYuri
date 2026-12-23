"""Materialize the reviewed SDK subset without changing the shared checkout."""
from pathlib import Path
import io, subprocess, sys, zipfile
PIN='15f329c33caa331a643a5fb3f138f2b5833faded'
paths=['Source/SDK/shinki-emu-libretro','Source/SDK/shinki-emu-browser','Source/FamilyApi/shinki-emu-abi/include']
if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    checkout=Path(sys.argv[1])
    raw=subprocess.check_output(['git','-C',str(checkout),'archive','--format=zip',PIN,*paths])
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        assert z.comment.decode()==PIN
        target=root/'out/sdk-movie'
        for info in z.infolist():
            if info.is_dir(): continue
            dst=target/info.filename
            if not dst.resolve().is_relative_to(target.resolve()): raise ValueError(dst)
            data=z.read(info)
            if dst.exists() and dst.read_bytes()!=data: raise ValueError('Different local SDK file '+str(dst))
            if not dst.exists():
                dst.parent.mkdir(exist_ok=True,parents=True)
                dst.write_bytes(data)
    print(PIN)
