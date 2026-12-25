#pragma once
#include "world.h"
#include <d2d1.h>
#include <dwrite.h>

namespace empire {
// Pointy hexes in odd-row offset coordinates. Camera origin is the centre
// of tile zero and radius is measured from the centre to the north vertex.
struct Camera { float x=0, y=0, r=50; };
D2D1_POINT_2F center(const Camera& cam,int tile);
int pick(const Camera& cam,float x,float y);
void releaseAtlas();
void drawAtlas(ID2D1RenderTarget* rt,IDWriteFactory* fonts,const World& w,
               const Camera& cam,int viewer,int selection,int hover,float time);
}
