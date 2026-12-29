package org.abner.empires;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Typeface;

import org.abner.empires.AtlasView.Cell;

/** Illustration in local coordinates with a radius of 100. No image assets
 * or device-specific typefaces are needed for the map. */
final class AtlasArt {
    private static final int INK = 0xff0b222c, GOLD = 0xffffd57b, PAPER = 0xfffff4d4;
    private static final int[] TEAM = {0xff54e4dd, 0xffffbf57, 0xffff7868, 0xffb6a4ff};
    private static final int[] TERRAIN = {
        0xffbaca7d, 0xff83ad77, 0xffb2b396, 0xffe6be78, 0xffead49e, 0xffcbdeda, 0xff197589
    };
    private static final int[] GOODS = {
        INK, 0xffffc74c, 0xfff69962, 0xffffefd7, 0xffc89cff, 0xffffde3d, 0xff44e1df
    };
    // Project and Unit IDs from world.h, not indices into the mobile menu.
    private static final int GALLEY = 59, FRIGATE = 61, PRIVATEER = 62, SUBMARINE = 65, CARRIER = 68;
    private static final int WORKER = 20, SETTLER = 21;
    private static final float[] X = {0,86.603f,86.603f,0,-86.603f,-86.603f,0};
    private static final float[] Y = {-100,-50,50,100,50,-50,-100};
    private static final String[] COUNT = new String[256];
    static {
        for (int i = 0; i < COUNT.length; ++i) COUNT[i] = String.valueOf(i);
    }

    private static Path shape(float... p) {
        Path out = new Path();
        out.moveTo(p[0], p[1]);
        for (int i = 2; i < p.length; i += 2) out.lineTo(p[i], p[i+1]);
        out.close();
        return out;
    }
    private static final Path HEX = shape(0,-100,86.603f,-50,86.603f,50,0,100,-86.603f,50,-86.603f,-50);
    private static final Path FACET = shape(-86,-50,0,-100,86,-50,55,-32,-26,-15,-86,13);
    private static final Path PINE = shape(0,-23,11,-2,7,-2,16,14,-16,14,-7,-2,-11,-2);
    private static final Path PINE_SHADE = shape(0,-23,11,-2,7,-2,16,14,0,14);
    private static final Path RIDGE = shape(-46,22,0,-41,46,22,-2,26);
    private static final Path CLIFF = shape(0,-41,46,22,12,23,-2,0);
    private static final Path SNOW = shape(-19,-15,0,-41,19,-15,7,-19,2,-13,-4,-21,-11,-16);
    private static final Path DUNE = shape(-42,11,-3,-15,47,10,4,5,-12,0);
    private static final Path DUNE_SHADOW = shape(-3,-15,47,10,4,5);
    private static final Path ROCK = shape(-12,5,-8,-7,4,-12,13,-3,7,9,-4,12);
    private static final Path STAR = shape(0,-14,4,-4,12,2,3,5,0,14,-4,5,-11,2,-4,-4);
    private static final Path DROPLET = shape(0,-14,9,1,7,9,0,12,-7,9,-9,1);
    private static final Path CROWN = shape(-16,6,-18,-9,-7,-2,0,-13,7,-2,18,-9,16,6);
    private static final Path FLAG = shape(0,0,28,2,21,9,28,15,0,13);

    private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.SUBPIXEL_TEXT_FLAG);
    private Canvas c;
    private float dp, unit, radius, x, y;
    private int base;

    AtlasArt() {
        p.setStrokeJoin(Paint.Join.ROUND);
        p.setStrokeCap(Paint.Cap.ROUND);
        text.setTextAlign(Paint.Align.CENTER);
        text.setTypeface(Typeface.DEFAULT_BOLD);
    }

    void begin(Canvas target, float r, float density) {
        c = target;
        radius = r;
        dp = r / density;
        unit = 100 / dp; // local units per dp
        base = c.save();
        c.scale(r / 100, r / 100);
        x = y = 0;
    }

    void place(float px, float py) {
        float u = px * 100 / radius, v = py * 100 / radius;
        c.translate(u - x, v - y);
        x = u;
        y = v;
    }

    void finish() {
        c.restoreToCount(base);
        c = null;
    }

    private Paint fill(int color) {
        p.setStyle(Paint.Style.FILL);
        p.setColor(color);
        return p;
    }
    private Paint edge(int color, float width) {
        p.setStyle(Paint.Style.STROKE);
        p.setStrokeWidth(width);
        p.setColor(color);
        return p;
    }
    private void block(float l, float t, float r, float b, int color) {
        c.drawRect(l,t,r,b,fill(color));
    }
    private void disc(float x, float y, float r, int color) {
        c.drawCircle(x,y,r,fill(color));
    }
    private void line(float x, float y, float u, float v, int color, float width) {
        c.drawLine(x,y,u,v,edge(color,width));
    }
    private void local(float x, float y, float scale) {
        c.save();
        c.translate(x,y);
        c.scale(scale,scale);
    }
    private void emblem(Path path, int color, float width) {
        c.drawPath(path,fill(color));
        c.drawPath(path,edge(INK,width));
    }
    private static int team(int s) { return s < 0 || s >= TEAM.length ? PAPER : TEAM[s]; }

    void terrain(Cell t, int id) {
        int hash = id * 0x59337df3;
        if (t == null) {
            c.drawPath(HEX,fill((hash & 2) == 0 ? 0xff133444 : 0xff143746));
            if (dp >= 10) {
                c.drawPath(HEX,edge(0x2669bbba,unit * .65f));
                if (dp > 20 && (hash & 3) == 0) {
                    line(-5,0,5,0,0x5476b7bd,unit);
                    line(0,-5,0,5,0x5476b7bd,unit);
                }
            }
            return;
        }
        int color = TERRAIN[t.terrain];
        c.drawPath(HEX,fill(color));
        if (dp > 12) {
            c.drawPath(FACET,fill((hash & 8) == 0 ? 0x14ffffff : 0x0d153d36));
            if (dp >= 18) texture(t,hash);
            if (t.shores != 0) {
                sides(t.shores, .929f, 0xff218e99, 12);
                sides(t.shores, .887f, 0xff54b8ac, 7);
                sides(t.shores, .969f, 0xfff1ddab, 6);
                sides(t.shores, .939f, 0xffd3f3d7, 2.5f);
            }
            c.drawPath(HEX,edge(0x69173432,.8f*unit));
        }
        if (!t.live) c.drawPath(HEX,fill(0x9c0c2535));
        else if (t.owner >= 0) c.drawPath(HEX,fill((team(t.owner)&0xffffff) | (dp > 17 ? 0x20000000 : 0x77000000)));
    }

    private void sides(int mask, float scale, int color, float width) {
        for (int e = 0; e < 6; ++e) if ((mask & (1<<e)) != 0)
            line(X[e]*scale,Y[e]*scale,X[e+1]*scale,Y[e+1]*scale,color,width);
    }

    private void texture(Cell t, int hash) {
        float shift = ((hash >>> 16) & 15) - 7;
        boolean busy = t.pop > 0 || t.army + t.workers + t.settlers > 0;
        switch (t.terrain) {
            case 0: case 4:
                for (int j = 0; j < 5; ++j) {
                    float u = (hash & 63) * 2 - 63, v = ((hash >>> 6) & 63) - 30;
                    if (j % 2 == 0) v += 14;
                    if (t.terrain == 4) {
                        disc(u,v,2.5f,0x41a97436);
                        disc(u+6,v+5,1.6f,0x72fff2ba);
                    } else {
                        line(u-3,v-6,u,v,0x6b618341,2);
                        line(u,v,u+3,v-7,0x55fff5c8,2);
                    }
                    hash = hash * 1664525 + 1013904223;
                }
                break;
            case 1:
                tree(17+shift,-41,.77f);tree(45,-16+shift,1.1f);
                tree(-47,7+shift,.86f);tree(-27,36+shift,.7f);
                if (!busy) { tree(-16,-18,1.2f);tree(5+shift,11,1.4f); }
                break;
            case 2: case 5:
                peak(-35,11+shift,.65f,t.terrain == 5);peak(26,-15+shift,.99f,t.terrain == 5);
                if (!busy) peak(0,20,1.14f,t.terrain == 5);
                break;
            case 3:
                for (int j = -1; j <= 1; ++j) {
                    local(j*19+shift,j*35,.88f);
                    c.drawPath(DUNE,fill(0xffffdd94));
                    c.drawPath(DUNE_SHADOW,fill(0xffb78447));
                    c.restore();
                }
                break;
            case 6:
                for (int j = 0; j < 8; ++j) {
                    float u = (hash & 63) * 1.68f - 55, v = ((hash >>> 7)&63) * 1.65f - 52;
                    line(u,v,u+8+((hash >>> 14)&7),v,0x638fdad6,2.6f);
                    hash = hash * 1664525 + 1013904223;
                }
        }
    }

    private void tree(float x, float y, float scale) {
        local(x,y,scale);
        c.drawOval(-10,11,25,22,fill(0x49273c32));
        block(-2,5,2,21,0xff684732);
        c.drawPath(PINE,fill(0xff347456));
        c.drawPath(PINE_SHADE,fill(0xff1b5344));
        line(-2,-16,-8,-4,0xff779856,2.3f);
        c.restore();
    }

    private void peak(float x, float y, float scale, boolean tundra) {
        local(x,y,scale);
        c.drawPath(RIDGE,fill(tundra ? 0xffe0edf2 : 0xff8f8872));
        c.drawPath(CLIFF,fill(tundra ? 0xff88aab7 : 0xff64665e));
        c.drawPath(SNOW,fill(0xfffffcdd));
        c.restore();
    }

    void markers(Cell t, boolean selected) {
        if (t != null && t.live) {
            if (dp >= 16 && t.road && t.links == 0) {
                line(-30,5,26,-7,0xff926038,11);
                line(-30,5,26,-7,0xfff3c385,5);
            }
            if (dp >= 16 && t.links != 0) {
                for (int e = 0; e < 6; ++e) if ((t.links & (1<<e)) != 0) {
                    float u = (X[e]+X[e+1])*.5f, v = (Y[e]+Y[e+1])*.5f;
                    line(0,0,u,v,0xff87633e,11);
                    line(0,0,u,v,0xfff2c689,6);
                }
            }
            if (t.border != 0) {
                float width = Math.min(12,Math.max(2.5f,unit*1.7f));
                border(t.disputed,.916f,team(t.owner),width);
                border(t.border & ~t.disputed,1,team(t.owner),width);
            }
            if (dp >= 26 && t.improvement > 0 && t.improvement != 4) work(t);
            if (t.resource > 0 && dp > 11) resource(t.resource);
            if (t.pop > 0 || t.army + t.settlers + t.workers > 0 || t.ship >= 0) occupants(t);
        }
        if (t != null && t.capital && dp >= 17) {
            local(43,-40,dp >= 36 ? .9f : 1.1f);
            disc(0,0,20,INK);
            c.drawPath(CROWN,fill(GOLD));
            line(-12,10,12,10,GOLD,2.8f);
            c.restore();
        }
        if (selected) {
            if (dp < 16) c.drawCircle(0,0,Math.max(100,6*unit),edge(PAPER,unit*1.5f));
            else {
                local(0,0,.94f);
                c.drawPath(HEX,fill(0x12ffdf8c));
                c.drawPath(HEX,edge(INK,unit*4));
                c.drawPath(HEX,edge(GOLD,unit*2.2f));
                for(int e=0;e<6;++e) disc(X[e],Y[e],2.36f*unit,PAPER);
                c.restore();
            }
        }
    }

    private void border(int mask, float scale, int color, float width) {
        if (dp >= 10) sides(mask,scale,INK,width*1.88f);
        sides(mask,scale,color,width);
    }

    private void work(Cell tile) {
        boolean occupied = tile.army + tile.workers + tile.settlers > 0 || tile.ship >= 0;
        local(occupied ? 55 : 13,occupied ? -17 : 4,occupied ? .63f : 1.08f);
        c.drawOval(-25,9,31,23,fill(0x533d4737));
        if (tile.improvement == 1 || tile.improvement == 7) {
            int color = tile.improvement == 1 ? 0xffffd060 : 0xff66b4cd;
            block(-26,-13,26,15,0xff594f37);
            for(int i=-18;i<=18;i+=9)line(i-3,10,i+3,-9,color,5);
        } else if (tile.improvement == 5) {
            line(-17,-11,-17,13,0xff88502d,5);line(17,-11,17,13,0xff88502d,5);
            line(-22,-2,22,-2,GOLD,7);line(-22,5,22,5,PAPER,2);
        } else {
            block(-19,-8,20,15,0xffdbb473);block(-6,1,7,15,INK);
            c.drawPath(ROOF,fill(tile.improvement == 2 ? 0xff505861 : 0xffa15d36));
        }
        c.restore();
    }

    private void resource(int n) {
        local(-48,-38,dp < 32 ? 1.16f : .96f);
        int color = GOODS[n];
        disc(0,0,19,INK);
        if (dp < 25) disc(0,0,11,color);
        else switch(n) {
            case 1:
                line(-4,11,4,-12,color,2.6f);
                for (int i=0;i<3;++i) {
                    line(-3+i*2,8-i*6,-9+i*2,i*-6,color,3.3f);
                    line(-3+i*2,8-i*6,7+i*2,5-i*6,color,3.3f);
                }
                break;
            case 2:
                c.drawPath(ROCK,fill(color));
                line(-7,-5,3,-9,PAPER,3);
                break;
            case 3:
                line(-9,-7,9,-7,color,4);
                line(-8,9,8,9,color,4);
                for (int i=-1;i<=1;++i)line(i*7,-6,i*7,7,color,2.4f);
                break;
            case 4: c.drawPath(STAR,fill(color)); break;
            case 5:
                block(-12,0,13,8,color);block(-7,-8,7,-2,color);
                line(0,1,0,8,INK,2);break;
            case 6: c.drawPath(DROPLET,fill(color)); break;
        }
        c.restore();
    }

    private static final Path ROOF = shape(-25,-6,0,-23,25,-6);
    private static final Path WALL = shape(-57,-24,-29,-22,-29,-12,29,-12,29,-22,57,-24,
        54,19,38,30,-38,30,-54,19);
    private static final Path KNIGHT = shape(-24,-9,16,-13,27,0,21,28,-19,28,-27,7);
    private static final Path HELM = shape(-28,-24,-22,-41,-3,-50,12,-48,25,-31,22,-24);
    private static final Path SHIELD = shape(-43,1,-25,-6,-6,0,-8,22,-25,33,-41,21);
    private static final Path BLADE = shape(19,-20,31,-55,43,-20,30,-9);
    private static final Path SCARF = shape(-26,-27,-20,-43,-3,-53,14,-48,24,-41,13,-29,-8,-28,-26,-12);
    private static final Path TURRET = shape(-21,-15,-14,-35,12,-35,24,-25,23,-10,-16,-8);
    private static final Path HULL = shape(-57,-8,-40,-18,38,-18,59,-7,43,19,-46,19);
    private static final Path KEEL = shape(-62,-8,47,-8,64,-18,50,14,25,23,-47,19);
    private static final Path SAIL = shape(-8,-52,22,-31,39,-16,-7,-18);
    private static final Path REAR_SAIL = shape(-17,-42,-19,-17,-43,-18);
    private static final Path HORSE = shape(14,23,26,7,39,0,49,4,56,-6,36,-30,17,-21,3,10);

    private void occupants(Cell t) {
        int side = t.ship >= 0 ? t.ship : t.camp >= 0 ? t.camp : t.owner;
        int color = team(side);
        int groups = (t.army > 0 ? 1 : 0) + (t.workers > 0 ? 1 : 0) + (t.settlers > 0 ? 1 : 0);
        if (dp < 17) {
            float r = Math.min(66,Math.max(29,3*unit));
            if (t.pop > 0) {
                block(-r,-r,r,r,INK);
                block(-.7f*r,-.7f*r,.7f*r,.7f*r,color);
                if (t.capital) disc(0,0,.38f*r,INK);
            } else {
                disc(0,0,r*.8f,INK);disc(0,0,r*.52f,color);
            }
            return;
        }
        if (t.ship >= 0) {
            local(0,7,1.04f);ship(color,t.vessel);c.restore();
            return;
        }
        if (t.pop > 0) {
            local(0,groups == 0 ? -4 : -27,groups == 0 ? .95f : .71f);
            city(color);
            c.restore();
            if (dp >= 49) label(0,64,t.city,PAPER,102,Math.min(20,12*unit));
        }
        if (groups == 0) return;
        if (dp < 34 && (groups > 1 || t.pop > 0)) {
            String qty = count(t.army+t.workers+t.settlers);
            label(0,28,qty,color,95,37);
            return;
        }
        float spacing = groups == 3 ? 49 : 63;
        float scale = groups == 3 ? .42f : t.pop > 0 ? .46f : groups > 1 ? .62f : .95f;
        float x = (1-groups)*spacing*.5f;
        if (t.army > 0) {
            group(t.kind,t.army,x,scale,t.pop>0,color);
            x += spacing;
        }
        if (t.workers > 0) {
            group(WORKER,t.workers,x,scale,t.pop>0,color);
            x += spacing;
        }
        if (t.settlers > 0) group(SETTLER,t.settlers,x,scale,t.pop>0,color);
    }

    private static String count(int n) { return n < COUNT.length ? COUNT[n] : "99+"; }

    private void label(float x,float y,String name,int color,float width,float size) {
        text.setTextSize(size);
        float length = text.measureText(name);
        if (length > width) {
            text.setTextSize(size * width / length);
            length = width;
        }
        float half = Math.max(length * .5f + size*.38f,size*.70f);
        float h = text.getTextSize()*.64f;
        float r = .31f*h;
        c.drawRoundRect(x-half,y-h,x+half,y+h,r,r,fill(INK));
        text.setColor(color);
        c.drawText(name,x,y - .5f * (text.ascent()+text.descent()),text);
    }

    private void group(int kind,int qty,float x,float scale,boolean city,int color) {
        float y = city ? 10 : -5;
        local(x,y,scale);
        c.drawOval(-42,20,53,44,fill(0x63243737));
        switch(kind) {
            case 3: case 4: case 8: case 12: case 13: case 14: case 15: case 17: case 18: case 19:
                vehicle(kind,color); break;
            default: soldier(kind,color);
        }
        c.restore();
        if (dp >= 28)
            label(x,city ? 35 : 43,count(qty),color,35,Math.min(city ? 21 : 28,12*unit));
    }

    private void city(int color) {
        c.drawOval(-62,1,65,38,fill(0x66142a2f));
        line(0,-10,0,-63,INK,4);
        local(0,-64,1);
        emblem(FLAG,color,2);
        c.restore();
        block(-19,-32,19,1,INK);
        block(-16,-32,15,0,0xffd8b781);
        block(-14,-27,-4,0,0xfffff3cf);
        local(0,-23,.92f);emblem(ROOF,color,3);c.restore();
        emblem(WALL,0xffe2c794,3.3f);
        for (int side = -1; side <= 1; side += 2) {
            local(side*43,-16,.73f);emblem(ROOF,color,4);c.restore();
            block(side*43-10,-18,side*43-1,18,PAPER);
            block(side*43+5,-18,side*43+10,19,0xff968467);
            line(side*43,-10,side*43,-2,INK,4);
        }
        block(-27,-9,27,1,PAPER);
        disc(0,13,10,INK);block(-10,13,10,29,INK);
        line(-22,12,-22,20,INK,3);line(22,12,22,20,INK,3);
    }

    private void soldier(int kind,int color) {
        boolean worker = kind == WORKER || kind == 10;
        boolean settler = kind == SETTLER;
        line(-13,20,-12,34,INK,13);line(10,20,16,34,INK,13);
        emblem(KNIGHT,worker || settler ? 0xffa36336 : 0xff426071,4);
        block(-9,-8,9,19,color);
        line(-19,17,18,17,INK,5);line(0,16,0,18,GOLD,6);
        disc(-1,-23,22,INK);
        disc(1,-23,18,0xfff4b577);
        block(-15,-28,18,-20,INK);
        line(6,-25,12,-25,PAPER,3);
        emblem(kind == 1 || kind == 2 ? SCARF : HELM,
            kind == 1 || kind == 2 ? color : worker || settler ? GOLD : 0xffd8e6dd,4);
        if (worker) {
            line(34,-44,25,28,INK,7);
            line(13,-34,34,-45,INK,9);line(34,-45,54,-35,INK,9);
            line(13,-34,34,-45,PAPER,4);line(34,-45,54,-35,PAPER,4);
        } else if (settler || kind == 1) {
            line(30,-55,30,31,INK,6);
            local(29,-55,.92f);emblem(FLAG,color,3);c.restore();
        } else if (kind == 2) {
            line(22,-33,22,28,INK,2);
            c.drawArc(1,-36,44,29,-90,180,false,edge(INK,7));
            c.drawArc(1,-36,44,29,-90,180,false,edge(GOLD,3));
        } else if (kind == 9 || kind == 11 || kind == 16) {
            line(15,13,46,-26,INK,8);line(14,20,34,-9,0xff684326,9);
            line(35,-12,40,-6,INK,6);
        } else {
            line(31,-27,31,31,INK,6);
            emblem(BLADE,0xffcee7e0,3);
            line(31,-16,31,-40,0xff7d9d9c,2);
            if (kind != 5) line(20,-11,42,-11,GOLD,4);
        }
        if (kind == 6) {emblem(HORSE,0xffa76537,4);disc(37,-11,3,INK);}
        else disc(29,4,7,0xfff9c78d);
        if (worker || settler) {
            c.drawRoundRect(-40,-7,-15,20,4,4,fill(INK));block(-36,-3,-19,16,color);
            block(-36,2,-19,6,INK);
        } else {
            emblem(SHIELD,color,4);
            disc(-25,11,8,INK);disc(-25,11,4,kind == 7 ? GOLD : PAPER);
        }
    }

    private void vehicle(int kind,int color) {
        c.drawRoundRect(-49,3,49,33,13,13,fill(INK));
        for(int x=-35;x<=35;x+=23)disc(x,21,7,0xff8c9c96);
        emblem(HULL,0xff596c70,4);
        line(-40,4,40,4,color,7);
        if (kind == 15 || kind == 8) {
            block(-39,-38,11,-16,INK);block(-35,-34,6,-19,0xffab8154);
            block(13,-30,31,-16,INK);
        } else if (kind == 18) {
            line(0,-15,0,-42,INK,5);
            c.drawArc(-31,-61,31,-22,-30,180,true,fill(INK));
            line(-13,-40,25,-53,color,6);
        } else {
            int rise = kind==4 || kind==12 || kind==13 || kind==17 ? -51 : -25;
            line(0,-23,56,rise,INK,10);line(0,-23,54,rise,PAPER,4);
            emblem(TURRET,color,4);
            line(-9,-24,5,-24,INK,5);
        }
    }

    private void ship(int color,int vessel) {
        line(-60,25,34,25,0x8ababfc8,4);
        line(-36,32,2,32,0x909ce7e0,3);
        emblem(KEEL,0xff627e89,3.5f);
        line(-48,3,45,3,color,6);
        if (vessel == GALLEY || vessel == FRIGATE || vessel == PRIVATEER) {
            line(-12,-12,-12,-53,INK,5);
            emblem(SAIL,PAPER,3);emblem(REAR_SAIL,color,3);
        } else if (vessel == SUBMARINE) {
            c.drawRoundRect(-50,-17,54,3,12,12,fill(INK));
            block(-13,-28,7,-8,INK);block(-9,-25,4,-20,color);
        } else {
            block(-28,-26,13,-8,INK);block(-22,-23,10,-12,color);
            line(-8,-25,-8,-47,INK,4);line(-18,-39,3,-39,INK,3);
            if (vessel == CARRIER) line(-59,-10,64,-19,PAPER,7);
            else {
                line(33,-13,54,-22,INK,5);
                disc(29,-11,9,INK);disc(29,-11,5,PAPER);
            }
        }
    }
}
