package org.abner.empires;

import android.content.Context;
import android.content.res.ColorStateList;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.RippleDrawable;
import android.text.TextUtils;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

/** Small set of touch-sized controls shared across the campaign and its sheets. */
final class Design {
    static final int NAVY=0xff081923, INK=0xff06141d, SLATE=0xff14333c, PANEL=0xff0e242d;
    static final int RULE=0xff2d4c56, PAPER=0xfff6f2df, MUTED=0xffabbfc3, GOLD=0xfff1c579,
            TEAL=0xff79e6c4, RED=0xffff9989, BLUE=0xffadd7ff;
    static final int FILL=ViewGroup.LayoutParams.MATCH_PARENT, FIT=ViewGroup.LayoutParams.WRAP_CONTENT;
    final Context context;
    Design(Context context) { this.context=context; }

    int dp(float value) { return Math.round(value*context.getResources().getDisplayMetrics().density); }
    void pad(View v,int h,int vert) { v.setPadding(dp(h),dp(vert),dp(h),dp(vert)); }
    LinearLayout line(boolean vertical) {
        LinearLayout v=new LinearLayout(context);
        v.setOrientation(vertical?LinearLayout.VERTICAL:LinearLayout.HORIZONTAL);
        if (!vertical) v.setGravity(Gravity.CENTER_VERTICAL);
        return v;
    }
    LinearLayout col() { return line(true); }
    LinearLayout row() { return line(false); }
    TextView text(String msg, int size, int color) {
        TextView v=new TextView(context);
        v.setText(msg); v.setTextSize(size); v.setTextColor(color);
        v.setGravity(Gravity.CENTER_VERTICAL);
        return v;
    }
    TextView head(String msg, int size) {
        TextView v=text(msg,size,PAPER);
        v.setTypeface(Typeface.SERIF);
        return v;
    }
    TextView cap(String msg, int color) {
        TextView v=text(msg,11,color);
        v.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        v.setLetterSpacing(.105f);
        return v;
    }
    void gap(LinearLayout dest,int dp) {
        dest.addView(new View(context),dp(dp),dp(dp));
    }
    void share(LinearLayout dest,View v,float weight) {
        boolean column=dest.getOrientation()==LinearLayout.VERTICAL;
        dest.addView(v,new LinearLayout.LayoutParams(column?FILL:0,column?0:FIT,weight));
    }
    void divider(LinearLayout dest) {
        View rule=new View(context);
        rule.setBackgroundColor(RULE);
        dest.addView(rule,FILL,Math.max(1,dp(.65f)));
    }
    void press(View v,int bg,int stroke,int corner,Runnable action) {
        GradientDrawable base=new GradientDrawable();
        base.setColor(bg); base.setCornerRadius(dp(corner));
        if(stroke!=0)base.setStroke(dp(1),stroke);
        v.setBackground(new RippleDrawable(ColorStateList.valueOf(0x4062d7da),base,null));
        v.setFocusable(true);
        v.setOnClickListener(x -> action.run());
    }
    Button button(String label, int style, Runnable action) {
        Button v=new Button(context);
        v.setText(label); v.setAllCaps(false); v.setMinWidth(dp(60)); v.setMinimumWidth(dp(60));
        v.setMinHeight(dp(48)); v.setMinimumHeight(dp(48)); v.setStateListAnimator(null);
        v.setMaxLines(1); v.setHorizontallyScrolling(false); v.setEllipsize(TextUtils.TruncateAt.END);
        v.setTextSize(15); v.setAutoSizeTextTypeUniformWithConfiguration(10,15,1,2);
        v.setTextColor(style==1?INK:style==2?TEAL:style==3?RED:PAPER);
        int fill=style==1?GOLD:style==2?0xff123b3d:style==3?0xff371f23:SLATE;
        press(v,fill,style==1?0:style==2?0xff287366:style==3?0xff774447:RULE,7,action);
        pad(v,5,6);
        return v;
    }
    void segment(LinearLayout line,String label,int style,float weight,Runnable fn) {
        if(line.getChildCount()>0)gap(line,5);
        share(line,button(label,style,fn),weight);
    }
    LinearLayout option(String name,String detail,boolean enabled,Runnable action) {
        LinearLayout outer=row();
        LinearLayout body=col();
        pad(outer,13,10); outer.setMinimumHeight(dp(56));
        TextView title=text(name,16,enabled?PAPER:0xffccd4d2);
        title.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        body.addView(title);
        if(!detail.isEmpty()){
            gap(body,2);
            body.addView(text(detail,13,enabled?MUTED:0xff96adb5));
        }
        share(outer,body,1);
        if(enabled) {
            TextView arrow=text("›",24,TEAL);
            arrow.setGravity(Gravity.CENTER);
            outer.addView(arrow,dp(27),FIT);
            press(outer,PANEL,0,8,action);
        }else{
            outer.setBackgroundColor(INK);
        }
        return outer;
    }
    void add(FrameLayout root,View child,int w,int h,int gravity) {
        root.addView(child,new FrameLayout.LayoutParams(w,h,gravity));
    }
}
