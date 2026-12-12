package io.github.jakerrw.crashbash;
import org.libsdl.app.SDLActivity;
import android.app.Dialog;
import android.os.Bundle;
import android.graphics.*;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.util.*;

public class CrashBashActivity extends SDLActivity {
    @Override protected String getMainFunction(){return "main";}
    @Override protected String[] getArguments(){String[] a=getIntent()==null?null:getIntent().getStringArrayExtra("args");return a==null?new String[0]:a;}
    @Override public void onCreate(Bundle b){
        super.onCreate(b);
        TextView edit=new TextView(this); edit.setText("HUD");edit.setTextSize(12);edit.setTextColor(Color.WHITE);
        edit.setGravity(Gravity.CENTER);edit.setBackgroundColor(0xB0223344);
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(dp(54),dp(28),Gravity.TOP|Gravity.CENTER_HORIZONTAL);
        lp.topMargin=dp(4);addContentView(edit,lp);edit.setOnClickListener(new View.OnClickListener(){public void onClick(View v){openEditor();}});
    }
    int dp(float v){return Math.round(v*getResources().getDisplayMetrics().density);}
    static final String[] MODES={"Global default","Jungle Bash","Space Bash","Snow Bash","Drain Bash","Papu Pummel","Swamp Fox","Desert Fox","Jungle Fox","Metal Fox","Big Bad Fox","Pogo Painter","Pogo-A-Gogo","El Pogo Loco","Pogo Padlock","Crashball","Beach Ball","N.Ballism","Sky Balls","Tilt Panic","Polar Panic","Melt Panic","Manic Panic","Bearminator","Dot Dash","Toxic Dash","Splash Dash","Dante's Dash","Ring Ding","Dragon Drop","Mallet Mash","Keg Kaboom","Oxide Ride"};
    static final int[] BITS={0,0x1000,0x2000,0x4000,0x8000,0x400,0x100,0x800,0x200,1,8};
    static final String[] BUTTONS={"D-pad","Triangle","Circle","Cross","Square","L1","L2","R1","R2","Select","Start"};
    static final String[] ICONS={"Original button","Jump","Attack","Fire / aim","Pick up / throw","Boost / charge","Brake","Pause","Bomb / mine","Shield","Turret left","Turret right","Kick","Attract","Accelerate","Mallet","Gunpowder","Shockwave"};
    static final String[] SHORT={"","↑","FIST","⊕","BOX","»","■","Ⅱ","BOMB","SHIELD","↶","↷","KICK","MAG","GAS","HAM","•••","◎"};
    static final String[] STYLES={"Filled circle","Square","Outline"};
    static final int[] COLORS={0x93e2ff,0x5dff9c,0xff80a0,0xffd35d,0xbc9bff,0xffffff};
    static class B {float x,y,r;int rgb,shape,bit,icon,on=1;}
    static class P {B[] b=new B[11];float alpha=.82f;P(){for(int i=0;i<11;i++)b[i]=new B();}}
    P[] profiles=new P[33];int profile=0,selected=3;boolean syncing;
    P defaults(){return defaultsFor(profile);}
    P defaultsFor(int pr){P p=new P();float[] x={.12f,.85f,.91f,.85f,.79f,.07f,.07f,.93f,.93f,.42f,.58f};
        float[] y={.73f,.61f,.73f,.85f,.73f,.13f,.24f,.13f,.24f,.93f,.93f};
        for(int i=0;i<11;i++){B b=p.b[i];b.x=x[i];b.y=y[i];b.r=i==0?.14f:i<5?.064f:.041f;b.rgb=COLORS[0];b.bit=BITS[i];b.icon=i==10?7:0;}
        int m=pr-1;
        if(m>=0&&m<=4){p.b[2].icon=4;p.b[3].icon=1;p.b[4].icon=2;}
        else if(m>=5&&m<=9){p.b[2].icon=8;p.b[4].icon=3;p.b[5].icon=10;p.b[7].icon=11;if(m==5){p.b[3].icon=9;p.b[7].icon=5;}}
        else if(m>=10&&m<=13)p.b[4].icon=3;
        else if(m>=14&&m<=17){p.b[4].icon=12;p.b[5].icon=5;p.b[7].icon=5;if(m==15)p.b[3].icon=13;}
        else if(m>=18&&m<=21){p.b[4].icon=5;if(m==21)p.b[2].icon=8;}
        else if(m>=23&&m<=26){p.b[4].icon=5;p.b[2].icon=3;p.b[7].icon=14;p.b[7].r=.065f;p.b[7].x=.90f;p.b[7].y=.43f;if(m==25)p.b[3].icon=1;}
        else if(m==27){p.b[4].icon=2;p.b[3].icon=1;}else if(m==28)p.b[4].icon=5;else if(m==29)p.b[4].icon=15;else if(m==30){p.b[4].icon=16;p.b[2].icon=17;}
        return p;}
    P copy(P src){P p=new P();p.alpha=src.alpha;for(int i=0;i<11;i++){B a=src.b[i],b=p.b[i];b.x=a.x;b.y=a.y;b.r=a.r;b.rgb=a.rgb;b.shape=a.shape;b.bit=a.bit;b.icon=a.icon;b.on=a.on;}return p;}
    File profileFile(){return new File(getFilesDir(),"mobile-controls.txt");}
    void readProfiles(){profiles=new P[33];try(BufferedReader br=new BufferedReader(new FileReader(profileFile()))){String s;while((s=br.readLine())!=null){String[] a=s.split(" ");int p=Integer.parseInt(a[1]);if(p<0||p>=33)continue;if(a[0].equals("p")){profiles[p]=defaultsFor(p);profiles[p].alpha=Float.parseFloat(a[2]);}else if(a[0].equals("b")&&profiles[p]!=null){B b=profiles[p].b[Integer.parseInt(a[2])];b.x=Float.parseFloat(a[3]);b.y=Float.parseFloat(a[4]);b.r=Float.parseFloat(a[5]);b.rgb=Integer.parseInt(a[6],16);b.shape=Integer.parseInt(a[7]);b.bit=Integer.parseInt(a[8]);b.icon=Integer.parseInt(a[9]);b.on=Integer.parseInt(a[10]);}}}catch(Exception ignored){}}
    void writeProfiles() throws IOException {File tmp=new File(getFilesDir(),"mobile-controls.tmp");try(PrintWriter w=new PrintWriter(new FileWriter(tmp))){for(int i=0;i<33;i++){P p=profiles[i];if(p==null)continue;w.printf(Locale.US,"p %d %.3f%n",i,p.alpha);for(int j=0;j<11;j++){B b=p.b[j];w.printf(Locale.US,"b %d %d %.5f %.5f %.5f %06x %d %d %d %d%n",i,j,b.x,b.y,b.r,b.rgb,b.shape,b.bit,b.icon,b.on);} }if(w.checkError())throw new IOException("write failed");}if(!tmp.renameTo(profileFile()))throw new IOException("rename failed");}
    P current(){if(profiles[profile]==null){P d=defaultsFor(profile);if(profile!=0&&profiles[0]!=null){P g=copy(profiles[0]);for(int i=0;i<11;i++)if(g.b[i].icon==0&&g.b[i].bit==d.b[i].bit)g.b[i].icon=d.b[i].icon;d=g;}profiles[profile]=d;}return profiles[profile];}
    SeekBar radius,alpha;Spinner mapping,icon,style,selector;CheckBox visible;TextView colour;Preview preview;
    Spinner spin(String[] names){Spinner s=new Spinner(this);ArrayAdapter<String> a=new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,names);s.setAdapter(a);return s;}
    interface Choice {void accept(int i);}
    void listen(Spinner s,Choice f){s.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){public void onNothingSelected(AdapterView<?> p){}public void onItemSelected(AdapterView<?> p,View v,int pos,long id){if(!syncing){f.accept(pos);preview.invalidate();}}});}
    void sync(){syncing=true;B b=current().b[selected];selector.setSelection(selected);radius.setProgress(Math.round(b.r*1000)-25);alpha.setProgress(Math.round(current().alpha*100)-15);style.setSelection(b.shape);icon.setSelection(b.icon);int m=0;for(int i=0;i<BITS.length;i++)if(BITS[i]==b.bit)m=i;mapping.setSelection(m);mapping.setEnabled(selected!=0);visible.setChecked(b.on!=0);colour.setBackgroundColor(0xff000000|b.rgb);syncing=false;preview.invalidate();}
    void addLabel(LinearLayout l,String text){TextView v=new TextView(this);v.setText(text);l.addView(v);}
    void openEditor(){
        profile=0;selected=3;readProfiles();
        Dialog d=new Dialog(this);LinearLayout root=new LinearLayout(this);root.setOrientation(LinearLayout.VERTICAL);root.setPadding(dp(8),dp(6),dp(8),dp(6));
        TextView header=new TextView(this);header.setText("BASH MOBILE STUDIO 0.2  •  Drag buttons to move");header.setTextSize(16);root.addView(header);
        LinearLayout row=new LinearLayout(this);row.setOrientation(LinearLayout.HORIZONTAL);Spinner modes=spin(MODES);row.addView(modes,new LinearLayout.LayoutParams(0,dp(44),1));
        Button reset=new Button(this);reset.setText("Reset profile");row.addView(reset);root.addView(row);
        LinearLayout body=new LinearLayout(this);body.setOrientation(LinearLayout.HORIZONTAL);preview=new Preview();body.addView(preview,new LinearLayout.LayoutParams(0,-1,2));
        ScrollView scroll=new ScrollView(this);LinearLayout settings=new LinearLayout(this);settings.setOrientation(LinearLayout.VERTICAL);scroll.addView(settings);body.addView(scroll,new LinearLayout.LayoutParams(0,-1,1));root.addView(body,new LinearLayout.LayoutParams(-1,0,1));
        addLabel(settings,"Selected button");selector=spin(BUTTONS);settings.addView(selector);
        addLabel(settings,"Size");radius=new SeekBar(this);radius.setMax(175);settings.addView(radius);
        addLabel(settings,"Profile opacity");alpha=new SeekBar(this);alpha.setMax(85);settings.addView(alpha);
        addLabel(settings,"Design");style=spin(STYLES);settings.addView(style);
        addLabel(settings,"Game button");mapping=spin(BUTTONS);settings.addView(mapping);
        addLabel(settings,"Action icon");icon=spin(ICONS);settings.addView(icon);
        colour=new TextView(this);colour.setText("  Tap to change color  ");colour.setGravity(Gravity.CENTER);colour.setTextColor(Color.BLACK);settings.addView(colour,new LinearLayout.LayoutParams(-1,dp(38)));
        visible=new CheckBox(this);visible.setText("Visible / active");settings.addView(visible);
        LinearLayout foot=new LinearLayout(this);Button save=new Button(this);save.setText("Save & apply");Button cancel=new Button(this);cancel.setText("Cancel");foot.addView(save);foot.addView(cancel);root.addView(foot);
        modes.setSelection(0);listen(modes,new Choice(){public void accept(int i){profile=i;sync();}});listen(selector,new Choice(){public void accept(int i){selected=i;sync();}});listen(style,new Choice(){public void accept(int i){current().b[selected].shape=i;}});listen(mapping,new Choice(){public void accept(int i){if(selected!=0&&i!=0)current().b[selected].bit=BITS[i];}});listen(icon,new Choice(){public void accept(int i){current().b[selected].icon=i;}});
        radius.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){public void onStartTrackingTouch(SeekBar s){}public void onStopTrackingTouch(SeekBar s){}public void onProgressChanged(SeekBar s,int p,boolean user){if(user&&!syncing){current().b[selected].r=(p+25)/1000f;preview.invalidate();}}});
        alpha.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){public void onStartTrackingTouch(SeekBar s){}public void onStopTrackingTouch(SeekBar s){}public void onProgressChanged(SeekBar s,int p,boolean user){if(user&&!syncing){current().alpha=(p+15)/100f;preview.invalidate();}}});
        colour.setOnClickListener(new View.OnClickListener(){public void onClick(View v){B b=current().b[selected];int n=0;for(int i=0;i<COLORS.length;i++)if(COLORS[i]==b.rgb)n=i;b.rgb=COLORS[(n+1)%COLORS.length];sync();}});
        visible.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener(){public void onCheckedChanged(CompoundButton v,boolean on){if(!syncing){current().b[selected].on=on?1:0;preview.invalidate();}}});
        reset.setOnClickListener(new View.OnClickListener(){public void onClick(View v){profiles[profile]=defaults();sync();}});cancel.setOnClickListener(new View.OnClickListener(){public void onClick(View v){d.dismiss();}});save.setOnClickListener(new View.OnClickListener(){public void onClick(View v){try{writeProfiles();d.dismiss();Toast.makeText(CrashBashActivity.this,"HUD profile saved",Toast.LENGTH_SHORT).show();}catch(IOException e){Toast.makeText(CrashBashActivity.this,e.toString(),Toast.LENGTH_LONG).show();}}});
        d.setContentView(root);d.show();if(d.getWindow()!=null){d.getWindow().setLayout(-1,-1);d.getWindow().getDecorView().setSystemUiVisibility(5894);}sync();
    }
    class Preview extends View {
        Paint paint=new Paint(3);int drag=-1;
        Preview(){super(CrashBashActivity.this);}
        protected void onDraw(Canvas c){super.onDraw(c);float w=getWidth(),h=getHeight(),u=Math.min(w,h);c.drawColor(0xff172332);P p=current();
            paint.setStyle(Paint.Style.FILL);paint.setColor(0xff304b40);c.drawRect(w*.18f,h*.12f,w*.82f,h*.88f,paint);
            for(int i=0;i<11;i++){B b=p.b[i];float x=b.x*w,y=b.y*h,r=b.r*u;int color=0xff000000|b.rgb;paint.setColor(color);paint.setAlpha(b.on==0?35:Math.round(p.alpha*255));paint.setStrokeWidth(dp(i==selected?3:1));paint.setStyle(b.shape==2?Paint.Style.STROKE:Paint.Style.FILL);
                if(b.shape==1)c.drawRect(x-r,y-r,x+r,y+r,paint);else c.drawCircle(x,y,r,paint);
                paint.setStyle(Paint.Style.STROKE);paint.setColor(i==selected?Color.YELLOW:color);if(b.shape==1)c.drawRect(x-r,y-r,x+r,y+r,paint);else c.drawCircle(x,y,r,paint);
                paint.setStyle(Paint.Style.FILL);paint.setColor(Color.WHITE);paint.setTextAlign(Paint.Align.CENTER);paint.setTextSize(Math.max(dp(9),r*.48f));String label=i==0?"✥":b.icon==0?BUTTONS[i]:SHORT[b.icon];c.drawText(label,x,y+paint.getTextSize()*.32f,paint);
            }}
        public boolean onTouchEvent(android.view.MotionEvent e){float w=getWidth(),h=getHeight();if(w<=0||h<=0)return true;float x=e.getX(),y=e.getY();P p=current();switch(e.getActionMasked()){
            case MotionEvent.ACTION_DOWN:float best=Float.MAX_VALUE;drag=-1;for(int i=0;i<11;i++){B b=p.b[i];float dx=x-b.x*w,dy=y-b.y*h,d=dx*dx+dy*dy;if(d<best&&d<Math.pow(b.r*Math.min(w,h)+dp(12),2)){best=d;drag=i;}}if(drag>=0){selected=drag;sync();}return true;
            case MotionEvent.ACTION_MOVE:if(drag>=0){B b=p.b[drag];b.x=Math.max(.04f,Math.min(.96f,x/w));b.y=Math.max(.04f,Math.min(.96f,y/h));invalidate();}return true;
            case MotionEvent.ACTION_UP:case MotionEvent.ACTION_CANCEL:drag=-1;return true;
        }return true;}
    }
}
