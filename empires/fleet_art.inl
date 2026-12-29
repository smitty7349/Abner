// Right-facing fleet in a shallow three-quarter view. Near rail slopes
// toward the bow. The water and wake belong to the moving map layer.
namespace fleetArt {
constexpr Color ice=0xe3f1e9, glass=0x83edfb, iron=0x334957, copper=0xe09444,
    oak=0xa96237, rope=0xf4cd84, linen=0xfff3d0;

void pennant(Pen& p,float x,float y,Color c){
    p.shape(c,{{x,y},{x-5,y-1},{x-11,y+1},{x-8,y+3},{x-10,y+5},{x-5,y+4},{x,y+5}},2);
    p.line(x-1,y+1,x-5,y,light,1);
}

// Curved lateen, with a sewn-in band of the owner's sailcloth.
void lateen(Pen& p,float x,float y,float w,Color c){
    p.shape(linen,{{x,y},{x+w,3},{x+w*.49f,1},{x-1,3},{x+2,-4}},2.6f);
    p.shape(c,{{x,y},{x+w,3},{x+w*.55f,0},{x+1,y+6}});
    p.shape(rope,{{x+1,-2},{x+w*.6f,1},{x-1,3}});
}

void sailship(Pen& p,int kind,Color c){
    // Carved stern, gunwale, planked side and gilded projecting ram.
    p.shape(oak,{{-27,-5},{-22,-4},{-17,0},{13,2},{24,-1},{22,8},{27,10},
        {17,14},{8,15},{-14,13},{-23,9}},3);
    p.shape(leather,{{-24,3},{-17,6},{14,9},{23,4},{19,12},{9,15},{-14,13},{-22,9}});
    p.shape(dark(c),{{-26,-4},{-19,1},{-17,5},{-24,3}});
    p.shape(c,{{-24,1},{-17,4},{13,6},{23,1},{22,6},{14,10},{-16,8},{-23,5}});
    p.line(-24,1,-17,4,rope,1.5f);p.line(-17,4,13,6,rope,1.5f);
    p.line(13,6,23,1,rope,1.5f);p.line(-16,11,11,13,copper,1.4f);
    if(kind==Galley){
        p.shape(copper,{{15,8},{23,6},{28,9},{17,13}},2);
        p.disc(19,8,1.7f,ice);p.oval(20,8,1,1,outline);
        p.rod(-3,3,-3,-20,oak,2);
        pennant(p,-3,-21,c);
        p.shape(linen,{{-17,-15},{8,-13},{13,-6},{11,2},{0,0},{-15,1},{-13,-6}},3);
        for(float x:{-14.f,-4.f,5.f}){
            p.shape(c,{{x,-14},{x+5,-13},{x+8,-6},{x+6,0},{x+2,0},{x+3,-6}});
        }
        p.rod(-18,-15,10,-13,rope,1.4f);
        for(int i=0;i<5;++i){
            float x=-14+6.f*i,y=6+0.4f*i;
            p.rod(x,y,x-8,y+7,copper,1.5f);
            p.disc(x,y,2.1f,c);p.oval(x-.4f,y-.5f,1,1,light);
        }
    }else{
        p.rod(16,3,28,-6,rope,1.5f);
        p.line(-23,0,-4,-18,leather,1.3f);p.line(-4,-18,27,-5,leather,1.3f);
        p.rod(-4,3,-4,-21,oak,1.8f);
        if(kind==Frigate){
            p.rod(10,4,10,-15,oak,1.4f);
            pennant(p,-4,-21,c);
            lateen(p,13,-12,11,c);
            p.shape(linen,{{4,-10},{14,-10},{17,-5},{16,3},{4,2}},2.3f);
            p.shape(c,{{5,-5},{17,-5},{17,-2},{5,-2}});
            p.shape(linen,{{-12,-16},{1,-16},{5,-12},{4,-8},{-12,-9},{-10,-12}},2.4f);
            p.shape(linen,{{-16,-9},{3,-9},{6,-4},{5,3},{-4,1},{-16,2},{-13,-4}},3);
            p.shape(c,{{-8,-15},{-3,-15},{1,-10},{-5,-10}});
            p.shape(c,{{-9,-8},{-3,-8},{0,-4},{-1,2},{-6,1},{-5,-4}});
            p.line(-17,-9,5,-9,oak,1.6f);
            for(int i=0;i<5;++i){
                float x=-17+7.f*i,y=6+0.5f*i;
                p.disc(x,y,1.9f,iron);p.oval(x-.5f,y-.5f,.9f,.6f,steel);
            }
        }else{
            pennant(p,-4,-21,c);
            lateen(p,5,-15,19,c);
            p.shape(iron,{{-15,-16},{2,-17},{5,-10},{2,2},{-7,0},{-20,1},{-14,-7}},3);
            p.shape(c,{{-14,-16},{2,-17},{4,-13},{-14,-12}});
            p.line(-13,-3,-3,-8,linen,1.6f);p.line(-12,-8,-3,-3,linen,1.6f);
            p.oval(-8,-8,4,3.5f,linen);p.line(-8,-7,-8,-5,linen,4);
            for(float x:{-10.f,-6.f})p.oval(x,-8,1.2f,1.1f,outline);
            p.shape(copper,{{-26,-4},{-19,0},{-18,5},{-24,3}});
            for(float x:{-13.f,-3.f,7.f})p.rod(x,6,x+4,12,iron,2.3f);
        }
    }
}

// Steel slab, shadowed keel, near-side belt and painted bow facets.
void hull(Pen& p,Color c){
    p.shape(shade,{{-27,2},{-18,-4},{13,-2},{28,2},{23,11},{14,15},{-21,12}},3.5f);
    p.shape(iron,{{-26,4},{14,9},{23,6},{19,12},{14,15},{-21,12}});
    p.shape(steel,{{-27,2},{-18,-4},{13,-2},{28,2},{14,8}});
    p.shape(shade,{{-22,2},{-16,-2},{13,0},{23,2},{13,6}});
    p.shape(c,{{-25,3},{14,8},{14,13},{-23,9}});
    p.shape(dark(c),{{14,8},{28,2},{24,9},{14,13}});
    p.line(-26,2,14,7,ice,1.3f);
    p.line(14,7,27,2,steel,1.2f);
    p.shape(ice,{{7,7},{11,7.5f},{8,12},{4,11.5f}});
    p.oval(21,7,1.5f,1.1f,outline);
    for(float x:{-20.f,-15.f,-10.f})p.oval(x,8+x*.1f,1.4f,1.1f,outline);
}

// Armored wheelhouse. The roof and angled windscreen wrap onto the front face.
void cabin(Pen& p,float x,float y,Color c){
    p.shape(steel,{{x-8,y-1},{x-7,y-11},{x+4,y-10},{x+7,y-3},{x+5,y},{x-1,y+1}},2.8f);
    p.shape(shade,{{x+1,y-8},{x+5,y-9},{x+7,y-3},{x,y+1}});
    p.shape(outline,{{x-7,y-8},{x+1,y-7},{x+5,y-9},{x+6,y-6},{x+1,y-3},{x-7,y-4}});
    p.line(x-6,y-7,x-1,y-6,glass,1.6f);p.line(x+2,y-6,x+5,y-8,glass,1.5f);
    p.shape(c,{{x-9,y-9},{x-5,y-12},{x+6,y-11},{x+1,y-8}},1.6f);
    p.line(x-7,y-10,x+1,y-9,ice,1);
}

void funnel(Pen& p,float x,float y,Color c){
    p.shape(iron,{{x,y+11},{x-3,y},{x+3,y},{x+6,y+11}},2.5f);
    p.shape(c,{{x-2,y+3},{x+4,y+3},{x+5,y+7},{x-1,y+7}});
    p.oval(x,y,4,1.8f,steel);p.oval(x,y,3,1,outline);
}

void gun(Pen& p,float x,float y,Color c,float slope,float reach){
    for(float d:{3.f,0.f}){
        p.rod(x+d,y-2,x+reach+d,y-slope-2,steel,1.9f);
        p.line(x+reach+d-2,y-slope-1,x+reach+d,y-slope-2,iron,2.3f);
    }
    p.shape(shade,{{x-6,y},{x-5,y-5},{x,y-7},{x+4,y-5},{x+5,y},{x+1,y+2}},2.8f);
    p.shape(c,{{x-5,y-5},{x,y-7},{x+4,y-5},{x+1,y-3}});
    p.shape(steel,{{x-5,y-5},{x+1,y-3},{x+1,y+1},{x-6,y}});
    p.line(x-4,y-4,x,y-3,ice,1);
}

void warship(Pen& p,int kind,Color c){
    if(kind==PatrolBoat){
        // Low planing hull with a single slanted, glazed bridge.
        p.shape(steel,{{-24,2},{-13,-4},{11,-2},{27,-3},{19,8},{11,13},{-19,10}},3.4f);
        p.shape(iron,{{-23,3},{11,7},{27,-3},{19,8},{11,13},{-19,10}});
        p.shape(c,{{-23,3},{10,6},{25,0},{16,8},{10,11},{-21,8}});
        p.line(-23,2,11,6,ice,1.5f);p.line(11,6,26,-2,ice,1.5f);
        p.rod(-8,0,-11,-15,iron,2);pennant(p,-11,-15,c);
        cabin(p,-7,2,c);gun(p,10,2,c,5,10);
        return;
    }
    hull(p,c);
    if(kind==Battleship){
        // Stepped main batteries, armored tower and spotter mast.
        funnel(p,-16,-12,c);
        p.rod(-7,-6,-7,-21,steel,2.3f);
        p.rod(-13,-18,-1,-18,iron,2);
        p.shape(iron,{{-18,2},{-13,-9},{-3,-10},{5,4}},3);
        cabin(p,-7,-4,c);p.line(-13,-3,-3,-2,steel,2);
        gun(p,4,-3,c,6,13);gun(p,12,4,c,5,14);
        p.shape(steel,{{-21,5},{0,7},{-3,10},{-19,8}});
        for(float x:{-16.f,-9.f,-2.f})p.oval(x,9+x*.13f,1.8f,1.5f,iron);
    }else if(kind==Cruiser){
        // Wide phased array and twin elevated flak mounts.
        p.shape(steel,{{-12,2},{-6,-17},{0,-17},{6,4}},3);
        p.shape(dark(c),{{-4,-16},{0,-17},{6,4},{-2,4}});
        p.shape(c,{{-13,-19},{-9,-21},{6,-19},{5,-13},{-12,-15}},3);
        for(float x:{-9.f,-5.f,-1.f,3.f})p.line(x,-19,x-1,-15+x*.12f,iron,1.7f);
        cabin(p,-3,2,c);
        gun(p,-17,2,c,14,5);gun(p,12,4,c,15,6);
    }else{
        // Twin raked stacks and hedgehog launcher on the quarterdeck.
        funnel(p,-16,-11,c);funnel(p,-8,-14,c);
        p.rod(3,-8,0,-19,steel,1.6f);
        p.rod(-4,-17,6,-16,steel,1.6f);
        cabin(p,3,2,c);gun(p,14,4,c,6,10);
        for(float x:{-20.f,-15.f,-10.f}){
            p.rod(x+2,4,x,-1,shade,3);p.oval(x,-1,2,1.4f,outline);
        }
    }
}

void utility(Pen& p,int kind,Color c){
    hull(p,c);
    if(kind==Transport){
        // Open troop well with three helmets and a ribbed landing gate.
        funnel(p,-15,-14,c);
        cabin(p,-13,1,c);
        p.shape(iron,{{-7,1},{-4,-6},{17,-4},{23,2},{11,5}},2.4f);
        for(float x:{-2.f,5.f,12.f}){
            p.disc(x,-4,3,leather);
            p.oval(x,-6,3.7f,3.4f,outline);p.oval(x,-6,3,2.8f,c);
            p.line(x-3,-5,x+4,-5,steel,1.6f);
        }
        p.shape(steel,{{-9,-2},{13,0},{13,6},{-10,3}},2);
        p.shape(shade,{{13,-1},{23,-6},{26,2},{13,7}},2.4f);
        for(float y:{0.f,3.f,6.f})p.line(15,y,23,y-4,steel,1.2f);
        for(float x:{-7.f,-1.f,5.f})p.line(x,-2,x,3,iron,1.5f);
    }else if(kind==Tender){
        // A-frame repair crane and high-contrast aid emblem.
        p.rod(-17,2,-10,-15,copper,3);p.rod(-17,-9,3,-20,copper,3);
        p.line(-16,-8,2,-18,rope,1.3f);
        p.disc(-16,-8,2.4f,steel);p.disc(3,-20,1.5f,iron);
        p.line(3,-19,3,-12,outline,2);p.disc(3,-12,1.8f,copper);
        funnel(p,12,-13,c);cabin(p,10,4,c);
        p.shape(c,{{-13,-6},{-2,-5},{-2,6},{-13,5}},2.5f);
        p.line(-11,0,-4,0,ice,3);p.line(-7.5f,-4,-7.5f,4,ice,3);
    }else{
        p.rod(8,-4,8,-17,steel,1.8f);pennant(p,8,-17,c);
        cabin(p,10,3,c);
        // Spiked mines on an inclined launch rack.
        p.rod(-26,3,3,1,iron,2.4f);
        for(float x:{-18.f,-4.f}){
            p.rod(x-6,-10,x+6,1,steel,1.7f);
            p.rod(x+6,-10,x-6,1,steel,1.7f);
            p.rod(x,-13,x,2,steel,1.8f);
            p.disc(x,-4,5.3f,iron);p.oval(x-2,-6,2,1.6f,steel);
            p.line(x-4,-2,x+4,-3,sun,2);
        }
    }
}

void sub(Pen& p,Color c){
    p.shape(iron,{{-22,6},{-26,-6},{-21,-5},{-13,3},{-9,6},{-25,12}},2.7f);
    p.shape(iron,{{-26,3},{-10,-2},{5,-2},{20,1},{27,6},{26,10},{20,14},
        {8,15},{-14,11},{-26,7}},3.2f);
    p.shape(outline,{{-24,7},{3,11},{19,12},{26,8},{24,12},{18,14},{7,15},{-15,11}});
    p.shape(shade,{{-24,4},{-8,-1},{5,-1},{21,3},{23,6},{4,4}});
    p.line(-19,3,4,2,steel,1.2f);
    p.shape(c,{{-23,4},{-3,5},{18,9},{3,9},{-19,6}});
    p.rod(1,-5,1,-16,steel,1.6f);p.rod(-1,-16,6,-16,steel,2);
    p.shape(iron,{{-11,1},{-6,-9},{3,-10},{7,2},{0,4}},2.6f);
    p.shape(c,{{-6,-9},{3,-10},{4,-5},{-8,-4}});
    p.line(-4,-6,3,-7,outline,2);p.line(-2,-6,2,-7,glass,1);
    p.shape(shade,{{-6,5},{4,6},{-7,13},{-15,12}},2);
    p.shape(c,{{-10,8},{-6,12},{-14,12}});
    for(float x:{17.f,22.f})p.oval(x,9,1.6f,1.1f,outline);
}

void flattop(Pen& p,Color c,int aboard){
    hull(p,c);
    p.shape(iron,{{-28,-1},{-17,-10},{24,-5},{28,-2},{17,9},{-27,4}},3.2f);
    p.shape(shade,{{-28,-1},{-17,-10},{24,-5},{28,-2},{17,6},{-28,1}});
    p.shape(c,{{-28,-1},{-24,-4},{21,1},{17,5},{-28,0}});
    p.line(-24,-1,19,3,ice,1.3f);p.line(-17,-8,24,-4,steel,1.3f);
    for(float x:{-4.f,2.f,8.f,14.f,20.f})p.line(x,-2+x*.1f,x+3,-1.7f+x*.1f,ice,1.2f);
    p.rod(-9,-9,-9,-21,steel,1.6f);p.rod(-14,-19,-4,-19,steel,1.7f);
    cabin(p,-9,-5,c);
    // One parked airframe per occupied deck slot.
    for(int slot=0;slot<aboard;++slot){
        const float x=1.f-17*slot;
        float y=x*.1f;
        p.shape(ice,{{x-6,y-3},{x-2,y-2},{x-3,y-6},{x+3,y-2},{x+9,y+1},
            {x+3,y+2},{x-6,y+5},{x-3,y+1},{x-7,y+1}},2.2f);
        p.line(x-4,y,x+2,y,c,2.2f);p.oval(x+3,y,2,1,outline);
    }
}
} // namespace fleetArt

void fleetModel(Pen& p,int kind,Color c,int aboard){
    switch(kind){
    case Galley: case Frigate: case Privateer: fleetArt::sailship(p,kind,c); break;
    case PatrolBoat: case Destroyer: case Cruiser: case Battleship: fleetArt::warship(p,kind,c); break;
    case Transport: case Tender: case Minelayer: fleetArt::utility(p,kind,c); break;
    case Submarine: fleetArt::sub(p,c); break;
    case Carrier: fleetArt::flattop(p,c,aboard); break;
    }
}
