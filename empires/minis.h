#pragma once
#include "atlas.h"

namespace empire {
// Figure coordinates use the same logical pixels as the board and inspector.
void drawFigure(ID2D1RenderTarget* rt,int kind,int side,float x,float y,float size,float time);
void drawService(ID2D1RenderTarget* rt,int project,int side,float x,float y,float radius,int aboard=2);
struct Transit {
    std::vector<int> path;
    Tile stationed{},moving{};
    ULONGLONG began=0;
    float progress()const{
        if(path.size()<2)return 1;
        return float(GetTickCount64()-began)/(235+90*float(path.size()-1));
    }
};
void drawMinis(ID2D1RenderTarget* rt,IDWriteFactory* fonts,const World& w,
               const Camera& cam,int viewer,int selection,int hover,float time,int selectedKind=-1,const Transit* march=nullptr);
// Caller checks ownership and line of sight before inspecting the tile.
int pickFigure(const Tile& t,const Camera& cam,int tile,float x,float y);
void releaseMinis();
}
