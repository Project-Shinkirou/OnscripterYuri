import {installMovie} from 'corekit-movie'
export function prepareMedia(m,host) {
  installMovie(m,host)
  // TextDecoder in Chrome rejects SharedArrayBuffer-backed views. Copy
  // only the bounded path, retaining the original shared heap for packets.
  const open = m.shinkiMovie.open
  m.shinkiMovie.open = (heap,ptr,len,...limits) => {
    if (!ptr || !len || len > 4096 || ptr + len > heap.byteLength) return 0
    const name = new Uint8Array(len + 1)
    name.set(heap.subarray(ptr, ptr + len),1)
    return open(name,1,len,...limits)
  }
}
export function open(module, query, host) {
  const m = module.instance(), fs = m.FS
  if (m.activeSession) throw Error('Session already open')
  prepareMedia(m,host)
  m.audioRate = host.sampleRate
  const enc = host.settings?.onsyuri_script_encoding ?? 'GBK'
  if (!['GBK', 'SHIFTJIS', 'UTF-8'].includes(enc)) throw Error('Unsupported script encoding')
  m.yuriEncoding = enc
  const prefix = '.shinki/onscripter-yuri/'
  const previous = new Map()
  function mount(root, path, bytes) {
    if (path.split('/').some(s => !s || s === '.' || s === '..' || /[\\:\0]/.test(s)))
      throw Error('Invalid content path')
    const dst = root + '/' + path
    fs.mkdirTree(dst.slice(0, dst.lastIndexOf('/')))
    fs.writeFile(dst, bytes)
  }
  // Reuse a Worker only after the prior session has flushed and closed.
  // These two MEMFS roots are private copies owned by this adapter.
  function clearMount(dir) {
    for (const item of fs.readdir(dir)) {
      if (item === '.' || item === '..') continue
      const path = dir + '/' + item
      if (fs.isDir(fs.lstat(path).mode)) {
        clearMount(path)
        fs.rmdir(path)
      } else fs.unlink(path)
    }
  }
  fs.mkdirTree('/game')
  fs.mkdirTree('/save')
  clearMount('/game')
  clearMount('/save')
  let total = 0
  host.paths.forEach((path, i) => {
    if (path.startsWith('.shinki/') || /\.mp4$/i.test(path)) return
    const n = host.files[i].size
    if (!Number.isSafeInteger(n) || n < 0 || (total += n) > 1073741824)
      throw Error('Game exceeds the 1 GiB memory mount limit')
    const data = new Uint8Array(n)
    if (n && host.readAt(i, 0, data) !== n) throw Error('Incomplete game file')
    mount('/game', path, data)
  })
  for (const [path, bytes] of host.saves) {
    if (!path.startsWith(prefix)) continue
    mount('/save', path.slice(prefix.length), bytes)
    previous.set(path, bytes)
  }
  function sync(dir) {
    for (const entry of fs.readdir('/save/' + dir)) {
      if (entry === '.' || entry === '..') continue
      const name = dir + entry, file = '/save/' + name
      const mode = fs.lstat(file).mode
      if (fs.isDir(mode)) sync(name + '/')
      if (!fs.isFile(mode)) continue
      const data = fs.readFile(file), key = prefix + name, prior = previous.get(key)
      if (prior?.length === data.length && data.every((x, i) => prior[i] === x)) continue
      host.write(key, data)
      previous.set(key, data)
    }
  }
  return module.openSession(host, {flush: () => sync('')})
}
