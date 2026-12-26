import {createRequire} from 'node:module'
import {resolve,join} from 'node:path'
import {fileURLToPath} from 'node:url'
import {readFileSync,writeFileSync} from 'node:fs'
import {createHash} from 'node:crypto'
const home=fileURLToPath(new URL('.',import.meta.url))
const kit=resolve(process.argv[2] ?? 'out/sdk-323749b')
const tools=resolve(process.argv[3] ?? home)
const require=createRequire(join(tools,'package.json'))
const esbuild=require('esbuild')
const source=join(kit,'Source/SDK/shinki-emu-browser/movie.js')
const digest=createHash('sha256').update(readFileSync(source,'utf8').replaceAll('\r\n','\n')).digest('hex')
if(digest!=='f6ef32de6daeedcd82625bd30b3b0f5c5fbffd0822e6e179ae1032942a0f6c60'||esbuild.version!=='0.25.12')throw Error('Unexpected build inputs')
const info=JSON.parse(readFileSync(join(tools,'node_modules/mediabunny/package.json')))
if(info.version!=='1.66.8'||info.license!=='MPL-2.0')throw Error('Unexpected Mediabunny package')
const result=await esbuild.build({
  absWorkingDir:home, entryPoints:['adapter.entry.js'], bundle:true, write:false,
  platform:'browser',format:'esm',target:'es2022',minify:true,legalComments:'inline',
  alias:{'corekit-movie':source,'movie-resampler':join(tools,'node_modules/mediabunny/dist/modules/src/resample.js')},nodePaths:[join(tools,'node_modules')],
  banner:{js:'/*! CoreKit b521f32 GPL-3.0-only | Mediabunny 1.66.8 MPL-2.0 | see shinki/licenses/SOURCES.md */'}
})
writeFileSync(join(home,'adapter.js'),result.outputFiles[0].contents)
