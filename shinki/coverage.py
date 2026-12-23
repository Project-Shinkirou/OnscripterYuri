from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
src=root/'src/onsyuri'
with (root/'shinki/coverage.tsv').open('w',encoding='utf8') as out:
    print('location','command or branch','implementation','runtime',sep='\t',file=out)
    for file in sorted(src.glob('*.cpp')):
        for n,line in enumerate(file.read_text(errors='replace').splitlines(),1):
            cmd=re.search(r'\{\s*"([^"]+)"\s*,\s*&\w+::(\w+)',line)
            if cmd:
                print(f'{file.name}:{n}',*cmd.groups(),'untested',sep='\t',file=out)
            elif re.match(r'\s*(?:else\b|if\s*\(|case\s|default:|#if)',line):
                print(f'{file.name}:{n}',line.strip().replace('\t',' '),'source only','untested',sep='\t',file=out)
