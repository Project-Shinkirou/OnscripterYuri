import {createRequire} from 'node:module'
import {resolve,join} from 'node:path'
import {fileURLToPath} from 'node:url'
import {readFileSync,writeFileSync} from 'node:fs'
import {createHash} from 'node:crypto'
const home=fileURLToPath(new URL('.',import.meta.url))
const kit=resolve(process.argv[2] ?? 'out/sdk-movie')
const tools=resolve(process.argv[3] ?? home)
const require=createRequire(join(tools,'package.json'))
const esbuild=require('esbuild')
const source=join(kit,'Source/SDK/shinki-emu-browser/movie.js')
const digest=createHash('sha256').update(readFileSync(source,'utf8').replaceAll('\r\n','\n')).digest('hex')
if(digest!=='4848ac0fcc7824247a5fc21bf6acd9ddb5b75e54537490161d3159320164684f'||esbuild.version!=='0.25.12')throw Error('Unexpected build inputs')
const info=JSON.parse(readFileSync(join(tools,'node_modules/mediabunny/package.json')))
if(info.version!=='1.66.8'||info.license!=='MPL-2.0')throw Error('Unexpected Mediabunny package')
const result=await esbuild.build({
  absWorkingDir:home, entryPoints:['adapter.entry.js'], bundle:true, write:false,
  platform:'browser',format:'esm',target:'es2022',minify:true,legalComments:'inline',
  alias:{'corekit-movie':source},nodePaths:[join(tools,'node_modules')],
  banner:{js:'/*! CoreKit 15f329c GPL-3.0-only | Mediabunny 1.66.8 MPL-2.0 | see shinki/licenses/SOURCES.md */'}
})
writeFileSync(join(home,'adapter.js'),result.outputFiles[0].contents)
