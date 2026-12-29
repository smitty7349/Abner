package org.abner.empires;

import android.app.Activity;
import android.app.AlertDialog;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.view.Gravity;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.util.Locale;
import java.util.concurrent.Executor;
import java.util.concurrent.Executors;
import java.util.function.IntConsumer;

import static org.abner.empires.Design.*;

/** The live field owns the screen until a final score or a confirmed withdrawal. */
final class FieldScreen {
    private static final Executor simulation=Executors.newSingleThreadExecutor(
        task->new Thread(null,task,"Field command",8L*1024*1024));
    private final Handler main=new Handler(Looper.getMainLooper());
    private final Design ui;
    private final Activity activity;
    private final LinearLayout panel;
    private final IntConsumer result;
    private final boolean practice;
    private final TextView status, blue, red, timer;
    private final Button speed, pause, auto;
    private final Button[] posts=new Button[3];
    private FieldView map;
    private AlertDialog prompt;
    private float[] state;
    private int pace=1;
    private boolean closed, suspended, paused=true, directing, ended, waiting;
    private long due;

    FieldScreen(Activity activity,FrameLayout root,Design ui,int[] mission,boolean practice,IntConsumer result){
        this.activity=activity;this.ui=ui;this.result=result;this.practice=practice;
        panel=ui.col();panel.setBackgroundColor(NAVY);panel.setClickable(true);
        ui.add(root,panel,FILL,FILL,Gravity.CENTER);
        LinearLayout top=ui.row();ui.pad(top,5,3);
        top.addView(ui.button("Exit",0,this::back));
        blue=number(top,0xff6de5f6);timer=number(top,PAPER);red=number(top,0xffff8d77);
        speed=ui.button("1×",0,this::cycle);top.addView(speed,ui.dp(48),FIT);
        ui.gap(top,4);
        pause=ui.button("Start",1,this::toggle);top.addView(pause);
        panel.addView(top);
        status=ui.text("Preparing the battlefield…",13,PAPER);
        status.setGravity(Gravity.CENTER);status.setMaxLines(1);
        status.setAutoSizeTextTypeUniformWithConfiguration(9,14,1,2);
        ui.pad(status,5,3);panel.addView(status,FILL,ui.dp(26));
        LinearLayout goals=ui.row();ui.pad(goals,5,2);
        ui.segment(goals,"All",0,1,()->order(0));
        ui.segment(goals,"Idle",0,1,()->order(3));
        for(int k=0;k<3;k++){
            int op=8+k;
            ui.segment(goals,""+(char)('A'+k),0,1,()->order(op));
            posts[k]=(Button)goals.getChildAt(goals.getChildCount()-1);
        }
        panel.addView(goals);
        LinearLayout tools=ui.row();ui.pad(tools,5,3);
        ui.segment(tools,"Map",0,1,()->{if(map!=null)map.overview();});
        ui.segment(tools,"Focus",0,1,this::focus);
        ui.segment(tools,"Repair",0,1,()->order(5));
        ui.segment(tools,"Stop",0,1,()->order(6));
        ui.segment(tools,"Auto",2,1,()->order(directing?0:7));
        auto=(Button)tools.getChildAt(tools.getChildCount()-1);
        panel.addView(tools);
        simulation.execute(()->{
            String error=FieldBridge.start(mission[0],mission[1],mission[2],mission[3],mission[4]);
            if(error==null||!error.isEmpty()){
                main.post(()->failed(error));return;
            }
            float[] land=FieldBridge.terrain(),frame=FieldBridge.frame(0);
            main.post(()->open(land,frame));
        });
    }
    private TextView number(LinearLayout top,int color){
        TextView v=ui.text("–",16,color);
        v.setMaxLines(1);v.setGravity(Gravity.CENTER);
        v.setAutoSizeTextTypeUniformWithConfiguration(10,17,1,2);
        ui.share(top,v,1);
        return v;
    }
    private void open(float[] land,float[] frame){
        if(closed)return;
        if(land==null||land.length<4||frame==null||frame.length<20){failed("Cannot load the field.");return;}
        map=new FieldView(activity,land,this::tap);
        panel.addView(map,1,new LinearLayout.LayoutParams(FILL,0,1));
        if(suspended)map.onPause();
        update(frame);
        focus();
        prompt=new AlertDialog.Builder(activity)
            .setTitle(practice?"Field drill":"Field command")
            .setMessage("You command the blue army. Hold A, B and C for points or destroy the enemy HQ. Lead after four minutes to win. Ties favor the defender.\n\nStart with everyone selected. Tap a post button to send troops. Tap a unit to select it, then tap the ground or a visible enemy. Drag to pan and pinch to zoom.\n\nAuto directs your forces until you give a new order."+(practice?" This drill leaves your campaign untouched.":""))
            .setPositiveButton("Begin",(d,w)->{if(!suspended)toggle();})
            .setNegativeButton("Plan first",null).show();
    }
    private void failed(String message){
        if(closed)return;
        if(prompt!=null)prompt.dismiss();
        ended=true;
        prompt=new AlertDialog.Builder(activity).setTitle("Field unavailable")
            .setMessage(message==null?"Your campaign is unchanged.":message)
            .setCancelable(false).setPositiveButton("Return",(d,w)->result.accept(0)).show();
    }
    private void cycle(){
        pace=pace==1?2:pace==2?4:1;
        speed.setText(String.format(Locale.ROOT,"%d×",pace));
    }
    private void toggle(){
        if(map==null||ended||suspended)return;
        paused=!paused;pause.setText(paused?"Play":"Pause");
        if(!paused){due=SystemClock.uptimeMillis();pump();}
        else if(state!=null)labels();
    }
    private void pump(){
        if(paused||ended||closed||suspended||waiting||SystemClock.uptimeMillis()<due)return;
        waiting=true;
        long now=SystemClock.uptimeMillis();
        int steps=Math.min(4,1+(int)Math.max(0,now-due)/50);
        due=Math.max(due+50*steps,now);
        int count=steps*pace;
        simulation.execute(()->{
            float[] out=FieldBridge.frame(count);
            main.post(()->{
                waiting=false;
                if(closed)return;
                update(out);
                if(!paused&&!ended)main.postAtTime(this::pump,due);
            });
        });
    }
    private void update(float[] frame){
        if(ended||closed)return;
        if(frame==null||frame.length<20){failed("Unable to continue this battle.");return;}
        state=frame;map.frame(frame);
        labels();
        if(state[3]<0)return;
        ended=true;
        if(prompt!=null)prompt.dismiss();
        boolean won=state[3]==0;
        int code=(1<<15)|(won?1<<14:0)|((int)state[4]<<7)|(int)state[5];
        prompt=new AlertDialog.Builder(activity).setCancelable(false)
            .setTitle(won?"Field victory":"The defenders held")
            .setMessage("Blue   "+(int)state[1]+"     /     Red   "+(int)state[2]+
                    "\n\nYour strength remaining    "+(int)state[4]+"%\nEnemy losses    "+(int)state[5]+"%"+
                    (practice?"\n\nPractice complete. Your campaign is unchanged.":""))
            .setPositiveButton(practice?"Finish drill":"Return to campaign",(d,w)->result.accept(code)).show();
    }
    private int displayedSecond=-1;
    private int selectedCount=-1;
    private boolean reflectedAuto, reflectedPause;
    private final int[] owners={-2,-2,-2};
    private void labels(){
        int seconds=Math.max(0,240-(int)state[0]/20), n=0;
        for(int i=19;i<19+10*(int)state[18];i+=10)if(state[i+8]==1)n++;
        if(displayedSecond!=seconds||state[3]>=0){
            timer.setText(String.format(Locale.ROOT,"%d:%02d",seconds/60,seconds%60));
            blue.setText(String.valueOf((int)state[1]));red.setText(String.valueOf((int)state[2]));
        }
        if(displayedSecond!=seconds||n!=selectedCount||directing!=reflectedAuto||paused!=reflectedPause){
            status.setText(String.format(Locale.ROOT,"%s    /    %d selected    /    Wave %d of 5",
                paused?"Paused":directing?"Auto command":"Hold the posts",n,(int)state[6]));
            auto.setText(directing?"Manual":"Auto");
            displayedSecond=seconds;selectedCount=n;reflectedAuto=directing;reflectedPause=paused;
        }
        for(int k=0;k<3;k++){
            int side=(int)state[11+k*3];
            if(owners[k]==side)continue;
            owners[k]=side;
            posts[k].setTextColor(side<0?GOLD:side==0?0xff6de5f6:0xffff9989);
            posts[k].setContentDescription("Send to "+(char)('A'+k)+(side<0?", neutral":side==0?", friendly":", enemy"));
        }
    }
    private void tap(int id,float x,float z){
        if(state==null||ended)return;
        for(int i=19;i<19+10*(int)state[18];i+=10){
            if((int)state[i]!=id||state[i+1]!=0)continue;
            if(state[i+9]==1)issue(state[i+8]==1&&selectedCount==1?2:1,id,x,z);
            else map.focus(x,z);
            return;
        }
        issue(4,id,x,z);
    }
    private void order(int op){issue(op,-1,0,0);}
    private void issue(int op,int id,float x,float z){
        if(state==null||closed||ended)return;
        directing=op==7;
        simulation.execute(()->{
            FieldBridge.order(op,id,x,z);
            float[] next=FieldBridge.frame(0);
            main.post(()->update(next));
        });
    }
    private void focus(){
        if(state==null)return;
        float x=0,z=0;
        for(int i=19;i<19+10*(int)state[18];i+=10)
            if(state[i+8]==1){x+=state[i+3];z+=state[i+5];}
        if(selectedCount>0)map.focus(x/selectedCount,z/selectedCount);
        else map.overview();
    }
    void back(){
        if(ended||closed)return;
        if(!paused)toggle();
        if(prompt!=null)prompt.dismiss();
        prompt=new AlertDialog.Builder(activity).setTitle(practice?"Leave drill?":"Withdraw?")
            .setMessage("Leave this field and keep your campaign unchanged.")
            .setNegativeButton("Stay",null).setPositiveButton("Leave",(d,w)->result.accept(0)).show();
    }
    void suspend(){
        suspended=true;
        if(!paused){paused=true;pause.setText(R.string.field_play);if(state!=null)labels();}
        if(map!=null)map.onPause();
    }
    void resume(){
        if(suspended&&map!=null){map.onResume();map.requestRender();}
        suspended=false;
    }
    void close(){
        closed=true;
        if(prompt!=null)prompt.dismiss();
        main.removeCallbacksAndMessages(null);
        if(map!=null&&!suspended)map.onPause();
        if(panel.getParent()!=null)((FrameLayout)panel.getParent()).removeView(panel);
        simulation.execute(FieldBridge::close);
    }
}
