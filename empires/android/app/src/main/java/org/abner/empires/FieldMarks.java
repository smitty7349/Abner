package org.abner.empires;

import java.nio.*;
import static android.opengl.GLES20.*;
import static org.abner.empires.FieldView.*;

/** Screen-space command indicators, batched into a single draw. Coordinates here are dp. */
final class FieldMarks {
    private static final int DARK=0xff092332, GOLD=0xffffcf68, WHITE=0xfffffbdd;
    private final FloatBuffer batch=ByteBuffer.allocateDirect(1024*1024).order(ByteOrder.nativeOrder()).asFloatBuffer();
    private float sx,sy,scale;
    private Camera cam;

    private static int color(float side) {
        return side<0?GOLD:side==0?0xff3af2fc:0xffff664c;
    }
    private float x(float px) { return (px-cam.x)*scale; }
    private float y(float pz,float height) {return ((pz-cam.z)*PITCH-height*RISE)*scale;}

    private void point(float x,float y,int c){
        batch.put(x*sx).put(y*sy).put(((c>>16)&255)/255f).put(((c>>8)&255)/255f)
             .put((c&255)/255f).put((c>>>24)/255f);
    }
    private void quad(float a,float b,float c,float d,float e,float f,float g,float h,int color){
        if(batch.remaining()<36)flush();
        point(a,b,color);point(c,d,color);point(e,f,color);
        point(a,b,color);point(e,f,color);point(g,h,color);
    }
    private void line(float a,float b,float c,float d,float w,int color){
        float t=w*.5f/Math.max(.01f,(float)Math.hypot(d-b,c-a));
        float u=(b-d)*t,v=(c-a)*t;
        quad(a-u,b-v,a+u,b+v,c+u,d+v,c-u,d-v,color);
    }
    private void diamond(float x,float y,float r,int color) {
        quad(x-r,y,x,y-r,x+r,y,x,y+r,color);
    }
    private void ring(float x,float y,float r,float w,int color) {
        float u=x+r,v=y;
        for(int i=1;i<=32;i++){
            double a=i*Math.PI/16;
            float p=x+r*(float)Math.cos(a),q=y+r*PITCH*(float)Math.sin(a);
            line(u,v,p,q,w,color);
            u=p;v=q;
        }
    }
    private void post(int index,float x,float y,int color,float pulse) {
        float r=Math.max(9,scale*5);
        ring(x,y,r,3,0x82061e25);
        ring(x,y,r,1.6f,color);
        ring(x,y,r*(.85f+.13f*pulse),1,color&0x66ffffff);
        float h=y-Math.max(17,Math.min(30,r));
        line(x,y,x,h,3,DARK);line(x,y,x,h,1.5f,color);
        diamond(x,y,3,color);
        diamond(x,h,12,color);diamond(x,h,10,DARK);
        // Letter forms stay legible regardless of system font size or camera magnification.
        if(index==0){
            line(x-3,h+4,x,h-4,1.6f,WHITE);line(x,h-4,x+3,h+4,1.6f,WHITE);
            line(x-2,h+1,x+2,h+1,1.4f,WHITE);
        } else if(index==1) {
            line(x-2,h-4,x-2,h+4,1.5f,WHITE);
            for(int j=-4;j<=4;j+=4)line(x-2.5f,h+j,x+1.8f,h+j,1.4f,WHITE);
            for(int j=-4;j<4;j+=4){
                line(x+1,h+j,x+2.7f,h+j+2,1.6f,WHITE);
                line(x+2.7f,h+j+2,x+1,h+j+4,1.6f,WHITE);
            }
        } else {
            line(x-2,h-4,x-2,h+4,1.6f,WHITE);
            line(x-2,h-4,x+2.5f,h-4,1.6f,WHITE);
            line(x-2,h+4,x+2.5f,h+4,1.6f,WHITE);
        }
    }
    void draw(Camera camera,float[] s,int end,Land land,int width,int height,float density) {
        cam=camera;
        sx=2*density/width;sy=-2*density/height;
        scale=cam.scale/density;
        float pulse=.5f+(float)Math.sin(s[0]*.15f)*.5f;
        for(int j=0;j<3;j++){
            int i=POSTS+j*3;
            post(j,x(s[i]),y(s[i+1],land.at(s[i],s[i+1])),color(s[i+2]),pulse);
        }
        for(int i=UNITS;i<end;i+=STRIDE){
            int c=color(s[i+1]);
            float x=x(s[i+3]),y=y(s[i+5],s[i+4]),hp=s[i+7];
            boolean selected=s[i+8]!=0, hq=s[i+2]==34||s[i+2]==14;
            float radius=(hq?2.65f:1.52f)*scale;
            if(selected) {
                float r=Math.max(8,radius+2);
                ring(x,y,r,3,DARK);
                ring(x,y,r,1.7f,GOLD);
            }
            float top=y-Math.max(6,radius*1.24f);
            if(scale<8 || hq) {
                float r=hq?6:3.5f;
                diamond(x,top,r+1,DARK);
                diamond(x,top,r,c);
                if(hq)diamond(x,top,2.4f,DARK);
                top-=r+3;
            }
            if(selected || hp<.99f || hq) {
                float w=Math.min(25,Math.max(hq?11:6,radius*.76f));
                line(x-w-1,top,x+w+1,top,4,DARK);
                line(x-w,top,x-w+2*w*hp,top,2,hp<.3f?GOLD:c);
            }
        }
        for(int i=end+1;i+6<s.length;i+=7) {
            float a=x(s[i]),b=y(s[i+2],s[i+1]),u=x(s[i+3]),v=y(s[i+5],s[i+4]);
            int c=color(s[i+6]);
            line(a,b,u,v,4,c&0x60ffffff);
            line(a,b,u,v,1.65f,c);
            line((a+u)*.5f,(b+v)*.5f,u,v,.85f,WHITE);
            diamond(u,v,5+pulse*2,0x78ffab45);diamond(u,v,2.6f,WHITE);
        }
        flush();
    }
    private void flush() {
        int count=batch.position()/6;
        if(count==0)return;
        glBindBuffer(GL_ARRAY_BUFFER,0);
        glDisableVertexAttribArray(1);
        batch.position(0);glVertexAttribPointer(0,2,GL_FLOAT,false,24,batch);
        batch.position(2);glVertexAttribPointer(2,4,GL_FLOAT,false,24,batch);
        glDrawArrays(GL_TRIANGLES,0,count);
        batch.clear();
    }
}
