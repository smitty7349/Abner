// Project the same ABN1 triangles as the desktop game. A small bounded sprite
// cache lets basic phones use the actual mesh art without requiring WebGL.
export const colors = ['#62ebf4','#ff7964','#cea3ff','#bef480'];
export const gold = '#ffd175';
export const pitch = .83;
const paints = colors.map(c => [1,3,5].map(i => parseInt(c.slice(i,i+2),16)));
const base = [1,11,1,0,12,1,7,6,4,5,8,10,11,8];
const turn = Math.PI * 2;

function sprite(vertices, sector, side) {
    const yaw = sector * turn / 16, c = Math.cos(yaw), s = Math.sin(yaw);
    const roof = Math.sqrt(1-pitch*pitch);
    const verts = new Float32Array(vertices.length / 10 * 3);
    let left=0, right=0, top=0, bottom=0;
    for (let v=0, i=0; i<vertices.length; i+=10, v+=3) {
        const x = c*vertices[i]-s*vertices[i+2], z=s*vertices[i]+c*vertices[i+2], h=vertices[i+1];
        const y=pitch*z-roof*h;
        verts[v]=x; verts[v+1]=y; verts[v+2]=roof*z+pitch*h;
        left=Math.min(x,left);right=Math.max(x,right);top=Math.min(y,top);bottom=Math.max(y,bottom);
    }
    const scale=Math.min(44,265/Math.max(right-left,bottom-top));
    const icon=document.createElement('canvas');
    const w=icon.width=Math.ceil((right-left)*scale)+4, h=icon.height=Math.ceil((bottom-top)*scale)+4;
    const context=icon.getContext('2d'), image=context.createImageData(w,h);
    const data=image.data, depth=new Float32Array(w*h).fill(-Infinity);
    for(let v=0;v<verts.length;v+=3){
        verts[v]=(verts[v]-left)*scale+2;
        verts[v+1]=(verts[v+1]-top)*scale+2;
    }
    const team=paints[side]||[244,200,80];
    // Orthographic depth buffer. Light and shadow depend on heading.
    for(let v=0,i=0;v<verts.length;v+=9,i+=30){
        const ax=verts[v],ay=verts[v+1],az=verts[v+2];
        const bx=verts[v+3],by=verts[v+4],bz=verts[v+5];
        const cx=verts[v+6],cy=verts[v+7],cz=verts[v+8];
        const u=bx-ax,o=by-ay,r=cx-ax,p=cy-ay,area=u*p-r*o;
        if(Math.abs(area)<.001)continue;
        const nx=vertices[i+3]*c-vertices[i+5]*s, nz=vertices[i+3]*s+vertices[i+5]*c,ny=vertices[i+4];
        const light=.55+.65*Math.max(0,-.44*nx+.78*ny-.44*nz);
        const shine=50*Math.pow(Math.max(0,-.3*nx+.95*ny+.08*nz),18);
        const tag=Math.round(vertices[i+9])%10;
        let red,green,blue;
        if(tag===1){red=team[0]*light;green=team[1]*light;blue=team[2]*light;}
        else if(tag===2||tag===4){red=132;green=255;blue=255;}
        else if(tag===3||tag===5){red=255;green=183;blue=57;}
        else{
            red=Math.sqrt(vertices[i+6])*255*light+shine;
            green=Math.sqrt(vertices[i+7])*255*light+shine;
            blue=Math.sqrt(vertices[i+8])*255*light+shine;
        }
        const x0=Math.floor(Math.min(ax,bx,cx)),x1=Math.ceil(Math.max(ax,bx,cx));
        const y0=Math.floor(Math.min(ay,by,cy)),y1=Math.ceil(Math.max(ay,by,cy));
        for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++){
            const t=((x-ax)*p-(y-ay)*r)/area, j=((y-ay)*u-(x-ax)*o)/area;
            if(t<0||j<0||t+j>1)continue;
            const at=y*w+x,z=az+t*(bz-az)+j*(cz-az);
            if(depth[at]>z)continue;
            depth[at]=z;
            const k=at*4;
            data[k]=red;data[k+1]=green;data[k+2]=blue;data[k+3]=255;
        }
    }
    context.putImageData(image,0,0);
    return {icon,x:left-2/scale,y:top-2/scale,w:w/scale,h:h/scale};
}

export async function loadRoster() {
    const bytes=window.abnerOnline?.roster ? await window.abnerOnline.roster() :
        await fetch('/roster.bin').then(r=>{if(!r.ok)throw Error('No roster');return r.arrayBuffer();});
    const view=new DataView(bytes);
    if(view.getUint32(0)!==0x41424e31)throw Error('Unsupported roster');
    const models=[],cache=new Map();
    for(let i=4;i<bytes.byteLength;){
        const n=view.getUint32(i,true); i+=4;
        if(!n||n%3||i+n*40>bytes.byteLength)throw Error('Invalid roster');
        models.push(new Float32Array(bytes,i,n*10));
        i+=n*40;
    }
    return (k,angle,side) => {
        k=models[k]?k:base[k-40]??1;
        const sector=(Math.round(angle/turn*16)+16)%16,key=k*1000+sector*10+side;
        if(!cache.has(key)){
            if(cache.size>220)cache.delete(cache.keys().next().value);
            cache.set(key,sprite(models[k],sector,side));
        }
        return cache.get(key);
    };
}

const palettes=[
    ['70894e','a89367','626753','515f39','2b9c9d','0e5875','c8b48c','566f39'],
    ['7f8858','b4a073','716655','727140','36a3a2','0e5e77','d9b67b','728350'],
    ['b4c6c1','91a4a2','627d87','7c969c','48adbc','13537b','e2f2ef','688783'],
    ['b07b50','d7ae71','875441','92634d','30a6a4','105b73','d5b690','838549'],
    ['537c49','a4955c','605e4f','486649','1a9791','134e63','c3ae84','567f3d']
];
function noise(x,y) {
    let h=Math.imul(x,0x326648cd)^Math.imul(y,0x21e630b9);
    h=Math.imul(h^(h>>>16),0x45d9f3b);
    return ((h^(h>>>16))>>>0)/4294967296;
}
function clouds(x,y){
    const a=x|0,b=y|0,dx=x-a,dy=y-b;
    return (1-dy)*(noise(a,b)*(1-dx)+noise(a+1,b)*dx)+dy*(noise(a,b+1)*(1-dx)+noise(a+1,b+1)*dx);
}

// Texture rows share the same pair of noise rows until crossing a lattice line.
// Keep only that pair per frequency, independent of the map's height.
function cloudRows(width,step,frequency){
    const row=new Float64Array(width);
    let lo=new Float64Array(width),hi=new Float64Array(width),at=-1;
    function sample(out,y){
        for(let i=0;i<width;i++){
            const x=i/step*frequency,a=x|0,dx=x-a;
            out[i]=noise(a,y)*(1-dx)+noise(a+1,y)*dx;
        }
    }
    return y=>{
        const v=y*frequency,b=v|0,dy=v-b;
        if(at!==b){
            const temp=lo;lo=hi;hi=temp;
            if(at<0||b!==at+1)sample(lo,b);
            sample(hi,b+1);at=b;
        }
        for(let i=0;i<width;i++)row[i]=(1-dy)*lo[i]+dy*hi[i];
        return row;
    };
}

// Bake one high-resolution terrain plate per match. Keep all input and
// hit-testing coordinates in the untouched grid supplied by the host.
export function terrainPlate(map) {
    const {width:w,height:h,biome}=map;
    const palette=(palettes[biome]||palettes[0]).map(hex=>[0,2,4].map(i=>parseInt(hex.slice(i,i+2),16)));
    const texture=document.createElement('canvas');
    const step=Math.min(9,Math.max(2,Math.floor(2060/w))), W=texture.width=w*step,H=texture.height=h*step;
    const context=texture.getContext('2d'),image=context.createImageData(W,H);
    const rgba=image.data;
    // Both layers are dense strings of one ASCII digit per cell.
    const cells=new Uint8Array(w*h),high=new Uint8Array(w*h);
    for(let i=0;i<cells.length;i++){
        cells[i]=map.terrain.charCodeAt(i)-48;
        high[i]=map.heights.charCodeAt(i)-48;
    }
    const rgb=new Float32Array(w*h*3);
    const water=n=>n===4||n===5;
    const seaEdge=[68,156,163],landEdge=[198,178,121];
    for(let i=0;i<cells.length;i++){
        const cell=cells[i], wet=water(cell);
        const shadow=wet?0:Math.min(36,Math.max(-36,((high[i+1]??0)+(high[i+w]??0)-(high[i-w]??0)-(high[i-1]??0))*5));
        const shore=(i+1<cells.length&&wet!==water(cells[i+1]))||(i>0&&wet!==water(cells[i-1]))||
                    (i>=w&&wet!==water(cells[i-w]))||(i+w<cells.length&&wet!==water(cells[i+w]));
        const tint=shore?(wet?seaEdge:landEdge):palette[cell]||palette[0];
        for(let ch=0;ch<3;ch++)rgb[i*3+ch]=tint[ch]+shadow;
    }
    const detail=cloudRows(W,step,.7),shade=cloudRows(W,step,.17);
    for(let y=0;y<H;y++){
        const worldY=y/step,details=detail(worldY),shades=shade(worldY);
        for(let x=0;x<W;x++){
            const worldX=x/step;
            const wet=water(cells[(worldY|0)*w+(worldX|0)]);
            const spots=details[x];
            const a=Math.max(0,Math.min(w-1.001,worldX-.5+.44*(spots-.5)));
            const b=Math.max(0,Math.min(h-1.001,worldY-.5+.31*(spots-.5)));
            const i=a|0,j=b|0,dx=a-i,dy=b-j,cell=(i+j*w)*3;
            const tint=(shades[x]-.5)*23+(spots-.5)*14+(noise(x,y)-.5)*11;
            const bright=tint+(wet?Math.max(0,clouds(worldX*.86,worldY*3.7)-.62)*69:0);
            const at=(x+y*W)*4;
            for(let ch=0;ch<3;ch++){
                const k=cell+ch, m=k+w*3;
                rgba[at+ch]=bright+(1-dy)*((1-dx)*rgb[k]+dx*rgb[k+3])+dy*((1-dx)*rgb[m]+dx*rgb[m+3]);
            }
            rgba[at+3]=255;
        }
    }
    context.putImageData(image,0,0);
    return texture;
}

export function treeTile(rocky,snow) {
    const c=document.createElement('canvas'); c.width=60;c.height=68;
    const p=c.getContext('2d');
    p.fillStyle='#12232968';p.beginPath();p.ellipse(36,45,21,10,.4,0,turn);p.fill();
    function poly(points,color){
        p.beginPath();
        for(let i=0;i<points.length;i+=2)p.lineTo(points[i],points[i+1]);
        p.closePath();p.fillStyle=color;p.fill();
    }
    if(rocky){
        poly([4,45,10,26,30,21,43,32,44,45,26,51],snow?'#567784':'#494b42');
        poly([4,40,10,24,30,20,41,31,29,40,19,43],snow?'#e8f4f4':'#9d9b86');
        poly([30,20,41,31,29,40,24,33],snow?'#acbfc5':'#757364');
    }else{
        for(let i=2;i>=0;i--){
            const d=i*9, x=i*4;
            poly([21,2+d,31+x,28+d,21,33+d,11-x,28+d],snow?'#2f5360':'#143c33');
            poly([21,2+d,21,28+d,11-x,25+d],snow?'#c9e5dc':'#538655');
            poly([21,2+d,31+x,25+d,21,28+d],snow?'#6b8f92':'#265845');
        }
    }
    return c;
}
