void environmentButton(Rect rect){
    string label=string(lightPresetNames[a.daylight])+" / "+skyPresetNames[a.skies];
    if(a.daylight==cycling&&a.skies==cycling)label="Dynamic light and weather";
    else label="Conditions    "+label;
    btn(rect,Conditions,label+"     W","Choose daylight and weather before deployment.");
}
void forecastButton(float h){
    auto& g=a.game;
    auto f=g.career.climate(g.ticks,g.nav.seed);
    auto clock=[](int left){return left?" "+duration(float(left)):string();};
    string label=lightPresetNames[f.light]+clock(f.lightSeconds)+"    /    "+skyPresetNames[f.sky]+clock(f.skySeconds);
    btn({24,h-210,208,29},Conditions,label,"Check the forecast and terrain effects.",false,13);
}
void climatePanel(){
    float w=a.v.w,h=a.v.h,x=w/2-395,y=h/2-261,l=x+35;
    auto& g=a.game;
    auto f=g.career.climate(g.ticks,g.nav.seed);
    box({0,0,w,h},deep,.78f);
    box({x,y,790,522},panel);
    box({x,y,790,4},ice);
    text(l,y+44,a.menu?"Battle conditions":"Field forecast",30,white,3);
    text(l+380,y+44,a.menu?"Applies to all commanders":"Battle paused",16,ice,2,340,2);
    auto row=[&](float t,const char* name,int field,int value,int next,int left,const char*const names[],const char*const effects[]){
        text(l,t,name,14,muted,2);
        if(a.menu){
            for(int i=0;i<=cycling;++i){
                int k=(i+(field==PickLight?1:6))%10;
                btn({l+146.f*i,t+20,136,41},field+i,names[i]+string("    ")+num(k),"",value==i,15);
            }
        }else{
            text(l,t+41,names[value],24,white,3);
            string future=left?string(names[next])+" in "+duration(float(left)):"Fixed for this battle";
            text(l+320,t+41,future,18,left?gold:muted,2,400,2);
        }
        text(l,t+86,effects[value],17,ice,1,720);
    };
    row(y+95,"LIGHT",PickLight,a.menu?a.daylight:f.light,f.nextLight,f.lightSeconds,lightPresetNames,lightEffects);
    row(y+214,"WEATHER",PickSky,a.menu?a.skies:f.sky,f.nextSky,f.skySeconds,skyPresetNames,skyEffects);
    line({l,y+335},{l+720,y+335},edge);
    text(l,y+363,"NATURAL COVER",14,gold,2);
    text(l,y+406,"Stay within 4 units of two trees to hide in fog or two rocks to avoid the snow slowdown. Harvesting removes cover. Ridges and radar counter fog.",17,white,1,718,0,true,70);
    btn({l+470,y+452,250,44},Conditions,a.menu?"Done    Enter":"Resume    Enter","",true,16);
    if(a.menu)text(l,y+474,"Choose Cycle to let conditions change during play.",15,muted);
}
