// Construction cards and their queue entries share the same visual vocabulary.
// The item text remains the source of amounts, conditions and unlock details.
namespace benefitsArt {
enum Mark { Blank, Grain, Roof, Hammer, Ingots, Coin, Arrows, Flask, Portico, Shield,
            Heart, Banner, Anchor, Swords, Umbrella, Plane, Reach, Star };
struct Marks {Mark first,second=Blank;};
constexpr Marks forProject(int project){
    switch(project){
    case Farm:return {Grain,Roof};
    case House:return {Roof,Heart};
    case Garden:return {Grain,Portico};
    case Mill:return {Hammer,Ingots};
    case Factory:return {Hammer};
    case Grid:return {Hammer,Flask};
    case Market:case ExchangeHall:return {Coin,Arrows};
    case Bank:return {Coin};
    case School:case University:case Institute:return {Flask};
    case Fort:case Citadel:case Garrison:return {Shield,Heart};
    case Bastion:return {Shield};
    case Temple:return {Portico,Banner};
    case Cathedral:return {Portico,Heart};
    case Monument:return {Portico};
    case Harbor:case DeepHarbor:return {Coin,Grain};
    case NavalStation:return {Hammer,Anchor};
    case Barracks:return {Hammer,Shield};
    case WarCollege:return {Swords,Shield};
    case Shelter:case WeatherNet:return {Umbrella};
    case ClimateLab:return {Grain,Flask};
    case Airstrip:return {Hammer,Flask};
    case Airbase:return {Plane};
    case AirCommand:return {Plane,Reach};
    case Station:return {Star,Flask};
    case Moon:return {Star,Ingots};
    case Colony:return {Star};
    default:return {Blank};
    }
}

// All shapes use a 20-unit square centered on the given point. Distinct
// silhouettes carry the meaning even when two colors are hard to separate.
static void draw(Client& ui,Mark mark,float x,float y,float r){
    const float s=r*.1f;
    auto stroke=[&](Color color,float a,float b,float c,float d,float weight=2){
        ui.line(x+s*a,y+s*b,x+s*c,y+s*d,color,max(1.f,s*weight));
    };
    auto shape=[&](Color color,std::initializer_list<Pt> points){
        ComPtr<ID2D1PathGeometry> path;
        ComPtr<ID2D1GeometrySink> sink;
        if(FAILED(ui.factory->CreatePathGeometry(&path))||FAILED(path->Open(&sink)))return;
        auto at=[&](Pt p){return Pt{x+p.x*s,y+p.y*s};};
        auto p=points.begin();
        sink->BeginFigure(at(*p++),D2D1_FIGURE_BEGIN_FILLED);
        for(;p!=points.end();++p)sink->AddLine(at(*p));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        if(SUCCEEDED(sink->Close()))ui.rt->FillGeometry(path.Get(),ui.pen(color));
    };
    constexpr Color food=0xace66f,work=0xffa361,science=0x99dffc,culture=0xd5a9fd;
    switch(mark){
    case Grain:
        stroke(food,0,-5,0,10);
        shape(food,{{0,-10},{2,-7},{0,-3},{-2,-7}});
        for(float d:{-1.f,1.f})for(float h:{-6.f,-1.f,4.f})
            shape(food,{{d,h+3},{d*6,h},{d*5,h+4},{d,h+6}});
        break;
    case Roof:
        shape(0x8de3b9,{{-10,-1},{0,-10},{10,-1},{7,-1},{7,8},{2,8},{2,1},{-2,1},{-2,8},{-7,8},{-7,-1}});
        break;
    case Hammer:
        stroke(work,-7,8,3,-3,4);
        shape(work,{{-5,-7},{-1,-10},{9,0},{6,3},{0,-3},{-4,-4},{-8,-3}});
        break;
    case Ingots:
        for(float a:{-5.f,5.f})shape(paper,{{a-4,7},{a-2,1},{a+2,1},{a+4,7}});
        shape(paper,{{-4,-1},{-2,-7},{2,-7},{4,-1}});
        break;
    case Coin:
        ui.dot(x,y,s*9,gold);
        ui.dot(x,y,s*6,0x93612a,1.4f*s);
        shape(ink,{{0,-4},{3,0},{0,4},{-3,0}});
        break;
    case Arrows:
        for(float d:{-1.f,1.f}){
            stroke(gold,-8*d,-4*d,6*d,-4*d,2.6f);
            shape(gold,{{4*d,-8*d},{10*d,-4*d},{4*d,0}});
        }
        break;
    case Flask:
        shape(science,{{-3,-8},{3,-8},{3,-3},{9,7},{7,9},{-7,9},{-9,7},{-3,-3}});
        stroke(science,-5,-8,5,-8);
        shape(ink,{{-1,-7},{1,-7},{1,-2},{3,1},{-3,1},{-1,-2}});
        ui.dot(x-2*s,y+5*s,1.3f*s,ink);
        break;
    case Portico:
        shape(culture,{{-10,-3},{0,-9},{10,-3}});
        for(float a:{-6.f,0.f,6.f})stroke(culture,a,-1,a,6,3);
        stroke(culture,-9,8,9,8,2.5f);
        break;
    case Shield:
        shape(0x78baff,{{-8,-6},{0,-9},{8,-6},{7,3},{0,10},{-7,3}});
        shape(0x386691,{{0,-6},{5,-4},{4,2},{0,6}});
        break;
    case Heart:
        ui.dot(x-4*s,y-3*s,5*s,red);ui.dot(x+4*s,y-3*s,5*s,red);
        shape(red,{{-8,0},{0,-3},{8,0},{0,9}});
        break;
    case Banner:
        stroke(culture,-6,-9,-6,9);
        shape(culture,{{-6,-8},{9,-8},{5,-3},{9,2},{-6,2}});
        break;
    case Anchor:
        ui.dot(x,y-6*s,2.6f*s,mint,2*s);
        stroke(mint,0,-4,0,8,2.5f);stroke(mint,-5,-1,5,-1);
        for(float d:{-1.f,1.f}){
            stroke(mint,0,8,d*8,3,2.5f);
            shape(mint,{{d*9,0},{d*4,2},{d*8,6}});
        }
        break;
    case Swords:
        for(float d:{-1.f,1.f}){
            stroke(red,-8*d,8,6*d,-6,2.6f);
            stroke(red,-8*d,2,-2*d,8);
            shape(red,{{4*d,-7},{9*d,-9},{7*d,-4}});
        }
        break;
    case Umbrella:
        shape(mint,{{-10,0},{-8,-5},{-4,-8},{4,-8},{8,-5},{10,0},{5,-1},{0,0},{-5,-1}});
        stroke(mint,0,-2,0,8);stroke(mint,0,8,-4,8);stroke(mint,-4,8,-4,5);
        break;
    case Plane:
        shape(science,{{0,-10},{2,-6},{2,-3},{9,2},{9,4},{2,2},{1,6},{4,8},{4,10},
                       {0,9},{-4,10},{-4,8},{-1,6},{-2,2},{-9,4},{-9,2},{-2,-3},{-2,-6}});
        break;
    case Reach:
        for(float d:{-1.f,1.f}){
            stroke(science,d*9,-6,d*9,6);
            stroke(science,d*6,0,d,0);
            stroke(science,d*6,0,d*2,-4);stroke(science,d*6,0,d*2,4);
        }
        break;
    case Star:
        shape(gold,{{0,-10},{3,-3},{10,0},{3,3},{0,10},{-3,3},{-10,0},{-3,-3}});
        break;
    case Blank:break;
    }
}
}

static int projectMarks(Client& ui,int project,float x,float y,float r=9.f){
    const auto pair=benefitsArt::forProject(project);
    if(!pair.first)return 0;
    if(!pair.second){benefitsArt::draw(ui,pair.first,x,y,r);return 1;}
    benefitsArt::draw(ui,pair.first,x-1.25f*r,y,r);
    benefitsArt::draw(ui,pair.second,x+1.25f*r,y,r);
    return 2;
}
