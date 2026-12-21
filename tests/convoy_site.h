#pragma once
#include "../src/terrain_ops.h"

static V tidalBank(const Navigation& nav){
    V bank{},site;
    float best=1e9f;
    for(int i=0;i<nav.N;++i){
        if(nav.tiles[i]!=Surface::Shoal)continue;
        V at=nav.pos(i);
        float d=sq(at-nav.home(0));
        if(d<best&&coast::launchSite(nav,at,site)){bank=at;best=d;}
    }
    return bank;
}
