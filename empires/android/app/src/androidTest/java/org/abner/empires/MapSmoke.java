package org.abner.empires;

import android.app.Activity;
import android.app.Instrumentation;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.InputDevice;
import android.view.MotionEvent;

import org.json.JSONObject;

/** Offline gesture regression test on a synthetic map. Leaves campaign saves untouched. */
public final class MapSmoke extends Instrumentation {
    @Override public void onCreate(Bundle arguments) {
        start();
    }

    @Override public void onStart() {
        Bundle report=new Bundle();
        try {
            runOnMainSync(this::exercise);
            report.putString("map","PASS");
            SortieTest.run();
            report.putString("field","PASS");
            finish(Activity.RESULT_OK,report);
        } catch(Throwable error) {
            report.putString("failure","FAIL "+error);
            finish(Activity.RESULT_CANCELED,report);
        }
    }

    private void exercise() {
        AtlasView map=new AtlasView(getTargetContext(),tile->{throw new AssertionError("Unexpected tap");});
        map.layout(0,0,1080,1600);
        try {
            map.bind(new JSONObject().put("cols",31).put("rows",21),-1);
        } catch(org.json.JSONException e) {throw new AssertionError(e);}
        int center=map.pick(540,800), east=map.pick(900,800);
        long t=SystemClock.uptimeMillis();
        touch(map,t,0,MotionEvent.ACTION_DOWN,440);
        touch(map,t,10,MotionEvent.ACTION_POINTER_DOWN | (1<<8),440,640);
        for(int i=1;i<=8;i++) touch(map,t,10+i*20,MotionEvent.ACTION_MOVE,440-i*43,640+i*43);
        touch(map,t,180,MotionEvent.ACTION_POINTER_UP | (1<<8),96,984);
        touch(map,t,190,MotionEvent.ACTION_UP,96);
        if(center<0 || map.pick(540,800)!=center || map.pick(900,800)>=east)
            throw new AssertionError("Pinch lost its anchor or failed to zoom");
        touch(map,t+700,0,MotionEvent.ACTION_DOWN,650);
        touch(map,t+700,60,MotionEvent.ACTION_MOVE,400);
        touch(map,t+700,80,MotionEvent.ACTION_UP,400);
        if(map.pick(540,800)<=center)throw new AssertionError("Map did not pan");
        map.overview();
        if(map.pick(540,800)!=center||map.pick(900,800)!=east)
            throw new AssertionError("Atlas failed to restore the whole map");
    }

    private static void touch(AtlasView map,long start,int dt,int action,float... xs) {
        MotionEvent.PointerProperties[] props=new MotionEvent.PointerProperties[xs.length];
        MotionEvent.PointerCoords[] coords=new MotionEvent.PointerCoords[xs.length];
        for(int i=0;i<xs.length;i++){
            props[i]=new MotionEvent.PointerProperties();
            props[i].id=i;
            props[i].toolType=MotionEvent.TOOL_TYPE_FINGER;
            coords[i]=new MotionEvent.PointerCoords();
            coords[i].x=xs[i];coords[i].y=800;coords[i].pressure=1;coords[i].size=1;
        }
        MotionEvent event=MotionEvent.obtain(start,start+dt,action,xs.length,props,coords,
                0,0,1,1,0,0,InputDevice.SOURCE_TOUCHSCREEN,0);
        try {map.dispatchTouchEvent(event);} finally {event.recycle();}
    }
}
