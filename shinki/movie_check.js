import createProbe from '/media-probe.js'
export async function exercise(adapter, runtime) {
  const paths=['tone.mp4','silent.mp4','tone441.mp4']
  const files=await Promise.all(paths.map(async name=>new Uint8Array(await (await fetch('/'+name)).arrayBuffer())))
  let short=false, reads=0, largest=0
  const host={paths,files:files.map(a=>({size:a.length})),readAt(id,at,dst) {
    largest=Math.max(largest,dst.length)
    reads++
    if (short) return 0
    dst.set(files[id].subarray(at,at+dst.length))
    return dst.length
  }}
  // The production package uses the exact same bundled adapter and shared heap.
  adapter.prepareMedia(runtime,host)
  const name=new TextEncoder().encode(paths[0])
  const pos=runtime._malloc(name.length)
  runtime.HEAPU8.set(name,pos)
  const handle=runtime.shinkiMovie.open(runtime.HEAPU8,pos,name.length,1<<20,1<<20,1<<20)
  runtime._free(pos)
  if(!handle)throw Error('Shared-heap movie open failed')
  runtime.shinkiMovie.close(handle)
  const probe=await createProbe()
  adapter.prepareMedia(probe,host)
  if(!probe._startVideo(0)||probe._stopVideo()!==5)throw Error('Missing cancel')
  const results=[]
  for (const [silent,fail] of [[0,true],[0,false],[1,false],[2,false]]) {
    short=fail
    if(!probe._startVideo(silent))throw Error('Movie open failed')
    let status=1
    for(let i=0;i<350 && status===1;++i) {
      await new Promise(resolve=>setTimeout(resolve,1000/60))
      status=probe._tickVideo()
    }
    const frames=probe._videoCount(), pcm=probe._audibleSamples(), time=probe._videoTime()
    if(probe._stopVideo()!==5)throw Error('Handle survived close')
    if(fail) {
      if(status!==-1)throw Error('Short read was accepted')
    } else if(status!==0 || frames!==24 || (silent===1?pcm!==0:pcm<80000) || time<48000 || time>50400) {
      throw Error(JSON.stringify({status,frames,pcm,time}))
    }
    results.push({status,frames,pcm,time})
  }
  if(!reads||largest>65536)throw Error('Invalid range read')
  return JSON.stringify({reads,largest,results})
}
