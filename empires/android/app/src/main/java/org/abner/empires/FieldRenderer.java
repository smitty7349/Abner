package org.abner.empires;

import android.content.res.AssetManager;
import android.opengl.GLSurfaceView;
import android.util.Log;
import java.io.*;
import java.nio.*;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

import static android.opengl.GLES20.*;
import static org.abner.empires.FieldView.*;

/** Heightfield and the desktop ABN1 meshes. Only the GL thread touches buffers and programs. */
final class FieldRenderer implements GLSurfaceView.Renderer {
    volatile Camera camera;
    volatile float[] snapshot;
    private final AssetManager assets;
    private final Land land;
    private final float density;
    private int width,height,program,view,model,spin,team,pass,time;
    private final int[] meshes=new int[42], counts=new int[40];
    private final FieldMarks marks=new FieldMarks();

    FieldRenderer(AssetManager assets,Land land,float density) {
        this.assets=assets;this.land=land;this.density=density;
    }

    private static final String VERT="""
        attribute vec3 p,n;
        attribute vec4 c;
        uniform vec4 view,model;
        uniform vec2 spin;
        uniform vec3 team;
        uniform mediump float pass;
        varying mediump vec4 tint;
        varying mediump vec3 world;
        void main(){
            tint=c;
            world=p;
            if(pass>2.5){
                gl_Position=vec4(p.xy,0.,1.);
                return;
            }
            vec3 v=p;
            vec3 normal=n;
            if(pass>0.5){
                mat2 r=mat2(spin.x,spin.y,-spin.y,spin.x);
                v.xz=r*p.xz;
                normal.xz=r*n.xz;
                v=v*model.w+model.xyz;
                if(pass>1.5){
                    v.xz+=(v.y-team.x)*vec2(.58,.37);
                    v.y=team.x;
                    tint=vec4(.01,.04,.07,.47);
                }
            }
            vec3 q=v-vec3(view.x,0.,view.y);
            gl_Position=vec4(q.x*view.z,(.6*q.y-.8*q.z)*view.w,
                pass>1.5?0.:-(.8*q.y+.6*q.z)/180.,1.);
            if(pass>1.5)return;
            vec3 light=normalize(vec3(-.57,.88,-.42));
            vec3 unit=normalize(normal);
            float sun=max(dot(unit,light),0.);
            if(pass<.5){
                tint=vec4(c.rgb*(.54+.61*sun),1.);
            }else{
                float tag=mod(floor(c.w+.5),10.);
                vec3 paint=sqrt(max(c.rgb,vec3(.0)));
                if(tag==1.)paint=team;
                float spec=pow(max(0.,dot(unit,normalize(light+vec3(0.,.8,.6)))),16.);
                paint=paint*(.52+.63*sun)+.28*spec;
                if(tag==2.||tag==4.)paint=vec3(.5,1.,1.);
                if(tag==3.||tag==5.)paint=vec3(1.,.72,.25);
                tint=vec4(paint,1.);
            }
        }
        """;
    private static final String FRAG="""
        precision mediump float;
        varying vec4 tint;
        varying vec3 world;
        uniform mediump float pass;
        uniform float clock;
        void main(){
            if(pass>.5){gl_FragColor=tint;return;}
            vec2 p=world.xz;
            float h=world.y;
            float wave=sin(1.72*p.x+3.91*p.y+clock)+sin(2.93*p.x-6.3*p.y+clock*.7);
            vec3 water=mix(vec3(.035,.21,.32),vec3(.13,.63,.64),smoothstep(.0,.16,h));
            water+=.015*wave+.22*smoothstep(.06,.18,h);
            vec3 sand=vec3(.81,.73,.49);
            vec3 ground=mix(sand,tint.rgb,smoothstep(.22,.54,h));
            gl_FragColor=vec4(mix(water,ground,smoothstep(.145,.224,h+.009*wave)),1.);
        }
        """;

    private int shader(int type,String source) {
        int s=glCreateShader(type);
        glShaderSource(s,source);glCompileShader(s);
        int[] ok=new int[1];glGetShaderiv(s,GL_COMPILE_STATUS,ok,0);
        if(ok[0]==0)Log.e("Field",glGetShaderInfoLog(s));
        return s;
    }

    @Override public void onSurfaceCreated(GL10 gl,EGLConfig config) {
        glClearColor(.022f,.072f,.11f,1);
        program=glCreateProgram();
        int vs=shader(GL_VERTEX_SHADER,VERT), fs=shader(GL_FRAGMENT_SHADER,FRAG);
        glAttachShader(program,vs);glAttachShader(program,fs);
        glBindAttribLocation(program,0,"p");glBindAttribLocation(program,1,"n");glBindAttribLocation(program,2,"c");
        glLinkProgram(program);
        glDeleteShader(vs);glDeleteShader(fs);
        int[] ok=new int[1];glGetProgramiv(program,GL_LINK_STATUS,ok,0);
        if(ok[0]==0){Log.e("Field",glGetProgramInfoLog(program));program=0;return;}
        glUseProgram(program);
        view=glGetUniformLocation(program,"view");
        model=glGetUniformLocation(program,"model");
        spin=glGetUniformLocation(program,"spin");
        team=glGetUniformLocation(program,"team");
        pass=glGetUniformLocation(program,"pass");
        time=glGetUniformLocation(program,"clock");
        glGenBuffers(meshes.length,meshes,0);
        terrain();
        try { loadRoster(); }
        catch(IOException ex){ Log.e("Field","Could not read the tactical roster",ex); }
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    }

    private static ByteBuffer bytes(int size) {
        return ByteBuffer.allocateDirect(size).order(ByteOrder.nativeOrder());
    }

    private void loadRoster() throws IOException {
        // Little-endian count followed by an unindexed triangle stream for each model.
        try(InputStream is=assets.open("roster.bin"); DataInputStream in=new DataInputStream(new BufferedInputStream(is))) {
            if(in.readInt()!=0x41424e31)throw new IOException("Bad roster signature");
            byte[] chunk=new byte[16384];
            for(int k=0;k<counts.length;k++){
                int cnt=Integer.reverseBytes(in.readInt());
                if(cnt<0 || cnt>1000000)throw new IOException("Bad vertex count");
                boolean keep=k<=3||k==10||k==14||k==23||k==25||k==27||k==34;
                ByteBuffer b=keep?bytes(cnt*40):null;
                for(int left=cnt*40;left>0;){
                    int size=Math.min(left,chunk.length);
                    in.readFully(chunk,0,size);
                    if(keep)b.put(chunk,0,size);
                    left-=size;
                }
                if(keep) {
                    counts[k]=cnt;
                    b.rewind();
                    glBindBuffer(GL_ARRAY_BUFFER,meshes[k]);
                    glBufferData(GL_ARRAY_BUFFER,cnt*40,b,GL_STATIC_DRAW);
                }
            }
        }
    }

    private void terrain(){
        FloatBuffer v=bytes(land.cols*land.rows*40).asFloatBuffer();
        ShortBuffer indices=bytes((land.cols-1)*(land.rows-1)*12).asShortBuffer();
        java.util.Random noise=new java.util.Random(1981);
        for(int z=0;z<land.rows;z++)for(int x=0;x<land.cols;x++){
            float h=land.vertex(x,z);
            v.put(land.x0+x).put(h).put(land.z0+z);
            v.put(land.vertex(x-1,z)-land.vertex(x+1,z)).put(2).put(land.vertex(x,z-1)-land.vertex(x,z+1));
            float rock=Math.max(0,Math.min(1,(h-1.3f)*.65f));
            float grain=.11f*noise.nextFloat()+.044f*(float)Math.sin(x*.34+Math.cos(z*.61));
            v.put(.23f+grain+.2f*rock).put(.42f+grain).put(.21f+grain+.21f*rock).put(0);
            if(x+1<land.cols && z+1<land.rows) {
                short a=(short)(z*land.cols+x),b=(short)(a+1),c=(short)(a+land.cols),d=(short)(c+1);
                indices.put(a).put(c).put(b).put(b).put(c).put(d);
            }
        }
        v.rewind();indices.rewind();
        glBindBuffer(GL_ARRAY_BUFFER,meshes[40]);
        glBufferData(GL_ARRAY_BUFFER,v.capacity()*4,v,GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,meshes[41]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.capacity()*2,indices,GL_STATIC_DRAW);
    }

    private void mesh(int index) {
        glBindBuffer(GL_ARRAY_BUFFER,meshes[index]);
        glVertexAttribPointer(0,3,GL_FLOAT,false,40,0);
        glVertexAttribPointer(1,3,GL_FLOAT,false,40,12);
        glVertexAttribPointer(2,4,GL_FLOAT,false,40,24);
    }

    @Override public void onSurfaceChanged(GL10 gl,int w,int h){
        width=w;height=h;
        glViewport(0,0,w,h);
    }

    @Override public void onDrawFrame(GL10 gl) {
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        Camera cam=camera;
        float[] s=snapshot;
        if(program==0||cam==null||s==null||s.length<=UNITS||width==0||height==0)return;
        glUseProgram(program);
        glUniform4f(view,cam.x,cam.z,2*cam.scale/width,2*cam.scale/height);
        glUniform1f(time,s[0]*.05f);
        glEnable(GL_DEPTH_TEST);glDisable(GL_BLEND);
        for(int i=0;i<3;i++)glEnableVertexAttribArray(i);
        glUniform1f(pass,0);
        mesh(40);
        glDrawElements(GL_TRIANGLES,(land.cols-1)*(land.rows-1)*6,GL_UNSIGNED_SHORT,0);
        int end=UNITS+STRIDE*(int)s[UNITS-1];
        // A constant depth during shadow projection ensures overlapping faces darken a pixel once.
        for(int mode=2;mode>=1;mode--){
            glClear(GL_DEPTH_BUFFER_BIT);
            if(mode==2)glEnable(GL_BLEND);else glDisable(GL_BLEND);
            glUniform1f(pass,mode);
            for(int i=UNITS;i<end;i+=STRIDE){
                float x=s[i+3],y=s[i+4],z=s[i+5],angle=s[i+6];
                if(Math.abs(x-cam.x)>width*.5f/cam.scale+9 ||
                   Math.abs(z-cam.z)>height*.5f/(cam.scale*PITCH)+14)continue;
                int k=(int)s[i+2];
                float scale=k==42?1.15f:1;
                if(k<0||k>=counts.length||counts[k]==0)k=1;
                glUniform4f(model,x,y,z,scale);
                glUniform2f(spin,(float)Math.cos(angle),(float)Math.sin(angle));
                if(mode==2)glUniform3f(team,land.at(x,z),0,0);
                else if(s[i+1]==0)glUniform3f(team,.03f,.91f,1);
                else glUniform3f(team,1,.23f,.12f);
                mesh(k);
                glDrawArrays(GL_TRIANGLES,0,counts[k]);
            }
        }
        glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);
        glUniform1f(pass,3);
        marks.draw(cam,s,end,land,width,height,density);
    }
}
