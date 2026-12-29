// Layered landscape illustrations drawn once per lobby.
export function paint(canvas,game){
  const c=canvas.getContext('2d'),ice=game==='abner';
  let seed=ice?1205:963;
  const rand=()=>(seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296;
  const fill=(color,x,y,w,h)=>{c.fillStyle=color;c.fillRect(x,y,w,h);};
  const poly=(color,...p)=>{
    c.beginPath();c.moveTo(p[0],p[1]);
    for(let i=2;i<p.length;i+=2)c.lineTo(p[i],p[i+1]);
    c.closePath();c.fillStyle=color;c.fill();
  };
  const line=(color,w,...p)=>{
    c.beginPath();c.moveTo(p[0],p[1]);c.lineWidth=w;
    for(let i=2;i<p.length;i+=2)c.lineTo(p[i],p[i+1]);
    c.strokeStyle=color;c.stroke();
  };
  const fade=(top,bottom,...colors)=>{
    const grad=c.createLinearGradient(0,top,0,bottom);
    colors.forEach((cl,i)=>grad.addColorStop(i/(colors.length-1),cl));return grad;
  };
  const sun=ice?858:325;
  fill(fade(0,421,...(ice?['#234f70','#599bbc','#bee6e0','#fff0ca']:['#975259','#e78d57','#ffc268','#ffebba'])),0,0,1200,724);
  const halo=c.createRadialGradient(sun,236,45,sun,236,407);
  halo.addColorStop(0,ice?'#fffde7ce':'#fffabe');halo.addColorStop(1,'#fff4aa00');
  fill(halo,0,0,1200,700);
  c.beginPath();c.arc(sun,236,ice?64:85,0,Math.PI*2);c.fillStyle='#fff9d7';c.fill();
  for(let i=0;i<86;i++){
    const x=rand()*1500-200,y=rand()*255+9,w=40+rand()*265,h=rand()*13;
    poly('#fff9de24',x,y,x+w*.32,y-h*.25,x+w*.54,y-h,x+w*.73,y-3,x+w,y-5,x+w*.62,y+2);
  }
  for(let k=0;k<4;k++){
    const body=(ice?['#8cbaba','#5f91a1','#396980','#1a425a']:['#e39862','#c97351','#944f46','#5c3940'])[k];
    let last=0,yp=0;
    for(let i=0;i<62;i++){
      const x=i*21,edge=Math.min(1,Math.abs(x-sun)/570);
      const y=311+k*36-edge*(74+Math.sin(i*.27+k*4)*62)-rand()*28;
      if(i){
        poly(body,last-1,445,last-1,yp,x+1,y,x+1,445);
        if((x>sun)===(yp>y))poly('#ffeed42b',last,yp,x,y,x+(x>sun?-1:1)*(22+rand()*80),y+rand()*82+12);
        if(k===3)for(let j=0;j<6;j++){
          const p=last+j*3.5,q=yp+(y-yp)*j/6;
          poly(body,p,q-rand()*19,p+5,q+4,p-5,q+5);
        }
      }
      last=x;yp=y;
    }
  }
  fill(fade(425,681,...(ice?['#9ad3d0','#217890','#0d3447']:['#f7ae64','#b8604a','#27313a'])),0,425,1200,310);
  for(let i=0;i<1570;i++){
    const y=rand()**2*264,x=rand()*1300-70;
    const ref=Math.abs(x-sun)<(60+rand()*(y+40));
    fill(ref?'#fff6bb85':i%2?'#fff9d433':'#11283434',x,426+y,3+rand()*(24+y*.39),1+rand()*y*.018);
  }

  if(ice){
    const navy='#0a2236',blue='#1d435b',light='#92b9c4',trim='#36fff7';
    function fighter(x,y,k){
      c.save();c.translate(x,y);c.scale(k,k);
      for(const h of [0,10])poly('#ebffff77',-33,h,-600,h+100,-605,h+94);
      poly(navy,82,-13,23,4,-7,38,-21,38,-16,11,-50,15,-71,22,-60,6,-74,-13,-58,-11,-43,-2,-13,-9,-50,-30,-35,-30,22,-11);
      poly('#426b80',82,-13,19,-3,-55,7,-32,-5);
      poly(trim,-16,10,17,3,-5,13,-13,30);
      fill('#d5fbff',-70,5,18,4);
      c.restore();
    }
    fighter(215,103,.61);fighter(363,117,1.03);fighter(271,179,.72);
    // Bow, armour belt and faceted deck.
    poly('#061a2cd9',45,503,482,464,1123,467,854,556,316,583);
    poly(navy,77,426,431,373,1111,392,958,533,317,503,112,476);
    poly('#45758b',77,426,431,373,1111,392,935,436,344,448);
    poly('#294d65',77,426,344,448,935,436,1015,418,934,477,440,485,104,456);
    poly('#143448',105,459,433,487,934,477,958,533,317,503,112,476);
    poly('#64879a',1111,392,935,436,958,533);
    poly('#395872',1111,392,1014,437,958,533);
    line('#b6d8e0',3,90,426,344,448,935,436,1111,392);
    for(let i=0;i<31;i++)fill(navy,327+i*12,456-i*.12,7,7);
    for(const x of [198,717,750,783]){
      poly('#1ab4cd',x,446,x+19,446,x+58,508,x+39,508);
      poly(trim,x,446,x+19,446,x+22,451,x+3,451);
    }
    for(let i=0;i<3;i++){
      const x=287+i*51;
      poly(blue,x,419,x+9,330-i*7,x+50,326-i*7,x+60,419);
      fill(navy,x+8,337-i*7,34,17);
      fill(light,x+9,328-i*7,40,6);
    }
    poly(navy,345,424,398,325,604,298,690,351,759,425);
    poly('#385e76',345,424,398,325,604,298,590,424);
    poly('#7599aa',590,424,604,298,690,351,708,424);
    poly(navy,387,334,572,319,660,333,651,353,571,351,389,364);
    for(let i=0;i<10;i++)fill('#7cd7e8',400+i*17,341-i*1.27,12,9);
    poly('#193a56',409,326,485,142,514,136,548,145,619,315,553,333);
    poly('#567e94',514,136,548,145,619,315,553,333);
    poly('#d1e2de',548,145,569,199,619,315,603,311);
    poly(trim,480,153,486,142,426,323,414,325);
    line(trim,5,468,203,531,203,566,192);
    poly(navy,478,232,511,228,524,295,457,302);
    for(let i=0;i<9;i++)line('#80bfd5',2,481-i*2.3,239+i*7,506+i,235+i*7);
    for(const x of [493,516,544])line(navy,3,x,154,x,rand()*45+68);
    line(navy,4,479,132,550,121);
    function turret(x,y,k){
      c.save();c.translate(x,y);c.scale(k,k);
      fill(navy,-70,-8,140,18);
      poly('#91afba',-65,-7,-47,-52,19,-57,60,-32,68,-7);
      poly(blue,-65,-7,-47,-52,8,-35,10,-7);
      poly('#476778',8,-35,60,-32,68,-7,10,-7);
      for(let i=0;i<2;i++){
        line(navy,10,35,-28+i*11,178,-68+i*12);
        line(light,2,35,-33+i*11,178,-73+i*12);
      }
      c.restore();
    }
    turret(785,421,.89);turret(669,376,.71);turret(233,412,.5);
    for(let i=0;i<440;i++){
      const x=32+rand()*945,y=472+x*.061+rand()*27;
      poly('#b4f8ff55',x,y,x+rand()*42,y-rand()*15,x+rand()*81,y+1);
    }
  }else{
    const d='#402c34',roof='#843837',stone='#ad5941',lit='#ffda8e',wall='#e29258';
    poly(d,375,507,503,403,670,361,808,336,1200,363,1200,644);
    for(let i=0;i<25;i++){
      const x=435+i*33,y=390+rand()*55-Math.sin(i*.15)*74;
      poly(i%3?'#704038':'#a55941',x,y,x+52,y,x+24,535,x-86,557);
      poly(d,x+52,y,x+69,y+5,x+46,544,x+9,543);
    }
    function tower(x,y,w,h,flag=false){
      fill(stone,x,y,w,h);fill(lit,x,y,w*.35,h);
      fill(wall,x+w*.35,y,w*.14,h);
      for(let a=1;a<4;a++)fill(d,x+a*w*.21,y+9,w*.061,Math.min(14,h*.23));
      fill(d,x-2,y-4,w+4,7);
      poly(roof,x-8,y-4,x+w*.42,y-w*.98,x+w+7,y-4);
      poly('#e27242',x-8,y-4,x+w*.42,y-w*.98,x+w*.26,y-4);
      line(d,2,x+w*.42,y-w*.94,x+w*.42,y-w-15);
      if(flag){
        const px=x+w*.42,py=y-w-49;
        line(d,3,px,py,px,y-w*.67);
        poly('#ae3124',px,py,px+35,py+6,px+72,py+2,px+48,py+18,px+69,py+32,px+28,py+28,px,py+31);
      }
    }
    function rampart(x,y,w,h){
      fill(stone,x,y,w,h);fill(wall,x,y,w,11);fill(lit,x,y,w,4);
      for(let j=0;j<w-9;j+=16)fill(wall,x+j,y-10,9,12);
      for(let j=13;j<w-8;j+=23)fill(d,x+j,y+23,5,13);
    }
    for(let i=0;i<30;i++)tower(495+rand()*667,240+rand()*66,10+rand()*19,117);
    tower(690,200,40,103);tower(903,149,44,181,true);tower(831,155,37,172);
    rampart(714,217,177,113);tower(722,171,52,140);tower(773,153,67,182,true);
    tower(942,208,49,127);tower(612,248,48,153,true);
    rampart(537,301,590,93);
    for(const [x,y] of [[521,289],[650,261],[866,256],[1041,221],[1132,244]])tower(x,y,47,403-y,x===1041);
    for(let i=0;i<27;i++){
      const x=478+rand()*700,y=371+rand()*51-(x-478)*.099;
      const w=17+rand()*28;
      fill(wall,x,y,w,33);fill(lit,x,y,8,34);
      poly(roof,x-4,y,x+w*.3,y-24,x+w*.87,y-19,x+w+5,y);
      fill(d,x+w*.39,y+6,6,10);
    }
    rampart(544,404,255,68);tower(489,372,60,99);tower(764,356,71,132,true);
    c.beginPath();c.arc(663,447,21,Math.PI,Math.PI*2);c.fillStyle=d;c.fill();fill(d,642,446,42,33);
    rampart(838,378,343,89);tower(1081,331,71,149);
    for(let i=0;i<180;i++){
      const x=370+rand()*860,y=502+(x-387)*.057+rand()*22;
      c.beginPath();c.arc(x,y,rand()*42+7,0,Math.PI*2);c.fillStyle=i%3?'#27232a':'#433235';c.fill();
    }
    for(let i=0;i<12;i++){
      const x=41+rand()*439,y=87+rand()*141,w=5+rand()*13;
      line('#854238',3,x-w,y-4,x-w*.45,y-4,x,y,x+w*.41,y-7,x+w,y-9);
    }
    function ship(x,y,k){
      c.save();c.translate(x,y);c.scale(k,k);line(d,3,0,0,0,-118);
      poly('#ffe9b5',-6,-109,-57,-20,-7,-30);poly('#b04b36',5,-97,44,-23,5,-31);
      poly(d,-68,-12,57,-18,44,1,-47,4);c.restore();
    }
    ship(258,516,.78);ship(123,467,.4);ship(349,453,.32);
  }
  fill(fade(446,720,'#08191d00','#0a1d2391',ice?'#0b2027':'#112126'),0,446,1200,279);
}
