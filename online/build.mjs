import {build} from 'esbuild';
import {readFile,writeFile,mkdir,copyFile,readdir,unlink} from 'node:fs/promises';
import {createHash} from 'node:crypto';
import {gzipSync} from 'node:zlib';
import {fileURLToPath} from 'node:url';
process.chdir(fileURLToPath(new URL('.',import.meta.url)));
const url=process.env.CONVEX_URL;
if(!/^https:\/\/[a-z0-9-]+\.convex\.cloud$/.test(url||''))throw Error('Build with CONVEX_URL from the chosen Convex deployment.');
const base='../web/public/';
await mkdir('dist',{recursive:true});
for(const name of ['abner.js','abner.css','abner-art.js','empires.js','empires-map.js','empires.css','lobby.js','covers.js','crest.svg','lobby.css']){
  await copyFile(base+name,'dist/'+name);
}
await copyFile('portal.css','dist/portal.css');
// A new mesh library invalidates only its own cache entry.
const roster=gzipSync(await readFile('../build/web/roster.bin'),{level:9});
const filename='roster-'+createHash('sha256').update(roster).digest('hex').slice(0,16)+'.gz';
for(const old of await readdir('dist')){
  if(old!==filename&&/^(roster\.bin|roster-[a-f0-9]{16}\.gz)$/.test(old))await unlink('dist/'+old);
}
await writeFile('dist/'+filename,roster);
const {version}=JSON.parse(await readFile('package.json','utf8'));
const html=(await readFile(base+'index.html','utf8'))
  .replace('id="portal"','id="portal" class="signed-out"')
  .replace('<script type="module" src="/lobby.js">','<link rel="stylesheet" href="/portal.css"><script type="module" src="/worlds.js">')
  .replace('Abner · Multiplayer','Abner Worlds · Multiplayer')
  .replace('</head>','<link rel="modulepreload" href="/covers.js"><link rel="preconnect" href="'+url.replace('.cloud','.site')+'"></head>')
  .replace('Checking host…','Connecting…').replace('Browser preview &nbsp; / &nbsp; v0.1.0','Online &nbsp; / &nbsp; v'+version);
await writeFile('dist/index.html',html);
await build({entryPoints:['client.js'],bundle:true,format:'esm',outfile:'dist/worlds.js',minify:true,
  define:{'process.env.ROSTER':JSON.stringify('/'+filename),'process.env.CONVEX_URL':JSON.stringify(url),'process.env.CONVEX_SITE_URL':JSON.stringify(url.replace('.cloud','.site'))}});
const config=await readFile('static.vercel.json','utf8');
await writeFile('dist/vercel.json',config.replaceAll('CONVEX_DEPLOYMENT',new URL(url).hostname.split('.')[0]));
