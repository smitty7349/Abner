// Embed the game art for offline email readers, including development previews.
import {readFile,writeFile} from 'node:fs/promises';
const art=await readFile(new URL('./abner-games-v1.jpg',import.meta.url),'base64');
await writeFile(new URL('./convex/banner.ts',import.meta.url),'export const art='+JSON.stringify(art)+';\n');
