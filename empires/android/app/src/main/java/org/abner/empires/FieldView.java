package org.abner.empires;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.view.GestureDetector;
import android.view.MotionEvent;
import android.view.ScaleGestureDetector;

/** Live field orders. The simulation sends immutable snapshots, never GL objects. */
@android.annotation.SuppressLint("ViewConstructor") // Requires live terrain data and a callback, never inflated.
final class FieldView extends GLSurfaceView {
    interface Tap { void tap(int id, float x, float z); }

    static final int POSTS = 9, UNITS = 19, STRIDE = 10;
    static final float PITCH = .8f, RISE = .6f;
    static final class Camera {
        final float x,z,scale;
        Camera(float x, float z, float scale) {
            this.x=x; this.z=z; this.scale=scale;
        }
    }

    static final class Land {
        final float[] heights;
        final int cols,rows;
        final float x0,z0,x1,z1;
        Land(float[] t) {
            heights=t;
            cols=(int)t[0]; rows=(int)t[1];
            x0=t[2]; z0=t[3]; x1=x0+cols-1; z1=z0+rows-1;
        }
        float vertex(int x,int z) {
            return heights[4+Math.min(rows-1,Math.max(0,z))*cols+Math.min(cols-1,Math.max(0,x))];
        }
        // Use the exact diagonal of the rendered mesh, including for picking.
        float at(float x,float z) {
            float u=clamp(x,x0,x1)-x0, v=clamp(z,z0,z1)-z0;
            int i=(int)u,j=(int)v;
            u-=i; v-=j;
            float b=vertex(i+1,j), c=vertex(i,j+1);
            return u+v<1 ? (1-u-v)*vertex(i,j)+u*b+v*c :
                (u+v-1)*vertex(i+1,j+1)+(1-v)*b+(1-u)*c;
        }

        float unproject(float x,float screen) {
            // March from the eye toward the first intersection with the relief.
            float far=screen/PITCH;
            for(float near=far+6;near>=far;near-=.25f) {
                if (near*PITCH-at(x,near)*RISE>screen) continue;
                float a=near,b=near+.25f;
                for(int k=0;k<8;++k) {
                    float mid=(a+b)*.5f;
                    if(mid*PITCH-at(x,mid)*RISE>screen)b=mid;
                    else a=mid;
                }
                return (a+b)*.5f;
            }
            return far;
        }
    }

    private final Land land;
    private final Tap tap;
    private final FieldRenderer field;
    private final GestureDetector move;
    private final ScaleGestureDetector pinch;
    private final float density;
    private boolean multiple, whole=true;
    private float pendingX,pendingZ;
    private int pick=-1;
    private float hitX,hitZ;

    FieldView(Context context, float[] terrain, Tap callback) {
        super(context);
        land=new Land(terrain);
        density=getResources().getDisplayMetrics().density;
        tap=callback;
        setEGLContextClientVersion(2);
        setEGLConfigChooser(8,8,8,0,16,0);
        field=new FieldRenderer(context.getAssets(),land,density);
        setRenderer(field);
        setRenderMode(RENDERMODE_WHEN_DIRTY);
        setClickable(true);
        setContentDescription("Battlefield. Tap a force or destination. Drag to pan, pinch to zoom.");
        move=new GestureDetector(context,new GestureDetector.SimpleOnGestureListener(){
            @Override public boolean onDown(MotionEvent e){return true;}
            @Override public boolean onSingleTapConfirmed(MotionEvent e) {
                if(multiple || !isShown())return false;
                return hit(e.getX(),e.getY());
            }
            @Override public boolean onDoubleTap(MotionEvent e) {
                Camera cam=field.camera;
                if(cam==null || multiple)return false;
                float x=cam.x+(e.getX()-.5f*getWidth())/cam.scale;
                float z=cam.z+(e.getY()-.5f*getHeight())/(cam.scale*PITCH);
                if(cam.scale>=14*density)overview();
                else focus(x,z);
                return true;
            }
            @Override public boolean onScroll(MotionEvent a,MotionEvent b,float dx,float dy) {
                Camera cam=field.camera;
                if(!multiple && cam!=null && !whole)
                    place(cam.x+dx/cam.scale,cam.z+dy/(cam.scale*PITCH),cam.scale);
                return true;
            }
        });
        move.setIsLongpressEnabled(false);
        pinch=new ScaleGestureDetector(context,new ScaleGestureDetector.SimpleOnScaleGestureListener(){
            float x,y;
            @Override public boolean onScaleBegin(ScaleGestureDetector d) {
                x=d.getFocusX();y=d.getFocusY();return true;
            }
            @Override public boolean onScale(ScaleGestureDetector d) {
                Camera cam=field.camera;
                if(cam==null)return false;
                float u=d.getFocusX(),v=d.getFocusY(),midX=getWidth()*.5f,midY=getHeight()*.5f;
                float scale=clamp(cam.scale*d.getScaleFactor(),fit(),Math.max(fit(),36*density));
                if(scale<=fit())overview();
                else {
                    whole=false;
                    place(cam.x+(x-midX)/cam.scale-(u-midX)/scale,
                          cam.z+((y-midY)/cam.scale-(v-midY)/scale)/PITCH,scale);
                }
                x=u;y=v;return true;
            }
        });
        pinch.setQuickScaleEnabled(false);
    }

    private static float clamp(float x,float a,float b){return Math.max(a,Math.min(x,b));}
    private float fit() {
        return Math.min(getWidth()/(land.cols+1f),getHeight()/((land.rows-1)*PITCH+7f));
    }
    private void place(float x,float z,float scale) {
        if(scale<=0 || !Float.isFinite(scale))return;
        float dx=Math.max(0,(land.x1-land.x0-getWidth()/scale)*.5f+2);
        float dz=Math.max(0,(land.z1-land.z0-getHeight()/(scale*PITCH))*.5f+3);
        float mx=(land.x0+land.x1)*.5f, mz=(land.z0+land.z1)*.5f;
        field.camera=new Camera(clamp(x,mx-dx,mx+dx),clamp(z,mz-dz,mz+dz),scale);
        requestRender();
    }

    void frame(float[] state) {
        field.snapshot=state;
        requestRender();
    }
    void overview() {
        whole=true;
        place((land.x0+land.x1)*.5f,(land.z0+land.z1)*.5f-1,fit());
    }
    void focus(float x,float z) {
        whole=false;
        pendingX=x;pendingZ=z;
        if(getWidth()>0 && getHeight()>0)
            place(x,z,Math.max(fit(),Math.max(14*density,Math.min(getWidth(),getHeight())/22f)));
    }
    @Override protected void onSizeChanged(int w,int h,int oldW,int oldH) {
        super.onSizeChanged(w,h,oldW,oldH);
        if(whole)overview();
        else if(field.camera==null)focus(pendingX,pendingZ);
        else place(field.camera.x,field.camera.z,Math.max(fit(),field.camera.scale));
    }
    // The gesture detector calls hit() and performClick() on a confirmed single tap.
    @android.annotation.SuppressLint("ClickableViewAccessibility")
    @Override public boolean onTouchEvent(MotionEvent e) {
        if(e.getActionMasked()==MotionEvent.ACTION_DOWN) {
            multiple=false;
            if(getParent()!=null)getParent().requestDisallowInterceptTouchEvent(true);
        }
        if(e.getPointerCount()>1)multiple=true;
        pinch.onTouchEvent(e);
        move.onTouchEvent(e);
        return true;
    }
    private boolean hit(float x,float y) {
        Camera cam=field.camera;
        float[] state=field.snapshot;
        if(cam==null || state==null)return false;
        x-=getWidth()*.5f;y-=getHeight()*.5f;
        hitX=cam.x+x/cam.scale;
        hitZ=land.unproject(hitX,cam.z*PITCH+y/cam.scale);
        pick=-1;
        float best=Float.POSITIVE_INFINITY;
        for(int i=UNITS,end=i+STRIDE*(int)state[i-1];i<end;i+=STRIDE) {
            int k=(int)state[i+2];
            float u=state[i+3],h=state[i+4],v=state[i+5];
            float dx=(u-cam.x)*cam.scale-x;
            boolean hq=k==14||k==34;
            float dy=((v-cam.z)*PITCH-(h+(hq?1.7f:.65f))*RISE)*cam.scale-y;
            float d=dx*dx+dy*dy, size=Math.max(density*13,cam.scale*(hq?2.55f:1.35f));
            if(d<best && d<=size*size) {
                best=d;pick=(int)state[i];hitX=u;hitZ=v;
            }
        }
        if(hitX<land.x0||hitX>land.x1||hitZ<land.z0||hitZ>land.z1)return false;
        return performClick();
    }
    @Override public boolean performClick() {
        super.performClick();
        tap.tap(pick,hitX,hitZ);
        return true;
    }
}
