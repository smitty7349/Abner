// Flight miniatures face up and right. Keep large patches of paint on the
// wings and place the glass above the fuselage so both read at map scale.
namespace airArt {
void canopy(Pen& p,float x,float y){
    p.shape(0x17617b,{{x-7,y+2},{x-5,y-3},{x,y-5},{x+5,y-4},{x+8,y},{x+3,y+2},{x-3,y+3}},3.6f);
    p.shape(lens,{{x-5,y},{x-3,y-3},{x+1,y-4},{x+4,y-3},{x+1,y},{x-4,y+1}});
    p.line(x-4,y-1,x,y-3,light,1.6f);
    p.line(x+1,y-4,x+4,y+2,outline,1.5f);
}
void exhaust(Pen& p,float x,float y){
    p.shape(sun,{{x+1,y-3},{x-8,y+2},{x+2,y+3}},2.2f);
    p.line(x-4,y+1,x+1,y,light,2);
    p.shape(gunmetal,{{x-1,y-3},{x+7,y-5},{x+8,y+2},{x,y+3}},3);
    p.line(x+1,y-3,x+2,y+2,steel,2);
}
void jet(Pen& p,Color c,bool interceptor){
    // Split tail and paired burners. The interceptor reverses the sweep
    // and puts a second pair of blades ahead of the cockpit.
    for(float s:{-1.f,1.f}){
        p.shape(shade,{{-11,2},{-22+2*s,4+10*s},{-16+2*s,3+10*s},{-4,1}},3.5f);
        if(interceptor){
            p.shape(steel,{{-15,3},{5+4*s,-1+21*s},{13+4*s,-2+21*s},{5,7*s},{10,-2}},4.2f);
            p.shape(c,{{-3,7*s},{6+4*s,-1+21*s},{13+4*s,-2+21*s},{3,7*s}});
            p.line(3,7*s,13+4*s,-2+21*s,light,1.5f);
            p.shape(shade,{{6,-1},{10+2*s,-2+11*s},{16+2*s,-3+11*s},{16,-3}},3);
        }else{
            p.shape(steel,{{-12,2},{-15+4*s,2+21*s},{-8+4*s,1+21*s},{14,-3}},4.2f);
            p.shape(shade,{{-12,2},{-15+4*s,2+21*s},{-11+4*s,2+21*s},{-5,1}});
            p.shape(c,{{-7,8*s},{-11+4*s,2+21*s},{-8+4*s,1+21*s},{10,-2}});
            p.line(-8+4*s,1+21*s,9,-2,light,1.5f);
        }
        exhaust(p,-19+s,4+4*s);
        p.shape(enamel,{{-16+s,3+7*s},{2+s,7*s},{8,-2},{-16,3}},3);
        p.line(-14+s,3+5*s,0,5*s,frost,1.6f);
    }
    p.shape(interceptor?gunmetal:frost,{{-14,-1},{7,-7},{19,-7},{27,-5},{25,-3},{13,2},{-12,6}},4);
    p.shape(interceptor?shade:enamel,{{-13,2},{18,-4},{25,-4},{13,2},{-12,6}});
    p.shape(c,{{-14,0},{16,-6},{26,-5},{10,-2},{-13,3}});
    p.shape(c,{{-13,1},{-21,-9},{-15,-10},{-4,-1}},3.5f);
    p.line(-20,-8,-15,-9,light,1.7f);
    canopy(p,9,-5);
    p.line(18,-6,23,-6,light,1.6f);
}
void bomber(Pen& p,Color c){
    // A deep flying wing with a stepped trailing edge and buried turbines.
    p.shape(gunmetal,{{26,-5},{-13,-21},{-24,-19},{-16,-9},{-21,-5},{-14,1},{-20,6},
                      {-11,9},{-16,16},{-8,17},{-11,23},{0,22},{26,-2}},4.5f);
    p.shape(enamel,{{26,-5},{-13,-21},{-24,-19},{-11,-13},{-7,-5},{-16,4},{3,1}});
    p.shape(shade,{{24,-4},{6,1},{-8,17},{-11,23},{0,22}});
    p.shape(c,{{-22,-19},{-13,-21},{19,-6},{23,-3},{0,22},{-8,23},{14,-3}});
    p.line(-13,-20,12,-8,frost,1.5f);p.line(20,-2,-1,21,frost,1.5f);
    for(float s:{-1.f,1.f}){
        float x=-12+2*s,y=2+7*s;
        p.shape(steel,{{x-2,y-3},{x+12,y-5},{x+16,y-2},{x+1,y+3}},3.5f);
        p.shape(enamel,{{x+1,y+2},{x+8,y-2},{x+15,y-2}});
        p.line(x,y-2,x+1,y+2,outline,4);
        p.line(x,y-1,x+1,y+2,sun,1.8f);
    }
    p.shape(shade,{{-15,2},{2,-7},{13,-8},{25,-5},{23,-2},{7,4},{-12,6}},3.6f);
    p.shape(gunmetal,{{-12,4},{16,-3},{24,-4},{7,4}});
    p.shape(steel,{{-13,2},{1,-5},{12,-6},{1,-1}});
    canopy(p,13,-5);
}
void observer(Pen& p,Color c){
    // Canvas parasol wing, glazed observation blister and exposed prop.
    p.shape(c,{{-24,-5},{-17,-6},{-9,3},{-13,15},{-20,16},{-23,6}},4);
    p.line(-21,-4,-18,15,light,2);
    p.shape(canvas,{{-7,-17},{3,-23},{8,-21},{16,15},{12,20},{1,22},{-3,17}},4);
    p.shape(c,{{-7,-17},{3,-23},{8,-21},{9,-14},{-6,-10}});
    p.shape(c,{{-2,13},{14,9},{16,15},{12,20},{1,22},{-3,17}});
    p.line(-6,-11,9,-15,light,2);p.line(-2,14,14,10,light,2);
    p.line(6,-20,13,14,light,1.8f);
    p.shape(brass,{{-24,3},{3,-7},{17,-9},{22,-5},{20,2},{7,6},{-22,7}},4.5f);
    p.shape(bronze,{{-22,6},{6,1},{20,-2},{20,2},{7,6},{-22,7}});
    p.shape(c,{{-23,4},{-26,-5},{-21,-7},{-11,2}},3.2f);
    p.line(-9,1,-8,6,light,2.5f);
    canopy(p,3,-3);
    p.shape(enamel,{{13,-8},{19,-9},{22,-5},{20,2},{15,3}},3);
    p.oval(23,-5,4,13,frost,.35f);
    p.rod(20,-17,26,7,steel,2.7f);
    p.disc(23,-5,3.4f,c);p.oval(24,-6,1.6f,1.4f,light);
}
void torpedo(Pen& p,Color c){
    // Gull wing and an exposed, brass-tipped anti-ship torpedo.
    for(float s:{-1.f,1.f}){
        p.shape(steel,{{4,-1},{10,10*s},{5+4*s,-1+21*s},{-5+4*s,1+21*s},
                       {-7,10*s},{-12,2}},4);
        p.shape(c,{{-7,10*s},{10,10*s},{5+4*s,-1+21*s},{-5+4*s,1+21*s}});
        p.line(-6+3*s,1+16*s,7+3*s,-1+16*s,light,2.3f);
        p.shape(enamel,{{-24,5},{-22+2*s,4+11*s},{-17+2*s,3+11*s},{-10,2}},3.6f);
    }
    p.shape(enamel,{{-24,2},{1,-7},{17,-9},{22,-6},{22,0},{9,5},{-22,7}},4);
    p.shape(steel,{{-23,3},{1,-7},{17,-9},{20,-5},{2,-2}});
    p.shape(c,{{-23,3},{-26,-6},{-19,-7},{-11,1}},3.5f);
    canopy(p,4,-5);
    p.rod(21,-15,26,5,steel,2);p.disc(23,-5,3.4f,brass);
    p.rod(-3,3,-1,9,gunmetal,3);p.rod(10,1,11,6,gunmetal,3);
    p.shape(brass,{{-11,6},{-5,9},{-8,15},{-12,15},{-10,10}},3);
    p.shape(frost,{{-8,7},{17,2},{22,4},{23,7},{19,10},{-7,13}},3.6f);
    p.shape(shade,{{-7,11},{20,6},{19,10},{-7,13}});
    p.shape(sun,{{15,3},{19,3},{23,6},{19,10},{16,10}},2.5f);
}
// High-wing lifter and its electronic escort share turbine pods.
void turbine(Pen& p,float x,float y,Color c){
    p.shape(gunmetal,{{x-10,y-2},{x+2,y-5},{x+6,y-2},{x+5,y+3},{x-9,y+4}},3.2f);
    p.shape(c,{{x-8,y-2},{x+2,y-5},{x+3,y+2},{x-8,y+3}});
    p.line(x-8,y-2,x+1,y-4,frost,1.7f);
    p.oval(x+4,y-1,3.7f,4.9f,steel);
    p.oval(x+5,y-1,2.6f,3.6f,outline);
    p.oval(x+5,y-1,1.2f,1.6f,sun);
}
void transport(Pen& p,Color c){
    p.shape(enamel,{{-26,-6},{-19,-8},{-10,3},{-12,16},{-20,17},{-23,3}},4);
    p.shape(c,{{-21,4},{-26,-11},{-19,-12},{-8,2}},4);
    p.line(-25,-9,-18,-10,light,2);
    p.shape(steel,{{-15,-16},{-12,-20},{-3,-22},{11,-5},{0,0},{-13,-4}},4);
    p.shape(c,{{-15,-16},{-12,-20},{-3,-22},{1,-17},{-14,-13}});
    turbine(p,4,-14,c);
    p.shape(shade,{{-22,0},{-7,-7},{14,-10},{23,-8},{27,-3},{25,3},{15,8},{-7,11},{-17,7},{-22,6}},4.5f);
    p.shape(frost,{{-22,0},{-7,-7},{14,-10},{23,-8},{26,-4},{-5,2}});
    p.shape(c,{{-21,1},{15,-5},{24,-2},{12,2},{-8,6},{-20,4}});
    p.shape(outline,{{10,-7},{19,-9},{24,-7},{26,-4},{21,-2},{13,-2}});
    p.shape(lens,{{13,-6},{18,-8},{20,-4},{15,-3}});
    p.shape(steel,{{20,-8},{24,-6},{25,-4},{22,-4}});
    p.shape(enamel,{{8,3},{16,1},{16,6},{9,7}},2.3f);
    p.line(10,4,14,3,light,1.5f);
    p.shape(steel,{{-9,1},{6,-2},{1,21},{-9,23},{-13,20}},4.2f);
    p.shape(c,{{-12,15},{2,12},{1,21},{-9,23},{-13,20}});
    p.line(5,-1,1,20,light,2);
    turbine(p,6,13,c);
}
void electronic(Pen& p,Color c){
    for(float s:{-1.f,1.f}){
        p.shape(steel,{{-15,3},{-16+4*s,3+20*s},{-9+4*s,2+20*s},{14,-3}},4);
        p.shape(c,{{-16+4*s,3+20*s},{-9+4*s,2+20*s},{1+2*s,12*s},{-15+2*s,2+12*s}});
        p.line(-15+3*s,3+15*s,-4+3*s,1+15*s,light,2);
        turbine(p,2+2*s,12*s,c);
    }
    p.shape(steel,{{-24,1},{10,-8},{21,-8},{27,-4},{25,0},{8,5},{-23,7}},4.3f);
    p.shape(enamel,{{-23,5},{20,-3},{26,-3},{25,0},{8,5},{-23,7}});
    p.shape(c,{{-23,3},{-26,-9},{-20,-10},{-10,0}},3.2f);
    p.shape(0x17617b,{{13,-6},{20,-8},{24,-6},{19,-3},{14,-3}},2.8f);
    p.line(15,-5,19,-6,lens,2);
    p.line(5,2,16,0,light,1.8f);
    // Rotodome stands clear of the back on a pair of pylons.
    p.rod(-9,2,-10,-6,shade,3);p.rod(4,0,2,-7,shade,3);
    p.oval(-4,-7,16,11,outline);p.oval(-4,-8,14,9,c);
    p.oval(-4,-9,12,7,gunmetal);p.oval(-4,-9,8,5,enamel);
    p.line(-15,-7,7,-11,frost,3);
    p.disc(-4,-9,3,sun);p.oval(-5,-10,1.4f,1.4f,light);
}
void fan(Pen& p,float x,float y,Color c){
    p.oval(x,y+1,11.8f,9.7f,outline);p.oval(x,y,10.4f,8.3f,c);
    p.oval(x,y,7.7f,6,outline);
    for(float a:{-1.f,1.f}){
        p.line(x,y,x+a*6,y+a*3,steel,2.3f);
        p.line(x,y,x+a*4,y-a*4,steel,2.3f);
    }
    p.disc(x,y,2.4f,brass);
    p.line(x-7,y-5,x-1,y-7,light,1.5f);
}
void gunship(Pen& p,Color c){
    // Armored assault VTOL with counter-rotating lift fans and chin gun.
    p.shape(c,{{-25,-10},{-18,-11},{-12,1},{-14,16},{-20,17},{-24,6}},4);
    p.line(-23,-6,-19,14,light,2);
    p.shape(enamel,{{-23,2},{-6,-4},{4,-13},{9,-11},{7,12},{-5,11},{-8,6},{-23,7}},4);
    fan(p,-2,-15,c);
    p.rod(13,6,27,3,gunmetal,5);p.line(16,5,27,2,steel,1.6f);
    p.shape(steel,{{-12,0},{-4,-7},{13,-10},{21,-7},{24,-1},{22,4},{7,8},{-6,7}},4);
    p.shape(gunmetal,{{-10,3},{6,1},{22,-3},{24,-1},{22,4},{7,8},{-6,7}});
    p.shape(c,{{-10,0},{-3,-6},{3,-7},{0,2},{-9,4}});
    canopy(p,13,-5);
    p.line(13,4,20,2,sun,2.2f);
    p.shape(enamel,{{-9,3},{5,1},{14,14},{0,17}},3.6f);
    p.shape(steel,{{7,10},{17,8},{22,10},{22,16},{10,19}},3.6f);
    p.oval(19,13,3.6f,4.3f,outline);
    p.oval(18,11,1.3f,1.3f,sun);p.oval(20,14,1.3f,1.3f,sun);
    fan(p,1,15,c);
}
} // namespace airArt

void aircraftModel(Pen& p,int kind,Color c){
    switch(kind){
        case Fighters:case Interceptor:airArt::jet(p,c,kind==Interceptor);break;
        case Bombers:airArt::bomber(p,c);break;
        case Spotter:airArt::observer(p,c);break;
        case Airlift:airArt::transport(p,c);break;
        case TorpedoBomber:airArt::torpedo(p,c);break;
        case Gunship:airArt::gunship(p,c);break;
        case Electronic:airArt::electronic(p,c);break;
    }
}
