package org.abner.empires;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.os.SystemClock;
import android.view.View;

import java.util.Random;

/** The harbor on the title screen is a decorative illustration, independent of the campaign. */
final class Frontispiece extends View {
    private static final int GOLD = 0xffffdc88;
    private static final int NIGHT = 0xff081923;
    private static final int MIST = 0xff6ee2d0;
    private static final float SEA = 622f;
    private static final float[] SPIRES = { 906, 303, 1065, 115, 1170, 259, 1315, 345 };
    private final Paint ink = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Path silk = new Path();
    private final RectF bounds = new RectF();
    private Bitmap landscape;
    private float scale, left;

    Frontispiece(Context context) {
        super(context);
        setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);
        setBackgroundColor(NIGHT);
    }

    @Override protected void onSizeChanged(int w, int h, int oldW, int oldH) {
        bounds.set(0, 0, w, h);
        // Keep the horizon and the central spire in frame as the window changes shape.
        scale = h / 1000f;
        left = w * .68f - scale * 1080;
        landscape = null;
    }

    @Override protected void onDetachedFromWindow() {
        landscape = null;
        super.onDetachedFromWindow();
    }

    @Override public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (focused) invalidate();
    }

    @Override protected void onDraw(Canvas canvas) {
        if (getWidth() == 0 || getHeight() == 0) return;
        if (landscape == null) {
            // Rasterize the intricate stonework just once per size, at most 8 MiB.
            float density = Math.min(1f, Math.min(2048f / getWidth(), 1024f / getHeight()));
            landscape = Bitmap.createBitmap(Math.max(1, Math.round(getWidth() * density)),
                    Math.max(1, Math.round(getHeight() * density)), Bitmap.Config.ARGB_8888);
            Canvas paper = new Canvas(landscape);
            paper.scale(landscape.getWidth() / bounds.width(), landscape.getHeight() / bounds.height());
            paper.translate(left, 0);
            paper.scale(scale, scale);
            new Scene(paper).draw(-left / scale, (bounds.width() - left) / scale);
        }
        canvas.drawBitmap(landscape, null, bounds, null);
        canvas.save();
        canvas.translate(left, 0);
        canvas.scale(scale, scale);
        boolean animate = ValueAnimator.areAnimatorsEnabled() && isShown() && hasWindowFocus();
        float t = animate ? (SystemClock.uptimeMillis() % 120000L) * .001f : 0;
        for (int i = 0; i < SPIRES.length; i += 2) {
            float size = i == 2 ? 1f : .57f;
            float wave = 6 * (float) Math.sin(t * 2.4 + i);
            canvas.save();
            canvas.translate(SPIRES[i], SPIRES[i+1] + 5);
            canvas.scale(size, size);
            silk.rewind();
            silk.moveTo(0, 0);
            silk.cubicTo(22, -12, 41, 7 + wave, 83, -5 + wave);
            silk.lineTo(60, 14 + wave);
            silk.lineTo(77, 23 + wave);
            silk.cubicTo(40, 31 + wave, 28, 16, 0, 27);
            silk.close();
            ink.setStyle(Paint.Style.FILL);
            ink.setColor(0xff007f86);
            canvas.drawPath(silk, ink);
            ink.setColor(MIST);
            ink.setStyle(Paint.Style.STROKE);
            ink.setStrokeWidth(2);
            canvas.drawPath(silk, ink);
            ink.setColor(0xffffebac);
            silk.rewind();
            silk.moveTo(11, 12); silk.lineTo(20, 5); silk.lineTo(29, 12); silk.lineTo(20, 19); silk.close();
            canvas.drawPath(silk, ink);
            canvas.restore();
        }
        // Scattered moving reflections in the channel below the sun.
        for (int n = 0; n < 42; n++) {
            float light = (float) Math.sin(t * (1.6f + n % 4 * .27f) + n * 4.7f);
            if (light < 0) continue;
            float x = 885 - (n * 79 % 232) + light * 12;
            float y = 763 + n * 73 % 210;
            ink.setColor(GOLD);
            ink.setAlpha((int) (light * light * 185));
            ink.setStrokeWidth(n % 3 == 0 ? 2f : 1.2f);
            canvas.drawLine(x, y, x + 22 * light, y, ink);
        }
        canvas.restore();
        if (animate) postInvalidateDelayed(48);
    }

    private static final class Scene {
        final Canvas c;
        final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        final Path path = new Path();
        final Random r = new Random(730);
        Scene(Canvas canvas) { c = canvas; }

        void shape(int color, float... v) {
            path.rewind();
            path.moveTo(v[0], v[1]);
            for (int i = 2; i < v.length; i += 2) path.lineTo(v[i], v[i+1]);
            path.close();
            p.setColor(color);
            c.drawPath(path, p);
        }
        void box(int color, float x, float y, float w, float h) {
            p.setColor(color);
            c.drawRect(x, y, x+w, y+h, p);
        }
        void stroke(int color, float width, float x, float y, float x2, float y2) {
            p.setColor(color); p.setStrokeWidth(width);
            c.drawLine(x, y, x2, y2, p);
        }
        void wash(float x, float y, float x2, float y2, int... colors) {
            p.setAlpha(255);
            p.setShader(new LinearGradient(x, y, x, y2, colors, null, Shader.TileMode.CLAMP));
            c.drawRect(x, y, x2, y2, p);
            p.setShader(null);
        }
        void disk(float x, float y, float radius, int color) {
            p.setColor(color); c.drawCircle(x, y, radius, p);
        }
        void glow(float x, float y, float radius, int color) {
            p.setAlpha(255);
            p.setShader(new RadialGradient(x, y, radius, color, color & 0xffffff, Shader.TileMode.CLAMP));
            c.drawCircle(x, y, radius, p);
            p.setShader(null);
        }
        void draw(float l, float right) {
            wash(l, 0, right, SEA + 1, 0xff143048, 0xff427a8c, 0xffdfa572, 0xffffd88e);
            glow(837, 332, 555, 0xffffcc6d);
            for (int i = 0; i < 110; i++)
                disk(l + r.nextFloat()*(right-l), r.nextFloat()*200, .5f+r.nextFloat(), 0x60fff1b6);
            p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(1.5f);
            disk(837, 339, 183, 0x75fff5c5); disk(837, 339, 171, 0x99fff5c5);
            p.setStyle(Paint.Style.FILL);
            disk(837, 339, 141, 0xffffedaa);
            glow(837, 339, 235, 0xaffffff1);
            for (int i = 0; i < 23; i++) {
                float x = 120+r.nextInt(1720), y = 105+r.nextInt(310), width = 98+r.nextInt(318);
                shape(0x4bffdfad, x,y, x+width*.28f,y-4, x+width*.51f,y-10, x+width,y+1, x+width*.39f,y+2);
            }
            for (int i = 0; i < 3; i++) {
                float x = 682 + i*44, y = i == 1 ? 262 : 287 + 11*i;
                shape(0xff504c49, x-13,y-6, x-4,y-4, x,y+1, x+6,y-7, x+17,y-10, x+7,y-4, x,y+5);
            }
            // Overlapping mountain chains disappear into the luminous sea mist.
            for (float x = l - 120; x < right + 100; x += 140) {
                float y = 347 + r.nextInt(148);
                shape(0xff9d9290, x-220,SEA, x-46,y+58, x,y, x+71,y+66, x+250,SEA);
                shape(0xffdfc1a4, x-88,y+97, x,y, x+53,y+49, x+11,y+25, x+7,y+38, x-9,y+20);
            }
            wash(l, 354, right, SEA, 0x00ffd58e, 0xfff4c48e);
            for (float x = l - 90; x < right + 240; x += 154) {
                float y = 449 + r.nextInt(96);
                shape(0xff537989, x-234,SEA, x-61,y+52, x-50,y+54, x,y, x+55,y+28, x+171,SEA);
                shape(0xff708c93, x-174,SEA, x,y, x-38,y+68, x-87,SEA);
            }
            wash(l, 461, right, SEA, 0x00ffd58e, 0xfff0c494);
            wash(l, SEA, right, 1000, 0xffffd999, 0xff4ca2a6, 0xff217c87, 0xff093c51, 0xff091f2b);
            for (int i = 0; i < 1500; i++) {
                float x = l + r.nextFloat() * (right-l), y = SEA + r.nextFloat()*378;
                int color = r.nextBoolean() ? 0x439de2cc : 0x39204959;
                box(color, x, y, 8 + r.nextInt(92), 1 + r.nextFloat() * 2);
            }
            for (int i = 0; i < 235; i++) {
                float y = 623 + r.nextFloat()*375, x = 795 + (float)r.nextGaussian()*(32 + (y-622)*.18f);
                box(i%4 == 0 ? 0x96ffdfa5 : 0x49ffbe77, x, y, 6 + r.nextInt(52), 1 + r.nextFloat()*2);
            }
            shape(0xff325968, l,399, 157,426, 255,512, 348,482, 498,583, 565,604, 632,639, l,647);
            shape(0xff325968, 1350,624, 1481,521, 1574,510, 1750,395, right+300,386, right+300,633);
            drawCity();
            ship(567, 741, .62f);
            ship(1414, 817, 1.03f);
            ship(1574, 737, .38f);
            shape(0xff102e39, l,801, 180,812, 341,904, 473,899, 592,968, 809,1000, l,1000);
            shape(NIGHT, 985,1000, 1132,953, 1225,961, 1338,906, 1502,875, 1592,801, right+300,785, right+300,1000);
            for (int i = 0; i < 54; i++) {
                float x = 1190 + r.nextInt(620);
                pine(x, 1000 - (x-1190)*.32f, (x-1130)*(.10f+.36f*r.nextFloat()), NIGHT);
            }
            for (int i = 0; i < 28; i++)
                pine(72+r.nextInt(515), 954+r.nextInt(52), 65+r.nextInt(222), 0xff0a2330);
            wash(l, 842, right, 1000, 0x00081923, 0xfe081923);
        }
        void drawCity() {
            // Shadow of the headland and a broken band of turquoise surf.
            shape(0x83304347, 765,731, 1360,690, 1643,709, 1412,739, 1274,789, 1058,827,
                    1094,808, 926,797, 971,780, 851,766, 914,760);
            for (int i=0; i<36; i++) box(0x7bb1efcc, 752+r.nextInt(572), 718+r.nextInt(51), 14+r.nextInt(70), 2);
            shape(0xff183745, 738,733, 782,704, 821,619, 861,607, 881,533, 1024,462, 1237,506,
                    1344,558, 1376,624, 1458,659, 1534,705, 1302,716, 1211,743, 1034,758, 909,744);
            shape(0xff965e4b, 742,731, 782,704, 821,619, 861,607, 881,533, 933,516, 917,604,
                    879,639, 876,666, 850,687, 833,734);
            shape(0xffd1925f, 771,714, 822,619, 861,607, 849,634, 816,668);
            shape(0xff664d4a, 883,737, 902,654, 936,634, 958,562, 1022,542, 966,680, 932,696, 910,741);
            for (int i=0; i<25; i++) {
                float x = 896 + r.nextInt(444), y = 593+r.nextInt(116);
                shape(i%3==0 ? 0xff43525a : 0xff21313d, x-36,y+44, x,y-33, x+29,y-45, x+10,y+19);
            }
            // Harbor stairs lit along the western edge.
            for (int i=0; i<24; i++) {
                box(0xff3c3940, 821+5*i, 722-5*i, 24, 8);
                box(0xffd88c4d, 821+5*i, 722-5*i, 24, 2);
            }
            for (int i=0; i<8; i++) box(NIGHT, 727+i*17, 719, 4, 15);
            box(0xff472c27, 715, 718, 157, 6);
            box(GOLD, 715, 718, 156, 2);

            // Tiers of the citadel. Every tower faces the same low western sun.
            tower(957, 298, 56, 228, false);
            tower(1223, 322, 43, 222, true);
            tower(1109, 236, 58, 260, false);
            tower(1006, 253, 47, 246, true);
            tower(1065, 223, 84, 251, true);
            tower(1170, 330, 53, 180, true);
            tower(906, 369, 47, 154, true);
            wall(930, 403, 1220, 125);
            tower(986, 368, 51, 161, false);
            tower(1139, 355, 59, 169, false);
            tower(1315, 408, 46, 159, true);
            for (int k=0; k<SPIRES.length; k+=2) {
                float x=SPIRES[k], y=SPIRES[k+1];
                stroke(0xff4c4036, 3, x,y, x,y+52);
                disk(x,y,4,GOLD);
            }
            for (int row=0; row<3; row++) {
                for (int i=0; i<12; i++) {
                    float x = 862 + i*39 + r.nextInt(18);
                    float y = 489 + row*36 - r.nextInt(42) + Math.abs(x-1070)*.12f;
                    house(x,y,30+r.nextInt(24));
                }
            }
            wall(847, 550, 1309, 65);
            tower(864, 514, 55, 105, false);
            tower(1306, 512, 61, 102, false);
            tower(959, 501, 48, 125, true);
            tower(1060, 496, 54, 135, true);
            // Recessed arch and portcullis.
            box(0xff4a4850, 981, 537, 55, 81);
            disk(1008,579,21,0xffc28d5f);
            box(0xffc28d5f,987,579,42,40);
            disk(1008,579,16,NIGHT);
            box(NIGHT,992,579,32,40);
            for (int i=0; i<5; i++) box(0xff63483b,995+i*6,572,2,43);
            for (int i=0;i<7;i++) {
                box(0xff152f3b, 975-i*6, 617+i*5, 55, 6);
                box(0xffd2a36a, 975-i*6, 617+i*5, 55, 1);
            }
            for (int i=0; i<48; i++) {
                float x = 1099+r.nextInt(286);
                pine(x, 647 + r.nextInt(36), 31+r.nextInt(55), 0xff0e3a40);
            }
            for (int i=0; i<19; i++) {
                float x = 840+r.nextInt(60);
                pine(x, 613 + r.nextInt(20), 25+r.nextInt(57), 0xff234c4b);
            }
            for (int i=0; i<6; i++) house(1126+i*31,680+r.nextInt(21),34);
            for (int i=0; i<8; i++) {
                float x=912+i*51;
                box(0xff10303b,x,737-6*i,30,9);
                box(0xff71bac0,x,746-6*i,33,2);
            }
        }
        void tower(float x, float y, float w, float h, boolean peak) {
            float l=x-w*.5f;
            wash(l,y,x+w*.5f,y+h,0xff69737a,0xff2a4656);
            wash(l,y,l+w*.38f,y+h,0xffffe2a4,0xffc58254);
            box(0xff263946, x+w*.36f,y,w*.14f,h);
            for (float level=y+22; level<y+h-15; level+=33) {
                box(0x6c203340,l,level-6,w,3);
                box(0x68fff3ba,l,level-7,w*.85f,1);
                for (float k=.16f; k<.9f; k+=.24f) {
                    box(0xff192c39,l+w*k,level,4,14);
                    box(GOLD,l+w*k,level+1,2,10);
                }
            }
            box(0xff122f3b,l-4,y-1,w+8,12);
            box(0xff458383,l-5,y-8,w+10,12);
            box(0xffebcb8a,l-6,y-9,w+12,3);
            if (peak) {
                shape(0xff17364a,l-8,y-9, x,y-w*1.18f, x+w*.5f+9,y-9);
                shape(0xff387782,l-8,y-9, x,y-w*1.18f, x-4,y-9);
                stroke(0xfff5c772,3,l-8,y-9,x,y-w*1.18f);
                stroke(0xff4fa29c,2,l-3,y-20,x+w*.55f,y-20);
            } else {
                for (int i=0; i<5; i++) {
                    box(0xff3f5965,l-5+i*w*.25f,y-19,w*.17f,12);
                    box(0xffffda90,l-5+i*w*.25f,y-19,3,11);
                }
            }
        }
        void wall(int x, int y, int right, int height) {
            wash(x,y,right,y+height,0xff908278,0xff344b58);
            for (int a=x; a<right; a+=24) {
                box(0xff475866,a,y-12,14,13);
                box(0xffd5af78,a,y-12,4,13);
                box(0xff223642,a+8,y+24,4,14);
                box(GOLD,a+8,y+25,2,10);
                box(0xff334354,a+18,y+10,4,height-10);
            }
            box(0xffffcd80,x,y,right-x,5);
            box(0xff253e4c,x,y+5,right-x,5);
        }
        void house(float x, float y, float w) {
            box(0xff2b4452, x,y-w*.71f,w,w*.71f);
            box(0xffd79c63, x,y-w*.71f,w*.31f,w*.71f);
            shape(0xff193e55,x-4,y-w*.68f, x+w*.28f,y-w*1.05f, x+w*.8f,y-w*1.05f,
                    x+w+4,y-w*.68f);
            shape(0xffebc081,x,y-w*.68f, x+w*.28f,y-w*1.05f, x+w*.45f,y-w*.68f);
            box(0xff142a37, x+w*.14f,y-15,4,12);
            box(GOLD, x+w*.50f,y-18,4,8);
            box(GOLD, x+w*.75f,y-18,4,8);
        }
        void pine(float x, float y, float h, int color) {
            float w=h*.22f;
            shape(color, x,y-h, x-w*.67f,y-h*.57f, x-w*.36f,y-h*.61f, x-w*.87f,y-h*.3f,
                    x-w*.53f,y-h*.34f, x-w,y, x+w,y, x+w*.55f,y-h*.37f, x+w*.78f,y-h*.31f,
                    x+w*.33f,y-h*.64f, x+w*.63f,y-h*.57f);
        }
        void ship(float x, float y, float size) {
            c.save();
            c.translate(x,y);
            c.scale(size,size);
            shape(0x93476e76, -81,0, 78,0, 55,14, -55,20);
            for (int m=0; m<2; m++) {
                int mast = -26 + 56*m, h = 179 - m*35;
                stroke(0xff3d3830,4,mast,0,mast,-h);
                stroke(0xff5d5342,2,mast,-h,-97+177*m,-24);
                shape(MIST,mast,-h,mast+42,-h-3,mast,-h+14);
                for (int i=0; i<2; i++) {
                    int sy = -h + 24+i*58;
                    shape(0xffffdf9e, mast-24,sy, mast+22,sy, mast+30,sy+42,
                            mast+21,sy+55, mast+3,sy+49, mast-35,sy+51, mast-40,sy+39);
                    shape(0xffbe8351, mast+22,sy, mast+30,sy+42, mast+21,sy+55, mast-14,sy+49, mast+15,sy+43);
                    stroke(0xff6b5034,3,mast-31,sy,mast+27,sy);
                }
            }
            shape(0xff112d3c, -100,-36, -18,-19, 75,-36, 68,-11, 48,0, -60,0);
            stroke(GOLD,3,-86,-28,-23,-16);
            stroke(GOLD,3,-23,-16,68,-26);
            for (int j=-4; j<5; j++) box(GOLD,14*j,-10,5,4);
            stroke(MIST,2,-96,2,79,2);
            c.restore();
        }
    }
}
