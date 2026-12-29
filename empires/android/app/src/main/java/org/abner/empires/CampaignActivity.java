package org.abner.empires;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.res.Configuration;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.text.TextUtils;
import android.util.SparseArray;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;

import org.json.JSONArray;
import org.json.JSONObject;

import java.util.ArrayDeque;
import java.util.function.Consumer;

import static org.abner.empires.Design.*;
import org.abner.empires.CampaignSession.Order;

public final class CampaignActivity extends Activity {
    private static final String[] SIZES={"Classic  ·  19 × 13","Large  ·  31 × 21","Vast  ·  47 × 31","Grand  ·  72 × 45","Epic  ·  96 × 61"};
    private static final String[] CLIMATES={"Temperate","Arid","Polar"};
    private static final String[] OPPOSITION={"One rival","Two rivals","Three rivals","Two allied pairs"};
    private static final String[] SKILL={"Easy","Standard","Hard"};
    private static final String[] TERRAIN={"Grassland","Forest","Highlands","Dunes","Coast","Tundra","Ocean"};
    private static final String[] NATIONS={"Tideborn","Verdant","Dominion","Meridian"};
    private static final int[] COLORS={0xff54e4dd,0xffffbf57,0xffff7868,0xffb6a4ff};
    private final int[] settings={1,0,2,1};
    private final SparseArray<JSONObject> known=new SparseArray<>();
    private final ArrayDeque<Order> stack=new ArrayDeque<>();
    private CampaignSession engine;
    private Design ui;
    private FrameLayout root;
    private View sheet, loading, notice;
    private LinearLayout bottom, top;
    private AtlasView atlas;
    private JSONObject state;
    private int selected=-1;
    private Order pending;
    private String targetLabel="";
    private boolean busy;
    private AlertDialog dialog;
    private FieldScreen field;

    @Override public void onCreate(Bundle saved) {
        super.onCreate(saved);
        engine=new CampaignSession(this);
        ui=new Design(this);
        root=new FrameLayout(this);
        root.setBackgroundColor(NAVY);
        setContentView(root);
        if (Build.VERSION.SDK_INT>=30) {
            getWindow().setDecorFitsSystemWindows(false);
            root.setOnApplyWindowInsetsListener((v,insets)->{
                android.graphics.Insets inset=insets.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
                v.setPadding(inset.left,inset.top,inset.right,inset.bottom);
                return WindowInsets.CONSUMED;
            });
        }
        if(Build.VERSION.SDK_INT>=33)
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(0,this::back);
        home();
        if(saved!=null && saved.getBoolean("playing") && engine.hasSave())
            play(new Order("resume",0));
    }
    @Override protected void onSaveInstanceState(Bundle out) {
        out.putBoolean("playing",state!=null);
        super.onSaveInstanceState(out);
    }
    @Override protected void onPause(){
        if(field!=null)field.suspend();
        super.onPause();
    }
    @Override protected void onResume(){
        super.onResume();
        if(field!=null)field.resume();
    }
    @Override protected void onDestroy(){
        if(field!=null)field.close();
        engine.close();
        if(dialog!=null)dialog.dismiss();
        super.onDestroy();
    }
    private boolean wide(){
        Configuration c=getResources().getConfiguration();
        return c.screenWidthDp>=600 && c.screenWidthDp>c.screenHeightDp;
    }
    @Override public void onConfigurationChanged(Configuration config){
        super.onConfigurationChanged(config);
        if(busy||field!=null)return;
        Order open=stack.peek();
        if(state==null)home();
        else { bars(); closeSheet(); }
        if(open!=null)menu(open);
    }

    private void home() {
        closeSheet(); root.removeAllViews();
        state=null; pending=null; known.clear(); atlas=null; selected=-1;
        boolean wide=wide();
        Configuration c=getResources().getConfiguration();
        int h=c.screenHeightDp;
        boolean small=wide?h<430:h<720;
        FrameLayout stage=new FrameLayout(this);
        ui.add(root,stage,FILL,FILL,Gravity.CENTER);
        int height=wide?FILL:ui.dp(Math.max(155,Math.min(h*0.54f,h-350)));
        ui.add(stage,new Frontispiece(this),FILL,height,Gravity.TOP);
        View shade=new View(this);
        shade.setBackground(new GradientDrawable(wide?GradientDrawable.Orientation.LEFT_RIGHT:GradientDrawable.Orientation.BOTTOM_TOP,
            new int[]{NAVY,0xbe081923,0x00081923,0x00081923}));
        ui.add(stage,shade,FILL,height,Gravity.TOP);
        LinearLayout copy=ui.col();
        int inset=ui.dp(wide?30:25);
        copy.setPadding(inset,ui.dp(small?12:22),inset,ui.dp(small?12:25));
        TextView brand=ui.cap("A B N E R     /     A N D R O I D",GOLD);
        brand.setLetterSpacing(.14f);copy.addView(brand);
        TextView title=ui.head("Empires",small?42:54);title.setIncludeFontPadding(false);
        copy.addView(title);
        ui.gap(copy,small?4:9);
        if(!small)copy.addView(ui.text("A world to discover. Six ages to shape.",15,PAPER));
        ui.gap(copy,small?12:22);
        boolean resume=engine.hasSave();
        if(resume){
            copy.addView(ui.button("Continue campaign",1,()->play(new Order("resume",0))));
            ui.gap(copy,7);
        }
        copy.addView(ui.button("New campaign",resume?0:1,()->menu(new Order("setup",0))));
        ui.gap(copy,7);
        LinearLayout extras=ui.row();
        ui.segment(extras,"Field guide",0,1,()->menu(new Order("guide",0)));
        ui.segment(extras,"3D battle drill",2,1.2f,()->commandField(null,new int[]{51703,1,12,12,3}));
        copy.addView(extras);
        ui.gap(copy,small?7:14);
        copy.addView(ui.text("Offline   /   v"+BuildConfig.VERSION_NAME,12,MUTED));
        ScrollView scroll=new ScrollView(this);scroll.addView(copy);scroll.setVerticalScrollBarEnabled(false);
        ui.add(stage,scroll,wide?ui.dp(Math.min(390,(int)(c.screenWidthDp*.49))):FILL,FIT,
                wide?Gravity.CENTER_VERTICAL|Gravity.START:Gravity.BOTTOM);
    }

    private void mountMap(){
        closeSheet();root.removeAllViews();
        LinearLayout game=ui.col();
        top=ui.col();bottom=ui.col();
        top.setBackgroundColor(NAVY);bottom.setBackgroundColor(NAVY);
        atlas=new AtlasView(this,this::tap);
        game.addView(top);ui.share(game,atlas,1);game.addView(bottom);
        ui.add(root,game,FILL,FILL,Gravity.CENTER);
    }
    private boolean finished(){return state.optInt("winner",-1)>=0;}
    private void accept(JSONObject snapshot,int focus) {
        boolean opening=state==null;
        JSONObject previous=state;
        state=snapshot;
        known.clear();
        JSONArray tiles=state.optJSONArray("tiles");
        for(int j=0;tiles!=null&&j<tiles.length();j++){
            JSONObject t=tiles.optJSONObject(j);known.put(t.optInt("i"),t);
        }
        if(opening)mountMap();
        if(focus>=0)selected=focus;
        if(known.get(selected)==null)selected=state.optInt("capital",-1);
        atlas.bind(state,selected);
        if((opening||focus>=0)&&selected>=0)atlas.focus(selected);
        bars();
        if(finished()&&(previous==null||previous.optInt("winner",-1)<0))menu(new Order("result",0));
    }
    private void stat(LinearLayout dest,String name,String value,int color){
        LinearLayout cell=ui.col();
        TextView key=ui.cap(name,color);
        key.setTextSize(10);key.setMaxLines(1);key.setAutoSizeTextTypeUniformWithConfiguration(8,10,1,2);key.setGravity(Gravity.CENTER);
        TextView data=ui.text(value,14,PAPER);
        data.setGravity(Gravity.CENTER);data.setMaxLines(1);data.setAutoSizeTextTypeUniformWithConfiguration(10,14,1,2);
        cell.addView(key);cell.addView(data);
        ui.share(dest,cell,1);
    }
    private void bars(){
        top.removeAllViews();bottom.removeAllViews();
        LinearLayout upper=ui.row();ui.pad(upper,6,3);
        int player=state.optInt("active");
        int delta=state.optInt("income");
        upper.addView(ui.button("Menu",0,()->menu(new Order("command",0))),ui.dp(63),FIT);
        stat(upper,"TURN",state.optInt("round")+"/120",COLORS[player]);
        stat(upper,"CREDITS",state.optInt("money")+(delta>=0?" +":" ")+delta,GOLD);
        stat(upper,"ORE",""+state.optInt("ore"),PAPER);
        stat(upper,"SCIENCE","+"+state.optInt("science"),BLUE);
        if(wide())stat(upper,"CULTURE",""+state.optInt("culture"),0xffd3adfc);
        stat(upper,"ORDERS",""+state.optInt("ap"),TEAL);
        top.addView(upper);ui.divider(top);
        ui.divider(bottom);
        LinearLayout controls=ui.row();ui.pad(controls,6,3);
        LinearLayout bar=ui.row();ui.pad(bar,6,2);
        JSONObject tile=known.get(selected);
        if(finished()){
            ui.share(bar,ui.head(state.optString("result"),17),1);
            bar.addView(ui.button("Results",1,()->menu(new Order("result",0))));
        } else if(pending!=null){
            LinearLayout detail=ui.col();ui.pad(detail,9,0);
            detail.addView(ui.cap("TAP A TARGET",GOLD));detail.addView(ui.text(targetLabel,15,PAPER));
            ui.share(bar,detail,1); bar.addView(ui.button("Cancel",0,this::cancelTarget));
        }else if(tile!=null){
            String name=tile.optString("name",TERRAIN[tile.optInt("terrain")]);
            int side=tile.optInt("camp",tile.optInt("owner",-1));
            if(side<0)side=tile.optInt("owner",-1);
            if(side<0)side=tile.optInt("ship",-1);
            String owner=side>=0?NATIONS[side]:tile.optBoolean("live")?"Unclaimed":"Unobserved";
            String sub=owner;
            int army=tile.optInt("army"),workers=tile.optInt("workers"),settlers=tile.optInt("settlers");
            if(army>0)sub+="  ·  "+army+" troops";
            if(workers>0)sub+="  ·  "+workers+" workers";
            if(settlers>0)sub+="  ·  "+settlers+" settlers";
            LinearLayout info=ui.col();ui.pad(info,8,0);
            TextView label=ui.head(name,18);
            label.setSingleLine();label.setEllipsize(TextUtils.TruncateAt.END);info.addView(label);
            TextView summary=ui.text(sub,12,side>=0?COLORS[side]:MUTED);
            summary.setSingleLine();summary.setEllipsize(TextUtils.TruncateAt.END);info.addView(summary);
            ui.share(bar,info,1);
            boolean city=tile.optInt("owner",-1)==player&&tile.optInt("pop")>0;
            if(city){bar.addView(ui.button("Build",0,()->menu(new Order("build",selected))));
                ui.gap(bar,4);bar.addView(ui.button("Train",0,()->menu(new Order("train",selected))));ui.gap(bar,4);}
            else if(side==player&&army>0){
                bar.addView(ui.button("Move",0,()->target(new Order("move",selected,0,-1,0,0),"Move or attack")));ui.gap(bar,4);
            }
            bar.addView(ui.button("Orders",2,()->menu(new Order("inspect",selected))));
        }
        bottom.addView(bar);
        if(pending==null&&!finished()){
            ui.segment(controls,"Cities",0,.88f,()->menu(new Order("cities",0)));
            ui.segment(controls,"Units",0,.86f,()->menu(new Order("units",0)));
            ui.segment(controls,"Research",0,1.19f,()->menu(new Order("study",0)));
            if(wide())ui.segment(controls,"Relations",0,1.19f,()->menu(new Order("diplomacy",0)));
        }
        ui.segment(controls,"Atlas",0,.87f,()->atlas.overview());
        if(pending==null&&!finished())
            ui.segment(controls,"End turn",1,1.22f,()->play(new Order("end",0)));
        else {
            ui.segment(controls,"Zoom −",0,1,()->atlas.zoom(.65f));
            ui.segment(controls,"Zoom +",0,1,()->atlas.zoom(1.5f));
        }
        bottom.addView(controls);
    }
    private void tap(int tile){
        if(busy||sheet!=null)return;
        if(pending!=null){play(pending.targeting(tile));return;}
        if(known.get(tile)==null){say("Uncharted. Send scouts to the edge of your sight.");return;}
        boolean again=tile==selected;
        selected=tile;atlas.bind(state,tile);bars();
        if(again&&!finished())menu(new Order("inspect",tile));
    }
    private void focus(int tile){
        closeSheet();selected=tile;atlas.bind(state,tile);atlas.focus(tile);bars();
    }
    private void target(Order order,String name){
        closeSheet();pending=order;targetLabel=name;bars();
    }
    private void cancelTarget(){pending=null;bars();}

    private void menu(Order order){
        if(busy)return;
        stack.push(order);
        showMenu(order);
    }
    private void showMenu(Order order) {
        switch(order.op){
            case "setup": setup();return;
            case "command": command();return;
            case "guide": guide();return;
            case "journal": journal();return;
            case "result": results();return;
            default: submit(order,false,r->renderMenu(order,r.response));
        }
    }
    private void closeSheet(){
        stack.clear();
        if(sheet!=null){root.removeView(sheet);sheet=null;}
    }
    private void previous(){
        stack.poll();
        if(stack.isEmpty())closeSheet();
        else showMenu(stack.peek());
    }
    private LinearLayout page(String title,String detail){
        if(notice!=null){root.removeView(notice);notice=null;}
        if(sheet!=null)root.removeView(sheet);
        FrameLayout curtain=new FrameLayout(this);
        curtain.setBackgroundColor(0x99021119);
        curtain.setOnClickListener(v->closeSheet());
        sheet=curtain;
        ui.add(root,curtain,FILL,FILL,Gravity.CENTER);
        LinearLayout panel=ui.col();
        panel.setClickable(true);panel.setBackgroundColor(NAVY);
        boolean side=wide();
        int w=getResources().getConfiguration().screenWidthDp;
        ui.add(curtain,panel,side?ui.dp(Math.min(480,(int)(w*.64f))):Math.min(ui.dp(w),ui.dp(570)),
                FILL,side?Gravity.END:Gravity.CENTER);
        LinearLayout header=ui.row();ui.pad(header,14,9);
        if(stack.size()>1){
            header.addView(ui.button("Back",0,this::previous));
            ui.gap(header,10);
        }
        TextView heading=ui.head(title,23);
        heading.setMaxLines(2);heading.setEllipsize(TextUtils.TruncateAt.END);
        ui.share(header,heading,1);ui.gap(header,6);
        header.addView(ui.button("Done",2,this::closeSheet));
        panel.addView(header);
        ui.divider(panel);
        ScrollView list=new ScrollView(this);
        list.setClipToPadding(false);
        LinearLayout content=ui.col();ui.pad(content,14,14);list.addView(content);
        ui.share(panel,list,1);
        if(!detail.isEmpty()){
            TextView blurb=ui.text(detail,15,MUTED);
            blurb.setLineSpacing(ui.dp(2),1);
            content.addView(blurb);ui.gap(content,15);
        }
        return content;
    }
    private void add(LinearLayout list,String title,String detail,Runnable action){
        list.addView(ui.option(title,detail,action!=null,action));ui.gap(list,6);
    }
    private void link(LinearLayout list,String title,String detail,String op){
        add(list,title,detail,()->menu(new Order(op,0)));
    }
    private void setup(){
        LinearLayout content=page("New campaign","Start in an unknown world. Your nation and capital are assigned when you begin.");
        String[] labels={"World size","Climate","Players","Rival skill"};
        String[][] choices={SIZES,CLIMATES,OPPOSITION,SKILL};
        for(int k=0;k<4;k++){
            int index=k;
            LinearLayout row=ui.row();
            TextView label=ui.text(labels[k],15,PAPER);ui.share(row,label,1);
            Button selector=ui.button(getString(R.string.step_choice,choices[k][settings[k]]),0,()->{});
            selector.setOnClickListener(v->{
                settings[index]=(settings[index]+1)%choices[index].length;
                selector.setText(getString(R.string.step_choice,choices[index][settings[index]]));
            });
            ui.share(row,selector,1.65f);content.addView(row);ui.gap(content,8);
        }
        ui.gap(content,12);
        content.addView(ui.button("Begin campaign",1,()->{
            Runnable start=()->play(new Order("new",settings[0],settings[1],Math.min(4,settings[2]+2),settings[3],settings[2]==3?1:0));
            if(engine.hasSave())ask("Replace campaign?","Your current local campaign will be replaced.","Start over",start);
            else start.run();
        }));
        ui.gap(content,14);
        content.addView(ui.text("Grand and Epic wrap east to west. Allied pairs give you a computer partner with shared sight. All games are single-player and offline.",13,MUTED));
    }
    private void command(){
        int delta=state.optInt("income");
        LinearLayout list=page(state.optString("nation"),"Turn "+state.optInt("round")+" of 120    /    "+state.optInt("culture")+" culture    /    "+
            (delta>=0?"+":"")+delta+" credits per turn");
        if(!finished()){
            link(list,"Relations","Trade, open borders, peace and war","diplomacy");
            link(list,"Research",state.optString("research"),"study");
            link(list,"Domestic policy","Government, beliefs, taxes and mobilization","policy");
        }
        link(list,"Paths to victory","Objectives and known rivals","victory");
        link(list,"Journal","Encounters, battles and production","journal");
        if(state.optInt("capital",-1)>=0)add(list,"Find capital","Center the map on your city",()->focus(state.optInt("capital")));
        link(list,"Field guide","Controls and first moves","guide");
        add(list,"Save and exit","Return to the title screen",()->submit(new Order("save",0),false,r->home()));
    }
    private void guide(){
        LinearLayout list=page("Field guide","Build a nation over 120 turns. Each order saves to this device.");
        add(list,"Read the map","Drag to pan, pinch to zoom or double-tap to get closer. Atlas fits the whole world on screen. Dark hexes are unexplored.",null);
        add(list,"Start at your capital","Tap Build for improvements or Train to recruit. Choose up to five projects. Tap a queued item to remove it. A governor can choose projects for idle cities.",null);
        add(list,"Explore safely","Tap a tile, then Orders. Send your scouts to explore or select a move and tap its destination. Attacks require confirmation. End turn lets all rivals play.",null);
        add(list,"Make first contact","Spot a border, soldier or ship. Open Menu and Relations to negotiate. Your journal records discoveries and events.",null);
        add(list,"Improve and expand","Workers can build three times each turn. Use Orders and Civilians for local improvements or Cities to automate workers. Only settlers can found cities. Claim land before settling.",null);
        add(list,"Plan for victory","Select Research for technology. Check Paths to victory for exact targets. Conquer every original capital, sustain prosperity or influence, build alliances or settle another world.",null);
        add(list,"Field command","Attack defended land after breaching walls. Choose Auto-resolve or 3D battle. Hold posts A, B and C for points or destroy the enemy HQ. Only ground troops capture posts. A draw favors the defender.",null);
        add(list,"Battle controls","Tap a blue unit to select it. Tap it again to select that type. Tap terrain to move, an enemy to attack or a letter to capture a post. Use Focus for a closer view. The drill at the title screen is separate from your campaign.",null);
    }
    private void journal(){
        LinearLayout list=page("Journal","Most recent reports first");
        JSONArray log=state.optJSONArray("log");
        for(int i=0;log!=null&&i<log.length();i++){
            TextView message=ui.text(log.optString(i),15,PAPER);
            ui.pad(message,5,13);list.addView(message);ui.divider(list);
        }
    }
    private void results(){
        LinearLayout list=page("Campaign complete","Turn "+state.optInt("round")+"   /   "+state.optString("nation"));
        list.addView(ui.head(state.optString("result"),24));ui.gap(list,20);
        link(list,"Standings","Compare outcomes","victory");
        link(list,"Journal","Review the campaign","journal");
        add(list,"Return to title","Play another world",this::home);
    }
    private void renderMenu(Order order, JSONObject source){
        renderMenu(order,source,"");
    }
    private void renderMenu(Order order, JSONObject source, String section){
        LinearLayout list=page(source.optString("title"),source.optString("detail"));
        JSONArray items=source.optJSONArray("items");
        if(items==null||items.length()==0){
            list.addView(ui.text("No orders available here.",15,MUTED));return;
        }
        java.util.Set<String> sections=new java.util.LinkedHashSet<>();
        for(int i=0;i<items.length();i++){
            String group=items.optJSONObject(i).optString("section");
            if(!group.isEmpty())sections.add(group);
        }
        if(sections.size()>1){
            if(section.isEmpty())section=sections.iterator().next();
            LinearLayout tabs=ui.row();
            for(String group:sections)
                ui.segment(tabs,group,section.equals(group)?1:0,1,()->renderMenu(order,source,group));
            list.addView(tabs);ui.gap(list,12);
        }
        boolean paired=order.op.equals("build")||order.op.equals("train")||order.op.equals("study");
        boolean locks=false;
        for(int i=0;i<items.length();i++){
            JSONObject item=items.optJSONObject(i);
            if(item==null)continue;
            if(!section.isEmpty()&&item.has("section")&&!section.equals(item.optString("section")))continue;
            boolean disabled=item.optBoolean("disabled");
            if(paired&&disabled&&!locks){
                locks=true;
                ui.gap(list,12);list.addView(ui.cap("REQUIREMENTS",GOLD));ui.gap(list,9);
            }
            add(list,item.optString("label"),item.optString("detail"),disabled?null:()->choice(item));
        }
    }
    private void choice(JSONObject item){
        if(busy)return;
        Order action=new Order(item);
        if(action.op.equals("@focus")){focus(action.a);return;}
        if(action.op.startsWith("@")){
            if(action.op.equals("@inspect")){
                selected=action.a;atlas.bind(state,selected);atlas.focus(selected);bars();
            }
            menu(new Order(action.op.substring(1),action.a));return;
        }
        if(item.optBoolean("target")){target(action,item.optString("label"));return;}
        String confirm=item.optString("confirm");
        if(!confirm.isEmpty())ask(item.optString("label"),confirm,"Confirm",()->play(action.confirmed()));
        else play(action);
    }
    private void ask(String title,String question,String positive,Runnable accept){
        dialog=new AlertDialog.Builder(this).setTitle(title).setMessage(question)
            .setNegativeButton("Cancel",null).setPositiveButton(positive,(d,id)->accept.run()).show();
    }
    private void commandField(Order attack,int[] mission){
        if(busy||field!=null)return;
        if(notice!=null){root.removeView(notice);notice=null;}
        field=new FieldScreen(this,root,ui,mission,attack==null,code->{
            field.close();field=null;
            if(attack==null)home();
            else if(code==0){cancelTarget();say("Withdrew. Your campaign is unchanged.");}
            else play(new Order("move",attack.a,attack.b,attack.c,attack.d,code));
        });
    }
    private void play(Order order){
        submit(order,true,r->{
            if(r.response.has("confirm")){
                JSONArray battle=r.response.optJSONArray("mission");
                if(battle==null)ask("Confirm order",r.response.optString("confirm"),"Proceed",()->play(order.confirmed()));
                else {
                    int[] mission=new int[5];
                    for(int i=0;i<5;i++)mission[i]=battle.optInt(i);
                    dialog=new AlertDialog.Builder(this).setTitle("Command the assault")
                        .setMessage(r.response.optString("confirm")+"\n\nTake command in a four-minute battle or let your generals resolve it now.")
                        .setNeutralButton("Cancel",null)
                        .setNegativeButton("Auto-resolve",(d,w)->play(order.confirmed()))
                        .setPositiveButton("3D battle",(d,w)->commandField(order,mission)).show();
                }
                return;
            }
            Order open=stack.peek();
            boolean keep=open!=null && (open.op.equals("build")||open.op.equals("train")||open.op.equals("study")||
                open.op.equals("policy")||open.op.equals("diplomacy"));
            boolean targeted=pending!=null;
            pending=null;
            if(!keep||r.state.optInt("winner",-1)>=0)closeSheet();
            JSONArray oldLog=state==null?null:state.optJSONArray("log");
            accept(r.state,r.response.optInt("focus",-1));
            if(keep&&!finished())showMenu(open);
            String tip=r.response.optString("message");
            JSONArray log=state.optJSONArray("log");
            if(order.op.equals("end")&&tip.startsWith("Round")&&log!=null&&log.length()>0&&
                (oldLog==null||!log.optString(0).equals(oldLog.optString(0))))
                tip=tip+"    /    "+log.optString(0).replaceFirst("^\\d+\\s+","");
            if(!keep && !finished() && (!tip.isEmpty()||targeted))say(tip.isEmpty()?"Order complete":tip);
            if(!r.warning.isEmpty())ask("Save failed",r.warning+" Use Save and exit to retry.","OK",()->{});
        });
    }
    private void submit(Order order,boolean refresh,Consumer<CampaignSession.Result> callback){
        if(busy)return;
        busy=true;
        Runnable indicator=()->{
            FrameLayout layer=new FrameLayout(this);
            layer.setClickable(true);layer.setBackgroundColor(0x99061923);
            LinearLayout box=ui.col();box.setGravity(Gravity.CENTER);
            box.addView(new ProgressBar(this),ui.dp(42),ui.dp(42));
            ui.gap(box,12);
            box.addView(ui.text(order.op.equals("end")?"Rivals are moving…":order.op.equals("new")?"Charting your world…":"Updating…",16,PAPER));
            ui.add(layer,box,FIT,FIT,Gravity.CENTER);
            loading=layer;ui.add(root,layer,FILL,FILL,Gravity.CENTER);
        };
        root.postDelayed(indicator,160);
        engine.submit(order,refresh,r->{
            root.removeCallbacks(indicator);
            if(loading!=null){root.removeView(loading);loading=null;}
            busy=false;
            if(!r.error.isEmpty()){
                if(!refresh&&stack.peek()==order)stack.pop();
                say(r.error);
            }else callback.accept(r);
        });
    }
    private void say(String text){
        if(notice!=null)root.removeView(notice);
        TextView caption=ui.text(text,14,PAPER);
        notice=caption;caption.setBackgroundColor(0xf0103039);caption.setGravity(Gravity.CENTER);
        ui.pad(caption,15,10);caption.setMaxLines(3);caption.setElevation(ui.dp(5));
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(FIT,FIT,Gravity.TOP|Gravity.CENTER_HORIZONTAL);
        lp.setMargins(ui.dp(20),ui.dp(62),ui.dp(20),0);root.addView(caption,lp);
        caption.animate().alpha(0).setStartDelay(2600).setDuration(350).withEndAction(()->root.removeView(caption));
    }
    // API 33+ registers OnBackInvokedCallback in onCreate. Older systems dispatch here.
    @android.annotation.SuppressLint("GestureBackNavigation")
    @Override public void onBackPressed(){back();}
    private void back(){
        if(field!=null){field.back();return;}
        if(busy)return;
        if(sheet!=null)previous();
        else if(pending!=null)cancelTarget();
        else if(state!=null)menu(new Order("command",0));
        else finish();
    }
}
