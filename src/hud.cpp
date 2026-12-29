#include "app.h"
#include "terrain_ops.h"
#include "army_report.h"
#include <cstdio>
namespace riven {
using Color=unsigned;
constexpr Color white=0xf0f6fb, muted=0xadc4ce, dim=0x7994a5, panel=0x0c1c28, deep=0x07121d,
    edge=0x355065,ice=0x55deff,red=0xff765a,gold=0xffc34e,green=0x7de7ae,violet=0xd1a3ff;
static bool highContrast=false;
static Color teamColor(int s){
    if(highContrast){
        static const Color accessible[]={0x68e8ff,0xffa518,0xf198d4,0x00c985,0xfde944,0xff664c,0x829cff,0xffffff};
        if(s>=0&&s<maxSides)return accessible[s];
    }
    static const Color colors[]={ice,red,0xce92ff,0xa3e76b,0xffdd3f,0xff63b8,0x6789ff,0xeef9f5};
    return s>=0&&s<maxSides?colors[s]:gold;
}
static string lineupLabel(int index){
    static const char* names[]={"1 vs 1","3 players","4 players","2 vs 2","4 vs 4","4 pairs","8 solo"};
    return names[index];
}
static string sideName(int side,bool teams){
    if(teams)return side?"T "+std::to_string(side+1):"Allies";
    return side?"AI "+std::to_string(side):"You";
}
static string num(float n){return std::to_string((int)n);}
template<class N> static string num(N n){return std::to_string(int(n));}
static string decimal(double n,int precision=2){
    char buffer[32];sprintf_s(buffer,"%.*f",precision,n);
    string result=buffer;
    while(result.back()=='0')result.pop_back();
    if(result.back()=='.')result.pop_back();
    return result;
}
static string mineHint(const Game& g){
    return "Ore   +"+decimal(4*g.rate()*g.mineBonus(0,false))+" land or +"+decimal(6*g.rate()*g.mineBonus(0,true))+" offshore"+
        (g.rareEnabled()?"    /    Violet sites add 1 RE per 45s":"");
}
static string duration(float t){
    char text[32];sprintf_s(text,"%02d:%02d",int(t)/60,int(t)%60);return text;
}
static string letters(int count){return "A–"+string(1,char('A'+count-1));}
static string scoreText(int ticks){
    char buffer[32];sprintf_s(buffer,"%d.%02d",ticks/20,(ticks%20)*5);return buffer;
}
struct Paint {
    App& a;
    Renderer& r;
    ID2D1RenderTarget* dc;
    bool openField=false;
    string playerName(int side)const{
        return sideName(side,a.game.teams);
    }
    ID2D1SolidColorBrush* brush(Color c,float alpha=1){
        r.ink->SetColor(D2D1::ColorF(c,alpha));return r.ink.Get();
    }
    void box(Rect b,Color c,float alpha=1,float rad=0){
        if(rad==0)dc->FillRectangle(b.box(),brush(c,alpha));
        else dc->FillRoundedRectangle(D2D1::RoundedRect(b.box(),rad,rad),brush(c,alpha));
    }
    void outline(Rect b,Color c,float alpha=1,float width=1){
        dc->DrawRectangle(b.box(),brush(c,alpha),width);
    }
    void line(V p,V q,Color c,float thick=1,float alpha=1){
        dc->DrawLine({p.x,p.z},{q.x,q.z},brush(c,alpha),thick);
    }
    void patrolPath(V start,V end){
        line(start,end,deep,4,.75f);
        line(start,end,gold,2);
        V along=norm(end-start),across=perp(along);
        for(float side:{-1.f,1.f}){
            V tip=side<0?start:end;
            if(dist(start,end)>30)for(float sign:{-1.f,1.f})
                line(tip,tip-along*(9*side)+across*(5*sign),gold,2);
            ring(tip,3,gold,0);
        }
    }
    void ring(V p,float rad,Color c,float thick=1,float alpha=1,float squash=1){
        D2D1_ELLIPSE el{{p.x,p.z},rad,rad*squash};
        if(!thick)dc->FillEllipse(el,brush(c,alpha));else dc->DrawEllipse(el,brush(c,alpha),thick);
    }
    void diamond(V p,float rad,Color color,float alpha=1){
        V h{rad,0},v{0,rad};
        line(p-h,p-v,color,2,alpha);line(p-v,p+h,color,2,alpha);
        line(p+h,p+v,color,2,alpha);line(p+v,p-h,color,2,alpha);
    }
    void cross(V p,float size,Color c){
        V x{size,0},y{0,size};
        line(p-x,p+x,deep,5);line(p-y,p+y,deep,5);
        line(p-x,p+x,c,2.5f);line(p-y,p+y,c,2.5f);
    }
    void field(V p,float radius,Color c){
        if(radius<=0)return;
        auto& v=a.v;
        int steps=clamp(int(radius*v.scale()*.16f),64,256);
        V last{};
        bool draw=false;
        for(int i=0;i<=steps;++i){
            V at=p+unit(i*2*pi/steps)*radius;
            if(at.x<0||at.z<0||at.x>v.area.W||at.z>v.area.H){draw=false;continue;}
            V next=v.screen(at,v.area.height(at)+.09f);
            if(draw){line(last,next,deep,3,.58f);line(last,next,c,1.5f,.95f);}
            last=next;draw=true;
        }
    }
    // Keep the whole radius visible on the minimap even at close zoom.
    void coverage(bool mini){
        auto draw=[&](V p,float radius,Color color){
            if(!mini){field(p,radius,color);return;}
            auto& v=a.v;
            float sx=v.mini().w/v.area.W,sz=v.mini().h/v.area.H;
            ring(v.miniPoint(p),radius*sx,color,1.4f,.95f,sz/sx);
        };
        auto ranges=[&](Kind k,V p,int tier){
            if(k==Radar){
                draw(p,a.game.radarReach(tier),ice);
                draw(p,a.game.sonarReach(tier),violet);
            }else if(k==Jammer)draw(p,jammerRadius(tier),gold);
            else if(k==Arty)draw(p,spec[Arty].range,gold);
        };
        for(auto site:a.preview)ranges(site.k,site.p,1);
        if(a.build||a.planner.open())return;
        for(auto& e:a.game.all)if(!e.side&&e.up()&&(e.k==Radar||e.k==Jammer||e.k==Arty)&&
            (a.chosen(e.id)||e.id==a.hover)){
            if(e.k==Arty)draw(e.p,e.type().range,gold);
            else ranges(e.k,e.p,e.level());
        }
    }
    void rangeLabels(Kind k,int tier,float x,float y){
        auto label=[&](float at,string title,float radius,Color color){
            line({at,y},{at+14,y},color,2.5f);
            text(at+21,y,title+" "+decimal(radius),13,color,2,128);
        };
        if(k==Radar){
            label(x,"Radar",a.game.radarReach(tier),ice);
            label(x+106,"Sonar",a.game.sonarReach(tier),violet);
        }else if(k==Jammer)label(x,"Jammer radius",jammerRadius(tier),gold);
        else if(k==Arty)label(x,"Bombard range",spec[Arty].range,gold);
    }
    void text(float x,float y,const string& str,int size=14,Color c=white,int weight=1,float w=650,int align=0,bool wrap=false,float height=0){
        int id=size*100+weight*10+align+(wrap?10000:0);
        auto& fmt=r.styles[id];
        if(!fmt){
            auto face=weight==3?L"Bahnschrift":weight==4?L"Consolas":L"Segoe UI";
            check(r.fonts->CreateTextFormat(face,nullptr,weight==0||weight==4?DWRITE_FONT_WEIGHT_NORMAL:
                weight==1?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_BOLD,DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL,float(size),L"en-us",&fmt));
            fmt->SetWordWrapping(wrap?DWRITE_WORD_WRAPPING_WRAP:DWRITE_WORD_WRAPPING_NO_WRAP);
            fmt->SetTextAlignment(align==1?DWRITE_TEXT_ALIGNMENT_CENTER:align==2?DWRITE_TEXT_ALIGNMENT_TRAILING:DWRITE_TEXT_ALIGNMENT_LEADING);
            fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        if(str.empty()||w<=0)return;
        float half=height>0?height*.5f:wrap?size*1.55f:float(size);
        // Layout depends on bounds and typography, not color or screen position.
        // Bound the cache because changing numbers produce many one-use labels.
        if(r.labels.size()>=1400)r.labels.clear();
        auto& layout=r.labels[{id,w,half,str}];
        if(!layout){
            wchar_t buf[512];int n=MultiByteToWideChar(CP_UTF8,0,str.c_str(),-1,buf,512);
            if(n<=1)return;
            check(r.fonts->CreateTextLayout(buf,n-1,fmt.Get(),w,2*half,&layout));
        }
        dc->DrawTextLayout({x,y-half},layout.Get(),brush(c),D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void center(V p,const string& str,int size,Color c=white,int weight=1,float width=200){
        text(p.x-width/2,p.z,str,size,c,weight,width,1);
    }
    void btn(Rect b,int id,const string& caption,const string& hint="",bool on=false,int size=14){
        bool hot=b.has(a.mouse);
        box(b,on?(hot?0xffd577:gold):hot?0x28475a:0x192e3d,1,3);
        if(!on)outline(b,hot?ice:edge,.95f);
        center({b.x+b.w/2,b.y+b.h/2},caption,size,on?deep:white,2,b.w-4);
        a.buttons.push_back({b,id,hint});
    }
    void mark(V c,float sz,Color color){
        auto at=[&](float x,float y){return c+V{x,y}*sz;};
        line(at(-.85f,.62f),at(0,-.83f),color,sz*.31f);
        line(at(0,-.83f),at(.85f,.62f),color,sz*.31f);
        line(at(-.37f,.64f),at(.37f,.64f),color,sz*.26f);
        line(at(-.23f,.25f),at(.23f,.25f),color,sz*.21f);
    }
    void pennant(V p,float size,Color color){
        ring(p,size,deep,0,.95f);
        ring(p,size,color,1.5f);
        line(p+V{-.35f,-.58f}*size,p+V{-.35f,.59f}*size,white,max(1.f,size*.1f));
        box({p.x-.32f*size,p.z-.53f*size,.85f*size,.61f*size},color);
    }
    void oreMarker(V q,bool rare,float radius){
        if(!rare){ring(q,radius,gold,0);return;}
        // A ringed diamond stays distinct from ordinary ore at map scale.
        ring(q,radius+2.3f,deep,0,.95f);
        diamond(q,radius+1.5f,violet);
        ring(q,radius*.72f,gold,0);
    }
    void deploymentMap(Rect b){
        auto& g=a.game;
        auto point=[&](V p){return V{b.x+b.w*p.x/g.nav.W,b.y+b.h*p.z/g.nav.H};};
        dc->DrawBitmap(r.map.Get(),b.box());
        for(auto& seam:g.seams)oreMarker(point(seam),g.rareDeposit(seam),2);
        for(auto& relay:g.beacons){
            auto at=point(relay.p);
            ring(at,7,deep,0);diamond(at,5,gold);
        }
        for(int side=0;side<g.players;++side)for(int wing=0;wing<g.teamSize();++wing){
            auto at=point(g.nav.home(g.seat(side,wing)));
            ring(at,9,deep,0);mark(at,7,teamColor(side));
            if(g.mode==MatchMode::Flags)pennant(point(g.flags[side].home),7,teamColor(side));
        }
        if(g.mode==MatchMode::Hill)ring(point(g.beacons[2].p),12,white,2);
        outline(b,muted,.45f);
    }
    void mapPicker(){
        auto& picker=a.maps;
        const float x=(a.v.w-1216)*.5f,y=(a.v.h-702)*.5f;
        box({0,0,a.v.w,a.v.h},deep,.76f);
        box({x,y,1216,702},deep,.99f,5);
        box({x,y,1216,4},gold);
        text(x+24,y+38,"Battlefields",32,white,3);
        text(x+228,y+39,"Hover to preview a map. Click its row to select it for deployment.",17,muted);
        btn({x+1050,y+19,142,38},CloseMaps,"Back     Esc");
        line({x+24,y+67},{x+1192,y+67},edge);

        // Only move keyboard focus to a row when the pointer actually moves.
        bool moved=sq(picker.pointer-a.mouse)>.01f;
        picker.pointer=a.mouse;
        int count[2]{};
        std::array<Rect,mapCount> rows{};
        for(int i=0;i<mapCount;++i){
            int col=int(battlefields[i].frontier);
            rows[i]={x+24+col*352.f,y+108+count[col]++*44.f,338,41};
            if(moved&&rows[i].has(a.mouse))picker.focus=MapId(i);
        }
        text(x+24,y+87,"DUEL    /    "+std::to_string(count[0]),14,ice,2);
        text(x+24,y+87,"1 vs 1",14,muted,1,338,2);
        text(x+376,y+87,"FRONTIER    /    "+std::to_string(count[1]),14,ice,2);
        text(x+376,y+87,"2–8 HQs",14,muted,1,338,2);
        for(int i=0;i<mapCount;++i){
            Rect row=rows[i];
            Landscape area{MapId(i),0,a.game.nav.colossal};
            bool selected=area.id==a.game.nav.id,focused=area.id==picker.focus;
            box(row,focused?0x233e50:selected?0x123449:panel,1,2);
            if(focused)outline(row,gold,.94f,1.5f);
            if(selected)box({row.x+1,row.y+1,3,row.h-2},ice);
            Rect thumb=area.colossal?Rect{row.x+19,row.y+3,35,35}:Rect{row.x+9,row.y+3,56,35};
            dc->DrawBitmap(r.mapPreview(area.id,false,area.colossal),thumb.box());
            text(row.x+77,row.y+20,area.name(),16,selected?ice:white,2,157);
            text(row.x+238,row.y+20,std::to_string(area.W)+" × "+std::to_string(area.H),14,muted,4,87,2);
            a.buttons.push_back({row,MapChoice+i,{}});
        }
        text(x+388,y+658,"Arrow keys to browse     /     Enter to select",14,muted,1,323);

        Landscape area{picker.focus,0,a.game.nav.colossal};
        float left=x+736;
        text(left,y+87,area.colossal?"COLOSSAL PREVIEW":"TERRAIN PREVIEW",13,muted,2);
        if(area.id==a.game.nav.id)text(left,y+87,"SELECTED",13,ice,2,456,2);
        text(left,y+123,area.name(),32,white,3,456);
        const char* climates[]={"Coastal plains","Forested hills","Snowfields","Badlands","Wetlands"};
        text(left,y+149,climates[area.biome()],15,green,2);
        text(left,y+149,std::to_string(area.W)+" × "+std::to_string(area.H),15,ice,4,456,2);
        Rect chart=area.colossal?Rect{left+85,y+168,285,285}:Rect{left,y+168,456,285};
        dc->DrawBitmap(r.mapPreview(area.id,true,area.colossal),chart.box());
        for(int i=0;i<(area.colossal?8:area.frontier()?4:2);++i){
            V home=area.home(i);
            V at{chart.x+chart.w*home.x/area.W,chart.y+chart.h*home.z/area.H};
            ring(at,area.colossal?10.f:13.f,deep,0,.95f);mark(at,area.colossal?7.f:9.f,teamColor(i));
        }
        outline(chart,muted,.6f);
        mark({left+9,y+475},7,ice);
        text(left+26,y+475,"Your HQ",14,white);
        mark({left+119,y+475},7,red);
        if(area.frontier()){
            mark({left+139,y+475},7,teamColor(2));mark({left+159,y+475},7,teamColor(3));
        }
        text(left+(area.frontier()?175:135),y+475,area.frontier()?"Possible rival HQs":"Rival HQ",14,white);
        text(left,y+475,"N ↑",14,muted,2,456,2);
        text(left,y+513,area.route(),16,white,1,456,0,true);
        line({left,y+545},{left+456,y+545},edge);
        auto& bank=rule(area.bank());
        text(left,y+565,bank.name,15,gold,2,456);
        text(left,y+587,bank.hint,15,muted,1,456);
        text(left,y+623,area.frontier()?"Frontier    /    2–8 HQs":"Duel    /    1 vs 1",15,ice,2);
        text(left,y+655,area.frontier()?"Select up to 8 HQs on Colossal. Pick 5, 10 or 20 outposts.":
            "Classic, Blitz, HQ Siege, Capture the Flag or King of the Hill.",15,white,1,456,0,true);
    }
    void matchSettings(float x,float y){
        auto mode=a.game.mode;
        auto& settings=a.menuRules();
        auto& edit=a.ruleEdit;
        bool full=mode==MatchMode::Classic;
        bool frontier=mode==MatchMode::Frontier;
        float height=full||frontier?316.f:274.f;
        box({x,y,304,height},deep,.96f,3);
        box({x,y,3,height},gold);
        text(x+16,y+24,"MATCH SETTINGS",13,gold,2);
        btn({x+204,y+10,85,28},RulesDefault,"Defaults",{},false,13);
        string hint="Click a value to type an exact number. Changes save to your profile.";
        Color color=muted;
        float row=y+52;
        if(frontier){
            text(x+16,row+16,"Outposts",14,white,1);
            for(int i=0;i<int(outpostChoices.size());++i){
                int count=outpostChoices[i];
                Rect b{x+144+i*50.f,row,45,33};
                btn(b,OutpostChoice+i,std::to_string(count),{},settings.outposts==count,15);
                if(b.has(a.mouse)&&edit.field<0)
                    hint="Capture "+letters(count)+". Score on all "+std::to_string(count)+" to earn "+std::to_string(2*count)+" points per second.";
            }
            row+=42;
        }
        for(int i=0;i<RuleCount;++i){
            auto f=ruleField(mode,settings,i);
            if(!f.step||(i==RecoveryRule&&!vulnerableHQ(mode)))continue;
            bool active=edit.field==i;
            bool hovered=Rect{x+10,row,285,35}.has(a.mouse);
            int value=settings.*f.member;
            string label=!value&&f.zero?f.zero:std::to_string(value)+f.unit;
            text(x+16,row+16,f.title,14,active?gold:white,1,127);
            btn({x+144,row,31,33},RuleLess+i,"-",{},false,17);
            Rect field{x+179,row,75,33};
            box(field,active?0x293440:hovered?0x15394a:panel);
            outline(field,active?(edit.invalid?red:gold):hovered?ice:edge);
            center({field.x+37.5f,row+16},active?(edit.digits.empty()?std::to_string(value):edit.digits)+"|":label,14,
                active?gold:ice,2,73);
            a.buttons.push_back({field,RuleValue+i,{}});
            btn({x+258,row,31,33},RuleMore+i,"+",{},false,17);
            if(active){
                hint=std::to_string(f.lo)+"-"+std::to_string(f.hi)+f.unit+(f.zero&&f.lo==0?"   /   0 turns it off":"");
                hint+="\nEnter to save    /    Esc to cancel";
                color=edit.invalid?red:gold;
            }else if(hovered&&edit.field<0){
                if(i==MinutesRule)hint=full?"Set 1-120 minutes or 0 to play without a deadline.":"Set 1-120 minutes. The clock measures game time at the selected speed.";
                if(i==ScoreRule)hint=territory(mode)?"Each side starts with these points. Hold more beacons to drain the rival's score.":
                    mode==MatchMode::Hill?"First to hold C for this many seconds in total wins. Off uses the clock only.":
                    "First to the target wins. Off uses the highest score at the time limit.";
                if(i==RecoveryRule)hint="HQs return during this period. After that, losing your HQ ends the match.";
                if(i==MetalRule)hint="Every side starts with this much metal.";
                if(i==PaceRule)hint="Scales income, construction, training and capture speed for all players.";
            }
            row+=42;
        }
        if(edit.field<0&&!edit.note.empty()){hint=edit.note;color=gold;}
        text(x+16,y+height-30,hint,13,color,1,274,0,true);
    }
    void savedGames(){
        const float x=a.v.w*.5f-332,y=a.v.h*.5f-260;
        box({0,0,a.v.w,a.v.h},deep,.83f);
        box({x,y,664,520},panel,1,4);box({x,y,664,4},ice);
        text(x+30,y+46,a.menu?"Resume a battle":"Save battle",28,white,3);
        btn({x+517,y+24,118,36},App::CloseSaves,"Back    Esc");
        text(x+31,y+83,a.profiles.current().name+"   /   "+(a.menu?"Select a save to restore its camera and orders.":"Choose a manual slot. Recovery copies rotate every two minutes."),15,muted,1,602);
        auto& cards=a.shelves[a.profiles.active];
        for(int b=0;b<saveBanks;++b){
            auto& c=cards[b];bool manual=b<manualBanks;
            float row=y+106+58*b+(manual?0.f:13.f);
            box({x+29,row,606,53},deep,.86f);
            box({x+29,row,3,53},manual?ice:green);
            text(x+46,row+27,num(b+1)+(manual?"    Manual":"    Auto"),15,manual?ice:green,2);
            text(x+162,row+27,c.key?c.name:"Available",16,c.key?white:dim,2,201);
            if(c.key)text(x+376,row+27,duration(float(c.seconds)),15,muted,4,80);
            if(a.menu?bool(c.key):manual)
                btn({x+470,row+7,149,39},App::ChooseSave+b,a.menu?"Resume":a.overwrite==b?"Confirm":c.key?"Replace":"Save","",a.overwrite==b);
        }
        text(x+31,y+489,a.careerNote.empty()?"Completing a battle retires its other saves.":a.careerNote,15,a.careerNote.empty()?muted:gold,1,604);
    }
#include "front_paint.h"
    #include "strategy_paint.h"
    #include "dominion_paint.h"
    #include "career_paint.h"
    #include "challenge_paint.h"
    #include "session_paint.h"
    #include "command_paint.h"
    #include "battalion_paint.h"
    #include "directive_paint.h"
    #include "diplomacy_paint.h"
    #include "space_paint.h"
    #include "link_paint.h"
    #include "army_paint.h"
    #include "expansion_paint.h"
    #include "academy_paint.h"
    #include "convoy_paint.h"
    #include "climate_paint.h"
    #include "route_paint.h"
    #include "living_paint.h"
    void menu(){
        if(a.page==FrontPage::Career){careerPage();return;}
        if(a.page==FrontPage::Conquest){conquest();return;}
        if(a.page==FrontPage::Title){title();return;}
        if(a.page==FrontPage::Campaign){campaign();return;}
        auto& g=a.game;
        const auto& rules=a.menuRules();
        string limit=duration(rules.minutes*60.f);
        float h=a.v.h,w=a.v.w,x=56,y=h*.5f-333;
        box({0,0,w,h},deep,.06f);
        dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        for(int i=0;i<240;++i){
            float u=i/240.f;
            box({w*u,0,w/240.f,h},deep,.97f*clamp((.63f-u)*3.2f,0.f,1.f));
        }
        dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        auto choice=[&](int i,int n,float top,int id,string label,bool active){
            float cell=456.f/n;
            Rect b{x+cell*i,top,cell-8,g.nav.colossal&&id>=PlayerCount&&id<PlayerCount+7?35.f:42.f};
            box(b,active?0x173e51:b.has(a.mouse)?0x28475a:panel,.98f,2);
            outline(b,active?ice:b.has(a.mouse)?white:edge,.95f);
            if(active)box({b.x+1,b.y+1,3,b.h-2},ice);
            center({b.x+b.w/2,b.y+b.h*.5f},label,15,active?ice:white,2,b.w-6);
            a.buttons.push_back({b,id,""});
        };
        box({x,y,32,3},gold);
        text(x+45,y+1,g.nav.frontier()?"F R O N T I E R     /     "+std::to_string(rules.minutes)+" MIN":"S K I R M I S H     /     1   V   1",12,white,2);
        mark({x+31,y+57},31,gold);
        text(x+80,y+56,"ABNER",68,white,3);
        text(x+287,y+1,ABNER_BUILD,13,ice,4,161,2);
        btn({x+316,y+39,131,38},CareerScreen,"Career    R");
        environmentButton({(w+172)/2-153,30,306,38});
        btn({(w+172)/2-153,78,306,38},ChallengeOpen,"Challenge code","Set a seed, share a skirmish or paste a friend's code");
        text(x,y+111,"BATTLEFIELD",12,muted,2);
        text(x,y+111,"Duel   1 vs 1     /     Frontier   2–8 HQs",14,muted,1,448,2);
        Rect chooser{x,y+130,448,76};
        bool hot=chooser.has(a.mouse);
        box(chooser,hot?0x234558:0x142e3e,1,3);
        outline(chooser,hot?white:ice,.9f,1.5f);
        dc->DrawBitmap(r.map.Get(),(g.nav.colossal?Rect{x+28,y+138,60,60}:Rect{x+10,y+138,96,60}).box());
        text(x+119,y+155,g.nav.name(),19,white,2,176);
        text(x+119,y+182,g.nav.frontier()?"Frontier   /   2–8 HQs":"Duel   /   1 vs 1",14,muted,1,176);
        box({x+297,y+146,140,44},hot?white:ice,1,3);
        center({x+367,y+168},"Browse all "+num(mapCount)+"   M",15,deep,2,136);
        a.buttons.push_back({chooser,BrowseMaps,{}});
        btn({x,y+212,176,34},ColossalMap,g.nav.colossal?"Colossal    ON     X":"Colossal    OFF    X",
            "Switch between standard and 1152 x 1152 Frontier maps",g.nav.colossal,14);
        if(g.nav.colossal)btn({x+185,y+212,263,34},ConvoyToggle,a.convoyNext?"Repair convoy    ON     V":"Repair convoy    OFF     V",
            "An amphibious convoy sets out at 08:00. Escort it for temporary field repairs or raid it to deny them.",a.convoyNext,14);
        else text(x+187,y+229,"Try a 1,152 x 1,152 Frontier",14,muted,1,261);
        text(x,y+253,"AI DIFFICULTY",12,muted,2);
        auto behavior=learnStyle(a.profiles.plan(g.mode),a.commander(),g.mode);
        string source=behavior.samples?"Learns from "+num(behavior.samples)+(behavior.samples==1?" recent battle":" recent battles"):
            behavior.personalized()?"Uses your opening profile":"Learns as you play";
        text(x+130,y+253,source,13,ice,1,318,2);
        const char* levels[]={"Smaller waves. Scouts search farther for 15s after contact.",
            "Early patrols. Scouts search farther for 30s after contact.",
            "Fast counters. Scouts search farther for 45s after contact."};
        for(int i=0;i<3;++i)choice(i,3,y+268,Level+i,levelName(Difficulty(i)),int(g.difficulty)==i);
        text(x,y+331,levels[int(g.difficulty)],14,muted,0,480);
        if(g.nav.frontier()){
            text(x,y+357,(g.teams?lineupLabel(g.lineup())+"    /    SHARED COMMAND    /    ":"FRONTIER     /     FREE FOR ALL     /     ")+std::to_string(rules.minutes)+" MIN",12,gold,2);
            text(x,y+383,letters(rules.outposts)+"    /    +1/s per outpost. Hold all "+std::to_string(rules.outposts)+" for +"+std::to_string(2*rules.outposts)+"/s.",15,white,1);
            text(x,y+405,(rules.points?"First to "+std::to_string(rules.points)+" points or lead at ":"Highest score at ")+limit+". HQs always recover.",14,muted);
            for(int i=0;i<4;++i)choice(i,4,y+422,PlayerCount+i,lineupLabel(i),g.lineup()==i);
            if(g.nav.colossal){
                for(int i=4;i<7;++i)choice(i-4,3,y+461,PlayerCount+i,lineupLabel(i),g.lineup()==i);
            }else text(x,y+482,g.teams?"Shared units, resources and score. F8 finds your ally.":"Colossal unlocks 4 vs 4, four pairs and eight solo.",14,muted);
        }else{
            text(x,y+357,"MATCH TYPE",12,muted,2);
            choice(0,3,y+374,Mode,"Classic",g.mode==MatchMode::Classic);
            choice(1,3,y+374,Mode+20,"Blitz",g.blitz());
            choice(2,3,y+374,SiegeMode,"HQ Siege",g.mode==MatchMode::Siege);
            choice(0,2,y+422,FlagMode,"Capture the Flag",g.mode==MatchMode::Flags);
            choice(1,2,y+422,HillMode,"King of the Hill",g.mode==MatchMode::Hill);
            string points=std::to_string(rules.points);
            string summary;
            switch(g.mode){
            case MatchMode::Classic:
                summary="Drain "+points+" points or destroy their HQ"+(rules.minutes?". Lead at "+limit+".":". No deadline.");break;
            case MatchMode::Blitz:summary="Drain "+points+" points or lead at "+limit+". HQs always recover.";break;
            case MatchMode::Flags:summary=(rules.points?"Return "+points+" flags first or lead at ":"Return the most enemy flags by ")+limit+".";break;
            case MatchMode::Hill:summary=(rules.points?"Hold C for "+points+" seconds or lead at ":"Hold island beacon C the longest by ")+limit+".";break;
            case MatchMode::Siege:summary="Destroy their HQ"+(rules.recovery?" after "+duration(rules.recovery*60.f):string())+" or lead on HQ health at "+limit+".";break;
            default:break;
            }
            text(x,y+482,summary,14,muted,0,480);
        }
        text(x,y+506,"STARTING HQ     /     ALL SIDES",12,muted,2);
        choice(0,2,y+521,Headquarters,"Walking Command Mech",!g.stationary);
        choice(1,2,y+521,FixedHQ,"Fixed Command Center",g.stationary);
        text(x,y+575,g.stationary?"Train a Hover Engineer first to build your base.":
            "The mech can build immediately and train engineers.",14,muted,0,480);
        auto& player=a.openingSettings();
        if(player.autoStart)btn({x,y+588,448,54},Start,"Deploy with setup     /     "+string(g.nav.name()),"",true,18);
        else{
            btn({x,y+588,167,54},Start,"Deploy","Start manually",true,18);
            btn({x+177,y+588,271,54},SetupDeploy,"Deploy with setup","Run your saved opening once",false,17);
        }
        btn({x,y+652,230,42},Practice,"Learn to play    /    Practice");
        box({x,y+653,3,40},ice);
        btn({x+240,y+652,116,42},Help,"Controls");
        btn({x+366,y+652,82,42},TitleScreen,"Home");
        float left=w-332,bottom=h-26;
        box({left,26,304,104},deep,.96f,3);
        box({left,26,3,104},player.autoStart?gold:ice);
        text(left+16,46,a.profiles.customized(g.mode)?string(modeName(g.mode))+"   /   Custom setup":"Shared setup",13,muted,2);
        text(left+16,72,player.name,18,white,2,270);
        text(left+16,107,player.autoStart?"Auto opening on":"Manual start",14,player.autoStart?gold:ice,2);
        btn({left+162,90,127,32},ProfilePanel,"Profiles    O");
        matchSettings(left,145);
        box({left,bottom-226,304,226},deep,.94f,3);
        text(left+16,bottom-204,g.nav.name(),17,white,2);
        string size=std::to_string(g.nav.W)+" x "+std::to_string(g.nav.H);
        text(left+154,bottom-204,size,14,ice,4,134,2);
        Rect mini=g.nav.colossal?Rect{left+67,bottom-186,170,170}:Rect{left+16,bottom-186,272,170};
        deploymentMap(mini);
        if(mini.has(a.mouse))outline(mini,ice,1,2);
        a.buttons.push_back({mini,BrowseMaps,{}});
    }
    void battlefield(){
        auto& g=a.game;auto& v=a.v;
        coverage(false);
        logisticsMarks();
        convoyMarkers(false);
        spaceFields();
        float k=v.scale(),pitch=v.pitch;
        auto ground=[&](V p){return v.screen(p,g.nav.height(p));};
        auto grid=[&](Kind kind,V p,Color color,bool cells){
            V d=footprint(kind);
            auto stroke=[&](V a0,V b0,bool border){
                if(cells||border)line(ground(p+a0),ground(p+b0),color,border?2.25f:1.f,border?1.f:.33f);
            };
            for(float x=-d.x;x<=d.x;x+=2)stroke({x,-d.z},{x,d.z},fabsf(x)==d.x);
            for(float z=-d.z;z<=d.z;z+=2)stroke({-d.x,z},{d.x,z},fabsf(z)==d.z);
        };
        auto tileMark=[&](V p,bool water,Color c,bool ready,bool slow){
            V q=ground(p);
            float r=pulseRadius*k;
            if(q.x<-r||q.z<-r||q.x>v.w+r||q.z>v.h+r)return;
            bool hot=dist(a.mouse,q)<=max(11.f,k);
            if(hot||a.placingPulse())field(p,pulseRadius,c);
            else if(k>=6)ring(q,r,c,1.4f,.45f,pitch);
            float size=clamp(k*.48f,4.f,10.f);
            if(ready&&k>=7){
                float beat=a.r.reducedMotion?.5f:.5f+.5f*sinf(g.time*3.6f);
                ring(q,k*(1.25f+beat*.35f),c,2,.8f-.38f*beat,pitch);
                q.z-=k*v.up*.84f+size;
            }
            ring(q,size+2,deep,0,.96f);
            if(water)ring(q,size,c,2);else diamond(q,size,c);
            if(ready)ring(q,max(1.6f,size*.35f),c,0);
            if(slow)ring(q,size+4,violet,1.8f);
            if(hot&&!a.placingPulse()){
                box({q.x-66,q.z-37,132,22},deep,.96f,3);
                center({q.x,q.z-26},string(slow?"Stasis":pulseName(water))+(ready?"":" queued"),13,c,2,126);
            }
        };
        for(auto& tile:g.pulses)tileMark(tile.p,tile.water,teamColor(tile.side),true,tile.stasis);
        for(const auto& o:g.buildReserve)if(o.planned!=MeshCount){
            grid(o.planned,o.p,gold,false);
            if(k>10){
                V c=ground(o.p);
                box({c.x-59,c.z-11,118,22},deep,.93f,3);
                bool pick=a.selected.size()==1&&a.first()&&a.first()->k==Engineer;
                center(c,pick?"Right-click to take":"Awaiting engineer",12,gold,2,115);
            }
        }
        for(auto& e:g.all)if(!e.side&&e.hp>0){
            if(e.hasBuildOrders())for(auto& o:e.orders){
                if(o.pulse>=0)tileMark(o.p,g.waterTile(o.p),gold,false,o.stasis);
                if(o.planned==MeshCount)continue;
                bool waiting=&o==&e.orders.front()&&g.team[0].metal<spec[o.planned].cost;
                grid(o.planned,o.p,waiting?gold:ice,false);
                if(k>7&&(e.orders.size()<=6||k*2*footprint(o.planned).x>125)){
                    V c=ground(o.p)-V{0,max(23.f,footprint(o.planned).z*k*pitch+12)};
                    box({c.x-61,c.z-11,122,waiting?39.f:22.f},deep,.93f,3);
                    center(c,spec[o.planned].name,12,waiting?white:ice,2,120);
                    if(waiting)center(c+V{0,17},"Need "+num(ceilf(spec[o.planned].cost-g.team[0].metal))+" more M",12,gold,2,120);
                }
            }
            if(e.escort&&e.active()&&(a.chosen(e.id)||a.chosen(e.partner)||e.id==a.hover||e.partner==a.hover)){
                if(auto* lead=g.get(e.partner);lead&&lead->active()){
                    V from=ground(lead->p),to=ground(e.p);
                    line(from,to,deep,4,.8f);line(from,to,green,2);
                    ring(from,6,deep,0);ring(from,5,green,0);
                    ring(to,6,deep,0);ring(to,5,green,2);
                }
            }
        }
        bool distant=g.nav.colossal&&k<4;
        for(auto p:g.seams){
            V q=ground(p);
            bool rare=g.rareDeposit(p);
            bool open=true;
            for(auto& e:g.all)if(e.k==Mine&&(!e.side||g.seen(e,0)==2)&&sq(e.p-p)<1){open=false;break;}
            if(!open){
                if(rare)ring(q,max(5.f,k*1.9f),violet,1.7f,.9f,pitch);
                continue;
            }
            if(distant){
                if(!rare)ring(q,2.6f,deep,0,.85f);
                oreMarker(q,rare,1.65f);continue;
            }
            ring(q,k*1.69f,rare?violet:gold,1.6f,.86f,pitch);
            if(rare||k<13||a.ghost==Mine){
                ring(q,7,deep,0,.87f);diamond(q,5,rare?violet:gold);
                if(rare)ring(q,2,gold,0);
                if(a.ghost==Mine&&k>11){
                    if(q.x<0||q.x>v.w)continue;
                    float x=clamp(q.x,61.f,v.w-61);
                    bool sea=g.nav.coast(p)<0;
                    box({x-58,q.z-(rare?56:38),116,rare?40.f:22.f},deep,.94f,2);
                    center({x,q.z-27},"+"+decimal((sea?6:4)*g.rate()*g.mineBonus(0,sea))+(sea?" /s offshore":" /s on land"),12,gold,2);
                    if(rare)center({x,q.z-45},"+1 RE / 45s",12,violet,2);
                }
            }
        }
        surfacePods(false);
        for(int i=0;i<int(g.beacons.size());++i){
            auto& b=g.beacons[i];V q=ground(b.p);
            Color c=b.contested?white:teamColor(b.owner);
            float radius=k*Beacon::radius;
            ring(q,radius,c,0,.056f,pitch);
            ring(q,radius,deep,3,.3f,pitch);ring(q,radius,c,1.5f,.92f,pitch);
            V m=v.beaconLabel(b.p);
            float pin=distant?10.f:15.f;
            ring(m,pin,deep,0,.93f);ring(m,pin,c,1.7f);
            if(i==g.relay){
                ring(q,radius+9+5*pulse(),gold,3,.88f,pitch);
                diamond(m,25,gold);diamond(m,29+pulse()*6,gold,.82f-.65f*pulse());
            }
            if(g.mode==MatchMode::Hill&&i==2&&!g.practice){
                ring(q,radius+5,white,2,.9f,pitch);ring(m,20,white,2);
            }
            center(m,string(1,char('A'+i)),distant?12:15,c,2);
            if(distant&&dist(m,a.mouse)>12){
                if(b.contested)ring(m,13,gold,1.5f,.76f);
                continue;
            }
            if(b.contested||(fabsf(b.claim)<.9999f&&fabsf(b.claim)>.001f)||dist(m,a.mouse)<17){
                float y=m.z-33;
                box({m.x-55,y-13,110,29},deep,.95f,3);
                if(g.nav.frontier()){
                    float step=104.f/g.players;
                    for(int s=0;s<g.players;++s)
                        center({m.x-52+step*(s+.5f),y-1},std::to_string(b.weight[s]),14,teamColor(s),2,step);
                    box({m.x-50,y+10,100,3},edge);
                    box({m.x-50,y+10,100*b.claim,3},teamColor(b.claimant));
                    continue;
                }
                center({m.x-35,y-1},std::to_string(b.weight[0]),14,ice,2,35);
                center({m.x+35,y-1},std::to_string(b.weight[1]),14,red,2,35);
                center({m.x,y-1},!b.balance()?"=":b.balance()>0?">":"<",14,white,2,24);
                box({m.x-50,y+10,100,3},edge);
                box({m.x-max(0.f,b.claim)*50,y+10,50*fabsf(b.claim),3},b.claim>0?ice:red);
                box({m.x-1,y+9,2,5},white);
            }
        }
        Entity* under=a.hover?g.get(a.hover):nullptr;
        for(auto& ghost:g.all)if(ghost.side){
            V point;
            if(g.falseContact(ghost,0,point))for(int j=-1;j<=1;++j)
                diamond(ground(g.nav.bounds(point+V{3.f*j,2.f*j})),6,teamColor(ghost.side));
        }
        for(auto& e:g.all)if(e.active()&&(!e.side||e.sight)){
            V q=ground(e.p),markAt=q-V{0,airY(e.k)*v.up*k};
            bool selected=a.chosen(e.id);
            float margin=88.f+(e.type().size+7)*k;
            if(!selected&& &e!=under&&(markAt.x < -margin||markAt.z < -margin||
                markAt.x>v.w+margin||markAt.z>v.h+margin))continue;
            if(e.sight==1&&e.side){diamond(markAt,6,teamColor(e.side));continue;}
            Color c=teamColor(e.side);
            auto& project=g.team[e.side].nuke;
            if(e.k==Core&&project.core==e.id&&k>7&&
               (project.stage==NukeStage::Building||project.stage==NukeStage::Ready)){
                bool ready=project.stage==NukeStage::Ready;
                float fill=1-project.remaining/nukeSeconds;
                float phase=ready?a.clock*1.8f:fill*48*pi;
                V halo=q-V{0,k*v.up*(1.3f+fill)};
                float radius=k*1.35f;
                Color glow=project.paused?red:ready?green:gold;
                ring(halo,radius,glow,1.5f,.5f,pitch);
                for(int i=0;i<3;++i){
                    float angle=phase+i*(2*pi/3);
                    V spark=halo+V{cosf(angle),sinf(angle)*pitch}*radius;
                    ring(spark,5,glow,0,.3f);ring(spark,2.5f,glow,0);
                }
            }
            if(e.up()&&(selected||&e==under)){
                field(e.p,e.shieldReach(),c);
                field(e.p,e.serviceRadius(),green);
                if(transport(e.k)&&!e.partner){
                    if(e.loading&&e.hasDrop)line(markAt,ground(e.drop),gold,2,.8f);
                    for(auto& rider:g.all)if(rider.boarding()&&rider.orders.front().focus==e.id)
                        line(markAt,ground(rider.p),ice,1.5f,.8f);
                }
            }
            if(e.absorbed>0&&k>6){
                float pulse=e.absorbed/.44f;
                ring(markAt,max(7.f,(e.type().size+1.25f-pulse*.72f)*k),c,3,pulse*.95f,pitch);
            }
            if(e.repairFlash>0&&k>=8)
                cross(markAt+V{max(12.f,k*e.type().size),-17-8*fmodf(a.clock,1)},6,green);
            if(e.up()&&e.shieldLimit()>0&&(selected||&e==under||k>7)){
                float x=markAt.x,y=markAt.z+max(17.f,(e.type().size+.64f)*k*pitch);
                box({x-25,y-2,50,7},deep);
                box({x-24,y,48*e.shield/e.shieldLimit(),3},e.shieldDelay?gold:c);
            }
            if(e.tier>1&&!e.side&&k>4){
                V at=markAt-V{0,max(21.f,k*e.type().size*pitch+13)};
                box({at.x-13,at.z-8,26,16},deep,.9f,2);
                center(at,e.tier==3?"III":"II",12,e.tier==3?gold:ice,2);
            }
            if(selected||&e==under){
                if(e.plane())line(q,markAt,c,1,.7f);
                ring(q,max(6.f,(e.type().size+.32f)*k),deep,3.4f,.45f,pitch);
                ring(q,max(6.f,(e.type().size+.32f)*k),selected?ice:white,2,.98f,pitch);
                if(selected&&e.orders.size()==2&&e.orders[0].patrol&&e.orders[1].patrol){
                    V next=ground(e.orders[0].p);
                    if(a.selected.size()<=12)line(markAt,next,gold,1.4f,.6f);
                    patrolPath(next,ground(e.orders[1].p));
                }else if(selected&&e.orders.size()==1&&e.orders.front().patrol){
                    V post=ground(e.orders.front().p);
                    if(a.selected.size()<=12)line(markAt,post,gold,1.4f,.7f);
                    diamond(post,6,gold);
                }else if(selected&&a.selected.size()<=12){
                    V last=markAt;
                    int step=0;
                    auto trail=[&](const Order& o){
                        V next=ground(o.p);
                        line(last,next,o.patrol?gold:ice,1.45f,.85f);
                        if(a.selected.size()==1&&e.orders.size()>1&&step<5){
                            ring(next,10,deep,0,.96f);
                            ring(next,10,ice,1.4f);
                            center(next,std::to_string(++step),12,white,2);
                        }else ring(next,4,white,1.4f,.91f);
                        last=next;
                    };
                    for(auto& o:e.orders)trail(o);
                    for(auto& o:e.rally)trail(o);
                }
            }
            if(distant){
                // Keep the map legible within a formation. Show only one role
                // symbol per contact and keep rings for the current selection.
                V p=markAt;
                if(e.k==HQ){
                    ring(p,10,deep,0);ring(p,10,c,1.6f);mark(p,6,c);
                }else if(e.plane()){
                    diamond(p,3.8f,deep);diamond(p,2.6f,c);ring(p,1.5f,c,0);
                }else if(e.type().domain==Sea&&e.mobile()){
                    ring(p,4.5f,deep,0);ring(p,3,c,1.75f);
                }else{
                    float size=e.mobile()?3.f:4.f;
                    Rect symbol{p.x-size,p.z-size,2*size,2*size};
                    box(symbol,c);outline(symbol,deep,.96f,1.2f);
                    if(!e.mobile())box({p.x-1.8f,p.z-1.8f,3.6f,3.6f},deep);
                    else if(e.k==Tank||e.k==Arty)line(p-V{1.7f,0},p+V{1.7f,0},deep,1.15f);
                }
                continue;
            }
            if(e.wing&&!e.side){
                V tip=markAt+V{9,-9};
                for(float s:{-1.f,1.f})line(tip,tip+V{s*4,-3},white,2);
            }
            if(k<10.4f||v.overview()){
                float sz=e.k==HQ?9.f:5.f;
                ring(markAt,sz+2,deep,0,.93f);
                if(e.plane())diamond(markAt,sz,c);
                else if(e.k==HQ)mark(markAt,sz*.8f,c);
                else if(e.shieldLimit()){
                    ring(markAt,4,c,1.6f);
                    if(e.k==ShieldHub)ring(markAt,1.5f,white,0);
                }else if(e.k==Depot)cross(markAt,4,green);
                else if(e.k==Power){
                    line(markAt-V{4,4},markAt+V{4,4},c,2);
                    line(markAt-V{4,-4},markAt+V{4,-4},c,2);
                    ring(markAt,2.6f,white,0);
                }else if(e.k==Core){
                    ring(markAt,5,c,2);
                    diamond(markAt,2,white);
                }else if(e.k>=Factory&&e.k<=Field){
                    line(markAt+V{-4,4},markAt+V{-4,-4},c,2);
                    line(markAt+V{-5,-4},markAt+V{5,-4},c,2);
                    line(markAt+V{4,-4},markAt+V{4,4},c,2);
                }else if(!e.mobile())box({markAt.x-sz*.7f,markAt.z-sz*.7f,sz*1.4f,sz*1.4f},c);
                else if(e.type().domain==Sea)ring(markAt,sz*.78f,c,2);
                else ring(markAt,sz*.72f,c,0);
            }
            if(producer(e.k)&&!e.queue.empty()){
                float width=clamp(3.8f*k,14.f,60.f);
                float y=markAt.z+max(9.f,(e.type().size+.6f)*pitch*k);
                float done=max(0.f,e.built)/e.queue.front().seconds();
                box({q.x-width*.5f-1,y-1,width+2,5},deep);
                if(g.producing(e))box({q.x-width*.5f,y,max(3.f,done*width),3},gold);
                else box({q.x-width*.5f,y,width,3},red);
            }
            if((selected||e.hp<e.type().hp*.98f||e.progress<1||&e==under||e.k==HQ)&&k>=8){
                float size=clamp(e.type().size*k*1.6f,22.f,78.f);
                float y=markAt.z-max(12.f,(e.k==HQ?5.6f:e.type().size+1.25f)*v.up*k+5);
                box({q.x-size/2-1,y-1,size+2,5},deep,.94f);
                box({q.x-size/2,y,size*(e.progress<1?e.progress:e.hp/e.type().hp),3},e.progress<1?gold:c);
                if(!e.side&&!e.mobile()&&e.progress<1&&!g.siteBuilder(e)){
                    box({q.x-43,y-23,86,20},deep,.95f,2);
                    center({q.x,y-13},"Paused  "+num(e.progress*100)+"%",12,gold,2);
                }
                if(e.k==HQ){
                    float half=e.reboot?61.f:24.f;
                    box({q.x-half,y-20,half*2,18},deep,.88f);
                    center({q.x,y-11},e.reboot?"Reboot   "+num(ceilf(e.reboot))+"s":"HQ",12,e.reboot?gold:c,2);
                }
            }
        }
        if(g.mode==MatchMode::Flags&&!g.practice)for(int i:{0,1}){
            auto& f=g.flags[i];
            V pos=v.flagLabel(f.p);
            ring(ground(f.home),k*Flag::radius,teamColor(i),2,.91f,pitch);
            line(ground(f.p),pos,deep,4);
            line(ground(f.p),pos,teamColor(i),2);
            pennant(pos,16,teamColor(i));
            if(f.dropped||f.carrier){
                box({pos.x-43,pos.z-42,86,21},deep,.95f,2);
                string label=f.dropped?num(ceilf((f.returnTick-g.ticks)*dt))+"s":i?"BRING HOME":"STOLEN";
                center({pos.x,pos.z-32},label,12,f.dropped?gold:teamColor(!i),2);
            }
        }
        for(const auto& shot:g.barrages){
            V p=ground(shot.p);
            float left=(shot.until-g.ticks)*dt;
            Color warning=shot.side?red:gold;
            float size=max(6.f,k*barrageRadius);
            ring(p,size,warning,0,.12f,pitch);ring(p,size,warning,2,.98f,pitch);
            ring(p,size*clamp(left/3.f,0.f,1.f),white,2,.85f,pitch);
            if(!distant){
                box({p.x-55,p.z-12,110,24},deep,.93f,3);
                center(p,"Skyfall  "+num(ceilf(left))+"s",14,warning,2);
            }
        }
        for(auto& f:g.fx)if(!f.burst&&f.time>0){
            V start=v.screen(f.a,g.nav.height(f.a)+f.y1),end=v.screen(f.b,g.nav.height(f.b)+f.y2);
            float age=f.age(a.acc),travel=min(1.f,age*1.7f);
            V head=start+(end-start)*travel,tail=start+(end-start)*max(0.f,travel-.34f);
            line(tail,head,teamColor(f.side),5,(1-age)*.65f);
            line(tail,head,white,1.6f,1-age);
            ring(start,clamp(k*.32f,3.f,12.f),gold,0,max(0.f,.8f-age*2));
            ring(head,2.5f,white,0,1-age);
            if(travel==1&&k>4){
                float reach=(age-.58f)*min(46.f,k*2);
                for(int i=0;i<5;++i){
                    V ray=unit(2.4f*i+f.b.x)*reach;
                    line(end+ray*.22f,end+ray,gold,1.6f,(1-age)*2);
                }
            }
        }
        orbitalMarkers(false);
        strikeMarkers(false);
        if(v.span<120)for(auto& pickup:g.pickups){
            float left=pickup.until-g.time;
            V p=ground(pickup.p)-V{0,34+min(60.f,2.2f*k)+22*(1.5f-left)};
            string label="+"+std::to_string(pickup.amount)+" metal";
            if(pickup.crystals)label+="   +"+std::to_string(pickup.crystals)+" crystal";
            if(pickup.biomass)label+="   +"+std::to_string(pickup.biomass)+" bio";
            if(pickup.rareEarths)label+="   +"+num(pickup.rareEarths)+" RE";
            float width=16+float(label.size())*7;
            box({p.x-width/2,p.z-12,width,24},deep,.92f,3);
            center(p,label,14,pickup.rareEarths?violet:gold,2,width);
        }
        if(v.span<120)for(const auto& note:g.combatNotices){
            float rise=a.prefs.reduced?0:20*(1.5f-note.until+g.time);
            V p=ground(note.p)-V{0,53+rise+min(50.f,2*k)};
            string label="Bounty  +"+num(note.earned.metal)+" M";
            if(note.earned.xp)label+="    +"+num(note.earned.xp)+" XP";
            float width=22+float(label.size())*7.5f;
            box({p.x-width/2,p.z-13,width,26},deep,.95f,3);
            box({p.x-width/2,p.z-13,3,26},gold);
            center(p,label,14,gold,2,width-4);
        }
        if(a.pingTime>0)ring(ground(a.ping),8+a.pingTime*24,ice,2,1,pitch);
        if(a.drag==App::Selecting||a.drag==App::Copying){
            Rect b{min(a.down.x,a.mouse.x),min(a.down.z,a.mouse.z),fabsf(a.mouse.x-a.down.x),fabsf(a.mouse.z-a.down.z)};
            box(b,ice,.13f);outline(b,ice);
        }
        if((a.drag==App::Formation||a.drag==App::PatrolLine)&&dist(a.down,a.mouse)>=App::dragThreshold){
            bool sweep=a.drag==App::PatrolLine;
            int n=max(1,int(a.leaders().size()));
            if(sweep){
                patrolPath(a.down,a.mouse);
                for(int i=1;i<n;++i)ring(a.down+(a.mouse-a.down)*(i/float(n)),4,gold,0);
            }else{
                line(a.down,a.mouse,gold,2);
                for(int i=0;i<n;++i)ring(a.down+(a.mouse-a.down)*(n==1?1.f:i/float(n-1)),4,gold,0);
            }
            V label=(a.down+a.mouse)*.5f;
            label={clamp(label.x,84.f,v.w-84),clamp(label.z-24.f,View::top+16,v.h-View::bottom-16)};
            box({label.x-77,label.z-12,154,24},deep,.94f,3);
            center(label,sweep?"Patrol line":"Hold line",14,gold,2);
        }
        if(a.ghost>=0&&a.first()&&a.first()->fixed)ring(ground(a.first()->p),reactorReach*k,ice,1.7f,.85f,pitch);
        if(a.placingPulse()&&a.mouse.z>=View::top&&a.mouse.z<v.h-View::bottom&&!v.mini().has(a.mouse)){
            V p=v.world(a.mouse);
            tileMark(p,g.waterTile(p),a.issue.empty()?green:red,false,a.stasis);
            for(int n=1;n<a.pulseBatch;++n){
                V q=p+unit((n-1)*pi*.25f)*6;
                if(auto* worker=a.first())tileMark(q,g.waterTile(q),g.placePulse(*worker,q,false,true).empty()?green:red,false,a.stasis);
            }
        }
        if(auto* site=g.get(a.resuming))grid(site->k,site->p,a.issue.empty()?green:gold,true);
        int index=0;
        for(auto [kind,p]:a.preview){
            bool saved=a.planner.drafting()&&index<int(a.planner.layout.size());
            if(a.ghost>=0){
                field(p,shieldRadius(kind),ice);
                field(p,repairRadius(kind),green);
            }
            grid(kind,p,saved?ice:a.issue.empty()?green:red,true);
            ++index;
            if(a.planner.open()&&(a.preview.size()<=6||index==1||k*pitch*2*footprint(kind).z>24)){
                V c=ground(p);
                ring(c,11,deep,0,.96f);ring(c,11,saved?ice:a.issue.empty()?green:red,1.5f);
                center(c,std::to_string(index),13,white,2);
            }
        }
        if(!a.issue.empty()&&a.mouse.z<v.h-View::bottom-(a.planner.counting()?Planner::bar:0)){
            float x=clamp(a.mouse.x-136,0.f,v.w-272);
            box({x,a.mouse.z+21,272,27},deep,.94f);
            center({x+136,a.mouse.z+34},a.issue,13,red,2,268);
        }
    }

    // Keep the two shortcuts anchored. Status is read-only, so an order can
    // start on the text, even over the former console or minimap.
    void groupBar(){
        if(a.drag||a.paused||a.help||a.crewPanel||a.spacePanel.open||a.regiments||a.profile.open||
           a.options||a.conditions||a.showArmy||a.combined||a.confirm)return;
        auto& v=a.v;auto& g=a.game;
        float mid=v.w*.5f,y=v.h-32;
        if(g.nav.colossal&&v.span>=240){
            float gap=106,base=mid-gap*g.players*.5f;
            box({base-98,2,196+gap*g.players,30},deep,.93f,4);
            center({base-48,17},lineupLabel(g.lineup()),13,white,2);
            for(int s=0;s<g.players;++s){
                float x=base+gap*s;
                mark({x+11,17},5,teamColor(s));
                center({x+60,17},num(g.team[s].outpostTicks*dt)+"   +"+num(g.team[s].pointsPerSecond())+"/s",13,teamColor(s),2,84);
            }
            center({mid*2-base+46,17},duration(g.timed()?max(0.f,ceilf(g.limitSeconds()-g.time)):g.time),14,white,4);
        }
        Rect bar{mid-172,y-19,344,38};
        box(bar,deep,.94f,5);outline(bar,edge);
        for(float offset:{-3.f,3.f}){
            V tip{bar.x+20,y+offset-2};
            for(float side:{-1.f,1.f})line(tip,tip+V{side*6,4},ice,2);
        }
        text(bar.x+36,y,num(a.selected.size())+" selected",15,ice,2,92);
        auto shortcut=[&](float x,float w,int id,string label,string key,float keyWidth){
            Rect area{x,y-16,w,32};
            if(area.has(a.mouse))box(area,0x26495a,1,3);
            float left=x+w-keyWidth-7;
            box({left,y-10,keyWidth,20},edge,.85f,3);
            center({left+keyWidth*.5f,y},key,12,ice,2,keyWidth);
            text(x+8,y,label,14,white,2,left-x-9);
            a.buttons.push_back({area,id,{}});
        };
        shortcut(mid-43,72,MapView,v.overview()?"Back":"Map","M",21);
        shortcut(mid+31,137,GroupPanels,"Commands","End",33);
        string status;Color tint=white;
        if(a.notice>0){status=a.message;tint=gold;}
        else if(a.queueMode){status="Queue on    /    Q to finish";tint=gold;}
        else if(a.mobileGroup()&&a.drag==App::None)status="Hover leader + Shift+F to follow    /    Ctrl hold    /    P patrol";
        if(!a.objectiveKey){
            int site=a.hoverBeacon();
            if(site>=0){
                auto reach=a.selectionReach(g.beacons[site].p,Beacon::radius);
                status="Base "+string(1,char('A'+site))+"    /    "+num(reach.direct)+" direct";
                if(reach.lift)status+="    /    "+num(reach.lift)+" need a lift";
                if(reach.air)status+="    /    "+num(reach.air)+" air support";
                if(reach.blocked)status+="    /    "+num(reach.blocked)+" blocked";
                tint=ice;
            }else if(auto* target=a.previewTarget()){
                auto odds=g.estimate(a.selected,*target);
                status=string(target->title())+"    /    "+num(odds.able)+" can engage";
                if(odds.chance>=0)status+="    /    "+num(odds.chance)+"% win estimate";
                if(odds.addId)status+="    /    G to reinforce";
                tint=white;
            }
        }
        for(int i=0;i<g.players;++i)if(g.team[i].nuke.stage==NukeStage::Incoming){
            status="Tactical nuke incoming    "+duration(ceilf(g.team[i].nuke.remaining));
            tint=red;break;
        }
        if(!status.empty()){
            float w=min(v.w-20,24+float(status.size())*7.9f);
            box({mid-w*.5f,y-51,w,25},deep,.88f,3);
            center({mid,y-39},status,13,tint,2,w-6);
        }
    }
    void overview(){
        auto& v=a.v;auto& g=a.game;
        float w=v.w,h=v.h,m=w/2;
        auto& t=g.team[0];auto& foe=g.team[1];
        box({0,0,w,62},deep,.96f);box({0,61,w,1},edge);
        mark({25,30},13,gold);
        if(!g.practice&&!a.school.active()){
            Rect command{5,7,41,47};
            outline(command,command.has(a.mouse)?gold:edge);
            a.buttons.push_back({command,StrategyOpen,"Strategic command   Ctrl+F2   /   Battalions, supply, diplomacy and co-op"});
        }
        auto stat=[&](float x,float width,string title,string value,Color color){
            text(x,17,title,11,muted,2,width);
            text(x,39,value,float(value.size())*10>width?13:17,color,3,width);
        };
        stat(50,115,"METAL",num(t.metal)+"  +"+decimal(t.income),gold);
        stat(169,82,"POWER",num(t.load+t.reserved)+" / "+num(t.cap),
             t.powerWait||t.freePower()<0?red:t.freePower()==0?gold:green);
        stat(255,47,"UNITS",num(t.units),ice);
        if(g.rareEnabled()){
            bool full=t.rareEarths==rareCap;
            stat(305,79,"RARE EARTHS",num(t.rareEarths)+(full?"  FULL":"  +"+num(g.rareSources(0))+"/45s"),violet);
            box({305,53,72,2},edge);
            float fill=full?1.f:float(t.rareTicks)/rareInterval;
            if(fill>0)box({305,53,72*fill,2},violet);
        }
        MatchMode mode=g.practice?MatchMode::Classic:g.mode;
        bool flags=mode==MatchMode::Flags,hill=mode==MatchMode::Hill,siege=mode==MatchMode::Siege;
        bool frontier=mode==MatchMode::Frontier;
        const int count=int(g.beacons.size());
        const bool expanded=count>5,stacked=count>10;
        // On a full 20-site map the northern row begins just below the score.
        // Put capture alerts beside it, clear of Q, P and T.
        bool compact=stacked&&v.overview();
        if(frontier){
            for(int i=0;i<g.players;++i){
                bool crowded=g.players>4;
                float x=m+(i%2?1:-1)*(expanded?222.f:151.f),y=crowded?8.f+15*(i/2):g.players==2?30.f:i<2?17.f:43.f;
                mark({x-38,y},crowded?4.f:7.f,teamColor(i));
                auto points=num(g.team[i].outpostTicks*dt);
                center({x+8,y},points,crowded?12:g.players==2&&points.size()<6?23:18,teamColor(i),3,71);
                string who=playerName(i);
                a.buttons.push_back({{x-46,y-(crowded?7:12),92,crowded?14.f:24.f},0,who+"    /    "+decimal(g.team[i].outpostTicks*dt)+
                    " points    /    "+std::to_string(g.team[i].held)+" bases scoring"});
            }
        }else for(int i=0;i<2;++i){
            float x=m+(i?158.f:-158.f);
            auto& s=g.team[i];
            string label=num(float(ceil(s.points)));
            float fill=float(s.points)/max(1.f,float(g.rules.points));
            if(flags){
                label=std::to_string(s.captures);
                pennant({x-30,23},10,teamColor(i));
                auto& f=g.flags[i];
                center({x,46},f.dropped?"DROPPED":f.carrier?"STOLEN":"HOME",11,f.carrier?gold:muted,2);
                a.buttons.push_back({{x-45,4,90,53},OurFlag+i,i?"Locate the red flag":"Locate your flag"});
            }else{
                if(hill){fill=s.hillTicks*dt/(g.rules.points?float(g.rules.points):g.limitSeconds());label=duration(s.hillTicks*dt);}
                if(siege){
                    auto* hq=g.find(i,HQ);
                    fill=hq?hq->hp/hq->type().hp:0;label=num(ceilf(fill*100))+"%";
                }
                box({x-44,44,88,3},edge);box({x-44,44,88*clamp(fill,0.f,1.f),3},teamColor(i));
            }
            center({x,24},label,25,teamColor(i),3);
        }
        for(int i=0;i<count;++i){
            auto& b=g.beacons[i];
            V p{m+(expanded?33.f*(i%10-4.5f):38.f*(i-2)),stacked?(i<10?15.f:45.f):30.f};
            Color c=b.contested?white:teamColor(b.owner);
            diamond(p,stacked?11.5f:expanded?14.f:16.f,teamColor(b.owner),b.owner<0?.62f:1.f);
            if(hill&&i==2)ring(p,20,white,1.5f);
            center(p,string(1,char('A'+i)),stacked?12:14,c,2);
            if(b.contested||(fabsf(b.claim)>0&&fabsf(b.claim)<1)){
                float barY=stacked?p.z+12:51,barH=stacked?2.f:4.f;
                box({p.x-15,barY,30,barH},edge);
                if(g.nav.frontier())box({p.x-15,barY,30*b.claim,barH},teamColor(b.claimant));
                else{
                    box({p.x-max(0.f,b.claim)*15,51,15*fabsf(b.claim),4},b.claim>0?ice:red);
                    box({p.x-1,50,2,6},white);
                }
            }
            if(g.nav.frontier()){
                string tip="Base "+string(1,char(65+i))+"    /    You "+std::to_string(b.weight[0]);
                for(int s=1;s<g.players;++s)tip+="    AI "+std::to_string(s)+"  "+std::to_string(b.weight[s]);
                tip+=b.scoring()?"    /    "+playerName(b.owner)+" +1/s":
                    b.owner>=0||b.contested?"    /    Scoring paused":"    /    Neutral";
                Rect hit=stacked?Rect{p.x-16,p.z-15,32,30}:Rect{p.x-16,12,32,36};
                a.buttons.push_back({hit,Jump+i,tip});
                continue;
            }
            string detail=b.contested&&!b.balance()?"Tied  /  Scoring paused":
                b.scoring()?(b.owner==0?"You hold":"Rival holds"):
                b.balance()?(b.balance()>0?"You advance":"Rival advances"):"Neutral";
            a.buttons.push_back({{p.x-16,12,32,36},Jump+i,"Beacon "+string(1,char(65+i))+
                "    /    You "+std::to_string(b.weight[0])+"    /    Rival "+std::to_string(b.weight[1])+"    /    "+detail});
        }
        string status=g.practice?"BEACONS":t.held==foe.held?"EVEN":t.held>foe.held?"ENEMY LOSING POINTS":"LOSING POINTS";
        string objective=num(float(t.held))+"   /   "+status+"   /   "+num(float(foe.held));
        if(flags)objective=g.flags[0].carrier||g.flags[0].dropped?"Recover your cyan flag to score":
            g.flags[1].carrier?"Bring red back to the cyan circle":"Take red with a land or hover unit";
        if(hill)objective="Hold C for the most time by "+duration(g.limitSeconds());
        if(siege)objective=g.time<g.recoveryLimit()?"HQs recover until "+duration(g.recoveryLimit()):
            "Destroy their HQ or lead on HP at "+duration(g.limitSeconds());
        if(frontier){
            int rival=1;
            for(int s=2;s<g.players;++s)if(g.team[s].outpostTicks>g.team[rival].outpostTicks)rival=s;
            const auto& other=g.team[rival];
            int gap=t.outpostTicks-other.outpostTicks;
            string margin=gap?scoreText(abs(gap))+(gap>0?" ahead":" behind"):"Tied on points";
            objective="You +"+std::to_string(t.pointsPerSecond())+"/s     "+margin+"     "+playerName(rival)+" +"+std::to_string(other.pointsPerSecond())+"/s";
            string sweep=std::to_string(count)+" outposts    /    Full control +"+std::to_string(2*count)+"/s";
            if(!t.outpostTicks&&!other.outpostTicks)objective=sweep;
            string detail="Each scoring outpost adds 1 point per second. Holding all "+std::to_string(count)+" doubles the rate.";
            int gain=t.pointsPerSecond()-other.pointsPerSecond();
            if(gap<0&&gain>0){
                int seconds=(-gap)/(20*gain)+1;
                detail="At these rates, you pass "+playerName(rival)+" in "+duration(float(seconds))+
                    ". Time left "+duration(ceilf(g.limitSeconds()-g.time))+".";
                if(g.rules.points&&other.outpostTicks+seconds*other.pointsPerSecond()*20>=g.rules.points*20)
                    detail=playerName(rival)+" will reach the target before you pass them at these rates.";
            }else if(gap<0)detail="You need a higher scoring rate than "+playerName(rival)+" to close the gap.";
            if(g.clinchedTick>=0)detail=g.frontierLeader==0?"Your lead is secure.":"Even full control cannot close the gap before time runs out.";
            a.buttons.push_back({{m-172,62,344,27},0,detail});
            for(int s=0;s<g.players;++s)if(g.team[s].held==count){
                float sx=compact?m+306:m,sy=compact?75.f:t.powerWait||t.freePower()<0?146.f:110.f;
                float sw=compact?254.f:302.f;
                box({sx-sw/2,sy-13,sw,27},deep,.97f,3);
                center({sx,sy},playerName(s)+"    /    ALL "+std::to_string(count)+"    +"+std::to_string(count)+" bonus    +"+std::to_string(2*count)+"/s total",13,teamColor(s),2,sw);
            }
        }
        if(g.practice)objective="Practice   /   No score limit";
        bool coached=a.school.active()&&a.school.id()!=29;
        float half=frontier?172.f:flags||hill||siege?144.f:116.f;
        if(!coached){
            box({m-half,62,half*2,27},deep,.91f,2);
            center({m,75},objective,12,flags||hill||siege||frontier?gold:t.held<foe.held?red:muted,2,half*2);
        }
        if(!coached&&a.beaconTimer>0&&a.changedBeacon>=0&&!(frontier&&g.team[max(0,g.beacons[a.changedBeacon].owner)].held==count)){
            int owner=g.beacons[a.changedBeacon].owner;
            Rect b=compact?Rect{m+179,62,254,27}:Rect{m-116,t.powerWait||t.freePower()<0?133.f:93.f,232,28};
            box(b,deep,.93f,2);
            string event=owner<0?"Neutralized":owner?"Rival captured":"You captured";
            center({b.x+b.w/2,b.y+14},event+"   /   "+string(1,char('A'+a.changedBeacon)),14,teamColor(owner),2);
            a.buttons.push_back({b,Jump+a.changedBeacon,"Click to visit this beacon"});
        }
        string name=g.teams?lineupLabel(g.lineup()):flags?"CTF":hill?"Hill":siege?"Siege":modeName(mode);
        text(w-365,20,g.practice?"PRACTICE":name+" / "+levelName(g.difficulty),frontier?10:11,muted,2,91,1);
        text(w-365,41,duration(g.timed()&&!g.practice?max(0.f,ceilf(g.limitSeconds()-g.time)):g.time),17,white,4,91,1);
        string goal;
        if(vulnerableHQ(mode)&&g.time<g.recoveryLimit())goal="HQ recovery   /   "+duration(ceilf(g.recoveryLimit()-g.time));
        if(g.rules.points){
            if(flags)goal="Flag target   /   "+std::to_string(g.rules.points);
            if(hill)goal="Hold C   /   "+duration(float(g.rules.points));
            if(frontier)goal="Point target   /   "+std::to_string(g.rules.points);
        }
        if(!g.practice&&!coached&&!goal.empty()){
            float left=compact?w-212:w-383;
            box({left,62,212,27},deep,.91f,2);
            center({left+106,75},goal,13,ice,2);
        }
        btn({w-271,14,53,34},Speed,num(a.speed)+"x","Change game speed");
        btn({w-209,14,83,34},Pause,"Pause","Space");
        btn({w-117,14,61,34},Sound,a.sound?"Audio":"Muted","Mute all audio. F10 for music and effect levels.");
        btn({w-47,14,33,34},Help,"?","F1     Field manual");
        V cursor=v.world(a.mouse);
        bool withForecast=!a.menu&&!g.practice&&!a.school.active()&&!g.bots[0];
        float terrainBottom=h-(withForecast?32:0);
        if(!a.aimingSatellite()&&a.hoverBeacon()<0&&cursor.x>=0&&cursor.z>=0&&cursor.x<g.nav.W&&cursor.z<g.nav.H&&
                a.mouse.z>View::top&&a.mouse.z<h-View::bottom-(a.planner.counting()?Planner::bar:0)&&!a.drag){
            auto& land=g.nav.terrain(cursor);
            auto route=a.selectionReach(cursor);
            float extra=route.count()?23.f:0.f;
            box({15,terrainBottom-245-extra,226,57+extra},panel,.94f,2);
            int sky=g.career.sky(g.ticks,g.nav.seed);
            auto tile=g.nav.tiles[g.nav.cell(cursor)];
            bool cover=(sky==1||g.convoy.enabled)&&(tile==Surface::Reeds||g.shelter(cursor,Fir,true));
            bool hidden=sky==1&&cover;
            bool shelter=sky==3&&g.shelter(cursor,Rock,true);
            string terrain=string(land.name)+(hidden?"    /    Fog cover":shelter?"    /    Windbreak":"");
            string detail=land.hint;
            if(g.convoy.enabled){
                if(tile==Surface::Shoal){
                    bool low=coast::low(g.ticks);
                    terrain=string(low?"Low tide":"High tide")+"    /    "+duration(ceilf((coast::turn(g.ticks)-g.ticks)*dt));
                    detail=low?"Raiders, engineers, carriers +25%":"Full ship speed   /   Low tide to launch";
                }else if(tile==Surface::Ridge)detail="Sight +25%   /   Artillery reload -15%";
                else if(cover)detail="Idle raiders hide here. Scout from air.";
            }
            text(25,terrainBottom-229-extra,terrain,14,hidden||shelter?ice:white,2,211);
            text(25,terrainBottom-206-extra,detail,11,muted,1,212);
            if(extra){
                string label;
                if(route.count()==1)label=route.blocked?"No route to this tile":route.air?"Fly over only    /    No capture":
                    route.lift?"Dropship needed":"Direct route";
                else{
                    auto part=[&](int n,const char* name){
                        if(n)label+=(label.empty()?"":"   ")+std::to_string(n)+" "+name;
                    };
                    part(route.direct,"direct");part(route.lift,"lift");part(route.air,"air");part(route.blocked,"blocked");
                }
                text(25,terrainBottom-205,label,12,route.blocked?red:route.lift?gold:ice,2,211);
            }
        }
        Rect minimap=v.mini();
        box({15,h-182,226,171},panel,.96f,4);
        btn({24,h-177,84,22},MapView,v.overview()?"Return   M":"Map   M","Toggle full map and local view",false,12);
        if(withForecast)forecastButton(h);
        btn({114,h-177,118,22},EdgePan,a.edgePan?"Edge pan on  F2":"Edge pan off  F2",
            a.edgePan?"Hold Ctrl to steady the view. Right-drag to pan.":"Right-drag to pan. F2 also lets the pointer pan near the edges.",false,12);
        dc->DrawBitmap(r.map.Get(),minimap.box());
        for(auto p:g.seams)oreMarker(v.miniPoint(p),g.rareDeposit(p),g.nav.colossal?1.f:1.8f);
        surfacePods(true);
        for(auto& ghost:g.all)if(ghost.side){
            V point;
            if(g.falseContact(ghost,0,point))for(int j=-1;j<=1;++j)
                ring(v.miniPoint(g.nav.bounds(point+V{3.f*j,2.f*j})),1.7f,teamColor(ghost.side),0);
        }
        for(auto& e:g.all)if(e.active()&&(!e.side||e.sight)){
            V p=v.miniPoint(e.p);Color c=teamColor(e.side);
            if(e.k==HQ)diamond(p,6,c);
            else if(g.nav.colossal&&e.mobile())box({p.x-1.5f,p.z-1.5f,3,3},c);
            else ring(p,e.mobile()?1.7f:2.6f,c,0);
        }
        for(auto& b:g.beacons){
            V p=v.miniPoint(b.p);
            ring(p,g.nav.colossal?4.f:7.f,deep,0);diamond(p,g.nav.colossal?3.f:5.f,teamColor(b.owner));
        }
        if(flags)for(int i:{0,1}){
            ring(v.miniPoint(g.flags[i].home),6,teamColor(i),2);
            pennant(v.miniPoint(g.flags[i].p),7,teamColor(i));
        }
        if(hill)ring(v.miniPoint(g.beacons[2].p),10,white,1.5f);
        if(g.relay>=0)ring(v.miniPoint(g.beacons[g.relay].p),10+3*pulse(),gold,2);
        V corners[]={{0,62},{w,62},{w,h-117},{0,h-117}};
        dc->PushAxisAlignedClip(minimap.box(),D2D1_ANTIALIAS_MODE_ALIASED);
        coverage(true);
        for(int i=0;i<4;++i)line(v.miniPoint(v.world(corners[i])),v.miniPoint(v.world(corners[(i+1)%4])),white,1.5f,.86f);
        orbitalMarkers(true);
        convoyMarkers(true);
        strikeMarkers(true);
        dc->PopAxisAlignedClip();
        outline(minimap,edge);
        if(sq(a.panDirection)>.0025f){
            V axis=norm(a.panDirection),across=perp(axis);
            V p{clamp(a.mouse.x+axis.x*26,16.f,w-16),clamp(a.mouse.z+axis.z*26,View::top+16,h-View::bottom-16)};
            if(p.x<260&&p.z>h-262)p.z=h-262;
            ring(p,13,deep,0,.8f);
            for(float side:{-1.f,1.f})line(p+axis*5,p-axis*3+across*(side*6),ice,2.5f);
        }
        if(t.powerWait||t.freePower()<0){
            if(compact){
                box({m-58,95,116,27},deep,.95f,3);
                center({m,108},"Build reactor (+12)",12,red,2,114);
            }else{
                box({m-175,95,350,32},deep,.95f,3);
                center({m,111},t.powerWait?"Order paused    /    Build a reactor (+12)":
                    "Power deficit    /    Build a reactor (+12)",14,red,2,344);
            }
        }
    }
    void orbitalGlyph(V p,Color color,bool hazard){
        if(hazard){
            V top=p-V{0,8},left=p+V{-8,6},right=p+V{8,6};
            line(left,top,color,1.7f);line(top,right,color,1.7f);line(left,right,color,1.7f);
            line(p-V{0,3},p+V{0,1},color,2);ring(p+V{0,3.5f},1,color,0);
            return;
        }
        // Two segmented solar panels on a tilted bus.
        V along{.89f,-.45f},across=perp(along);
        line(p-along*6,p+along*6,color,2);
        for(float side:{-1.f,1.f}){
            V panelMid=p+along*(7*side);
            line(panelMid-along*2.5f,panelMid+along*2.5f,color,6);
            line(panelMid-across*3,panelMid+across*3,deep,1);
        }
        line(p-across*4,p+across*4,white,4);
        line(p+across*4,p+across*7,color,1.5f);
        ring(p+across*7,1.5f,color,0);
    }
    void orbitalMarkers(bool mini){
        orbitMarker(mini);
        auto& g=a.game;auto& v=a.v;
        const auto& passes=g.team[0].satellites;
        if(g.fallout.empty()&&!a.aimingSatellite()&&passes[0].until<=g.ticks&&passes[1].until<=g.ticks)return;
        float now=g.time+a.acc;
        struct Timer {Rect box;Color color;const char* name;float remaining,total;bool hazard;};
        vector<Timer> labels;
        Rect fieldRect=openField?Rect{0,0,v.w,v.h}:Rect{0,View::top,v.w,v.playHeight()};
        if(!mini)dc->PushAxisAlignedClip(fieldRect.box(),D2D1_ANTIALIAS_MODE_ALIASED);
        auto ground=[&](V q){return v.screen(q,g.nav.height(q)+.09f);};
        auto inside=[&](V q){return q.x>=0&&q.z>=0&&q.x<g.nav.W&&q.z<g.nav.H;};
        auto zone=[&](V at,int until,const SatelliteSpec* sat){
            bool hazard=!sat,repair=sat==&satelliteSpecs[int(Satellite::Repair)],preview=until==0;
            float radius=hazard?nukeRadius:sat->radius;
            Color color=hazard?0xffa447:repair?green:ice;
            if(mini){
                V p=v.miniPoint(at);
                float sx=v.mini().w/g.nav.W,sz=v.mini().h/g.nav.H;
                ring(p,radius*sx,color,0,.17f,sz/sx);ring(p,radius*sx,deep,3,.74f,sz/sx);
                ring(p,radius*sx,color,1.6f,1,sz/sx);
                if(hazard)diamond(p,3.5f,color);
                else if(repair)cross(p,3,color);
                else ring(p,2,color,0);
                return;
            }
            V p=ground(at);
            float size=radius*v.scale(),ry=size*v.pitch;
            if(p.x+size<0||p.x-size>v.w||p.z+size<fieldRect.y||p.z-size>fieldRect.y+fieldRect.h)return;
            if(inside(at-V{radius,radius})&&inside(at+V{radius,radius}))
                ring(p,size,color,0,hazard?.15f:.05f,v.pitch);
            field(at,radius,color);
            if(preview){
                for(int i=0;i<4;++i){
                    V axis=unit(i*pi*.5f);
                    line(p+axis*6,p+axis*17,deep,5);line(p+axis*6,p+axis*17,color,2);
                }
                ring(p,3,color,0);
                return;
            }
            if(hazard){
                // Pulsing amber ticks sit just inside the exact terrain boundary.
                int count=clamp(int(size/4),12,72);
                for(int i=0;i<count;++i){
                    V d=unit(2*pi*i/count);
                    V outer=at+d*radius,inner=outer-d*min(1.5f,9/v.scale());
                    if(inside(outer))line(ground(inner),ground(outer),color,2.5f,.7f+.25f*sinf(now*4));
                }
            }else if(repair){
                for(int i=0;i<8;++i){
                    float phase=fmodf(now*.6f+i*.39f,1.f);
                    V q=at+unit(i*2.4f)*(radius*(.32f+.08f*(i%7)));
                    if(!inside(q))continue;
                    V up=ground(q)-V{0,phase*min(21.f,ry*.3f)};
                    float half=clamp(size*.06f,2.5f,5.f),fade=sinf(phase*pi);
                    line(up-V{half,0},up+V{half,0},color,2.3f,fade);
                    line(up-V{0,half},up+V{0,half},color,2.3f,fade);
                }
            }else{
                V axis=unit(now*1.8f);
                V last=p;
                for(int i=1;i<=32;++i){
                    V q=at+axis*(radius*i/32);
                    if(!inside(q))break;
                    V next=ground(q);
                    line(last,next,color,5,.14f);line(last,next,color,1.5f,.81f);
                    last=next;
                }
                ring(last,3,ice,0);
            }
            // Place timers clear of the center. Stack nearby passes on separate rows.
            constexpr float w=120,h=24;
            float left=clamp(p.x-w/2,5.f,v.w-w-5);
            float bottom=fieldRect.y+fieldRect.h-h-10,top=openField?10.f:116.f;
            float y=clamp(p.z+clamp(ry+5,25.f,90.f),top,bottom);
            float step=y>(top+bottom)/2?-h-3:h+3;
            for(size_t i=0;i<labels.size();++i){
                auto hit=std::find_if(labels.begin(),labels.end(),[&](const Timer& other){
                    return fabsf(other.box.x-left)<w+2&&fabsf(other.box.y-y)<h+2;
                });
                if(hit==labels.end())break;
                y=hit->box.y+step;
            }
            labels.push_back({{left,y,w,h},color,hazard?"Fallout":sat->name,
                (until-g.ticks)*dt,float(hazard?falloutSeconds:sat->seconds),hazard});
        };
        for(const auto& area:g.fallout)if(area.until>g.ticks)zone(area.p,area.until,nullptr);
        for(size_t i=0;i<passes.size();++i)
            if(passes[i].until>g.ticks)zone(passes[i].p,passes[i].until,&satelliteSpecs[i]);
        V cursor;
        if(a.aimingSatellite()&&a.satellitePosition(cursor))
            zone(cursor,0,&satelliteSpecs[int(a.satellitePick)]);
        // Draw last so the sweep, fills and boundary marks never cross a timer.
        for(const auto& label:labels){
            Rect b=label.box;
            box(b,deep,.95f,3);
            box({b.x,b.y+b.h-2,b.w*label.remaining/label.total,2},label.color);
            orbitalGlyph({b.x+15,b.y+11},label.color,label.hazard);
            text(b.x+31,b.y+11,label.name,13,label.color,2,52);
            text(b.x+83,b.y+11,num(ceilf(label.remaining))+"s",14,white,4,30,2);
        }
        if(!mini)dc->PopAxisAlignedClip();
    }
    void strikeMarkers(bool mini){
        auto& g=a.game;auto& v=a.v;
        auto marker=[&](V at,float seconds){
            bool incoming=seconds>0;
            Color color=incoming?red:gold;
            float pulse=.5f+.5f*cosf((g.time+a.acc)*2*pi);
            if(mini){
                float radius=nukeRadius*v.mini().w/v.area.W;
                V p=v.miniPoint(at);
                ring(p,radius,color,0,.18f+.21f*pulse);ring(p,radius,color,2);
                diamond(p,4,white);return;
            }
            V p=v.screen(at,g.nav.height(at)+.09f);
            float radius=v.scale()*nukeRadius;
            ring(p,radius,color,0,.055f+.04f*pulse,v.pitch);
            field(at,nukeRadius,color);
            ring(p,15+3*pulse,deep,4);ring(p,15+3*pulse,color,2);
            for(int i=0;i<4;++i){
                V d=unit(pi*.5f*i);line(p+d*9,p+d*26,deep,4);line(p+d*9,p+d*26,color,2);
            }
            if(incoming){
                if(seconds<1.6f){
                    float t=max(0.f,seconds-a.acc)/1.6f;
                    V head=p+V{.38f,-1}*(v.playHeight()*t);
                    V tail=head+V{.38f,-1}*105;
                    line(tail,head,red,11,.33f);line(tail,head,gold,4,.9f);
                    ring(head,10,gold,0,.4f);ring(head,5,white,0);
                }
                box({p.x-58,p.z+31,116,24},deep,.93f,3);
                center({p.x,p.z+43},"IMPACT   "+num(ceilf(seconds))+"s",13,red,2,114);
            }
        };
        for(int s=0;s<g.players;++s){
            auto& n=g.team[s].nuke;
            if(n.stage==NukeStage::Incoming)marker(n.target,n.remaining);
        }
        if(a.aimingNuke()){
            V point;
            if(a.strikePick==StrikePick::Confirm)marker(a.strikePoint,0);
            else if(a.strikePosition(point))marker(point,0);
        }
    }
    // Stack the active project and selected unit's orders down the same edge.
    float projectStatus(){
        auto& g=a.game;
        auto& n=g.team[0].nuke;
        float x=a.v.w-259,y=g.practice?324.f:g.career.enabled?139.f:99.f;
        if(g.career.enabled)y=orbitPanel(y);
        if(g.pact.active(g.ticks)){
            btn({x,y,244,32},DiplomacyOpen,"Ceasefire    "+playerName(g.pact.side)+"    "+duration(ceilf((g.pact.until-g.ticks)*dt)),
                "Ctrl+D    Open diplomacy",true);y+=39;
        }
        if(g.relay>=0){cacheStatus(x,y);y+=48;}
        if(g.convoy.enabled){
            y=convoyCard(x,y);
            if(auto* e=a.first();e&&a.selected.size()==1&&e->k==Engineer&&showRoutes())y=carrierCard(x,y,*e);
        }
        for(int s=0;s<g.players;++s){
            auto& pending=g.team[s].nuke;
            if(pending.stage!=NukeStage::Incoming)continue;
            Rect card{x,y,244,58};
            box(card,0x311923,.96f,3);outline(card,red);
            text(x+14,y+17,"TACTICAL NUKE",14,red,2);
            text(x+161,y+17,duration(ceilf(pending.remaining)),16,white,3,69,2);
            text(x+14,y+37,"Click to view impact area",13,white,1);
            box({x,y+54,244*pending.remaining/nukeWarning,4},red);
            a.buttons.push_back({card,NukeWatch,"View the marked area. All sides take damage."});
            return y+card.h+8;
        }
        if(n.stage==NukeStage::Idle)return y;
        bool ready=n.stage==NukeStage::Ready,waiting=n.stage==NukeStage::Pending;
        float missing=ceilf(nukeCost-g.team[0].metal);
        Color c=ready?green:n.paused?red:gold;
        string label=waiting?(missing>0?"Need "+num(missing)+" M":"No power"):
            ready?"Ready":n.paused?"No power":duration(ceilf(n.remaining/g.rate()));
        if(auto core=g.get(n.core);core&&core->disabledUntil>g.ticks){label="Jammed";c=red;}
        Rect card{x,y,244,36};
        box(card,card.has(a.mouse)?0x204055:deep,.96f,3);
        text(x+12,y+16,"Tactical nuke    N",14,white,2);
        text(x+133,y+16,label,14,c,2,98,2);
        if(!waiting)box({x,y+33,244*(1-n.remaining/nukeSeconds),3},c);
        a.buttons.push_back({card,NukeFocus,"Select the Tech Core"});
        return y+card.h+8;
    }
    float supportStatus(float y){
        auto& g=a.game;
        const auto& t=g.team[0];
        float x=a.v.w-259;
        if(!g.fallout.empty()){
            const auto& area=g.fallout.back();
            Rect tag{x,y,244,31};
            Color amber=0xffa447;
            box(tag,tag.has(a.mouse)?0x573320:0x301f15,.97f,3);
            orbitalGlyph({x+17,y+15},amber,true);
            text(x+35,y+15,"Fallout",14,amber,2);
            text(x+101,y+15,"View    "+duration(ceilf((area.until-g.ticks)*dt)),13,white,2,130,2);
            a.buttons.push_back({tag,FalloutWatch,"View the latest zone. Mobile units on all sides take "+num(falloutDps)+" base damage per second."});
            y+=38;
        }
        if(!t.core&&t.satellites[0].ready<=g.ticks&&t.satellites[1].ready<=g.ticks)return y;
        for(int i=0;i<int(satelliteSpecs.size());++i){
            auto kind=Satellite(i);
            const auto& info=satelliteSpecs[i];
            const auto& pass=t.satellites[i];
            Rect card{x+i*125,y,119,51};
            float left=card.x;
            Color c=i?green:ice;
            bool live=pass.until>g.ticks,waiting=pass.ready>g.ticks;
            bool placing=a.aimingSatellite()&&a.satellitePick==kind;
            string block=g.satelliteBlock(0,kind);
            string label=std::to_string(info.cost)+" M    "+std::to_string(info.power)+" P";
            string hint=i?"Repair friendly units for "+std::to_string(info.seconds)+"s at "+num(orbitalRepairRate)+" HP/s.":
                "Reveal an area for "+std::to_string(info.seconds)+"s. Submarines still need normal spotting.";
            if(live){
                label="View   "+duration(ceilf((pass.until-g.ticks)*dt));
                hint="Click to center on your "+string(info.name)+" satellite.";
            }else if(waiting)label="Ready in "+num(ceilf((pass.ready-g.ticks)*dt))+"s";
            else if(t.coreTier<satelliteTier)label="Tier 2 Core";
            if(!live&&!block.empty())hint=block;
            if(placing){label="Choose area";hint="Click again to cancel. No metal spent.";}
            bool hot=card.has(a.mouse);
            box(card,hot?0x203947:deep,.97f,3);
            outline(card,placing?gold:live||hot?c:edge,1,placing?2.f:1.f);
            orbitalGlyph({left+17,y+15},c,false);
            text(left+32,y+15,info.name,14,c,2);
            text(left+85,y+15,i?"F7":"F6",13,white,4,24,2);
            center({left+59,y+35},label,13,live?c:placing?gold:block.empty()?white:muted,1,115);
            if(waiting){
                float fraction=live?(pass.until-g.ticks)*dt/info.seconds:1-(pass.ready-g.ticks)*dt/g.passCooldown(0,kind);
                box({left,y+48,119*clamp(fraction,0.f,1.f),3},live?c:dim);
            }
            a.buttons.push_back({card,ReconPass+i,hint});
        }
        return y+59;
    }
    void satellitePanel(float y){
        auto kind=a.satellitePick;
        const auto& info=satelliteSpecs[int(kind)];
        Color c=kind==Satellite::Recon?ice:green;
        float w=a.v.w;
        box({253,y,3,106},c);
        orbitalGlyph({283,y+28},c,false);
        text(305,y+27,string(info.name)+" satellite",21,white,2);
        text(274,y+57,std::to_string(info.cost)+" metal    /    "+std::to_string(info.power)+" power",15,c,2);
        text(274,y+82,std::to_string(info.seconds)+"s active    /    "+std::to_string(a.game.passCooldown(0,kind))+"s cooldown",13,muted);
        text(566,y+26,"Click the battlefield or minimap to deploy",17,c,2);
        text(566,y+55,kind==Satellite::Recon?"Reveals units and buildings. Submarines still need normal spotting.":
            "Restores "+num(orbitalRepairRate)+" HP/s to your mobile units, including aircraft.",14,white,1,w-770);
        text(566,y+82,"Radius "+num(info.radius)+"    /    M for full map    /    Right-drag to pan",14,muted);
        btn({w-187,y+24,152,56},CancelPass,"Cancel    Esc","Cancel before paying");
    }
    void researchPanel(float y){
        auto& g=a.game;
        const auto& team=g.team[0];
        // Use the vacant left end of the command row. No extra map area
        // is claimed, including on screens with the minimum logical width.
        float step=min(211.f,(a.v.w-548-253)/float(rareSpecs.size()));
        const char* summary[]={"+20% radar and sonar","-20% satellite cooldown","-20% experimental reload"};
        for(int i=0;i<int(rareSpecs.size());++i){
            const auto& tech=rareSpecs[i];
            bool done=team.research[i];
            string error=g.researchRare(0,i,false);
            bool ready=error.empty()&&!done;
            Rect card{253+i*step,y,step-6,37};
            bool hot=card.has(a.mouse);
            Color c=done?green:ready?violet:muted;
            box(card,hot?0x28475a:done?0x143438:deep,.98f,2);
            outline(card,hot?white:ready||done?c:edge);
            text(card.x+7,y+10,"F"+num(i+3)+"   "+tech.name,12,c,2,card.w-75);
            text(card.x+card.w-66,y+10,done?"Active":num(team.rareEarths)+" / "+num(tech.cost)+" RE",12,c,2,59,2);
            string detail=!done&&team.coreTier<=i?"Needs Tech Core "+num(i+1):summary[i];
            text(card.x+7,y+25,detail,12,ready?white:muted,1,card.w-12);
            float fill=done?1.f:min(1.f,float(team.rareEarths)/tech.cost);
            if(fill>0)box({card.x+1,y+35,(card.w-2)*fill,2},done?green:violet);
            string hint=string(tech.effect)+"    /    ";
            if(done)hint+="Active for this battle";
            else hint+="Costs "+num(tech.cost)+" RE    /    "+(ready?"Buy once for your team":error);
            a.buttons.push_back({card,RareResearch+i,hint});
        }
    }
    void nukePanel(Entity& e,float x,float y){
        auto& g=a.game;auto& n=g.team[0].nuke;
        string cost=std::to_string(nukeCost)+" metal";
        string power=std::to_string(nukePower)+" power";
        float width=a.v.w-x-30;
        if(e.disabledUntil>g.ticks&&n.stage!=NukeStage::Incoming){
            text(x,y+36,"Tech Core jammed    /    "+num(ceilf((e.disabledUntil-g.ticks)*dt))+"s",17,red,2);
            text(x,y+67,"Queued work resumes automatically.",14,muted);
        }else if(n.stage==NukeStage::Idle){
            auto why=g.nukeBlock(e);
            bool wait=why.empty()&&g.team[0].metal<nukeCost;
            btn({x,y+24,204,58},NukeBuild,wait?"Queue tactical nuke":"Build tactical nuke",
                why.empty()?"Starts when funded. Losing this Tech Core loses the project.":why,why.empty(),16);
            text(x+226,y+34,cost+"    /    "+power+"    /    "+duration(ceilf(nukeSeconds/g.rate())),16,white,2,width-226);
            text(x+226,y+67,wait?"Queue now. Starts with "+num(ceilf(nukeCost-g.team[0].metal))+" more metal.":
                why.empty()?"One use. The grid powers construction only.":why,14,wait||!why.empty()?gold:muted,1,width-226);
        }else if(n.stage==NukeStage::Incoming||n.core!=e.id){
            bool active=n.stage==NukeStage::Incoming;
            btn({x,y+24,204,58},active?NukeWatch:NukeFocus,active?"View impact area":"Find active core");
            text(x+226,y+37,"Tactical nuke",17,gold,2);
            text(x+226,y+66,active?"Impact in "+num(ceilf(n.remaining))+"s. Friendly fire is on.":"One project at a time across all Tech Cores.",14,muted);
        }else if(n.stage==NukeStage::Pending){
            float missing=ceilf(nukeCost-g.team[0].metal);
            text(x,y+32,"Tactical nuke    /    Pending",17,gold,2);
            text(x,y+68,missing>0?"Waiting for "+num(missing)+" more metal":"Waiting for "+power+" to be free",14,white,1,width-190);
            btn({x+width-175,y+25,166,55},NukeCancel,"Cancel pending","No metal or power has been spent.");
        }else if(n.stage==NukeStage::Building){
            string refund=num(floorf(nukeCost*n.remaining/nukeSeconds))+" metal";
            text(x,y+30,n.paused?"Tactical nuke    /    Paused":"Tactical nuke    /    "+duration(ceilf(n.remaining/g.rate())),16,n.paused?red:gold,2);
            box({x,y+49,width-199,5},edge);box({x,y+49,(width-199)*(1-n.remaining/nukeSeconds),5},gold);
            text(x,y+76,n.paused?"Resume with "+power+" available.":power+" reserved during construction",14,muted,1);
            btn({x+width-175,y+25,166,55},NukeCancel,"Cancel project","Refund "+refund);
        }else if(!a.aimingNuke()){
            btn({x,y+24,204,58},NukeAim,"Choose target","Preview the impact area before confirming.",true,16);
            text(x+226,y+34,"Tactical nuke ready",17,green,2);
            text(x+226,y+67,num(nukeWarning)+"s warning    /    Radius "+num(nukeRadius)+"    /    "+num(falloutSeconds)+"s fallout    /    Friendly fire",14,muted);
        }else{
            bool locked=a.strikePick==StrikePick::Confirm;
            text(x,y+33,locked?"Target marked":"Click a point on the battlefield",17,gold,2);
            string hint="Right-drag to pan. Click to preview.";
            if(locked){
                int risk=0;
                for(auto& ally:g.all)if(!ally.side&&ally.active()&&dist(ally.p,a.strikePoint)<nukeRadius)++risk;
                hint=risk?std::to_string(risk)+" at risk from friendly fire. Click to retarget.":"Friendly fire. Click the map to retarget.";
                btn({x+width-322,y+24,164,58},NukeConfirm,"Confirm launch","Cannot be recalled. Impact in "+num(nukeWarning)+"s, then "+num(falloutSeconds)+"s of fallout.",true,16);
            }
            text(x,y+66,hint,14,locked?red:muted,1,width-331);
            btn({x+width-144,y+24,139,58},NukeBack,"Cancel    Esc","Keep the tactical nuke ready");
        }
    }
#include "passenger_paint.h"
    void cargoPanel(Entity& e,float top){
        auto& g=a.game;
        int aboard=g.cargoCount(e),reserved=g.cargoCount(e,true);
        box({15,top,335,101},deep,.96f,3);
        text(28,top+21,string(e.k==LandingShip?"CARRIER    ":"DROPSHIP    ")+std::to_string(aboard)+" / "+std::to_string(e.seats())+" aboard",13,ice,2);
        for(int i=0;i<e.seats();++i)box({28+156.f*i/e.seats(),top+37,156.f/e.seats()-5,5},i<aboard?green:i<reserved?gold:edge);
        if(reserved<e.seats()&&(e.loading||(!e.fetch&&!aboard&&!e.inbound())))
            btn({190,top+9,148,35},LoadNearby,"Load nearby   U","Pick up the closest eligible idle land vehicles within 30 units.",true,13);
        else text(192,top+23,reserved==e.seats()?"All seats reserved":e.fetch?"Auto pickup":"Busy",13,gold,2);
        string status=e.fetch?"Flying to waiting passengers":e.returning?"Returning from delivery":
            reserved>aboard?"Picking up "+std::to_string(reserved-aboard)+" more":
            aboard?"Passengers aboard":e.k==LandingShip?"Ramp ready":e.orders.empty()?"Auto-ferry ready":"Following orders";
        if(aboard&&reserved==aboard){
            Cargo seats;
            for(auto& unit:g.all)if(unit.carrier==e.id&&unit.hp>0)seats.push_back(unit.k);
            status=passengerList(seats);
        }
        if(status.size()>42)text(28,top+60,status,12,white,1,305,0,true,32);
        else text(28,top+62,status,14,white,1,305);
        text(28,top+83,e.wave?"Waiting for the rest of the group.":e.loading?(e.hasDrop?"Landing set. Right-click to change it.":"Right-click land or a base to unload."):
            aboard?"Automatic delivery in progress.":e.k==LandingShip?"U loads nearby units. Right-click dry land.":"Send land units to an island for pickup.",13,muted);
        a.buttons.push_back({{15,top,335,101},0,"Green seats are aboard. Gold seats are reserved."});
    }
    void wavePanel(float top){
        int shown=0;
        for(auto& wave:a.game.waves){
            if(top+50>a.v.h-278||shown==3)break;
            float eta=0;bool paused=false;
            for(auto& slot:wave.slots)if(!slot.member)if(auto* site=a.game.get(slot.producer)){
                eta=max(eta,a.game.queueSeconds(*site,slot.index+1));
                paused|=!a.game.producing(*site)||site->reboot>0;
            }
            box({15,top,320,48},deep,.95f,2);
            string goal=wave.order.beacon>=0?"Base "+string(1,char('A'+wave.order.beacon)):"Marker";
            text(28,top+15,"Group "+std::to_string(wave.id)+"    /    "+goal,14,white,2);
            text(165,top+15,std::to_string(wave.ready)+" / "+std::to_string(wave.total)+" ready",13,ice,2,156,2);
            text(28,top+34,paused?"Production paused":"Auto-send in ~"+duration(ceilf(eta)),12,paused?gold:green,1);
            if(!shown&&a.game.waves.size()>1)text(195,top+34,std::to_string(a.game.waves.size())+" groups",12,muted,1,126,2);
            ++shown;top+=53;
        }
    }
    #include "type_paint.h"
    float tierPanel(Entity& e,float top){
        auto& g=a.game;
        auto abilities=[&](int tier)->string{
            int step=tier-1;
            auto n=[](int value){return std::to_string(value);};
            string speed=decimal(1+.5f*step)+"x training";
            if(e.experimental){
                if(e.k==Factory)return "One experimental slot    /    10 power";
                if(e.k==Arty)return "320 peak damage    /    "+decimal(g.reloadDelay(e),1)+"s reload";
                return "620 shield    /    Protects allies within 10";
            }
            if(trainedUnit(e.k)){
                string hull=n(100+10*step)+"% HP, ";
                if(e.k==Engineer)return hull+n(100+12*step)+"% work and repair speed";
                if(e.k==Ferry)return hull+n(100+12*step)+"% flight speed";
                if(e.k==ShieldPack)return hull+n(100+20*step)+"% shield, +"+n(step)+" radius";
                return hull+n(100+8*step)+"% weapon damage";
            }
            switch(e.k){
            case HQ:return n(6+3*step)+" power, "+speed+", tier "+n(tier)+" buildings";
            case Mine:return decimal((e.wet?3:2)*(1+tier)*g.rate())+" metal per second";
            case Power:return "+"+n(12+6*step)+" grid capacity";
            case Field:return speed+", repairs "+n(19+7*step)+" HP/s";
            case Factory:case Yard:return speed+" at this site";
            case Core:return step?"+"+n(10*step)+"% training, +"+n(25*step)+"% construction":"Unlocks advanced units";
            case Radar:return "Radar "+decimal(a.game.radarReach(tier))+"    /    Sonar "+decimal(a.game.sonarReach(tier));
            case Jammer:return "Jammer radius "+decimal(jammerRadius(tier));
            case Depot:return n(19+7*step)+" HP/s within "+n(9+2*step)+" units";
            case ShieldHub:return n(600+300*step)+" shield, radius "+n(14+3*step)+", +"+n(40+10*step)+"/s";
            default:return n(100+25*step)+"% base damage";
            }
        };
        auto group=g.upgradeGroup(e,false);
        bool bulk=group.sites>1&&(group.count||group.pending);
        Rect panelBox{15,top,342,bulk?159.f:121.f};
        box(panelBox,deep,.96f,3);
        text(28,top+18,"TIER  "+std::to_string(e.tier)+" / 3",13,ice,2);
        bool damaged=!e.mobile()&&e.hp<e.type().hp;
        text(112,top+18,e.title(),14,white,2,damaged?143.f:230.f,2);
        if(damaged)btn({263,top+6,82,24},RepairSite,"Repair",
            "Send the nearest idle engineer. Restores "+num(engineerRepairRate)+" HP/s for free.",false,13);
        text(28,top+42,abilities(e.tier),13,white,1,314);
        if(e.tier<3){
            string block=g.upgradeBlock(e);
            string next=e.k==Turret?(e.tier==1?"Medium":"Heavy"):"Tier "+std::to_string(e.tier+1);
            text(28,top+63,next+"    "+abilities(e.tier+1),13,gold,1,318);
            int missing=int(ceilf(e.upgradeCost()-g.team[0].metal));
            int cost=g.career.enabled?crystalCost(e):0;
            int shortage=cost-g.team[0].crystals;
            bool wait=block.empty()&&(missing>0||shortage>0);
            string caption=string(wait?"Queue":"Upgrade")+"    "+std::to_string(e.upgradeCost())+" M";
            if(cost)caption=(wait?"Queue  ":"Tier up  ")+std::to_string(e.upgradeCost())+"M  "+std::to_string(cost)+"C";
            string hint=block.empty()?"Upgrading restores full HP. Training progress is preserved.":block;
            string status=block.empty()?"Ready   /   Full heal":block;
            if(wait)status="Need "+std::to_string(missing)+" more metal";
            if(e.upgradePending){
                btn({27,top+80,155,31},CancelUpgrade,"Cancel pending","Remove this unpaid upgrade.",false,13);
                if(wait)status="Waiting for "+std::to_string(missing)+" metal";
            }else btn({27,top+80,155,31},Upgrade,caption,hint,block.empty(),13);
            if(wait&&shortage>0)status="Need "+std::to_string(shortage)+" more crystal"+(shortage==1?"":"s");
            text(193,top+96,status,12,wait?gold:block.empty()?green:muted,1,158);
        }else{
            if(e.k==Factory&&!e.experimental){
                auto block=g.convertFactory(e,false);
                btn({27,top+58,317,32},ConvertFactory,"Convert to experimental     1800 M   +8 P",
                    block.empty()?"Permanently replace normal production with Skyfall and Bastion.":block,block.empty(),13);
                text(28,top+103,block.empty()?"Replaces standard production permanently.":block,12,block.empty()?gold:muted,1,317);
            }else text(28,top+73,"Maximum tier",15,green,2);
            if(e.k==Core)text(28,top+97,"Only the strongest active core grants speed.",12,muted);
        }
        if(bulk){
            if(group.count){
                string title="Upgrade all ("+std::to_string(group.count)+")    "+std::to_string(group.cost)+" M";
                if(group.crystals)title="All ("+std::to_string(group.count)+")    "+std::to_string(group.cost)+"M   "+std::to_string(group.crystals)+"C";
                btn({27,top+118,189,31},UpgradeAll,title,"Upgrade this type across the map. Unpaid upgrades wait for resources.",false,13);
            }else text(28,top+133,"Upgrades pending",13,gold,2);
            if(group.pending)
                btn({223,top+118,122,31},CancelUpgrades,"Cancel all ("+std::to_string(group.pending)+")",
                    "Cancel pending upgrades of this type across the map.",false,13);
            else{
                bool shortfall=g.team[0].metal<group.cost||g.team[0].crystals<group.crystals;
                text(226,top+133,shortfall?"Queues the rest":"All ready",12,shortfall?gold:green,1,119);
            }
        }
        a.buttons.push_back({panelBox,0,e.k==Core?"The strongest active core sets the speed of your entire base.":"Upgrade your HQ first to unlock the next tier."});
        return top+panelBox.h+8;
    }
    void orders(float y0){
        auto& g=a.game;
        auto ids=a.idleUnits();
        int count=int(ids.size()),pages=max(1,(count+App::idleRows-1)/App::idleRows);
        a.idlePage=clamp(a.idlePage,0,pages-1);
        auto* e=a.first();
        bool paired=e&&e->partner&&(a.selected.size()==1||(a.selected.size()==2&&a.chosen(e->partner)));
        bool showPair=e&&!a.planner.open()&&!a.build&&(paired||(a.selected.size()==2&&e->mobile()));
        btn({15,74,showPair?106.f:122.f,33},IdlePanel,"Idle   "+std::to_string(count)+"     I",
            "Idle units include the walking HQ. Press I to select the next one.",a.idleOpen);
        btn({showPair?129.f:145.f,74,showPair?113.f:137.f,33},OpenTemplates,"Templates   T","Stamp a base or queue a saved unit mix",a.planner.open());
        if(!g.practice&&!a.school.active()){
            auto& run=g.opener;
            string title=run.active?"Auto  "+std::to_string(run.done)+"/"+std::to_string(run.plan.size()):"Profile";
            btn({showPair?250.f:290.f,74,112,33},ProfilePanel,title+"   O",run.used?run.status:"Learn or run your opening",run.active,13);
        }
        if(showPair)
            btn({a.game.practice?250.f:370.f,74,102,33},Pair,paired?"Unpair   L":"Pair   L",
                paired?"Release both units. The leader keeps its orders.":"Link two allies. Lead with the first or the one with orders.",paired);
        if(!a.idleOpen){
            float row=a.completed.empty()?114.f:154.f;
            if(g.teams&&!g.practice){
                btn({15,row+40,122,31},AllyFocus,"Ally HQ    F8","Cycle allies. Ctrl+F8 calls up to six of their units to the cursor.",false,13);
                btn({145,row+40,160,31},AllyToggle,g.allyAuto?"AI on    Shift+F8":"AI off    Shift+F8","Pause or resume allied orders. Current orders finish.",g.allyAuto,13);
                btn({313,row+40,124,31},OrdersOpen,"Orders   Ctrl+F","Assign allied jobs, inspect progress and protect a spending reserve.",false,13);
            }
            btn({15,row,122,33},Armies,"Groups    F","Save groups, set formations and manage field officers");
            if(!g.practice)btn({145,row,137,33},SpaceOpen,"Orbit   Ctrl+O","Open the orbital station");
            if(!g.practice&&!a.school.active()&&!g.opener.used&&!g.voyage.active())
                btn({290,row,112,33},SetupLive,"Run setup","Start your saved opening once    /    Ctrl+Enter",false,13);
        }
        if(!a.completed.empty()){
            int n=int(a.completed.size());
            auto* unit=g.get(a.completed.begin()->first);
            string what=n==1&&unit?unit->title():std::to_string(n)+" units";
            Rect b{a.idleOpen?249.f:15.f,114,255,33};
            box(b,b.has(a.mouse)?0x245141:panel,.97f,3);
            box({b.x,b.y,3,b.h},green);
            bool drop=n==1&&unit&&transport(unit->k)&&unit->loading&&!unit->hasDrop;
            center({b.x+127,b.y+16},drop?(unit->k==LandingShip?"Loaded carrier ready    /    Select":"Loaded drop ready    /    Select"):"Orders done    /    "+what,14,green,2,245);
            a.buttons.push_back({b,Finished,"Select units that just finished their orders"});
        }
        if(a.idleOpen){
            int start=a.idlePage*App::idleRows;
            int rows=min(count-start,App::idleRows);
            float bottom=146+max(1,rows)*33.f;
            Rect bg{15,113,226,bottom-105+(pages>1?35:0)};
            box(bg,deep,.97f,3);
            text(27,131,"IDLE UNITS",12,muted,2);
            text(132,131,"SELECT",11,ice,2,95,2);
            if(!count)text(27,161,"All units busy",14,white);
            for(int i=0;i<rows;++i){
                auto* b=g.get(ids[start+i]);
                Rect row{22,146+33.f*i,212,30};
                bool active=a.chosen(b->id);
                box(row,row.has(a.mouse)?0x28475a:active?0x15394a:panel);
                text(row.x+8,row.y+15,b->loading?(b->k==LandingShip?"Loaded carrier":"Loaded drop"):b->title(),14,active?ice:white,1,150);
                text(row.x+156,row.y+15,"#"+std::to_string(b->id),13,muted,4,48,2);
                a.buttons.push_back({row,IdleUnit+b->id,"Select and center this unit"});
            }
            if(pages>1){
                if(a.idlePage)btn({22,bottom+3,59,28},IdlePrevPage,"Prev","",false,13);
                center({128,bottom+17},std::to_string(a.idlePage+1)+" / "+std::to_string(pages),13,muted);
                if(a.idlePage+1<pages)btn({175,bottom+3,59,28},IdleNextPage,"Next","",false,13);
            }
            a.buttons.push_back({bg,0,"I    Cycle through idle units"});
        }
        float top=(a.completed.empty()?154.f:194.f)+(g.teams&&!g.practice?40.f:0.f);
        bool details=!a.idleOpen&&!a.build&&!a.planner.open()&&!a.aimingNuke()&&!a.aimingSatellite();
        if(details)top=unitTypes(top);
        // Keep outpost I and the eastern passes clear on a compact full map.
        // Unit details return as soon as the player zooms back in.
        if(a.aimingSatellite()||(a.v.overview()&&g.beacons.size()>5))return;
        if(details){
            bool teaching=a.school.active()&&a.school.id()!=29&&a.school.id()!=25;
            // At full zoom keep the expansion seams visible beside the research controls.
            bool surveying=e&&g.rareEnabled()&&a.v.overview()&&(e->k==Core||e->k==Mine);
            if(e&&e->up()&&e->upgradeable()&&a.selected.size()==1&&!teaching&&!surveying){
                top=tierPanel(*e,top);
            }
            if(e&&e->up()&&transport(e->k)&&!e->partner&&a.selected.size()==1){
                cargoPanel(*e,top);top+=110;
            }
            if(!g.waves.empty())wavePanel(top+(e&&e->k==Leviathan&&a.selected.size()==1?110.f:0.f));
        }
        if(e&&e->k==Leviathan&&e->up()&&details&&a.selected.size()==1){
            int aboard=g.deckCount(*e),inbound=g.deckCount(*e,true)-aboard;
            Rect deck{15,top,338,101};
            box(deck,deep,.95f,3);
            text(27,top+23,"FLIGHT DECK    "+std::to_string(aboard)+" / "+std::to_string(deckCapacity),13,ice,2);
            if(inbound)text(160,top+23,"+"+std::to_string(inbound)+" in",13,gold,2);
            if(aboard)btn({215,top+7,130,31},LaunchAll,"Launch all   J","Launch and select all aircraft",true,13);
            if(!aboard)text(26,top+67,inbound?"Aircraft approaching the moving deck":"Select aircraft and right-click the Leviathan.",14,muted);
            int index=0;
            for(int i=0;i<6;++i){
                int n=0;
                for(auto& plane:g.all)if(plane.hp>0&&plane.carrier==e->id&&plane.k==deckTypes[i])++n;
                if(n){
                    btn({24+163.f*(index%2),top+43+28*(index/2),158,25},LaunchType+i,
                        string(spec[deckTypes[i]].name)+"  "+std::to_string(n),"Launch and select this type of aircraft",false,12);
                    ++index;
                }
            }
            a.buttons.push_back({deck,0,"Aircraft on deck travel with the Leviathan and repair while aboard."});
        }
        if(e&&e->escort)e=g.get(e->partner);
        if(!e||!e->mobile()||a.build||a.planner.open()||e->orders.empty())return;
        float x=a.v.w-241;
        int total=int(e->orders.size()),rows=min(5,total);
        while(rows>1&&y0+42+rows*28+(total>rows?24:0)>a.v.h-View::bottom)--rows;
        Rect bg{x,y0,226,42+rows*28.f+(total>rows?24:0)};
        box(bg,deep,.93f,3);
        text(x+12,y0+18,a.selected.size()>1?"UNIT #"+std::to_string(e->id):"ORDERS",12,muted,2);
        text(x+102,y0+18,std::to_string(total)+" LEFT",12,ice,2,110,2);
        for(int i=0;i<rows;++i){
            const auto& o=e->orders[i];
            string name=o.patrol?(total==1?"Hold":"Patrol"):"Move";
            auto* b=g.get(o.focus);
            if(o.pulse>=0)name=o.stasis?"Stasis":pulseName(g.waterTile(o.p));
            else if(o.recover)name=o.focus?"Hijack":o.recover<0?"Reclaim site":"Recover wreck";
            else if(o.planned!=MeshCount)name=spec[o.planned].name;
            else if(o.beacon>=0)name="Secure beacon "+string(1,char('A'+o.beacon));
            else if(o.focus&&(!b||(b->side&&b->sight!=2)))name="Last position";
            else if(b){
                if(o.pickup)name="Board ";
                else if(o.landing)name="Land on ";
                else if(b->side)name="Engage ";
                else if(o.construction)name="Build ";
                else if(o.repair)name="Repair ";
                else if(!b->mobile())name="Visit ";
                else if(e->k==Engineer&&b->mobile()&&b->hp<b->type().hp)name="Repair ";
                else name=i==total-1?"Follow ":"Meet ";
                name+=b->title();
            }
            float y=y0+48+i*28.f;
            if(!i)box({x+6,y-13,214,26},0x15394a);
            text(x+14,y,std::to_string(i+1),14,ice,4);
            text(x+36,y,name,14,o.repair?green:i?muted:white,1,o.planned!=MeshCount?117.f:184.f);
            if(o.pulse>=0)
                text(x+153,y,o.pulse>0?num(o.pulse*100/pulseSeconds)+"%":num(pulseCost)+" M",13,gold,2,58,2);
            else if(o.planned!=MeshCount)
                text(x+153,y,num(spec[o.planned].cost)+" M",13,gold,2,58,2);
            else if(!o.focus&&o.beacon<0)
                text(x+105,y,num(o.p.x)+", "+num(o.p.z),13,muted,4,105,2);
        }
        if(total>rows)text(x+14,bg.y+bg.h-17,"+ "+std::to_string(total-rows)+" more",13,muted);
        a.buttons.push_back({bg,0,"Q    Append orders       /       X    Clear the selection's orders"});
    }
    void accessGuide(int index){
        auto& g=a.game;auto& v=a.v;
        const auto& b=g.beacons[index];
        auto reach=a.selectionReach(b.p,Beacon::radius);
        string letter(1,char('A'+index));
        float width=418,height=reach.count()?320.f:268.f;
        float x=a.mouse.x<v.w*.5f?a.mouse.x+38:a.mouse.x-width-38;
        if(v.mini().has(a.mouse))x=254;
        float y=clamp(a.mouse.z-85,106.f,v.h-View::bottom-height-49);
        if(a.school.active()&&a.school.id()!=29)y=max(y,min(214.f,v.h-View::bottom-height));
        box({x,y,width,height},deep,.98f,3);
        outline({x,y,width,height},edge);box({x,y,3,height},ice);
        diamond({x+30,y+25},14,teamColor(b.owner));
        center({x+30,y+25},letter,14,white,2);
        text(x+55,y+25,g.nav.island(b.p)?"Island access":"Base access",18,white,2);
        string owner=b.owner<0?"Neutral":playerName(b.owner)+
            (b.scoring()?(g.nav.frontier()?"   +1/s":"   holding"):"   paused");
        text(x+235,y+25,owner,14,teamColor(b.owner),2,166,2);
        string strength="In ring     You  "+std::to_string(b.weight[0]);
        for(int s=1;s<g.players;++s)strength+="      "+playerName(s)+"  "+std::to_string(b.weight[s]);
        text(x+18,y+54,strength,13,white,1);
        box({x+17,y+72,width-34,1},edge);
        text(x+18,y+90,"FROM HOME    /    CAPTURE STRENGTH",12,muted,2);
        text(x+282,y+90,"ROUTE",12,muted,2);
        int row=0;
        auto lineOf=[&](Kind k,string label){
            V home=spec[k].domain==Sea?g.harbor[0]:g.nav.home(0);
            auto route=g.access(k,home,b.p,Beacon::radius);
            float at=y+112+21*row++;
            text(x+18,at,label,13,route==Access::Blocked?dim:white,1,260);
            text(x+282,at,route==Access::Direct?"Direct":route==Access::Ferry?"Auto-ferry":
                route==Access::Support?"Cannot contest":"No route",13,
                route==Access::Direct?green:route==Access::Ferry?gold:route==Access::Support?ice:dim,2,128);
        };
        auto item=[](Kind k,string name){return name+" "+std::to_string(captureWeight(k));};
        lineOf(Raider,item(Raider,"Hover-raider"));
        lineOf(Engineer,item(Engineer,"Engineer")+"   "+item(ShieldPack,"Shield carrier")+"   "+item(Leviathan,"Leviathan"));
        lineOf(Tank,item(Tank,"Tank")+"   "+item(Truck,"Flak truck")+"   "+item(Arty,"Artillery"));
        lineOf(Behemoth,item(Behemoth,"Behemoth"));
        lineOf(Boat,item(Boat,"Boat")+"   "+item(Cruiser,"Cruiser")+"   "+item(Sub,"Sub")+"   "+item(Ship,"Dreadnought"));
        if(!g.stationary)lineOf(HQ,item(HQ,"Command mech"));
        lineOf(Jet,"All aircraft, including Tempest   0");
        if(reach.count()){
            box({x+15,y+height-87,width-30,50},panel);
            text(x+24,y+height-72,"Selected     "+std::to_string(reach.direct)+" direct     "+std::to_string(reach.lift)+
                " by lift     "+std::to_string(reach.air)+" air     "+std::to_string(reach.blocked)+" blocked",13,white,2,378);
            text(x+24,y+height-51,"Strength    "+std::to_string(reach.directWeight)+" direct    +"+
                std::to_string(reach.liftWeight)+" after landing",13,ice,2,376);
        }
        text(x+18,y+height-18,a.planner.dispatch?(reach.blocked?"Change the mix or choose a reachable destination.":"Click to send the finished group here."):reach.lift?
            (g.find(0,Ferry)?"Right-click to land here. Four seats per trip.":"Train a dropship at an airfield for auto-pickup."):
            "Right-click to send units. Aircraft cannot capture.",13,gold,1,390);
    }
    void counterHint(float x,float top,const string& hint){
        box({x+16,top,298,1},edge);
        text(x+16,top+15,"COUNTER",11,gold,2);
        text(x+16,top+42,hint,13,white,1,298,0,true);
    }
    bool battlePreview(){
        auto* target=a.hoverTarget();
        if(!target)return false;
        auto hint=a.game.counters(*target);
        if(hint.empty())return false;
        auto odds=a.game.estimate(a.selected,*target);
        auto& v=a.v;
        auto bounty=a.game.bountyFor(0,*target);
        float width=330,height=(odds.chance<0?127.f:211.f)+(bounty.metal?29:0);
        auto showBounty=[&](float x,float y){
            if(!bounty.metal)return;
            float bottom=y+height;
            box({x+16,bottom-31,298,1},edge);
            string label=transport(target->k)||target->k==Valkyrie?"Hull bounty":"Bounty";
            text(x+16,bottom-16,label+"    +"+num(bounty.metal)+" M",14,gold,2,155);
            text(x+163,bottom-16,bounty.xp?"+"+num(bounty.xp)+" combat XP":"Combat XP capped",13,ice,2,151,2);
        };
        float gap=clamp(target->type().size*v.scale()+22,48.f,110.f);
        float left=a.mouse.x-width-gap,right=a.mouse.x+gap;
        float x=a.mouse.x<v.w*.5f?right:left;
        float y=clamp(a.mouse.z-57,96.f,v.h-View::bottom-height-12);
        if(odds.chance<0){
            auto tint=teamColor(target->side);
            box({x,y,width,height},deep,.97f,4);
            outline({x,y,width,height},edge);box({x,y,3,height},tint);
            text(x+16,y+19,target->title(),16,white,2,204);
            text(x+222,y+19,num(ceilf(target->hp))+" HP",14,tint,2,92,2);
            string roles=targetLabel(target->k,target->wet);
            if(targets(target->k,target->wet))roles=(flagship(target->k)?"Simultaneous    ":"Targets    ")+roles;
            text(x+16,y+42,roles,13,muted,1,298);
            counterHint(x,y+59,hint);showBounty(x,y);
            return false; // Preserve contextual orders and notices along the bottom.
        }
        if(auto* ally=a.game.get(odds.addId)){
            V pos=v.screen(ally->p,a.game.nav.height(ally->p)+airY(ally->k));
            if(pos.z>View::top+16&&pos.z<v.h-View::bottom-16){
                float radius=max(15.f,v.scale()*ally->type().size+5);
                if(left>16&&right+width<v.w-16&&fabsf(pos.x-x-width*.5f)<width*.5f+radius)
                    x=x==right?left:right;
                ring(pos,radius,ice,2,.9f,v.pitch);
                V tag=pos-V{0,max(25.f,v.scale()*2.2f)};
                if(tag.z>View::top+12){ring(tag,10,ice,0);center(tag,"G",13,deep,2);}
            }
        }
        Color tint=odds.chance<35?red:odds.chance<65?gold:green;
        box({x,y,width,height},deep,.97f,4);
        outline({x,y,width,height},edge);box({x,y,3,height},tint);
        text(x+16,y+20,target->title(),16,white,2,206);
        text(x+222,y+20,"WIN EST.",11,muted,2,92,2);
        string nearby=std::to_string(odds.nearby)+" nearby";
        text(x+16,y+43,num(ceilf(target->hp))+" HP    /    "+nearby+" visible rivals",13,muted,1,225);
        text(x+238,y+45,std::to_string(odds.chance)+"%",24,tint,3,76,2);
        box({x+16,y+62,298,4},edge);
        if(odds.chance)box({x+16,y+62,2.98f*odds.chance,4},tint);
        string count=std::to_string(odds.able)+" of "+std::to_string(a.selected.size())+" can engage";
        text(x+16,y+83,count,13,odds.able?white:red,1);
        text(x+181,y+83,domainLabel(a.game.targetClass(*target)),12,muted,2,133,2);
        if(odds.extra!=MeshCount){
            auto& extra=spec[odds.extra];
            if(odds.addId){
                text(x+16,y+106,string("G   Add idle ")+extra.name,14,ice,2,238);
            }else{
                string site=extra.domain==Sea?"Naval yard":extra.domain==Air?"Airfield":"Land factory";
                text(x+16,y+106,"+1 "+string(extra.name)+"   /   "+site,13,ice,2,240);
            }
            text(x+256,y+106,std::to_string(odds.improved)+"%",15,green,2,58,2);
        }else text(x+16,y+106,odds.chance?"Right-click to engage":"No available reinforcement",14,ice,2,294);
        text(x+16,y+128,"Estimate at contact. Hidden units can change it.",12,muted,1,302);
        counterHint(x,y+143,hint);showBounty(x,y);
        return true;
    }
    void guide(){
        if(!a.game.practice)return;
        struct Page {const char *headline,*line1,*line2,*line3,*focus;int highlight;};
        static const Page pages[]={
            {"Find your base","You command cyan. Each beacon you hold",
             "earns metal. Right-drag to pan.","Scroll to zoom. M shows the whole map.","Find HQ",MapView},
            {"Train a builder","Select your HQ with H. Click Hover engineer",
             "below. Engineers can build on both land","and water. The walking HQ can build too.","Find HQ",Buy+Engineer},
            {"Earn more metal","Press E for your engineer, then B. Choose","Extractor and click the gold ore west of HQ.",
             "Watch your metal income rise at the top.","Find builder",Construct+Mine},
            {"Power your army","Press B and choose Power reactor. Place it",
             "on open land. It adds 12 power. At capacity,","new production waits. Your units stay active.","Find builder",Construct+Power},
            {"Open a factory","Press B, choose Land factory and click","clear ground near your base. Green marks",
             "a valid site. Use the speed button to hurry.","Find builder",Construct+Factory},
            {"Build your first tank","Press Z to select your factory. Click Main","battle tank below. Each tank uses 2 power.",
             "Quantities of 5 or 10 queue a batch.","Find factory",Buy+Tank},
            {"Chain two orders","Press Q. Right-click two spots on land.",
             "Press Q again to leave queue mode. Click","Orders done to find the tank or I to cycle idle.","Find tank",QueueMode},
            {"Pick a stance","Select Defense for 10% less hull damage",
             "or Attack for 10% more damage dealt.","Balanced restores the original values.","Find tank",DefenseMode},
            {"Take beacon A","With the tank selected, right-click the A","above the ring. Wait until it turns cyan.",
             "Greater capture strength wins. Ties stall.","Find beacon A",Jump},
            {"Ready for a match","Try more builds here or start fresh with","your chosen opponent. F1 opens the field",
             "manual. Space pauses the game.","Find HQ",0}
        };
        static_assert(sizeof(pages)/sizeof(*pages)==Ready+1);
        auto& p=pages[a.lesson];
        bool done=a.lessonDone();
        float x=a.v.w-365,y=74;
        Rect pane{x,y,350,242};
        box(pane,deep,.97f,4);
        text(x+17,y+22,"PRACTICE     /     "+std::to_string(a.lesson+1)+" OF "+std::to_string(Ready+1),12,ice,2);
        btn({x+236,y+8,103,28},Reset,"End practice","Return to deployment",false,12);
        for(int i=0;i<=Ready;++i)box({x+17+i*32.f,y+44,28,3},i<a.lesson?ice:i==a.lesson?gold:edge);
        text(x+17,y+70,p.headline,21,white,2);
        text(x+17,y+103,p.line1,14,white,1,320);
        text(x+17,y+125,p.line2,14,white,1,320);
        text(x+17,y+147,p.line3,14,white,1,320);
        string status=a.lesson==Orientation?"Practice has no time limit. The AI waits.":
            a.lesson==Ready?"Start match resets your practice base.":done?"Complete    /    Continue when ready":"Try it now or skip ahead";
        float progress=0;
        if(!done&&a.lesson>=FirstWorker&&a.lesson<=FirstTank){
            const Kind jobs[]={Engineer,Mine,Power,Factory,Tank};
            Kind job=jobs[a.lesson-FirstWorker];
            if(auto *site=a.game.find(0,job,false)){
                progress=site->progress;
                status=progress>0?"Building    "+num(progress*100)+"%":"Waiting for a builder";
            }else for(auto& factory:a.game.all)
                if(!factory.side&&!factory.queue.empty()&&factory.queue.front()==job){
                    progress=max(0.f,factory.built)/spec[job].seconds;
                    status=factory.job==Job::Metal?"Waiting for metal":factory.job==Job::Power?"Waiting for power":
                        "Training    "+num(progress*100)+"%";
                    break;
                }
        }
        text(x+17,y+177,status,13,done?green:progress?ice:muted,2);
        if(progress>0){
            box({x+151,y+175,182,4},edge);
            box({x+151,y+175,182*progress,4},ice);
        }
        btn({x+15,y+198,126,32},LessonFocus,p.focus,"Select and center the relevant unit",false,13);
        if(a.lesson>Orientation)btn({x+148,y+198,65,32},LessonBack,"Back","Previous step",false,13);
        bool end=a.lesson==Ready;
        btn({x+220,y+198,115,32},end?Start:LessonNext,end?"Start match":done?"Next":"Skip",
            end?"Start a new match with the selected AI":"Show the next lesson",done,14);
        a.buttons.push_back({pane,0,""});
        if(!done&&!progress){
            int target=p.highlight;
            if(a.lesson>=FirstMine&&a.lesson<=FirstFactory&&!a.build)target=Build;
            if(a.lesson==FirstBeacon){
                V pos=a.v.beaconLabel(a.game.beacons[0].p);
                if(pos.z>90&&pos.z<a.v.h-188&&pos.x<x-24)ring(pos,22+2*sinf(a.clock*4),white,2);
            }else for(auto& b:a.buttons)if(b.id==target)outline(b.rect,ice,1,2.5f);
        }
    }
    void layoutIcon(const Layout& plan,V at){
        if(plan.empty())return;
        float radius=1;
        for(auto& s:plan){
            auto d=footprint(s.k);
            radius=max(radius,max(fabsf(s.p.x)+d.x,fabsf(s.p.z)+d.z));
        }
        float scale=19/radius;
        for(auto& s:plan){
            auto d=footprint(s.k)*scale,c=at+s.p*scale;
            Color color=s.k==Power?gold:s.k==Depot?green:ice;
            Rect b{c.x-d.x,c.z-d.z,max(2*d.x,1.f),max(2*d.z,1.f)};
            box(b,color,.46f);outline(b,color);
        }
    }
    void gridControls(Planner& book,float left,float y,float span){
        float top=y-Planner::bar;
        Rect strip{253,top,a.v.w-268,Planner::bar};
        box(strip,deep,.98f);box({253,top,3,Planner::bar},ice);
        float middle=top+24;
        top+=7;
        text(left,middle,"Quantity",14,ice,2);
        const int counts[]={1,4,20,50};
        for(int i=0;i<4;++i)
            btn({left+70+44*i,top,39,34},GridOne+i,std::to_string(counts[i]),"Pick a quantity or type a number from 1 to 100",book.quantity==counts[i]);
        btn({left+253,top,34,34},GridLess,"-","One fewer building",false,18);
        center({left+312,middle},std::to_string(book.quantity),17,white,2,48);
        btn({left+337,top,34,34},GridMore,"+","One more building",false,18);
        if(book.brush==Mine)btn({left+383,top,135,34},BuildAllOre,"Build all  ("+std::to_string(book.deposits)+")",
            "Enter queues all open deposits across the map, including distant and contested areas. Pay on arrival.",true,14);
        else btn({left+383,top,109,34},GridSpacing,book.spaced?"Wide gaps":"Compact",
            book.spaced?"Click to pack buildings together":"Click for 8 extra map units between neighbors. Helps isolate reactors.",book.spaced);
        if(span>832){
            text(left+530,middle,spec[book.brush].name,14,white,2,span-758);
            text(left+span-228,middle,num((book.brush==Mine?int(a.preview.size()):book.quantity)*spec[book.brush].cost)+" M",14,gold,2,82,2);
        }
        btn({left+span-132,top,126,34},AddGrid,book.automatic()?"Near HQ":"Add "+std::to_string(book.quantity),
            book.automatic()?"Queue this order once around your HQ. Each site waits for metal.":"Add a grid to the sketch, or click the map to position it yourself.",true,15);
        a.buttons.push_back({strip,0,book.automatic()?"Type 1 to 100. Move over the map to preview a different area.":"Type a quantity. Add puts a grid below the previous group."});
    }
    void templates(Entity& e){
        auto& book=a.planner;
        float w=a.v.w,y=a.v.h-164,left=267,span=w-left-27;
        box({253,y,w-268,153},panel,.98f,4);
        box({253,y,3,153},ice);
        auto cost=[](const Layout& plan){
            float sum=0;
            for(auto& s:plan)sum+=spec[s.k].cost;
            return num(sum)+" M";
        };
        bool units=book.page==Page::Units;
        if(book.automatic()){
            gridControls(book,left,y,span);
            text(left,y+24,"Auto build",18,white,2);
            string info=a.issue.empty()?"Click an area or choose Near HQ. Sites start as metal arrives.":a.issue+". Try another area or a smaller order.";
            if(book.brush==Mine)info=!a.issue.empty()?a.issue:
                "Nearest "+std::to_string(a.preview.size())+" of "+std::to_string(book.deposits)+" open   /   Click map or HQ   /   Enter builds all";
            text(left+116,y+24,info,14,a.issue.empty()?ice:gold,1,span-374);
            btn({w-279,y+8,131,32},CrewStamp,book.crew?"Auto crew":"Solo builder",
                "Auto shares work and replaces lost builders. Solo keeps this batch with this engineer.",book.crew,13);
            btn({w-142,y+8,115,32},Back,"Cancel   Esc","Leave without placing an order");
        }else if(book.drafting()){
            bool copy=book.page==Page::Copy;
            if(!copy)gridControls(book,left,y,span);
            string summary=book.layout.empty()?"Empty sketch":std::to_string(book.layout.size())+(book.layout.size()==1?" site":" sites")+"   /   "+cost(book.layout);
            text(left,y+24,book.name()+"   /   "+summary,span<820?14:16,white,2,min(span-402,265.f));
            if(span>=936)text(left+265,y+24,copy?"Drag around buildings to copy.":"Type a count, then Add or click the map.",13,ice,1,span-670);
            btn({w-427,y+8,105,32},CopyArea,copy?"Back to sketch":"Copy area","Replace the draft with buildings inside a box",copy,13);
            btn({w-316,y+8,69,32},UndoSite,"Undo","Remove the last group or site");
            btn({w-241,y+8,121,32},SaveBase,"Save layout","Save the arrangement in this slot",true);
            btn({w-114,y+8,86,32},BaseTab,"Discard","Leave without saving changes",false,13);
        }
        if(book.automatic()||book.drafting()){
            float cell=span/6;
            Kind start=book.automatic()?Mine:Power;
            for(int i=0;i<=ShieldHub-start;++i){
                auto k=Kind(start+i);
                btn({left+(i%6)*cell,y+50+48*(i/6),cell-6,41},PlanKind+k,spec[k].name,
                    num(spec[k].cost)+" metal    /    "+spec[k].hint,book.page!=Page::Copy&&book.brush==k,13);
            }
            if(!book.automatic())text(left+5*cell,y+118,std::to_string(maxLayout)+" sites max",13,muted);
            return;
        }
        if(book.page==Page::Stamp){
            layoutIcon(book.layout,{left+32,y+47});
            text(left+74,y+33,book.name(),22,white,2);
            text(left+74,y+63,std::to_string(book.layout.size())+(book.layout.size()==1?" building":" buildings")+"    /    "+cost(book.layout),15,gold);
            bool canShare=e.k==Engineer&&!e.partner;
            float room=span-275-(canShare?141:0);
            text(left+275,y+33,"Click to stamp   /   Shift-click to repeat",15,white,2,room);
            text(left+275,y+63,book.crew?"Idle engineers help as metal arrives.":string(e.title())+" builds in order as metal arrives.",14,muted,1,room);
            if(canShare)btn({w-164,y+23,136,45},CrewStamp,book.crew?"Auto crew":"Solo builder",
                "Toggle automatic help and replacement for this layout",book.crew);
            string status=book.shifted?std::to_string(book.shifted)+(book.shifted==1?" site moved to fit":" sites moved to fit"):"Green footprints fit";
            text(left+8,y+115,a.issue.empty()?status:a.issue,14,a.issue.empty()?green:red,2,span-450);
            btn({w-468,y+95,135,40},FitSites,book.fit?"Fit nearby on":"Fit nearby off","Try nearby cells for blocked sites. Check the preview before stamping.",book.fit);
            btn({w-323,y+95,142,40},BaseTab,"Other layouts");
            btn({w-173,y+95,145,40},Back,"Cancel   Esc");
            return;
        }
        btn({left,y+9,122,32},BaseTab,"Buildings","Plan or copy a base",!units);
        if(!a.producers().empty())btn({left+128,y+9,119,32},UnitTab,"Unit batch","Set how many of each unit to train",units);
        btn({w-116,y+9,87,32},Back,"Esc","Close templates");
        if(units){
            int power=0,queued=0;
            float metal=0;
            for(auto* f:a.producers())queued+=int(f->queue.size());
            int n=menuSlots(e.k);
            float cell=(span-194)/max(n,3);
            for(int i=0;i<n;++i){
                auto job=menuOrder(e.k,i,book.cargo);
                int count=book.mix[i];
                metal+=job.cost()*count;power+=job.power()*count;
                float x=left+i*cell,mid=x+(cell-6)*.5f;
                bool locked=job.needsCore()&&!a.game.team[0].core;
                box({x,y+49,cell-6,93},deep,.9f,2);
                const char* label=job.name();
                if(cell<142){
                    switch(job.kind){
                    case Raider:label="Raider";break;
                    case Tank:label="Tank";break;
                    case Truck:label="Flak";break;
                    case Arty:label="Artillery";break;
                    case ShieldPack:label="Shield";break;
                    case Vanguard:label="Vanguard";break;
                    case Fortress:label="Fortress";break;
                    case Salvager:label="Crawler";break;
                    case Boat:label="Gunboat";break;
                    case Cruiser:label="Cruiser";break;
                    case Sub:label="Stealth sub";break;
                    case Ship:label="Dread";break;
                    case LandingShip:label=job.loaded?"Loaded":"Carrier";break;
                    case Sweeper:label="Sweeper";break;
                    case Jet:label="Fighter";break;
                    case Ferry:label=job.loaded?"Loaded":"Dropship";break;
                    case Gunship:label="Gunship";break;
                    case Bomber:label="Bomber";break;
                    case Swarm:label="Swarm";break;
                    default:break;
                    }
                }
                center({mid,y+66},label,cell<142?12:14,job.loaded?ice:white,2,cell-9);
                center({mid,y+86},locked?"Tech Core":num(job.cost())+"M  "+std::to_string(job.power())+"P",12,locked?red:muted,1,cell-9);
                a.buttons.push_back({{x,y+49,cell-6,49},job.loaded?int(CargoOpen):0,
                    job.loaded?passengerList(job.cargo)+"    /    Click to change passengers":string(job.name())+"    /    "+spec[job.kind].hint});
                float offset=min(61.f,(cell-10)*.5f),sign=min(34.f,offset-12);
                btn({mid-offset,y+102,sign,30},SubProduct+i,"−","Remove one",false,18);
                center({mid,y+117},std::to_string(count),cell<100?15:20,count?ice:dim,3);
                btn({mid+offset-sign,y+102,sign,30},AddProduct+i,"+",job.loaded?"Add one with "+passengerList(job.cargo):"Add one",false,18);
            }
            string totals=std::to_string(recipeTotal(book.mix))+" orders     "+num(metal)+" M     "+std::to_string(power)+" P";
            text(left+266,y+25,totals,15,ice,2,270);
            if(loadedSlot(e.k)>=0)btn({w-487,y+9,124,32},CargoOpen,"Passengers  U","Choose a mix for every loaded transport in the batch",false,13);
            else text(w-489,y+25,std::to_string(queued)+" queued",13,muted,1,112,2);
            btn({w-355,y+9,110,32},DefaultBatch,"Starter mix","Load the starter batch for this producer");
            btn({w-238,y+9,115,32},ClearBatch,"Clear counts","Start with an empty batch");
            btn({w-213,y+49,184,27},SaveBatch,"Save mix","Keep these counts between matches for this production line",false,13);
            btn({w-213,y+81,184,27},PrintBatch,"Queue batch","Train now. Each unit leaves as soon as it is built.",false,13);
            btn({w-213,y+113,184,29},SendBatch,book.dispatch?"Cancel destination":"Send when ready",
                "Choose a destination now. Units gather until the whole group is built.",true,14);
            if(book.dispatch&&a.notice<=0){
                box({left,y-43,span,36},deep,.98f,2);
                center({left+span*.5f,y-25},"Click a destination or "+letters(int(a.game.beacons.size()))+". The group will leave together when production finishes.",15,gold,2,span-10);
            }
            if(n==1){
                text(left+cell+20,y+78,"HQ production",17,white,2);
                text(left+cell+20,y+111,"Select a factory, yard or airfield to mix other units.",14,muted);
            }
            return;
        }
        text(left+264,y+25,a.templateBuilder()?"Choose a layout, then click the map. Metal is paid one site at a time.":"Train a hover engineer at the HQ before placing a layout.",14,ice,1,span-365);
        float cell=span/3;
        const char* hints[]={"Four power reactors    /    +48 power","Reactor, land factory, depot and radar","Reactor, base shield, turret and flak"};
        for(int i=0;i<6;++i){
            float x=left+cell*(i%3),top=y+49+(i/3)*49;
            auto layout=i<3?presetBase(i):a.library.bases[i-3];
            bool empty=layout.empty();
            string label=i==0?"Four reactors":i==1?"Starter base":i==2?"Outpost":"Layout "+std::to_string(i-2);
            if(empty){
                btn({x,top,cell-6,43},NewBase+i-3,"+   New layout   "+std::to_string(i-2),"Sketch a plan or copy your existing buildings");
                continue;
            }
            Rect b{x,top,cell-(i<3?6:88),43};
            box(b,b.has(a.mouse)?0x28475a:deep,.94f,3);
            outline(b,b.has(a.mouse)?ice:edge);
            layoutIcon(layout,{x+28,top+21});
            if(i>=3){
                bool same=std::all_of(layout.begin(),layout.end(),[&](auto s){return s.k==layout.front().k;});
                label=std::to_string(layout.size())+(same?" x "+string(spec[layout.front().k].name):" buildings");
            }
            text(x+55,top+12,label,13,white,2,b.w-57);
            text(x+55,top+30,cost(layout),13,gold,2,b.w-57);
            string hint=i<3?hints[i]:std::to_string(layout.size())+" buildings    /    Click to stamp this layout";
            a.buttons.push_back({b,PickBase+i,hint});
            if(i>=3)btn({x+cell-82,top,76,43},NewBase+i-3,"Replace","Redraw this layout. Only Save overwrites it.",false,13);
        }
    }
    void console(){
        auto& g=a.game;auto& v=a.v;float w=v.w,h=v.h;
        Entity* e=a.first();
        if(a.planner.open()&&e){templates(*e);return;}
        float y=h-117;
        box({253,y,w-268,106},panel,.96f,4);
        box({253,y,3,106},ice);
        if(a.aimingSatellite()){satellitePanel(y);return;}
        if(a.build&&e&&(e->builds()||e->fixed)){
            if(a.ghost==Radar){
                text(273,y+23,"Radar    "+decimal(a.game.radarReach(1)),14,ice,2);
                text(273,y+49,"Sonar    "+decimal(a.game.sonarReach(1)),14,violet,2);
            }else text(273,y+26,a.queueMode&&!e->fixed?"Queue build":"Construction",19,white,2);
            V cursor=v.world(a.mouse);
            if(!a.preview.empty())cursor=a.preview.front().p;
            if(a.placingPulse())text(273,y+53,(a.stasis?"Stasis":string(pulseName(g.waterTile(cursor))))+"  x"+num(a.pulseBatch),13,gold);
            else if(a.ghost==Jammer)rangeLabels(Jammer,1,273,y+53);
            else if(a.ghost!=Radar)text(273,y+53,a.ghost>=0?titleOf(g.nav.model(Kind(a.ghost),cursor)):"Select a site",13,gold);
            btn({273,y+69,126,26},Back,"Back    Esc");
            if(e->fixed){
                if(e->pendingSite())btn({425,y+14,194,73},CancelReactor,"Cancel reactor","Release the unpaid reactor site.");
                else btn({425,y+14,194,73},Construct+Power,"2   Reactor    140 M    +12 P","Place on land inside the HQ circle.",true);
                btn({632,y+14,186,73},Buy+Engineer,"1   Train engineer   90 M","For full construction",false);
                text(837,y+34,"Engineers build every structure.",16,white,2);
                text(837,y+65,"Press B once the first engineer is ready.",14,muted);
                return;
            }
            if(e->k==Engineer){
                btn({253,y-46,165,37},AutoBuild,"Auto build","Choose a quantity and let engineers find legal sites");
                btn({425,y-46,177,37},PlacePulse,"Mines    K     40 M","Use kits first. Choose 1 to 9 sites before clicking.",a.placingPulse()&&!a.stasis);
                btn({609,y-46,166,37},ChooseStasis,"Stasis   Shift+K","Requires kits from a land factory",a.placingPulse()&&a.stasis);
                if(!e->partner&&!a.placingPulse())btn({a.ghost==Mine?944.f:782.f,y-46,142,37},AssistBuild,
                    e->assist?"Auto crew   B":"Solo builder   B","Toggle sharing and HQ replacements for new sites.",e->assist,14);
                if(a.ghost==Mine)btn({782,y-46,155,37},BuildAllOre,"Build all   Shift+Enter",
                    "Queue land and offshore extractors map-wide, nearest first. Distant sites may be contested.",true,14);
                if(a.placingPulse()){
                    box({782,y-46,w-803,37},deep,.96f,3);
                    text(793,y-28,num(g.pulseCount(0))+" / "+num(pulseLimit)+"     1–9 sites    /    "+num(a.stasis?g.stocks[0].stasis:g.stocks[0].pulse)+" kits     /    Z K for more",14,white,2,w-810);
                }
            }
            float bw=(w-448)/6;
            for(int i=0;i<=ShieldHub-Mine;++i){
                auto k=Kind(Mine+i);auto& s=spec[k];
                Rect b{425+bw*(i%6),y+10+46*(i/6),bw-5,41};
                bool hot=b.has(a.mouse),on=a.ghost==k;
                box(b,on?gold:hot?0x28475a:0x192e3d,1,2);outline(b,on?gold:hot?ice:edge);
                center({b.x+b.w/2,b.y+12},string(1,"1234567890-="[i])+"   "+(k==Depot?"Depot / Barracks":s.name),13,on?deep:white,2,b.w-3);
                string power=k==Power?"+12":std::to_string(drain(k));
                center({b.x+b.w/2,b.y+29},num(s.cost)+" M    "+power+" P",12,on?deep:k==Power?green:gold,1,b.w-3);
                string hint=k==Mine?mineHint(g):s.hint;
                if(k==Core)hint=g.rareEnabled()?"N for Rare Earth research. Tier 2 satellites, tier 3 tactical nuke.":
                    "Tier 2 unlocks satellites. Tier 3 unlocks a tactical nuke. N finds the Core.";
                if(k==Radar)hint="Radius   /   Radar "+decimal(a.game.radarReach(1))+"    Sonar "+decimal(a.game.sonarReach(1));
                if(k==Jammer)hint="Jammer radius   "+decimal(jammerRadius(1));
                if(g.team[0].metal<s.cost)hint="Queue now. Construction waits for "+num(ceilf(s.cost-g.team[0].metal))+" more metal.";
                a.buttons.push_back({b,Construct+k,hint+"    /    "+num(s.cost)+" metal"});
            }
            return;
        }
        if(e){
            auto& s=e->type();
            auto sites=a.producers();
            bool group=sites.size()>1;
            int available=0,allQueued=0;
            if(!sites.empty())for(auto& f:g.all)if(f.up()&&!f.side&&f.k==e->k&&f.experimental==e->experimental){
                ++available;allQueued+=int(f.queue.size());
            }
            const char* plural=e->k==Factory?" land factories":e->k==Yard?" naval yards":" airfields";
            string title=a.selected.size()>1?std::to_string(a.selected.size())+" selected":e->title();
            if(a.selected.size()>1&&trainedUnit(e->k)&&std::all_of(a.selected.begin(),a.selected.end(),[&](int id){
                auto* u=g.get(id);return u&&u->k==e->k;
            }))title=string(spec[e->k].name)+"    x "+std::to_string(a.selected.size());
            if(a.selected.size()==1)if(auto label=g.career.signature(e->side,e->k))title=label;
            if(group)title=std::to_string(sites.size())+plural;
            bool movable=a.selected.size()==1&&e->up()&&e->k!=HQ&&!e->side;
            bool groupControls=a.mobileGroup();
            text(274,y+25,title,movable||groupControls?18:21,white,2,movable||groupControls?194.f:328.f);
            if(groupControls)btn({475,y+8,136,34},GroupPanels,"Hide HUD    End","Clear the battlefield for group orders",false,14);
            if(movable)btn({475,y+8,136,34},Relocate,a.relocating?"Cancel     Esc":"Relocate    Y",
                "Move up to 16 units for "+std::to_string(relocateCost(*e))+" metal. Preview first.",a.relocating!=0,14);
            if(e->mobile()&&trainedUnit(e->k)&&!a.build){
                int count=0;
                for(int id:a.selected)if(auto* unit=g.get(id);unit&&unit->cohesion)++count;
                if(count||e->merit||e->formation||e->inspired){
                    box({264,y-78,335,27},deep,.94f,2);
                    text(276,y-64,e->formation?string(formationNames[e->formation]):e->inspired?"Captain nearby    /    +6%":count?"Cohesion    /    -6% damage":"Merit    "+std::to_string(e->merit)+" / 18",13,green,2,215);
                    if(a.selected.size()==1)text(489,y-64,string(rankNames[veteran(*e)])+(e->callSign?" #"+std::to_string(e->callSign):""),13,gold,2,96,2);
                }
            }
            string sub=e->progress<1?"Construction   "+num(e->progress*100)+"%":e->waits(g.nav)?"Waiting for an idle dropship":e->returning?"Returning to base":s.hint;
            if(e->experimental&&e->k==Factory)sub="One slot per converted factory";
            if(e->k==Fortress)sub=e->deployed?"Deployed    /    Shields, artillery and flak":"Stationary deployment takes 2 seconds";
            if(e->droneLimit())sub=std::to_string(e->drones)+" / "+std::to_string(e->droneLimit())+(e->k==Kraken?" escort subs":e->k==Swarm?" attack drones":" scout drone    /    Sweep radius 7");
            if(e->abilityUntil>g.ticks)sub=e->k==Mole?"Burrowed":e->k==Phantom?"Cloaked":e->k==Eclipse?"Satellite intercepted":"Impact armor active";
            if(coast::battery(g,*e))sub="High ground    /    Reload time -15%";
            if(coast::ambush(g,*e))sub="Ambush cover    /    Move or fire to reveal";
            if(e->k==Valkyrie&&e->fetch)sub="Evacuating to the nearest depot or HQ";

            if(e->fixed)sub="Fixed HQ  /  trains engineers and builds reactors";
            if(e->k==Mine&&e->up()){
                sub="+"+decimal(e->extraction()*g.rate()*g.mineBonus(e->side,e->wet))+" metal per second";
                if(g.rareExtractor(*e))sub+="    /    +1 RE per 45s";
            }
            if(e->k==Power&&e->up())sub="Grid capacity    +"+std::to_string(e->output())+" power";
            if(e->k==Depot&&e->up())sub="Repairs nearby units for "+decimal(g.serviceRate(*e),1)+" HP/s";
            if(e->k==Core&&e->up())sub=e->tier>=satelliteTier?"Satellites    /    F6 Recon    /    F7 Repair":"Upgrade to tier 2 for satellite support";
            if(e->wave)sub="Assembling with group "+std::to_string(e->wave);
            if(e->boarding())sub="Waiting for transport";
            if(e->up()&&e->shieldLimit()&&e->k!=Fortress){
                sub="Shield   "+num(e->shield)+" / "+num(e->shieldLimit());
                if(e->shieldDelay>0)sub+="     Recharge in "+num(ceilf(e->shieldDelay))+"s";
                else sub+=e->shield<e->shieldLimit()?"     Recharging":"     Ready";
            }
            if(e->up()&&e->k==Turret&&e->wet)sub="Local sea defense  /  1 power";
            if(a.selected.size()>1){
                int strength=0;
                for(int id:a.selected)if(auto unit=g.get(id);unit&&unit->up()&&!unit->reboot)
                    strength+=captureWeight(unit->k,unit->fixed);
                sub="Capture "+std::to_string(strength)+"   /   Right-drag    Ctrl hold    P patrol";
            }
            if(e->disabledUntil>g.ticks)sub="Systems jammed    /    "+num(ceilf((e->disabledUntil-g.ticks)*dt))+"s";
            if(group)sub="Right-click to set a shared rally point";
            else if(available>1&&e->canShare()&&allQueued)
                sub=std::to_string(e->queue.size())+" here   /   "+std::to_string(allQueued)+" across "+std::to_string(available)+plural;
            if(e->partner&&a.selected.size()<=2)if(auto* ally=g.get(e->partner)){
                sub=string(e->escort?"Escorting ":"Escorted by ")+ally->title()+"    /    L to unpair";
            }
            if(e->pendingSite()){
                Kind next=e->orders.front().planned;
                float missing=ceilf(spec[next].cost-g.team[0].metal);
                sub=string(spec[next].name)+(missing>0?"    /    Waiting for "+num(missing)+" metal":e->fixed?"    /    Starting":"    /    Moving to site");
            }else if(e->k==Engineer&&!e->orders.empty()&&e->orders.front().pulse>=0){
                auto& o=e->orders.front();
                float missing=ceilf(pulseCost-g.team[0].metal);
                sub=string(pulseName(g.waterTile(o.p)))+"    /    "+
                    (missing>0?"Waiting for "+num(missing)+" metal":o.pulse>0?num(100*o.pulse/pulseSeconds)+"%":"Moving to site");
            }else if(e->k==Engineer&&!e->orders.empty()&&e->orders.front().repair){
                if(auto* site=g.get(e->orders.front().focus))
                    sub=string(site->title())+"    /    "+num(site->hp)+" of "+num(site->type().hp)+" HP";
            }
            if(e->reboot>0)sub="Emergency recovery   /   "+num(ceilf(e->reboot))+"s remaining";
            bool solo=a.selected.size()==1&&e->up()&&!e->partner&&!e->wave;
            if(solo&&flagship(e->k)){
                auto status=[&](float at,const char* name,float remaining){
                    text(at,y+50,name,12,white,2);
                    text(at+40,y+50,remaining>0?decimal(ceilf(remaining*10)/10)+"s":"Ready",12,
                         remaining>0?gold:green,1,54,2);
                    box({at,y+62,94,3},edge);
                    box({at,y+62,94*(1-remaining/s.delay),3},remaining>0?gold:green);
                };
                status(274,"Land",e->landCd);status(388,"Sea",e->waterCd);status(502,"Flak",e->airCd);
            }else if(solo&&e->experimental&&e->k==Arty)text(274,y+53,"Range 160   /   Needs a spotter   /   3s warning",14,gold);
            else if(solo&&(e->k==Radar||e->k==Jammer||e->k==Arty))rangeLabels(e->k,e->level(),274,y+53);
            else text(274,y+53,sub,14,muted,1,340);
            string details=num(e->hp)+" / "+num(s.hp)+"   HP";
            if(e->up()&&(e->upkeep()||supply(e->k)))
                details+="     /     "+(supply(e->k)?"+"+std::to_string(e->output()):std::to_string(e->upkeep()))+" power";
            if(targets(e->k,e->wet))details+="    /    "+targetLabel(e->k,e->wet);
            text(274,y+81,group?"Orders go to the shortest queue":a.selected.size()>1?"Shift   Queue orders     /     P   Patrol":details,13,ice,2);
            float x=621;
            if(e->progress<1&&a.selected.size()==1){
                auto* builder=g.siteBuilder(*e);
                if(!builder)btn({x,y+12,163,44},ResumeSite,"Resume build","Send the nearest idle, unpaired engineer. No extra metal.",true);
                else{
                    bool next=builder->fixed||builder->orders.front().focus==e->id;
                    string state=!next?"In build queue":builder->reboot?"HQ recovering":builder->fixed||dist(builder->p,e->p)<6?"Building":"Builder en route";
                    text(x,y+34,state,16,ice,2,160);
                }
                btn({x+178,y+12,160,44},CancelSite,"Cancel project","Recover unbuilt metal");
                text(x+352,y+34,"Refund   "+num(floorf(e->type().cost*(1-e->progress)))+" metal",14,gold);
                text(x,y+80,"Select an engineer and right-click this site to finish it at no extra cost.",14,muted,1,w-x-24);
            }else if(!sites.empty()){
                int running=0,queued=0,waiting=0,repeating=0,sharing=0;
                float longest=0,soonest=1e6f;
                Entity* nextSite=sites.front();
                for(auto f:sites){
                    bool active=g.producing(*f)&&!f->reboot;
                    running+=active;queued+=int(f->queue.size());
                    waiting+=!f->queue.empty()&&!active;repeating+=f->repeat;sharing+=f->share;
                    if(!f->queue.empty()){
                        longest=max(longest,g.queueSeconds(*f));
                        if(active)soonest=min(soonest,g.queueSeconds(*f,1));
                    }
                    if(f->queue.size()<nextSite->queue.size())nextSite=f;
                }
                bool land=e->k==Factory,hasCargo=loadedSlot(e->k)>=0;
                bool compact=land||hasCargo;
                if(!e->experimental){
                box({253,y-46,compact?165.f:246.f,37},panel,.96f,2);
                text(compact?261.f:268.f,y-28,compact?"QTY":"QUANTITY",12,muted,2);
                int amounts[]={1,5,10};
                for(int i=0;i<3;i++)btn({compact?296+i*40.f:343+i*51.f,y-43,compact?36.f:46.f,31},BatchOne+i,std::to_string(amounts[i]),
                    "Total units per click. Shift-click always adds five.",a.batch==amounts[i]);
                }else btn({253,y-46,165,37},0,"Experimental","One active or queued unit per experimental factory.",true,13);
                if(available>1)btn({compact?423.f:506.f,y-46,compact?91.f:149.f,37},AllSites,(compact?"All  (":"Select all   (")+std::to_string(available)+")",
                    "View all queues and split new orders across these buildings",group&&int(sites.size())==available);
                if(e->canShare()){
                    bool on=sharing==int(sites.size());
                    Rect b{compact?(available>1?520.f:423.f):(available>1?661.f:506.f),y-46,95,37};
                    if(repeating==int(sites.size())){
                        box(b,deep);center({b.x+b.w/2,b.y+b.h/2},"Share paused",13,muted,2);
                        a.buttons.push_back({b,0,"Repeat keeps this queue local. Turn Repeat off to allow sharing."});
                    }else btn(b,ShareQueue,on?"Share on":sharing?"Share mixed":"Share off",
                        "Idle sites help with waiting orders when funded. Repeat stays local.",on,13);
                }
                if(land&&!e->experimental)btn({available>1?621.f:524.f,y-46,135,37},Works,"Defense works   K","Queue field kits or flak trucks",false,13);
                if(hasCargo)btn({available>1?621.f:524.f,y-46,135,37},CargoOpen,"Passengers   U","Choose which land vehicles launch aboard each transport",false,13);
                int slots=e->experimental?2:max(4,menuSlots(e->k));
                bool expanded=slots>6;
                float bw=(w-x-43)/(expanded?5:slots);
                for(int i=0;i<(e->experimental?2:menuSlots(e->k));++i){
                    auto job=menuOrder(e->k,i,a.library.loadouts[recipeIndex(e->k)]);
                    if(e->experimental){job.kind=i?Tank:Arty;job.experimental=true;}
                    Kind k=job.kind;auto& u=job.experimental?prototype(k):spec[k];
                    Rect b{x+(expanded?i%5:i)*bw,y+5+(expanded?31*(i/5):0),bw-5,expanded?28.f:57.f};
                    bool locked=job.experimental?!g.team[0].labReady():job.needsCore()&&!g.team[0].core;
                    box(b,b.has(a.mouse)?0x2e5063:0x1b3243,1,2);outline(b,job.loaded?ice:edge);
                    string shortcut=a.quickTrain==e->id?"":e->k==HQ?"H":e->k==Factory?"Z":e->k==Field?"V":e->k==Yard?"C":"";
                    if(!shortcut.empty()||a.quickTrain==e->id)shortcut+=num((i+1)%10)+"  ";
                    string caption=job.experimental?job.name():k==Tank?"Tank":k==Ferry&&!job.loaded?"Dropship":k==Gunship?"Gunship":k==ShieldPack?"Shields":job.name();
                    if(expanded){
                        if(k==Vanguard)caption="Vanguard";
                        if(k==Fortress)caption="Fortress";
                        if(k==Salvager)caption="Crawler";
                        if(k==Swarm)caption="Swarm";
                        if(k==LandingShip)caption=job.loaded?"Loaded ship":"Carrier";
                        if(k==Arty)caption="Artillery";
                        if(k==Sub)caption="Stealth sub";
                    }
                    text(b.x+6,b.y+(expanded?8:12),shortcut+caption,expanded?12:14,locked?dim:a.quickTrain==e->id?gold:white,2,b.w-9);
                    string seconds=num(ceilf(job.seconds()/g.trainingRate(*nextSite)))+"s";
                    string cost=num(job.cost())+" M   "+std::to_string(job.power())+" P   "+seconds;
                    if(expanded)cost=num(job.cost())+"M   "+std::to_string(job.power())+"P   "+seconds;
                    text(b.x+6,b.y+(expanded?21:30),locked?(job.experimental?"T3 HQ, CORE & POWER":"TECH CORE"):cost,expanded?11:12,locked?red:gold,2,b.w-9);
                    if(!expanded)text(b.x+6,b.y+46,job.experimental?(i?"Shield radius 10":"Range 160   /   Blast radius 12"):k==Ferry?"Empty ferry":targetLabel(k),11,locked?dim:ice,2,b.w-10);
                    string hint=string(u.hint)+(targets(k)?"    /    Targets   "+targetLabel(k):"    /    Support");
                    if(flagship(k))hint=string(u.hint)+"    /    One per factory    /    "+num(u.cost)+" metal, 8 power";
                    else if(captureWeight(k))hint+="    /    Capture "+std::to_string(captureWeight(k));
                    if(job.loaded)hint=passengerList(job.cargo)+"    /    U changes passengers. Right-click dry land to unload.";
                    else if(loadsTransport(e->k,k))hint="Choose passengers or build empty. U opens the passenger list.";
                    if(expanded)hint=string(job.name())+"    /    "+hint;
                    a.buttons.push_back({b,job.loaded?int(BuyLoaded):Buy+k,hint});
                }
                if(e->k==HQ){
                    if(!g.buildReserve.empty())btn({available>1?661.f:506.f,y-46,189,37},CancelRelief,
                        "Stop retries   ("+std::to_string(g.buildReserve.size())+")",
                        "Cancel the relief hire and release waiting plans. Paid foundations remain.",false,14);
                    bool fullBuild=!e->fixed||g.find(0,Engineer);
                    if(fullBuild){
                        btn({x+bw,y+11,bw-5,49},Build,e->fixed?"Engineer build   B":"Build    B","Open all construction",true);
                        Kind next=!g.find(0,Mine,false)?Mine:!g.find(0,Factory,false)?Factory:Power;
                        btn({x+bw*2,y+11,bw-5,49},Suggest+next,spec[next].name,
                            next==Mine?mineHint(g):spec[next].hint);
                    }
                    if(e->fixed){
                        Rect reactor{x+bw*(fullBuild?3:1),y+11,bw-5,49};
                        if(e->pendingSite())btn(reactor,CancelReactor,"Cancel reactor","Release the unpaid site. Engineer training continues.",false,13);
                        else btn(reactor,LocalPower,"HQ reactor","Place a nearby reactor without an engineer. 140 metal, +12 power");
                    }
                    if(!fullBuild)text(x+bw*2+12,y+35,e->queue.empty()?"Train an engineer for all buildings.":"Training unlocks the Build menu.",14,gold,1,315);
                }
                bool loop=repeating==int(sites.size());
                if(!e->experimental)btn({x,y+67,112,29},Repeat,loop?"Repeat on":repeating?"Repeat mixed":"Repeat off","R   Cycle selected queues. Repeat pauses automatic sharing.",loop,13);
                btn({x+121,y+67,100,29},Cancel,"Remove",!e->queue.empty()&&e->queue.back().replacement?
                    "Cancel the relief engineer and stop retries.":"Remove one unit from the longest queue",false,13);
                string queue=a.quickTrain==e->id?"Numbers queue units   /   Esc ends":"Right-click to set rally";
                if(e->mobile())queue="Right-click to move";
                if(!e->queue.empty()){
                    const auto& job=e->queue.front();
                    string state=e->built<0?"":num(100*e->built/job.seconds())+"%";
                    if(e->job==Job::Power)state+="  Paused, need "+std::to_string(job.power()-g.team[0].freePower())+" more power";
                    if(e->disabledUntil>g.ticks)state+="  Jammed";
                    if(e->job==Job::Tech)state+=job.experimental?"  Needs T3 HQ, Core and reactor":"  Needs Tech Core";
                    if(e->job==Job::Metal){
                        float missing=ceilf(job.cost()-g.team[0].metal);
                        state+=missing>0?"  Needs "+num(missing)+" more M":"  Funding";
                    }
                    queue=std::to_string(e->queue.size())+" queued   /   "+job.name()+"   "+state;
                }
                if(group)queue=std::to_string(running)+" building   /   "+std::to_string(queued)+" queued   /   "+std::to_string(waiting)+" waiting";
                float extent=w-x-264;
                text(x+235,y+(queued?72:81),queue,13,waiting?gold:ice,1,extent);
                if(queued){
                    string times=running?"Next  "+duration(ceilf(soonest)):"Paused";
                    times+=repeating?"    /    Current cycle  ":"    /    Queue  ";
                    times+="~"+duration(ceilf(longest))+(waiting?" of work":"");
                    text(x+235,y+92,times,13,white,2,extent);
                    string hint="Game time at current rates. Estimates exclude delays for metal, power and tech.";
                    if(!group&&!e->queue.empty()&&e->queue.front().loaded)
                        hint="Aboard this order    /    "+passengerList(e->queue.front().cargo)+"    /    Times exclude resource delays.";
                    a.buttons.push_back({{x+235,y+64,extent,40},0,hint});
                }
            }else if(e->up()&&e->k==Core&&a.selected.size()==1){
                nukePanel(*e,x,y);
                if(g.rareEnabled()&&!a.aimingNuke())researchPanel(y-46);
            }else if(e->up()&&e->shieldLimit()&&a.selected.size()==1){
                text(x,y+33,e->mobile()?"Right-click an ally to escort it.":"Protects nearby units and buildings.",16,ice,2);
                text(x,y+67,"Radius "+num(e->shieldReach())+"    /    Recharge starts after 6s    /    One shield per hit",14,muted);
            }else if(e->up()&&e->k==Depot&&!e->wet){
                btn({x,y+14,182,41},StoreTroops,"Shelter nearby   J","Store idle unpaired land vehicles within the service ring");
                btn({x+190,y+14,161,41},ReleaseTroops,"Deploy all   U","Return vehicles to the battlefield");
                text(x+370,y+34,"Barracks    "+num(g.housed(*e))+" / "+num(2+2*e->level()),16,ice,2);
                text(x,y+78,"Sheltered vehicles repair inside, retain power draw and deploy if the depot falls.",14,muted,1,w-x-24);
            }else if(e->up()&&e->k==Depot){
                text(x,y+33,e->repairFlash?"Repairing nearby units":"Ready to repair",16,green,2);
                text(x,y+67,"Move units inside the green ring to recover "+decimal(g.serviceRate(*e),1)+" HP per second.",14,muted);
            }else if(e->mobile()){
                if(e->k==Engineer)btn({x,y+13,112,44},Build,"Build    B","Open construction",true);
                else if(e->builds())btn({x,y+24,159,58},Build,"Build    B","Open construction",true);
                else btn({x,y+24,159,58},Stop,"Stop    X");
                if(transport(e->k)&&!e->partner&&a.selected.size()==1){
                    int aboard=g.cargoCount(*e);
                    text(x+188,y+41,aboard?"Right-click land or an outpost to unload.":"Right-click a ground unit to collect it.",15,white);
                    string hint=aboard?"X cancels the trip and keeps passengers aboard.":"Right-click land or a base to unload. X cancels pickup.";
                    if(aboard&&e->loading&&!e->hasDrop&&g.cargoCount(*e,true)<e->seats())
                        hint="Spare seats available. U picks up nearby vehicles.";
                    text(x+188,y+69,hint,14,muted);
                }else if(e->k==Engineer){
                    btn({x+122,y+13,120,44},AutoBuild,"Auto build","Choose what and how many to build, then click an area or Near HQ");
                    btn({x+252,y+13,108,44},AssistBuild,e->assist?"Auto crew":"Solo builder",
                        "Toggle automatic help and replacement for new sites. Solo keeps this builder on its own jobs.",e->assist,13);
                    btn({x+370,y+13,118,44},CrewMenu,"Tasks     J","Split a capture route or queue buildings for selected engineers",true);
                    btn({x+498,y+13,121,44},PlacePulse,"Mines    K","40 metal each. Pulse on land, Echo at sea. Shift-click for several.");
                    int jobs=int(std::count_if(e->orders.begin(),e->orders.end(),[](auto& o){return o.autoBuild;}));
                    string status=jobs?"Auto build    /    "+std::to_string(jobs)+" left here    /    X stops this engineer":
                        "Right-click a unit or building to repair   /   "+decimal(repairRate(g,*e),1)+" HP/s";
                    if(!e->orders.empty()&&e->orders.front().secure>=0)
                        status="Capture "+string(1,char('A'+e->orders.front().beacon))+"   /   "+std::to_string(e->orders.size())+" orders";
                    int bonus=crewBonus(g,*e);
                    if(bonus)status="Crew +"+std::to_string(bonus)+"%    /    "+status;
                    text(x,y+81,status,14,bonus?green:jobs?ice:muted,1,w-x-30);
                }else if(e->k==Sub){
                    bool ready=e->tideReady<=g.ticks;
                    string label=ready?"Tidal surge    F9":surging(*e,g.ticks)?"Surging":
                        "Charging    "+num(ceilf((e->tideReady-g.ticks)*dt))+"s";
                    btn({x+180,y+24,166,58},TidalSurge,label,"Nearby ships and submarines. 40s recharge.",ready,15);
                    text(x+362,y+41,"+40% speed     /     +6 HP per second",14,ice,2,w-x-376);
                    text(x+362,y+69,"Radius 12     /     Lasts 8 seconds",14,muted,1,w-x-376);
                }else if(e->k==Arty){
                    text(x+188,y+41,"Right-click a visible target to bombard it",15,white);
                    text(x+188,y+69,e->experimental?"Spot with allies. Land and sea targets have 3s to escape.":"Gold ring shows reach. Deals 55% extra damage to buildings.",14,muted);
                }else if(flagship(e->k)){
                    text(x+188,y+41,"Engages land, sea and air at once",15,white);
                    text(x+188,y+69,e->k==Behemoth?"Land routes only. Too large for a dropship.":"Air support only. Too large for a flight deck.",14,muted);
                }else{
                    text(x+188,y+41,"Right-click    Move or attack",15,white);
                    text(x+188,y+69,e->type().domain==Land?"Right-click islands for a lift. P + right-drag to patrol.":"P + right-drag    Patrol       Ctrl + right-drag    Hold       X    Stop",14,muted,1,w-x-200);
                }
            }
        }else{
            text(274,y+29,"Field command",21,white,2);
            text(274,y+57,"Left-drag to select. Right-drag to pan. Right-click to move.",15,muted);
            text(274,y+82,a.game.practice?"Practice    /    Take your time":string(modeName(g.mode))+"    /    F1 for rules",13,gold);
            btn({w-447,y+28,127,50},All,"Army    Tab");
            btn({w-309,y+28,132,50},Worker,"Engineer    E");
            btn({w-166,y+28,128,50},Center,"HQ    H");
        }
        if(!a.build){
            float x=w-548;
            bool mobile=e&&e->mobile();
            if(mobile){
                btn({x,y-46,127,37},QueueMode,a.queueMode?"Queue on    Q":"Queue    Q",
                    "Append moves, targets and construction until Q or Esc",a.queueMode);
                bool same=true,armed=false;
                for(int id:a.selected)if(auto* unit=g.get(id);unit&&unit->mobile()){
                    if(unit->stance!=e->stance)same=false;
                    if(unit->type().damage)armed=true;
                }
                btn({x+133,y-46,127,37},BalancedMode,"Balanced","F3    Restore standard values",
                    same&&e->stance==Stance::Balanced);
                btn({x+266,y-46,127,37},DefenseMode,"Defense   -10%","F4    Take 10% less hull damage after shields",
                    same&&e->stance==Stance::Defense);
                Rect attack{x+399,y-46,127,37};
                if(armed)btn(attack,AttackMode,"Attack   +10%","F5    Deal 10% more damage. Support units keep their stance.",
                    same&&e->stance==Stance::Attack);
                else{
                    box(attack,panel);
                    center({attack.x+63,attack.y+18},"Attack   N/A",14,dim,2);
                    a.buttons.push_back({attack,0,"Support units cannot attack"});
                }
            }
            if(mobile&&producer(e->k))return;
            if(mobile)x=253;
            float cell=mobile?min(133.f,(w-811)/4):133.f;
            for(int i=0;i<4;++i){
                static const char* title[]={"Land    Z","Naval    C","Air    V","Engineer    E"};
                btn({x+i*cell,y-46,cell-6,37},i==3?Worker:Scout+40+i,title[i],"Select and locate");
            }
        }
    }
    void roleGuide(float x,float y){
        const bool extra=a.manual==SpecialistGuide;
        text(x+34,y-207,extra?"Use Z, C or V then a number. Press 0 for slot ten.":"Hover a unit to see its counters.",16,gold,1,455);
        btn({x+510,y-224,165,33},extra?ManualRoles:SpecialistGuide,extra?"Standard units":"Specialists   >",{},true,14);
        text(x+43,y-169,"UNIT",12,muted,2);
        int index=0;
        for(auto category:{OnLand,OnWater,InAir,Submerged})
            center({x+300+74.f*index++,y-169},domainLabel(category),14,ice,2);
        center({x+624,y-169},"Capture",14,gold,2);
        int row=0;
        auto item=[&](Kind kind,bool atSea=false){
            float lineY=y-146+18*row;
            if(row++%2==0)box({x+34,lineY-9,642,18},edge,.27f);
            text(x+43,lineY,atSea?"Torpedo buoy":kind==HQ?"HQ  /  mech or fixed":spec[kind].name,14,white,1,210);
            int column=0;
            for(auto category:{OnLand,OnWater,InAir,Submerged}){
                V at{x+300+74.f*column++,lineY};
                if(targets(kind,atSea)&category)ring(at,4.6f,ice,0);
                else line(at-V{3,0},at+V{3,0},edge,1.5f);
            }
            int weight=captureWeight(kind);
            center({x+624,lineY},kind==HQ?"3  /  0":weight?std::to_string(weight):"-",14,weight?gold:dim,2);
        };
        if(extra){
            for(int i=Vanguard;i<MeshCount;++i)item(Kind(i));
            const char* notes[]={
                "5 tanks, 2 flak trucks and a shield carrier take 20% less frontal damage.",
                "3 artillery, 2 engineers and 2 tanks cut artillery reload time by 20%.",
                "4 subs focus fire for +15%. A Leviathan, 2 cruisers and 3 jets repair 50% faster.",
                "3 loaded dropships with 2 gunships protect landings. 5 engineers work 20% faster.",
                "Right-click wrecks for metal. A tier 3 crawler can rebuild a friendly wreck.",
                "Tier 2 engineers can claim ruins and hijack vehicles at 30% health or below.",
                "Survival, damage, captures and victory earn merit. Reach Legendary at 18."
            };
            for(int j=0;j<7;++j)text(x+37,y+79+20*j,notes[j],14,j<4?ice:white,1,635);
            return;
        }
        for(auto k:{Raider,Tank,Truck,Arty,Engineer,ShieldPack,Behemoth,Boat,Cruiser,Sub,Ship,Leviathan,
                    Jet,Ferry,Gunship,Bomber,Tempest,HQ,Turret,Flak})item(k);
        item(Turret,true);
    }
    void fieldGuide(float x,float y){
        text(x+34,y-207,"Hover "+letters(int(a.game.beacons.size()))+" for routes. Aircraft cannot capture or contest.",16,gold,1);
        int i=0;
        auto row=[&](string title,string detail,Color tint=ice){
            float at=y-167+i++*21;
            text(x+34,at,title,15,tint,2,146);
            text(x+190,at,detail,15,white,0,492);
        };
        row("Capture","Each color shows one side's strength inside the ring.",gold);
        row("Advantage","The stronger side advances. The bigger the lead, the faster.",gold);
        row("Ties","Equal opposing strength freezes progress and income.",gold);
        row("Scoring","An owned beacon scores while empty or ahead.",gold);
        auto& settings=a.menu?a.menuRules():a.game.rules;
        row("HQ recovery",a.game.practice||!vulnerableHQ(a.game.mode)?"HQs recover throughout this match.":
            settings.recovery?"HQs recover until "+duration(settings.recovery*60.f)+". Then HQ loss ends play.":"HQ loss ends the match immediately.",gold);
        Surface bank=a.game.nav.bank();
        for(auto terrain:{Surface::Plain,Surface::Road,Surface::Ridge,bank,Surface::Shoal,Surface::Water})
            row(rule(terrain).name,rule(terrain).hint);
        row("Depot","Move into a depot's green ring to restore 19 HP per second.",green);
        row("Engineer","Right-click a friendly unit or building to restore 9 HP/s.",green);
        row("Shields","Build a base shield or train a carrier at a land factory.",green);
        row("Recharge","One shield absorbs each hit. Recharge begins after 6 seconds.",green);
        if(a.game.rareEnabled()){
            row("Rare Earths","Violet ore yields 1 RE per 45s. Salvage enemy wrecks for 1-2 RE.",violet);
            row("Research","N selects a Tech Core. F3, F4 or F5 buys a team bonus for this battle.",violet);
        }
        if(!a.game.practice){
            const auto& style=a.game.botStyle;
            row("AI playstyle",style.hasLessons()?"Each AI favors units that worked in its past battles.":style.samples?"Army mix informed by "+num(style.samples)+(style.samples==1?" recent battle.":" recent battles."):
                style.personalized()?"AI uses your saved opening preferences.":"AI follows its own doctrine until you teach it.",gold);
            row("AI counters","Blips guide scouts. Only identified units trigger counters.",gold);
        }
    }
    void modeGuide(float x,float y){
        text(x+34,y-207,"Every beacon earns metal. The match type decides how you win.",16,gold,1);
        auto entry=[&](MatchMode mode,float top,string a1,string a2,string a3){
            bool selected=a.game.mode==mode;
            if(selected)box({x+24,top-10,662,63},0x15394a);
            text(x+34,top,modeName(mode),15,selected?gold:ice,2);
            text(x+173,top,a1,15,white,1);
            text(x+173,top+19,a2,15,muted,0);
            text(x+173,top+38,a3,15,muted,0);
        };
        auto& settings=a.profiles.current().matches;
        auto limit=[&](MatchMode mode){return duration(settings[int(mode)].minutes*60.f);};
        auto score=[&](MatchMode mode){return std::to_string(settings[int(mode)].points);};
        auto hq=[&](MatchMode mode){
            int n=settings[int(mode)].recovery;
            return n?"HQs recover until "+duration(n*60.f)+".":"HQs can fall immediately.";
        };
        using M=MatchMode;
        entry(M::Classic,y-168,"Drain "+score(M::Classic)+" points with a beacon lead or destroy their HQ.",
            hq(M::Classic)+(settings[int(M::Classic)].minutes?" Lead on points at "+limit(M::Classic)+".":" No time limit."),
            settings[int(M::Classic)].minutes?"At the deadline more scoring beacons break a tie.":
                "Hold more scoring beacons to drain the other side's points.");
        entry(M::Blitz,y-102,"Drain "+score(M::Blitz)+" points or lead at "+limit(M::Blitz)+". HQs always recover.",
            "Income, training, construction and capture run at "+std::to_string(settings[int(M::Blitz)].pace)+"%.",
            "More scoring beacons break a tie. Equal counts mean a draw.");
        entry(M::Flags,y-36,(settings[int(M::Flags)].points?"First to "+score(M::Flags)+" returns or lead at ":"Return the most flags by ")+limit(M::Flags)+".",
            "Use a land or hover unit. Bring red back while cyan is home.",
            "Touch a dropped flag or wait 20s. Click a score to locate a flag.");
        entry(M::Hill,y+30,(settings[int(M::Hill)].points?"Hold C for "+score(M::Hill)+" seconds or lead at ":"Own C for the most time by ")+limit(M::Hill)+".",
            "Send hover-raiders or train dropships to ferry your land units.",
            "The clock stops counting for the owner when tied or outnumbered.");
        entry(M::Siege,y+96,"Destroy the rival HQ. "+hq(M::Siege),
            "If both survive to "+limit(M::Siege)+", the healthier HQ wins.",
            "Equal results in Siege, Flag or Hill are draws.");
        entry(MatchMode::Frontier,y+162,"Choose a Frontier battlefield for 1 to 3 rival AIs.",
            "Choose 5, 10 or 20 outposts. All together earn double points.",
            (settings[int(M::Frontier)].points?"First to "+score(M::Frontier)+" points or lead at ":"Highest total at ")+limit(M::Frontier)+". Tied scores draw.");
    }
    void frontierReport(float m,float y){
        auto& g=a.game;
        int count=int(g.beacons.size()),cols=min(10,count);
        bool paired=count>cols;
        float cell=paired?80.f:65.f,extra=cols*cell-325;
        float width=676+extra,height=paired?680.f:594.f;
        float x=m-width/2,top=y-height/2;
        int winner=g.winner;
        bool tie=winner>=g.players;
        float high=1;
        int bestOther=0;
        for(int s=0;s<g.players;++s){
            high=max(high,float(g.team[s].outpostTicks));
            if(s!=winner)bestOther=max(bestOther,g.team[s].outpostTicks);
        }
        int gap=tie?0:g.team[winner].outpostTicks-(winner==0?bestOther:g.team[0].outpostTicks);
        string outcome=tie?"Draw on points":winner==0?"Victory by "+scoreText(gap)+" points":
            playerName(winner)+" won by "+scoreText(gap)+" points";
        if(!tie&&winner&&g.players>2)outcome=playerName(winner)+" won. You finished "+scoreText(gap)+" points behind.";
        box({x,top,width,height},panel,.99f,5);box({x,top,width,4},gold);
        bool reached=g.rules.points&&high>=g.rules.points*20;
        // A wide scoreboard can leave less than one card's width on either
        // side. Reserve the right end of the header, above the score graph.
        bool inset=a.reward.total()&&x<awardWidth+32;
        float awardLeft=inset?x+width-32-awardWidth:x+width+16;
        float headerWidth=inset?awardLeft-(x+30)-24:width-60;
        text(x+30,top+32,"FRONTIER     /     "+duration(g.time)+"     /     "+string(g.nav.name()),13,muted,2,headerWidth);
        text(x+30,top+74,outcome,29,white,3,headerWidth);
        string reason=reached?std::to_string(g.rules.points)+" point target reached":std::to_string(g.rules.minutes)+" min limit";
        text(x+30,top+107,reason+"    /    +1 per base per second    /    All "+std::to_string(count)+
            " add a +"+std::to_string(count)+"/s bonus",15,gold,1,headerWidth);
        float gx=x+32,gy=top+139,gw=611+extra,gh=114;
        box({gx,gy,gw,gh},deep,.95f);
        for(int i=0;i<=4;++i){
            float xx=gx+i*gw*.25f;
            line({xx,gy},{xx,gy+gh},edge);
            center({xx,gy+gh+15},duration(g.time*i*.25f),12,muted,4,60);
        }
        for(int s=0;s<g.players;++s){
            V last{gx,gy+gh};int sample=0;
            for(auto& totals:g.frontierHistory){
                float progress=min(1.f,++sample*5.f/max(dt,g.time));
                V next{gx+gw*progress,gy+gh*(1-totals[s]/high)};
                line(last,next,teamColor(s),2.4f);last=next;
            }
            ring(last,3,teamColor(s),0);
        }
        string timeline="No side finished with a clear lead.";
        if(!tie){
            timeline=playerName(winner)+" took the final lead at "+duration(g.leadTick*dt)+".";
            if(!reached&&g.clinchedTick>=0)timeline+="   Even all "+std::to_string(count)+" bases could not close the gap after "+duration(g.clinchedTick*dt)+".";
        }
        text(gx,top+300,timeline,14,white,1,gw);
        float row=top+338,right=gx+extra,rh=g.players>4?(paired?25.f:17.f):paired?51.f:30.f;
        text(gx,row,paired?"POINTS BY OUTPOST     /     A–J   AND   K–T":"POINTS",12,muted,2);
        if(!paired)for(int j=0;j<cols;++j)center({gx+82+cell*j,row},string(1,char('A'+j)),13,muted,2);
        center({right+409,row},"BONUS",12,gold,2);
        center({right+485,row},"AT END",12,muted,2);
        text(right+522,row,"TOTAL",12,muted,2,86,2);
        for(int s=0;s<g.players;++s){
            row+=g.players>4?(s?rh+1:27.f):paired?(s?53.f:42.f):32.f;
            const auto& side=g.team[s];
            Color c=teamColor(s);
            box({gx-6,row-rh/2,gw+10,rh},s==winner?0x203947:deep,.89f);
            box({gx-6,row-rh/2,3,rh},c);
            text(gx+2,row,playerName(s),13,c,2,47);
            for(int j=0;j<count;++j){
                float px=gx+50+(j%cols)*cell,py=row+(paired?(j<cols?-1:1)*(g.players>4?6.f:11.f):0);
                if(paired)center({px+7,py},string(1,char('A'+j)),g.players>4?10:12,muted,2,16);
                text(px+(paired?17:0),py,scoreText(side.byOutpost[j]),g.players>4?11:13,white,4,cell-(paired?17:0),1);
            }
            center({right+409,row},scoreText(side.bonusTicks),13,gold,4,69);
            center({right+485,row},"+"+std::to_string(side.pointsPerSecond())+"/s",14,c,2,62);
            text(right+522,row,scoreText(side.outpostTicks),side.outpostTicks>=2000000?15:17,c,2,86,2);
        }
        if(g.players==2&&!reached){
            int rate=g.team[0].pointsPerSecond()-g.team[1].pointsPerSecond();
            string note="The final scoring rate shows how fast each side earned points at the buzzer.";
            if(winner==1&&rate>0)note="You were gaining "+std::to_string(rate)+" point"+(rate==1?"":"s")+
                " per second. You needed "+duration(float(gap/(20*rate)+1))+" more at that rate to pass AI 1.";
            text(gx,top+height-143,note,14,ice,1,gw);
        }
        float left=m-306,buttonsY=top+height-82;
        btn({left,buttonsY,211,50},Start,g.career.province>=0?"World map":"Play again","",true,16);
        if(g.voyage.active())btn({left+222,buttonsY,239,50},RecordDetail,"Mission results");
        else if(g.career.province>=0)btn({left+222,buttonsY,239,50},CareerReport,"Career rewards");
        else btn({left+222,buttonsY,239,50},Reset,"Return to deployment");
        btn({left+472,buttonsY,139,50},Exit,"Exit game");
        careerAward(awardLeft,inset?top+16:top);
    }
    void profileSteps(const OpeningRun& plan,float q,float y){
        auto& ui=a.profile;
        const auto& h=plan.habits;
        struct Row {string name,detail;bool done=false,now=false;};
        vector<Row> rows;
        string note;
        if(ui.extras){
            rows.push_back({"First deposits",h.ore==1?"Land first":h.ore==2?"Offshore first":"Closest"});
            rows.push_back({"Unit stance",h.stance==1?"Defense":h.stance==2?"Attack":"Balanced"});
            rows.push_back({"Rally",h.rally==1?"Nearest open post":h.rally==2?"Toward center":"At producer"});
            for(int i=0;i<int(h.upgrades.size());){
                auto goal=h.upgrades[i];
                int j=i+1;
                while(j<int(h.upgrades.size())&&h.upgrades[j].kind==goal.kind&&h.upgrades[j].tier==goal.tier)++j;
                rows.push_back({string("Upgrade ")+spec[goal.kind].name,"T"+std::to_string(goal.tier)+"   x "+std::to_string(j-i),
                    plan.active&&plan.upgraded>=j,plan.active&&plan.upgraded>=i&&plan.upgraded<j&&plan.done==int(plan.plan.size())});
                i=j;
            }
            for(int i=0;i<int(h.production.size());){
                Kind k=h.production[i];
                int j=i+1;
                while(j<int(h.production.size())&&h.production[j]==k)++j;
                rows.push_back({string("Train ")+spec[k].name,"x "+std::to_string(j-i),plan.active&&plan.trained>=j,
                    plan.active&&plan.trained>=i&&plan.trained<j&&plan.done==int(plan.plan.size())&&plan.upgraded==int(h.upgrades.size())});
                i=j;
            }
            if(h.production.empty())rows.push_back({"Starting force","No units queued"});
            note="Direct orders and factory rally points take priority.";
        }else{
            int total=0;
            for(int i=0;i<=int(plan.plan.size());){
                if(i==plan.layoutAt&&!plan.base.empty()){
                    for(auto& site:plan.base)total+=int(spec[site.k].cost);
                    rows.push_back({"Saved layout",num(float(plan.base.size()))+" sites",a.game.openingLayoutSent});
                }
                if(i==int(plan.plan.size()))break;
                Kind k=plan.plan[i];
                int j=i+1;
                while(j<int(plan.plan.size())&&plan.plan[j]==k&&(plan.base.empty()||j!=plan.layoutAt))++j;
                bool afterLayout=!plan.base.empty()&&i>=plan.layoutAt;
                if(!afterLayout)total+=int(spec[k].cost)*(j-i);
                rows.push_back({spec[k].name,afterLayout?"Goal "+std::to_string(std::count(plan.plan.begin(),plan.plan.begin()+j,k)):"x "+std::to_string(j-i),
                    plan.active&&plan.done>=j,plan.active&&plan.done>=i&&plan.done<j});
                i=j;
            }
            note=std::to_string(total)+" metal for the opening"+(plan.base.empty()?".":" and layout.");
        }
        int pages=max(1,(int(rows.size())+7)/8);
        ui.page=clamp(ui.page,0,pages-1);
        box({q,y+176,396,240},deep);
        for(int i=ui.page*8;i<min(int(rows.size()),(ui.page+1)*8);++i){
            auto& item=rows[i];
            float top=y+191+30.f*(i%8);
            if(item.now)box({q,top-15,396,30},0x15394a);
            text(q+13,top,(i<9?"0":"")+std::to_string(i+1),13,item.now?ice:dim,4);
            text(q+50,top,item.name,15,item.done?green:white,1,205);
            text(q+254,top,item.done?"Done":item.detail,14,item.done?green:item.now?ice:muted,2,128,2);
        }
        if(pages>1){
            btn({q,y+422,56,26},ProfilePrev,"<");
            center({q+105,y+435},std::to_string(ui.page+1)+" / "+std::to_string(pages),13,white);
            btn({q+156,y+422,56,26},ProfileNext,">");
        }else text(q,y+434,note,14,muted,0,396);
    }
    void profilePanel(){
        auto& ui=a.profile;
        auto& player=a.openingSettings();
        if(ui.editing){stepEditor(player);return;}
        auto& run=a.game.opener;
        float x=(a.v.w-904)/2,y=(a.v.h-640)/2,l=x+30,q=x+478;
        box({0,0,a.v.w,a.v.h},deep,.8f);
        box({x,y,904,640},panel,1,4);
        box({x,y,904,4},ice);
        text(l,y+40,"Player profiles",29,white,3);
        text(x+260,y+42,a.menu?"DEPLOYMENT":"MATCH PAUSED",12,ice,2);
        bool quick=player.starter&&player.autoStart&&player.remember&&player.useHabits;
        if(!run.active)btn({x+513,y+22,234,35},ProfileQuick,quick?"Starter force on":"Quick setup",
            quick?"Turn off the default unit mix. Keep Auto and learning.":"Enable Auto and learning. Start with two raiders and a tank until you teach a mix.",quick,15);
        btn({x+764,y+22,110,35},ProfileClose,ui.renaming?"Cancel   Esc":"Close   Esc");
        if(ui.renaming){
            box({l,y+73,687,43},deep);
            outline({l,y+73,687,43},ice);
            text(l+16,y+94,ui.draft.empty()?"Type a name, up to 18 characters":ui.draft+"|",16,white);
        }else for(int i=0;i<3;++i){
            Rect b{l+i*232.f,y+73,222,43};
            bool on=i==a.profiles.active;
            box(b,on?0x15394a:deep);
            outline(b,on||b.has(a.mouse)?ice:edge);
            text(b.x+12,b.y+22,"0"+std::to_string(i+1),13,on?ice:dim,4);
            text(b.x+42,b.y+22,a.profiles.slots[i].name,15,on?white:muted,2,175);
            a.buttons.push_back({b,ProfileSlot+i,""});
        }
        btn({x+726,y+73,148,43},ProfileName,ui.renaming?"Save   Enter":"Rename",{},ui.renaming);
        line({x+451,y+140},{x+451,y+545},edge);
        bool shared=a.menu&&a.page==FrontPage::Title;
        bool custom=!shared&&a.profiles.customized(a.planMode());
        text(l,y+146,custom?modeName(a.planMode()):"Shared setup",14,ice,2,150);
        if(!shared&&!run.active)btn({l+154,y+131,239,30},ProfileScope,
            ui.confirmScope?"Confirm reset":custom?"Use shared setup":string("Customize ")+modeName(a.planMode()),{},false,13);
        else if(shared)text(l+166,y+146,"Customize by mode in Skirmish",13,muted,1,230);
        btn({l,y+170,94,38},ProfilePreset,"Targets",{},!player.useLearned&&!player.useSteps);
        btn({l+100,y+170,99,38},ProfileLearned,"Learned",{},!player.useSteps&&player.useLearned);
        btn({l+205,y+170,84,38},ProfileSteps,"Steps",{},player.useSteps);
        btn({l+295,y+170,98,38},ProfileEdit,"Edit steps");
        int slot=a.profileLayout();
        bool hasBase=slot>=0&&!a.library.bases[slot].empty();
        auto previewRun=run.active?run:prepareOpening(player,hasBase?a.library.bases[slot]:Layout{});
        auto& plan=previewRun.plan;
        int quantities[]={player.engineers,player.extractors,player.reactors};
        Kind kinds[]={Engineer,Mine,Power};
        const char* names[]={"HQ engineers","Extractors","Power reactors"};
        for(int i=0;i<3;++i){
            float top=y+223+i*44.f;
            text(l,top+16,names[i],16,white);
            int n=player.useLearned||player.useSteps?int(std::count(plan.begin(),plan.end(),kinds[i])):quantities[i];
            if(!player.useLearned&&!player.useSteps&&!run.active){
                btn({l+250,top,38,33},ProfileWorkerLess+2*i,"-",{},false,18);
                btn({l+355,top,38,33},ProfileWorkerMore+2*i,"+",{},false,18);
            }
            center({l+322,top+16},std::to_string(n),19,ice,3);
        }
        string base=player.layout==4?"None":!player.layout?"First saved":"Layout "+std::to_string(player.layout);
        text(l,y+379,"Then build",16,white);
        btn({l+179,y+360,214,38},ProfileBase,base+"     >",{},false,15);
        if(hasBase){
            layoutIcon(a.library.bases[slot],{l+22,y+424});
            text(l+53,y+424,"Layout "+std::to_string(slot+1)+" adds "+std::to_string(a.library.bases[slot].size())+" buildings",14,green);
        }else text(l,y+424,player.layout==4?"Stop after the order shown.":"Empty slot. Press T in a match to save a layout.",14,player.layout==4?muted:gold);
        auto toggle=[&](int id,float top,string title,bool enabled){
            text(l,top+17,title,15,white);
            btn({l+315,top,78,34},id,enabled?"On":"Off",{},enabled);
        };
        toggle(ProfileAuto,y+444,"Run automatically on deployment",player.autoStart);
        toggle(ProfileRemember,y+481,"Learn my choices for 5 minutes",player.remember);
        toggle(ProfileExtras,y+518,"Use learned extras",player.useHabits);
        btn({q,y+134,192,34},ProfileBuildTab,"Build order",{},!ui.extras,15);
        btn({q+200,y+134,196,34},ProfileExtrasTab,"Units & upgrades",{},ui.extras,15);
        profileSteps(previewRun,q,y);
        string history=ui.extras?(player.habits.empty()?"No personal choices yet":"Personal choices saved"):
            "Manual openings    "+std::to_string(player.history.size())+" / 5";
        text(q,y+471,history,15,white,2);
        if(!player.history.empty()||!player.habits.empty())
            btn({q+262,y+454,134,34},ProfileForget,ui.confirmForget?"Confirm clear":"Clear history",{},ui.confirmForget,13);
        text(q,y+513,player.remember?"Your orders teach this profile, even with Auto on. Auto skips its own orders.":"Learning is off. You can still save an opening manually during a match.",14,muted,0,392,0,true);
        line({l,y+554},{x+874,y+554},edge);
        bool canLearn=!a.menu&&!ui.recorded&&!a.game.voyage.active();
        string info=ui.note.empty()?(run.used?run.status:ui.recorded?"Saved this match.":a.menu?
            "Pick targets, edit the steps or use a learned order.":"Save your opening so far or start Auto."):ui.note;
        if(ui.note.empty()&&a.game.voyage.active()&&!run.used)info="Campaign missions leave your learned opening unchanged.";
        text(l,y+596,info,15,ui.note.empty()?muted:gold,1,canLearn?425.f:602.f,0,true);
        if(canLearn)btn({x+470,y+573,183,46},ProfileLearn,run.used?"Save my choices":"Learn this opening");
        btn({x+666,y+573,208,46},ProfileRun,run.active?"Stop Auto":a.menu&&a.page!=FrontPage::Skirmish?"Done":a.menu?"Deploy with Auto":"Run Auto",{},true,16);
    }
    void overlay(){
        float w=a.v.w,h=a.v.h,m=w/2,y=h/2;
        box({0,0,w,h},deep,.65f);
        if(a.help){
            float x=m-355;box({x,y-303,710,606},panel,.99f,5);box({x,y-303,710,4},gold);
            text(x+26,y-256,"Field manual",24,white,2,163);
            const char* tabs[]={"Controls","Unit roles","Field rules","Modes","Orders","Keys","3.0"};
            for(int j=0;j<7;++j)btn({x+193+71.f*j,y-273,68,36},ManualControls+j,tabs[j],"",a.manual==ManualControls+j||(j==1&&a.manual==SpecialistGuide),13);
            if(a.manual==ManualKeys)keyGuide(x,y);
            else if(a.manual==ManualRoles||a.manual==SpecialistGuide)roleGuide(x,y);
            else if(a.manual==ManualField)fieldGuide(x,y);
            else if(a.manual==ManualModes)modeGuide(x,y);
            else if(a.manual==ManualOrders||a.manual==ManualCommand){
                const char* command[][2]={
                    {"R then T    Tours","At Home, open Career, then Tours. After level 50, keep your skills and earn ribbons by capturing posts, building and fighting."},
                    {"Ctrl+F    Allies","In a team game, open Orders. Assign a job or set aside resources. Giving a unit your own order takes control of it."},
                    {"Ctrl+L    Lift","Point to an island to preview the route. Send the army first, then request lift for the passengers still waiting."},
                    {"V    Convoys","In Colossal setup, switch on Repair convoy. In battle, Insert follows the convoy. Keep an armed escort in its ring."},
                    {"Ctrl+Y    Ferry","In coastal operations and convoy matches, take one idle engineer to a shoal at low tide. Spend 420 metal and 3 power on a carrier."},
                    {"F9    Saves","At Home or while paused, choose a manual save or an automatic copy. Every profile has three of each. Autosaves rotate every two minutes."},
                    {"F10    Options","Choose graphics, high contrast or shortcuts. Swap two battle keys. The manual lists defaults. Save diagnostics writes a local file."}
                };
                const char* controls[][2]={
                    {"J    Nearest","Select engineers. Set the count next to Capture nearest. Pick letters to limit the search. Append keeps existing routes."},
                    {"K    Mines","Choose a site with an engineer. Land gets Pulse, water gets Echo. Each costs 40 metal. Shift queues more. Ctrl-click retires one."},
                    {"U    Passengers","At a naval yard or airfield, choose up to 8 or 4 vehicles. Enter queues the load. C 0 or V 6 repeats it. Right-click dry land to unload."},
                    {"Y    Relocate","Select one unit or completed building. Preview a nearby move for 25% of its price, minimum 20 metal. Esc cancels. HQ stays put."},
                    {"F9    Tidal surge","Submarines boost speed by 40% and restore 6 HP per second to ships within 12 units for 8 seconds. Recharge takes 40 seconds."},
                    {"Orbit","Career and conquest. Click Orbit to find the post. Keep a scoring unit there for 12 seconds during a pass. Click the prize to switch it."},
                    {"A    Army report","After a battle or in History, E shows bounties, salvage and combat XP. Tab shows trends. Arrow keys switch sides."}
                };
                auto changes=a.manual==ManualCommand?command:controls;
                for(int i=0;i<7;++i){
                    float row=y-198+63.f*i;
                    line({x+34,row-30},{x+676,row-30},edge);
                    text(x+34,row,changes[i][0],16,ice,2,143);
                    text(x+185,row,changes[i][1],15,white,1,492,0,true,61);
                }
            }
            else{
            text(x+34,y-207,a.game.teams?"Ctrl+F allied orders. F8 finds allies. Ctrl+F8 calls help. Shift+F8 toggles AI.":"Open Modes to see how to win. Use Tab to turn pages.",17,gold,1);
            const char* rows[][2]={
                {"Select and move","Left-drag a group. Right-click ground or a visible enemy."},
                {"Guard a line","Right-drag with Ctrl to hold or P to patrol. Both fire in range."},
                {"Queue orders","Q appends up to 24 steps, or 256 for builders. X clears orders."},
                {"Idle units","I cycles idle units. Click Orders done to select finishers."},
                {"Stance","F3 balanced   /   F4 defense -10% hull   /   F5 attack +10%"},
                {"Pan","Right-drag, middle-drag or use WASD. F2 toggles edge pan."},
                {"Camera","Scroll to zoom. M shows the map. End toggles panels."},
                {"Select","Tab army   /   H HQ   /   E engineer   /   Z C V factories"},
                {"Pair","Select two allies. L links or releases them. Order either."},
                {"Templates","T opens layouts and batches. Auto crew replaces losses at HQ."},
                {"Engineers","B builds. B again picks Solo. J splits tasks. K lays mines."},
                {"Production","Share on lets idle sites take waiting orders. R repeats locally."},
                {"Harvest",a.game.career.enabled?"Rocks give crystal, trees give biomass. Both also give metal.":"Drive through trees for 1 metal and rocks for 2. Once each."},
                {"Power","Units use power for life. A reactor adds 12 and restarts jobs."},
                {"Follow   Shift+F","Select escorts. Hover a friendly unit and press Shift+F. Move the leader."},
                {"Flight deck","Right-click your Leviathan with aircraft. J launches from it."},
                {"Groups","Ctrl + 1-9 assigns. Press a number to recall the group."},
                {"Dropships","Right-click an island for auto-pickup. U loads nearby units."},
                {"Phase 2","Extra Tech Cores give backup. Losing all pauses heavy jobs."},
                {"Win estimate","Hover a visible rival. G adds the suggested idle unit."},
                {"Upgrades","Ctrl+U upgrades your selection. Ctrl+Shift+U upgrades that type across the map."},
                {"Satellites","Tier 2 Tech Core. F6 reveals an area. F7 repairs units. Click to place."},
                {"Tactical nuke","N finds a Core. Tier 3 unlocks a strike with 45s of fallout."}};
            int i=0;for(auto& row:rows){
                text(x+34,y-171+i*17,row[0],15,ice,2);
                text(x+190,y-171+i*17,row[1],15,white,0,504);i++;
            }
            }
            btn({x+34,y+233,642,41},Help,"Return    /    Esc", "",true,16);
        }else{
            int win=a.game.winner;
            if(win<0){pauseMenu(m,y);return;}
            celebration(w,h);
            if(a.game.voyage.active()&&!a.results){campaignResult(m,y);return;}
            if(win>=0&&a.game.mode==MatchMode::Frontier){frontierReport(m,y);return;}
            box({m-232,y-166,464,332},panel,.98f,4);box({m-232,y-166,464,4},gold);
            auto& g=a.game;
            bool draw=win==(g.nav.frontier()?4:2);
            center({m,y-103},win<0?"Paused":win==0?"Victory":draw?"Draw":"Defeat",40,white,3);
            auto score=[&](int side){
                auto& s=g.team[side];
                if(g.mode==MatchMode::Flags)return std::to_string(s.captures);
                if(g.mode==MatchMode::Hill){
                    char t[20];sprintf_s(t,"%.2fs",s.hillTicks*dt);return string(t);
                }
                if(g.mode==MatchMode::Siege){
                    auto* hq=g.find(side,HQ);return num(hq?ceilf(hq->hp):0)+" HP";
                }
                return decimal(s.points,4);
            };
            center({m,y-53},win<0?string(g.nav.name())+"   /   "+(g.practice?"Practice":string(modeName(g.mode))):
                string(modeName(g.mode))+"    /    "+score(0)+"  -  "+score(1),17,ice,1,430);
            if(win>=0)center({m,y-31},g.result+"   /   "+duration(g.time),13,muted,1,430);
            else center({m,y-31},ABNER_BUILD,13,muted,4,430);
            btn({m-186,y-14,372,49},win<0?Pause:Start,win<0?"Resume":g.career.province>=0?"World map":"Play again","",true,16);
            if(g.career.province>=0)btn({m-186,y+44,372,44},CareerReport,"Career rewards");
            else btn({m-186,y+44,372,44},Reset,"Return to deployment");
            btn({m-186,y+98,372,40},Exit,"Exit game");
            careerAward(m+232+16,y-166);
        }
    }
};
void App::hud(){
    highContrast=r.contrast;
    auto dc=r.ui.Get();dc->BeginDraw();buttons.clear();
    Paint p{*this,r,dc,clearField()};
    if(strategy.panel||strategy.custom()){
        p.strategyHud();check(dc->EndDraw());return;
    }
    if(school.modal()){
        if(school.phase==Academy::Directory)p.academyDirectory();else p.academyCard();
        p.focusKeys();check(dc->EndDraw());return;
    }
    if(link.open)p.linkScreen();else if(menu)p.menu();else{
        p.battlefield();p.routePreview();p.fieldTools();
        if(!game.practice&&!school.active()&&!p.openField&&!paused&&!help&&game.winner<0)p.strategyStrip();
        if(p.openField)p.groupBar();
        else{
            p.overview();
            float ordersTop=p.supportStatus(p.projectStatus());
            p.orders(ordersTop);p.console();p.guide();
            if(game.career.enabled)p.supplies();
        }
        p.liftDispatch();
        if(logisticsVisible())p.logisticsCard();
        if(school.active()&&!paused&&!help&&!spacePanel.open&&!regiments&&!worksOpen&&!crewPanel)p.academyCoach();
    }
    if(impactReplay>0)buttons.clear();
    else if(help||paused||game.winner>=0){
        buttons.clear();p.overlay();
    }
    if(browsing){buttons.clear();p.savedGames();}
    else if(sharing.open){buttons.clear();p.challengeCard();}
    else if(directives.open){buttons.clear();p.alliedOrders();}
    else if(diplomacy.open){buttons.clear();p.diplomacyDesk();}
    else if(passengers.open()){buttons.clear();p.passengerPicker();}
    else if(spacePanel.open&&!menu&&!paused&&game.winner<0){buttons.clear();p.spaceMap();}
    else if(regiments){buttons.clear();if(battalion.open)p.battalionDesk();else p.commandDesk();}
    else if(worksOpen){buttons.clear();p.defenseWorks();}
    else if(combined){buttons.clear();p.allArmies();}
    else if(showArmy){buttons.clear();p.armyReport();}
    else if(confirm){buttons.clear();p.confirmReset();}
    else if(crewPanel&&!paused){buttons.clear();p.tasks();}
    else if(options){buttons.clear();p.optionsPanel();}
    else if(maps.open()){buttons.clear();p.mapPicker();}
    else if(conditions){buttons.clear();p.climatePanel();}
    else if(profile.open){buttons.clear();p.profilePanel();}
    else if(!p.openField&&!menu&&!help&&!paused&&game.winner<0){
        string tip;
        if(hover)if(auto e=game.get(hover)){
            tip=e->title();
            if(targets(e->k,e->wet))tip+="    /    Targets   "+targetLabel(e->k,e->wet);
            if(e->disabledUntil>game.ticks)tip+="    /    Jammed";
            if(e->side&&!selected.empty()){
                int able=0;
                for(auto id:selected)if(auto* unit=game.get(id);unit&&game.canHit(*unit,*e))++able;
                tip=string(domainLabel(game.targetClass(*e)))+"    /    "+e->title()+
                    "    /    "+std::to_string(able)+" of "+std::to_string(selected.size())+" can engage";
            }
            if(game.ceasefire(e->side,0))tip=string(e->title())+"    /    Ceasefire    "+duration(ceilf((game.pact.until-game.ticks)*dt));
            if(!e->side&&e->up()){
                if(e->formation)tip+="    /    "+string(formationNames[e->formation]);
                if(e->cohesion)tip+="    /    Cohesion -6%";
                if(e->k==Engineer)tip+="    /    J tasks    /    Crew +"+std::to_string(crewBonus(game,*e))+"%";
                if(e->mobile())tip+="    /    Capture "+std::to_string(captureWeight(e->k,e->fixed));
                if(auto* shield=game.protector(*e))tip+="    /    Shield "+num(shield->shield)+" of "+num(shield->shieldLimit());
                if(transport(e->k))tip+="    /    "+std::to_string(game.cargoCount(*e,true))+
                    " of "+std::to_string(e->seats())+" seats taken.";
                if(e->repairFlash>0)tip+="    /    Repairing";
                if(!e->mobile()&&e->hp<e->type().hp&&first()&&first()->k==Engineer)
                    tip=string(e->title())+"    /    Right-click to repair for free    /    "+decimal(repairRate(game,*first()),1)+" HP/s from selected engineer";
                if(e->k==Radar)tip+="    /    Radar "+decimal(game.radarReach(e->tier))+"    /    Sonar "+decimal(game.sonarReach(e->tier));
                if(e->k==Jammer)tip+="    /    Blocks radar, sonar and recon within "+decimal(jammerRadius(e->tier));
                if(e->k==Arty)tip+="    /    Range "+decimal(e->type().range);
                if(e->progress<1&&!e->mobile())tip=string(e->title())+"    /    "+num(e->progress*100)+"%    /    Right-click with an engineer to finish for free";
                if(auto* passenger=first();passenger&&passengerKind(passenger->k)){
                    if(transport(e->k))tip="Right-click to board    /    "+std::to_string(game.cargoCount(*e,true))+" of "+std::to_string(e->seats())+" seats taken";
                    else if(e->mobile()&&(e->plane()||e->type().domain==Sea||e->k==Leviathan))
                        tip="Land units ride in dropships or landing carriers. Select one and press U for nearby idle passengers.";
                }
            }
        }
        if(game.rareEnabled()&&mouse.z>View::top&&mouse.z<v.h-View::bottom){
            if(auto* site=game.get(hover);site&&game.rareExtractor(*site)&&!site->side)
                tip+="    /    +1 Rare Earth per 45s";
            if(!hover)for(V seam:game.rareSeams)if(sq(v.screen(seam,v.area.height(seam))-mouse)<121){
                tip="Rare Earths    /    Build an extractor for metal and +1 RE per 45s";
                break;
            }
        }
        if(auto* worker=first();worker&&selected.size()==1&&(worker->k==Engineer||worker->k==Salvager)){
            if(!hover&&mouse.z>62&&mouse.z<v.h-102){
                V at=v.world(mouse);
                for(const auto& wreck:game.recovery.wrecks)if(game.recovery.visible(game,wreck)&&sq(wreck.p-at)<6.25f){
                    bool restore=worker->k==Salvager&&worker->tier==3&&wreck.side==0&&!flagship(wreck.k);
                    tip=string(spec[wreck.k].name)+" wreck    /    "+num(ceilf((wreck.until-game.ticks)*dt))+
                        "s    /    Right-click to "+(restore?"rebuild at half HP":"recover "+num(game.scrapValue(*worker,wreck))+" metal");
                    if(int rare=game.rareSalvage(worker->side,wreck))tip+=" and "+num(rare)+" RE";
                }
                for(const auto& ruin:game.recovery.ruins)if(!ruin.claimed&&sq(ruin.p-at)<6.25f)
                    tip=string(spec[ruin.k].name)+" ruin    /    Right-click with a tier 2 engineer to reclaim";
            }else if(auto* enemy=game.get(hover);enemy&&worker->k==Engineer&&enemy->side&&enemy->sight==2&&
                trainedUnit(enemy->k)&&!enemy->plane()&&!submarine(enemy->k)&&!flagship(enemy->k)&&enemy->k!=Engineer)
                tip="Tier 2 engineers can hijack enemy vehicles at 30% HP or less. Right-click to attempt.";
        }
        for(auto& beacon:game.beacons)if(dist(mouse,v.beaconLabel(beacon.p))<=16)
            tip="Right-click to secure this beacon before continuing the queue.";
        for(auto& b:buttons)if(b.rect.has(mouse)){tip=b.hint;break;}
        if(build&&ghost>=0&&first()&&mouse.z>62&&mouse.z<v.h-View::bottom){
            float missing=ceilf((placingPulse()?pulseCost:spec[ghost].cost)-game.team[0].metal);
            if(placingPulse()&&stasis)tip="Stasis    /    Half speed for 8s. Requires a kit. Shift-click to queue.";
            else if(placingPulse()&&game.stocks[0].pulse)tip="Use a kit    /    1s base time    /    No extra metal";
            else if(placingPulse())tip=string(pulseName(game.waterTile(v.world(mouse))))+
                (missing>0?"    /    Waits for "+num(missing)+" more metal":"    /    40 M on completion")+
                "    /    Shift-click to queue    /    Ctrl-click yours to retire";
            else if(resuming)tip=issue.empty()?"Click to finish this site    /    Already paid":issue;
            else if(ghost==Mine&&issue.empty()&&!preview.empty()&&game.rareDeposit(preview.front().p))
                tip="Metal and +1 RE per 45s    /    "+(missing>0?"Queue for "+num(missing)+" more metal":string("Click to build an extractor"));
            else if(missing>0&&issue.empty())tip="Click to queue    /    Starts automatically with "+num(missing)+" more metal";
            else tip="Enter for a nearby site    /    Click to place    /    Esc to cancel";
        }
        if(aimingNuke()||aimingSatellite())tip.clear();
        if(notice>0)tip=message;
        if(Rect{46,0,120,62}.has(mouse)){
            auto& t=game.team[0];
            auto& combat=game.armies[0].combat;
            tip="Metal  +"+decimal(t.income)+"/s   /   Terrain "+num(t.recovered())+
                "   /   Bounties "+num(combat.bounty)+"   /   Salvage "+num(combat.salvage);
        }
        if(Rect{166,0,86,62}.has(mouse)){
            auto& t=game.team[0];
            tip="Power    /    "+std::to_string(t.load)+" in use    /    "+std::to_string(t.reserved)+
                " reserved    /    "+std::to_string(abs(t.freePower()))+(t.freePower()<0?" short":" free");
        }
        if(game.rareEnabled()&&Rect{302,0,83,62}.has(mouse)){
            tip="Rare Earths  "+num(game.team[0].rareEarths)+" / "+num(rareCap)+" RE    /    "+num(game.rareSources(0))+
                " active sites    /    N for Tech Core research";
        }
        int beacon=hoverBeacon();
        if(beacon>=0)p.accessGuide(beacon);
        else if(!p.battlePreview()&&!tip.empty()&&(!planner.dispatch||notice>0)){
            float w=clamp(18.f+float(tip.size())*8.3f,116.f,605.f);
            float top=v.h-210-(planner.counting()?Planner::bar:0);
            if(first()&&trainedUnit(first()->k)&&!planner.open()&&!build)top-=29;
            p.box({(v.w-w)/2,top,w,32},deep,.94f,3);
            p.center({v.w/2,top+16},tip,14,notice>0?gold:white,1,w);
        }
    }
    p.focusKeys();
    check(dc->EndDraw());
}
}
