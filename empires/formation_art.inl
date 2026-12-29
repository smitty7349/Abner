// Shared materials and fittings for the evolving army. Local units are
// centered on the figure, with ground contact near y=27.
constexpr Color brass=0xe5a349, enamel=0x436070, canvas=0xc28e52, gunmetal=0x273945,
                jade=0x536f58, frost=0xd8e9dd, lens=0x87f6ff;

void ancients(Pen& p,Color c,float a,bool shield){
    p.shape(dark(c),{{-4,-6},{-13,-3},{-21,23},{-2,18}},3);
    foot(p,c);
    face(p,0,-13);
    p.shape(c,{{0,-19},{-8,-28},{-16,-27},{-22,-19+a},{-11,-22},{-5,-16}},3);
    p.shape(brass,{{-11,-10},{-9,-20},{0,-26},{8,-21},{12,-14},{6,-13},{4,-7},{-3,-4}},4);
    p.shape(light,{{-8,-16},{-6,-20},{0,-24},{2,-17}});
    p.line(-9,-12,10,-16,bronze,2);
    p.line(1,-13,8,-13,outline,2.8f);
    p.rod(6,0,16,5,leather,6);
    if(shield){
        // Short sword, tall scutum and central brass boss.
        p.shape(steel,{{14,0},{15,-13},{23+a*2,-23},{24,-13},{20,0}},4);
        p.shape(light,{{15,-1},{16,-13},{23+a*2,-23},{19,-1}});
        p.rod(11,-1,24,1,brass,2.8f);p.disc(16,5,3,skin);
        p.shape(brass,{{-24,-8},{-1,-10},{9,-6},{7,23},{-3,27},{-23,24}},4.8f);
        p.shape(c,{{-22,-6},{-1,-8},{-2,24},{-21,22}});
        p.shape(dark(c),{{-1,-8},{7,-5},{5,21},{-2,24}});
        p.line(-21,0,-3,-2,light,1.7f);p.line(-20,16,-3,18,light,1.7f);
        p.shape(light,{{-14,-5},{-7,7},{-13,22},{-19,7}});
        p.disc(-13,7,5,bronze);p.oval(-14,6,3,3,light);
    }else{
        // Diagonal sarissa and round shield, distinct from infantry's kite.
        float y=-23+a*3;
        p.rod(-24,25,32,y,bronze,3.5f);
        p.line(-24,24,31,y-1,light,1.3f);
        p.shape(steel,{{22,y+3},{39,y-5},{32,y+8},{22,y+10}},3.7f);
        p.shape(light,{{22,y+3},{39,y-5},{24,y+7}});
        p.shape(c,{{20,y+9},{31,y+11},{35,y+18},{27,y+14},{17,y+13}},2.2f);
        p.disc(4,2,3.7f,skin);
        p.disc(-13,6,15,brass);p.disc(-13,6,12,c);
        p.shape(dark(c),{{-22,13},{-5,-2},{-2,7},{-9,16},{-17,17}});
        p.disc(-13,6,6,bronze);p.oval(-15,4,3,3,light);
        for(float x:{-22.f,-4.f})p.oval(x,6,1,1,light);
    }
}
void horsemen(Pen& p,Color c,float a){
    scout(p,c,a);
    p.shape(steel,{{7,-5},{18,-16},{21,-12},{17,6},{10,13},{3,8}},3.4f);
    p.line(8,-1,17,4,light,2);
    p.shape(dark(c),{{-22,2},{4,6},{0,20},{-10,15},{-23,17}},3);
    p.shape(c,{{-22,2},{-9,4},{-10,14},{-22,16}});
    p.line(-21,12,-12,10,sun,2);
    p.shape(steel,{{-13,-16},{-12,-24},{-4,-29},{4,-24},{5,-17},{1,-10},{-6,-11}},3);
    p.line(-4,-18,5,-20,outline,3);p.oval(1,-19,1,1,lens);
    p.line(-11,-20,-4,-26,light,1.5f);
    float y=-21+3*a;
    p.rod(-34,7,34,y,canvas,3.6f);p.line(-34,6,34,y-1,light,1);
    p.shape(frost,{{29,y-1},{40,y-4},{34,y+3},{27,y+5}},3);
    p.shape(c,{{25,y+4},{12,y+1},{7,y-4},{17,y-4},{25,y+1}},2);
    p.disc(-8,-4,10,brass);p.disc(-8,-4,7,c);
    p.shape(light,{{-14,-6},{-8,-4},{-2,-7},{-8,1}});
}
void wheel(Pen& p,float x,float y,float r,Color c,float a){
    p.disc(x,y,r,gunmetal);p.disc(x,y,r*.67f,shade);
    p.line(x-r*.6f,y+a,x+r*.6f,y-a,steel,1.6f);
    p.line(x-a,y-r*.6f,x+a,y+r*.6f,steel,1.6f);
    p.disc(x,y,r*.27f,c);
}
void siegeRam(Pen& p,Color c,float a){
    p.rod(-30,13,20,17,leather,8);
    for(float x:{-26.f,-4.f,16.f}){
        p.rod(x-5,16,x,-11,bronze,4);
        p.line(x-6,12,x-1,-11,light,1);
    }
    float x=25+a*3;
    p.rod(-20,-7,-19+3*a,7,steel,2);p.rod(10,-6,12+3*a,7,steel,2);
    p.rod(-33+3*a,2,x,6,bronze,10);
    p.line(-31+3*a,-1,x,3,brass,2);
    p.shape(shade,{{x-8,0},{x+4,-1},{x+8,4},{x+11,12},{x+2,13},{x-8,9}},4);
    p.disc(x+1,5,5,steel);p.oval(x+2,5,2,2,shade);
    p.shape(0xab542e,{{-38,-7},{-23,-25},{15,-22},{28,-7},{11,-2}},4);
    p.shape(steel,{{11,-2},{15,-22},{28,-7}},2.3f);
    p.shape(c,{{-37,-7},{-25,-22},{-8,-21},{-17,-5}});
    for(float u:{-32.f,-15.f,3.f})p.line(u,-8,u+10,-21,brass,2.2f);
    for(float u:{-30.f,-13.f,5.f})p.oval(u,-8,1.1f,1.1f,light);
    p.line(-22,-24,15,-21,light,2);
    p.line(-32,5,14,9,leather,1.6f);
    p.rod(-35,10,16,14,bronze,5);
    for(float u:{-24.f,7.f})wheel(p,u,18+u*.08f,10,c,a);
}

void specialist(Pen& p,int kind,Color c,float a){
    const bool airborne=kind==Airborne,marine=kind==Marine;
    Color cloth=marine?enamel:kind==Engineer?canvas:jade;
    if(airborne){
        for(float x:{-32.f,-14.f,12.f,29.f})p.line(x,-14+a,-4,6,outline,2);
        p.shape(c,{{-34,-11+a},{-31,-21},{-18,-28},{2,-30},{21,-26},{30,-15+a},
            {20,-18},{11,-12+a},{-1,-16},{-14,-11+a},{-24,-16}},3);
        p.shape(frost,{{-14,-11+a},{-12,-23},{2,-29},{-1,-16}});
        p.line(3,-28,13,-15,light,2);
    }
    foot(p,cloth);
    p.shape(dark(c),{{-21,-7},{-10,-9},{-7,8},{-20,11}},4);
    p.line(-20,-4,-12,-5,c,3);
    face(p,-2,airborne?-8.f:-12.f);
    if(marine){
        p.shape(c,{{-14,-15},{-16,-20},{-7,-26},{8,-24},{11,-17},{-5,-13}},4);
        p.line(-9,-14,10,-17,outline,2);
        p.disc(4,-20,2.4f,sun);
        p.rod(-19,-4,-22,-28,steel,1.8f);
    }else if(airborne){
        p.line(-33,-12+a,-13,5,outline,1.8f);
        p.line(28,-16+a,11,3,outline,1.8f);
        p.line(-23,-16,-9,-2,frost,1.2f);
        p.shape(steel,{{-12,-8},{-10,-14},{-3,-17},{7,-14},{9,-8}},3);
        p.rod(-7,-8,7,-8,gunmetal,4);p.line(-3,-9,5,-9,lens,2);
    }else if(kind==Rifle){
        p.shape(0x374d46,{{-12,-13},{-12,-20},{-7,-24},{4,-24},{10,-15},{14,-13},{-7,-10}},4);
        p.line(-10,-13,12,-15,steel,2);
        p.line(-4,-23,-2,-13,c,3);
    }else{
        p.shape(steel,{{-11,-12},{-11,-20},{-4,-25},{4,-24},{9,-14}},3);
        p.rod(-10,-12,9,-15,outline,6);
        p.line(-7,-13,7,-15,lens,3);
    }
    p.shape(c,{{-10,-6},{-2,-3},{8,-5},{6,2},{-7,0}},2);
    p.rod(-10,0,-14,6,cloth,6);
    p.rod(-14,6,-2,10,leather,5);
    if(kind==Engineer){
        p.rod(-2,15,20,-13,steel,6);
        p.shape(steel,{{10,-11},{12,-21},{19,-25+a},{18,-16},{24,-13},{33,-18+a},{30,-9},{21,-5}},4);
        p.line(13,-12,15,-19,light,2);
        p.shape(bronze,{{-24,8},{-3,6},{-2,21},{-22,23}},3.5f);
        p.line(-23,12,-3,10,light,2);p.line(-15,10,-14,21,c,4);
        p.disc(10,1,3,leather);
    }else{
        float x=kind==Rifle?30.f:marine?26.f:17.f;
        float y=(kind==Rifle?-13.f:marine?-2.f:3.f)+a*2;
        p.rod(4,1,14,y+5,cloth,6);
        p.rod(-12,10,x,y,gunmetal,5);
        p.line(-10,8,x,y-2,steel,1.6f);
        p.rod(1,6,4,15,shade,4);
        if(kind==Rifle)p.shape(light,{{x-1,y-3},{x+10,y-6},{x+1,y+2}},2);
        if(marine){p.rod(8,y-3,17,y-4,steel,4);p.rod(x-2,y,36,y-1,shade,8);}
        p.disc(13,y+4,3.3f,leather);
        p.disc(-3,9,3,skin);
    }
}

void antiTank(Pen& p,Color c,float a){
    p.rod(-8,7,-35,21,shade,6);p.rod(-34,21,-29,22,steel,6);
    p.rod(-5,7,-34,4,shade,5);
    wheel(p,13,12,10,shade,a);
    p.shape(jade,{{-23,-9},{-6,-18},{10,-16},{19,10},{-7,17},{-23,12}},4);
    p.shape(steel,{{-22,-8},{-6,-18},{9,-16},{-3,-7}});
    p.shape(c,{{-21,-6},{-5,-4},{-4,5},{-21,3}});
    p.line(-17,-10,-9,-9,outline,3);
    p.rod(1,-1,33,-8+a,gunmetal,6);
    p.line(2,-3,35,-10+a,steel,1.6f);
    p.rod(28,-7+a,36,-9+a,steel,8);
    for(float x:{31.f,34.f})p.line(x,-10+a,x+1,-5+a,outline,1.3f);
    p.oval(37,-9+a,2,4,outline);
    wheel(p,-10,14,13,c,a);
}
void vehicle(Pen& p,int kind,Color c,float a){
    // Wheeled chassis with a foreshortened far tire and common running boards.
    const bool truck=kind==Supply,car=kind==Car;
    const Color plate=car?jade:truck?bronze:enamel;
    wheel(p,28,11,9,shade,a);
    p.shape(dark(plate),{{-34,-1},{18,2},{34,-2},{32,14},{12,20},{-34,15}},4);
    p.shape(plate,{{-34,-1},{-23,-10},{24,-9},{34,-2},{14,8},{-34,4}},3);
    p.shape(c,{{-34,3},{13,7},{14,12},{-34,8}});
    p.line(-33,3,13,7,light,1);
    for(float x:{-25.f,-7.f,14.f})wheel(p,x,17+x*.08f,8.5f,c,a);
    if(truck||car){
        float x=car?-17.f:5.f;
        p.shape(plate,{{x,1},{x+2,-12},{x+9,-19},{21,-17},{29,-5},{36,0},{34,9},{20,13}},3.7f);
        p.shape(frost,{{x+2,-12},{x+9,-19},{21,-17},{13,-10}});
        p.shape(gunmetal,{{13,-10},{21,-16},{28,-6},{17,-1}},2);
        p.line(17,-11,21,-13,lens,2);
        p.shape(gunmetal,{{x+2,-10},{11,-9},{15,-2},{x+2,-3}});
        p.line(x+3,-9,10,-8,lens,1.5f);
        p.shape(steel,{{17,-1},{29,-5},{36,0},{21,7}});
        p.line(25,7,31,4,outline,4);
        p.oval(22,8,2,2,light);p.oval(34,2,1.5f,1.5f,light);
        p.line(x+1,1,16,4,c,4.5f);
        wheel(p,15,18,9,c,a);
        if(truck){
            p.shape(canvas,{{-36,1},{-36,-16},{-29,-22},{-3,-20},{3,-14},{3,4}},4);
            p.shape(0xe4b762,{{-35,-15},{-29,-21},{-3,-19},{2,-13}});
            for(float u:{-31.f,-10.f})p.line(u,1,u,-16,leather,3);
            p.shape(c,{{-26,-13},{-14,-12},{-14,2},{-26,0}},2.5f);
            p.line(-20,-10,-20,-2,light,3);
            p.line(-24,-6,-16,-6,light,3);
            p.line(-27,-17,-15,-16,light,1.5f);
            p.line(-35,-2,1,1,bronze,2);
        }else{
            p.rod(-21,-1,-25+a,-26,steel,1.4f);
            p.shape(shade,{{-18,-12},{-12,-23},{1,-21},{5,-14},{-4,-10}},3);
            p.shape(c,{{-13,-21},{0,-20},{-4,-14},{-17,-14}});
            p.rod(0,-16,21,-23+a,steel,4);
            p.rod(19,-22+a,25,-24+a,gunmetal,5);
        }
    }else{
        p.rod(-10,-2,-9,-12,steel,7);
        if(kind==Radar){
            // Offset parabolic reflector and feed boom.
            float dx=3*a;
            p.shape(steel,{{-31+dx,-25},{-21+dx,-14},{10+dx,-3},{4+dx,-1},{-14+dx,-3},{-28+dx,-11}},3);
            p.shape(c,{{-32+dx,-26},{-22+dx,-27},{-4+dx,-22},{10+dx,-13},{14+dx,-5},{7+dx,-4},
                      {-11+dx,-10},{-26+dx,-18}},3);
            p.line(-21+dx,-23,7+dx,-8,light,2);
            p.rod(-9+dx,-15,3+dx,-28,gunmetal,2);
            p.disc(4+dx,-27,3,sun);
            for(float u:{18.f,24.f})p.line(u,-22,u+4,-17,lens,2.8f);
        }else if(kind==Rocket){
            p.shape(shade,{{-29,-10},{0,-29},{17,-27},{25,-12},{-9,4},{-22,2}},4);
            p.shape(steel,{{-28,-9},{0,-28},{15,-26},{-13,-8}});
            p.shape(c,{{-13,-8},{15,-26},{23,-13},{-9,3}});
            p.line(-12,-5,16,-22,light,1.7f);
            p.shape(gunmetal,{{4,-24},{16,-28},{26,-13},{12,-9}},3);
            for(float u:{0.f,6.f})for(float v:{0.f,6.f}){
                float x=10+u+v*.54f,y=-21+v-u*.34f;
                p.disc(x,y,2.8f,outline);p.oval(x+a,y,2.1f,2.1f,sun);
            }
        }else{
            for(float u:{-17.f,1.f}){
                for(float v:{0.f,7.f}){
                    p.rod(u+v,-6,u+v+13,-25+a,steel,3.5f);
                    p.rod(u+v+11,-22+a,u+v+15,-28+a,gunmetal,3);
                    p.line(u+v+12,-22+a,u+v+15,-27+a,steel,1.5f);
                }
            }
            p.shape(jade,{{-24,-2},{-21,-13},{-10,-17},{8,-14},{14,-4},{5,3}},3.7f);
            p.shape(c,{{-20,-11},{-3,-9},{-5,0},{-22,-3}});
            p.line(-17,-5,-11,-10,light,2);p.line(-11,-10,-7,-4,light,2);
            p.disc(7,-8,5,steel);p.disc(7,-8,2,shade);
        }
        p.rod(14,-4,25,-8,steel,3);
        p.line(18,-3,26,-6,gunmetal,3);
        p.oval(17,9,2,2,light);p.oval(31,2,2,2,light);
    }
}
void siegeWalker(Pen& p,Color c,float a){
    for(float sign:{1.f,-1.f}){
        float hip=sign*9,knee=sign*22,heel=sign*16+2*a;
        p.rod(hip,0,knee,8,steel,10);
        p.rod(knee,8,heel,22,gunmetal,9);
        p.line(knee-2,9,heel-2,20,light,2);
        p.disc(knee,8,6,shade);p.disc(knee,8,3,c);
        p.shape(shade,{{heel-7,20},{heel+3,19},{heel+14,24},{heel+13,28},{heel-10,28}},3);
        p.line(heel-6,23,heel+4,23,steel,2);
    }
    p.rod(-14,-15,-18,-29,steel,2);
    p.shape(enamel,{{-24,-7},{-19,-20},{0,-26},{16,-20},{22,-8},{9,4},{-14,1}},4);
    p.shape(steel,{{-17,-19},{-1,-25},{15,-20},{2,-16}});
    p.shape(c,{{-21,-10},{-16,-17},{0,-13},{-1,-1},{-17,-3}});
    p.shape(gunmetal,{{2,-14},{15,-19},{20,-10},{6,-7}},3);
    p.line(5,-12,16,-15,lens,3.6f);
    p.rod(12,-4,35,-7+a,shade,8);
    p.line(22,-7,34,-9+a,steel,2);
    p.oval(35,-7+a,2.5f,4.3f,outline);
    p.disc(-17,-10,10,steel);
    p.rod(-20,-8,3,-4,shade,12);
    p.line(-21,-12,1,-8,light,2);
    p.rod(-3,-5,5,-4,c,12);
    p.oval(6,-4,3,6,outline);p.oval(6,-4,1.3f,3,sun);
}
