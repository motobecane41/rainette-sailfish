#include "arcade_pad.hpp"
#include "arcade_ui.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
using namespace std;

enum Ground { Meadow, Road, River, Rail };
Ground lane(int n) {
    if(n<=0) return Meadow;
    static const Ground rows[]={Meadow,Road,Road,Meadow,River,River,Meadow,Rail,Meadow,Road,Road,Road,Meadow,River,River,River};
    int i=n%16;
    return rows[n/16%2 && i ? 16-i:i];
}
float period(int n){
    return lane(n)==Rail?32:lane(n)==River?4.4f:n%3?5:7;
}
float lengthOf(int n){
    return lane(n)==Rail?9:lane(n)==River?2.85f:n%3?1.48f:2.55f;
}
float speed(int n){
    float v=lane(n)==Rail?8:lane(n)==River?1.12f:2.05f+.26f*(n%4);
    return (n%2?1:-1)*v*(1+min(n,80)*.005f);
}
float offset(int n,double t,float x){
    return remainder(t*speed(n)+n*3.721-x,period(n));
}
struct Game {
    double time=0;
    float x=0,cam=0,jump=0,oldX=0,oldRow=0;
    int row=0,high=0,bonus=0,checkpoint=0,lives=3;
    float flash=0;
    bool started=false,paused=false;
    int score()const{return high+bonus;}
    void move(int dx,int dy){
        if(paused || flash>0 || jump>0) return;
        if(!lives){*this=Game();return;}
        if(row+dy<checkpoint || fabs(x+dx)>4.51f) return;
        started=true;
        oldX=x;oldRow=row;
        row+=dy;x=clampX(x+dx);
        if(lane(row)!=River)x=round(x);
        jump=.155f;
    }
    static float clampX(float a){return max(-4.f,min(4.f,a));}
    void tick(float dt){
        if(paused || !lives)return;
        time+=dt;
        cam+=(row-cam)*min(1.f,dt*7);
        if(flash>0){flash-=dt;return;}
        jump=max(0.f,jump-dt);
        if(jump>0)return;
        Ground g=lane(row);
        if(g==River)x+=speed(row)*dt;
        float d=fabs(offset(row,time,x));
        bool hit=g==River?(d>lengthOf(row)/2 || fabs(x)>4.55f):
                 g!=Meadow && d<lengthOf(row)/2+.21f;
        if(hit){
            lives--;flash=lives?.55f:0.f;x=0;row=checkpoint;
            return;
        }
        if(g==Meadow){
            checkpoint=row;
            if(row>high && abs(x)<=.1f)bonus+=5;
        }
        high=max(high,row);
    }
};
#ifdef TEST
#include <cassert>
int main(){
    Game a;
    a.move(0,-1);assert(!a.jump);
    a.move(0,1);a.move(0,1);assert(a.row==1);
    a.jump=0;a.x=offset(1,0,0);a.tick(.001);
    assert(a.lives==2 && !a.row);
    Game b;b.row=4;b.x=offset(4,0,0);float start=b.x;
    b.tick(.01);assert(b.x<start && b.lives==3);
    b.x+=2;b.tick(.01);assert(b.lives==2);
    Game c;c.row=3;c.tick(.01);c.tick(.01);assert(c.score()==8);
    c.row=7;c.x=offset(7,c.time,0);c.tick(.001);assert(c.row==3 && c.lives==2);
    c.paused=true;double t=c.time;c.tick(.1);assert(c.time==t);
    c.paused=false;c.lives=1;c.flash=0;
    c.row=7;c.x=offset(7,c.time,0);c.tick(.001);
    assert(!c.lives);c.move(0,1);assert(c.lives==3 && !c.score());
}
#else
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengles2.h>
#include <vector>
#include <string>
Game game;
struct Vertex {float x,y,z,r,g,b;};
vector<Vertex> vertices;
struct Point {float x,y,z;};
void face(Point a,Point b,Point c,Point d,int color,float k=1){
    for(auto p:{a,b,c,a,c,d})
        vertices.push_back({p.x,p.y,p.z,k*((color>>16)&255)/255,k*((color>>8)&255)/255,k*(color&255)/255});
}
void rect(float x,float y,float w,float h,int c){
    face({x,y,0},{x+w,y,0},{x+w,y+h,0},{x,y+h,0},c);
}
void box(float x,float y,float z,float w,float h,float l,int c){
    auto p=[](float a,float b,float f){
        b-=game.cam;
        return Point{225+42*(a+.19f*b),618-32*b+6*a-29*f,(b-.19f*a-f)/48};
    };
    float a=x-w/2,b=x+w/2,u=y-h/2,v=y+h/2,t=z+l;
    Point A=p(a,u,t),B=p(b,u,t),C=p(b,v,t),D=p(a,v,t);
    face(A,B,C,D,c);
    if(l>0){
        face(A,B,p(b,u,z),p(a,u,z),c,.67f);
        face(B,C,p(b,v,z),p(b,u,z),c,.81f);
    }
}
void frog(float x,float y,float z){
    for(int s:{-1,1}){
        box(x+s*.32,y,z,.22,.59,.19,0x52bb53);
        box(x+s*.19,y+.14,z+.38,.23,.26,.23,0xbdff52);
        box(x+s*.19,y+.04,z+.43,.17,.1,.17,0xffffff);
        box(x+s*.19,y-.02,z+.45,.09,.04,.11,0x14283a);
    }
    box(x,y,z,.62,.56,.42,0x9aef36);
    box(x,y-.27,z+.04,.44,.06,.17,0xfff79b);
}
void vehicle(float x,int n){
    float w=lengthOf(n);
    if(lane(n)==River){
        box(x,n,-.08,w,.76,.22,0xc57840);
        for(float i:{-1.f,1.f})box(x+i*1.14,n,.14,.12,.76,.015,0xffb762);
        return;
    }
    int count=lane(n)==Rail?4:1;
    for(int j=0;j<count;j++){
        float a=w/count,b=x-w/2+a*(j+.5f);
        int color=count>1?0xff6549:n%3==0?0xffb638:n%3==1?0xf45576:0x58ddff;
        box(b,n,.12,a-.06,.72,.36,color);
        box(b,n,.48,a*.65,.64,.27,0x243b53);
        box(b,n,.75,a*.68,.66,.06,count==1?color:0xffe6c6);
        for(int s:{1,-1}){
            box(b+s*a*.29,n,.02,.28,.78,.26,0x172433);
            box(b+copysignf(a*.5f-.045f,speed(n)),n+s*.22,.25,.07,.14,.13,0xfffdac);
        }
    }
}
void world(){
    for(int n=int(game.cam)-12;n<int(game.cam)+26;n++){
        Ground g=lane(n);
        int c=g==River?0x239ed0:g==Road?0x414d66:g==Rail?0x90766c:n%2?0x6acb82:0x80db86;
        box(0,n,g==River?-.12:0,32,1,0,c);
        for(int i=-11;i<=10;i++){
            if(g==Road)box(i,n+.46,.01,.49,.05,0,0xa9bacb);
            if(g==River)box(i+.2*sin(game.time+i+n),n+.32,.001,.34,.045,0,0x67dcf5);
            if(g==Rail)box(i,n,.01,.23,.94,.04,0x513941);
            if(g==Meadow && abs(i)>=5){
                float h=.64+.18*abs((n*7+i)%6);
                box(i,n,0,.29,.29,.53,0x804836);
                box(i,n,.42,.86,.84,h,i%2?0x228566:0x26a568);
                box(i,n,.42+h,.59,.59,.32,0x48bf70);
            }else if(g==Meadow && (i+n)%3==0)
                box(i+.25,n+.24,0,.12,.12,.11,0xffef99);
        }
        if(g==Rail){
            float pos=offset(n,game.time,0);
            bool warning=pos*speed(n)<0 || fabs(pos)<9;
            for(int s:{1,-1}){
                box(0,n+s*.28,.05,32,.08,.05,0xd7dbe3);
                box(s*4.65,n-.45,0,.12,.12,1,0x243b53);
                box(s*4.65,n-.45,1,.32,.32,.32,
                    warning ? (int(game.time*6)%2?0xff2538:0xffae38):0x28eb90);
            }
        }
        if(g!=Meadow){
            float p=period(n);
            for(float b=offset(n,game.time,0)-p*ceil(13/p);b<16;b+=p)
                if(b>-16)vehicle(b,n);
        }else if(n>game.high){
            float z=.45+.13*sin(game.time*4);
            box(0,n,z,.26,.26,.26,0xffdf36);
            for(int s:{1,-1})box(s*.2,n,z+.15,.14,.16,.07,0xffffed);
        }
    }
    float f=game.jump/.155f;
    frog(game.x*(1-f)+game.oldX*f,game.row*(1-f)+game.oldRow*f,
         .15f+3*f*(1-f));
}
void label(string s,int y,int size,int color,int center=225){
    static const string keys="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+";
    static const int glyph[]={075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        025755,065656,034443,065556,074647,074644,034553,055755,072227,011152,055655,044447,057755,
        057775,025552,075744,025573,075765,034217,072222,055557,055552,055775,055255,055222,071247,002720};
    int x=center-(4*s.size()-1)*size/2;
    for(char ch:s){
        auto i=keys.find(ch);
        if(i!=string::npos)for(int j=0;j<15;j++)
            if(glyph[i]&(1<<(14-j)))rect(x+j%3*size,y+j/3*size,size,size,color);
        x+=4*size;
    }
}
ArcadePad pad;
ArcadeTouches gestures{};
ArcadeButton buttons[3];

void paint(int x,int y,int w,int h,int radius,int color){
    if(!radius){rect(x,y,w,h,color);return;}
    Point center={float(x+radius),float(y+radius),0};
    Point last={float(x+w),center.y,0};
    for(int i=1;i<=40;i++){
        float a=i*6.2831853f/40;
        Point next={center.x+radius*cos(a),center.y+radius*sin(a),0};
        face(center,last,next,center,color);
        last=next;
    }
}

void steer(int bits){
    if(bits & (AR_LEFT|AR_RIGHT))game.move(bits&AR_LEFT?-1:1,0);
    else if(bits & (AR_UP|AR_DOWN|AR_FIRE))game.move(0,bits&AR_DOWN?-1:1);
}

int best=0;
void hud(){
    const int navy=0x102e43, lime=0xcaff68;
    rect(0,0,450,86,navy);
    label(to_string(game.score()),28,6,0xffffff,126);
    label("RECORD",17,3,0x86cddd);
    label(to_string(best),40,5,lime);
    for(int i=0;i<3;i++){
        int x=294+i*24,c=i<game.lives?0xff6480:0x355266;
        rect(x,38,19,9,c);rect(x+5,47,9,5,c);
        rect(x,34,7,5,c);rect(x+12,34,7,5,c);
    }
    const auto& pause=buttons[1];
    const int u=pause.r/4;
    paint(pause.x-pause.r,pause.y-pause.r,2*pause.r,2*pause.r,pause.r,0x307195);
    for(int x:{pause.x-2*u,pause.x+u})rect(x,pause.y-2*u,u,4*u,0xffffff);
    pad.draw(paint,buttons[0]);
    const auto& b=buttons[2];
    paint(b.x-b.r,b.y-b.r,2*b.r,2*b.r,b.r,pad.held&AR_FIRE?0x37cbaa:navy);
    label("SAUT",b.y-arcade_scaled(4)*2,arcade_scaled(4),0xffffff,b.x);
    if(game.paused || !game.lives || !game.started){
        rect(27,156,396,120,navy);
        label(game.paused?"PAUSE":game.lives?"RAINETTE":"PERDU",174,10,lime);
        label(game.paused?"TOUCHE POUR REPRENDRE":game.lives?"CAPTURE LES LUCIOLES":"TOUCHE POUR REJOUER",242,4,0xffffff);
    }
    if(game.flash>0 && game.lives)label("OUPS",380,9,navy);
}
GLuint shader(GLenum mode,const char* src){
    GLuint id=glCreateShader(mode);
    glShaderSource(id,1,&src,nullptr);glCompileShader(id);
    GLint ok;glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok){char msg[1024];glGetShaderInfoLog(id,sizeof msg,nullptr,msg);SDL_Log("%s",msg);exit(1);}
    return id;
}
void setup(){
    GLuint program=glCreateProgram();
    glAttachShader(program,shader(GL_VERTEX_SHADER,
        "attribute vec3 p,c; varying lowp vec3 color; void main(){color=c; gl_Position=vec4(p.x/225.-1.,1.-p.y/450.,p.z,1.);}"));
    glAttachShader(program,shader(GL_FRAGMENT_SHADER,
        "varying lowp vec3 color; void main(){gl_FragColor=vec4(color,1.);}"));
    glBindAttribLocation(program,0,"p");glBindAttribLocation(program,1,"c");
    glLinkProgram(program);glUseProgram(program);
    GLuint buffer;glGenBuffers(1,&buffer);glBindBuffer(GL_ARRAY_BUFFER,buffer);
    for(int i=0;i<2;i++){
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(i*3*sizeof(float)));
    }
}
void draw(){
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES,0,vertices.size());vertices.clear();
}
int main(int argc,char** argv){
    bool preview=argc>1 && string(argv[1])=="--preview";
    if(SDL_Init(SDL_INIT_VIDEO)<0){SDL_Log("%s",SDL_GetError());return 1;}
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,16);
    SDL_SetHint(SDL_HINT_ORIENTATIONS,"Portrait");
    SDL_Window *win=SDL_CreateWindow("Rainette",0,0,450,900,SDL_WINDOW_OPENGL|
        (preview?SDL_WINDOW_HIDDEN:SDL_WINDOW_FULLSCREEN_DESKTOP|SDL_WINDOW_RESIZABLE));
    if(!win || !SDL_GL_CreateContext(win)){SDL_Log("%s",SDL_GetError());return 1;}
    SDL_GL_SetSwapInterval(1);setup();
    char* path=SDL_GetPrefPath("rainette","rainette");
    string file=string(path?path:"")+"best";SDL_free(path);
    if(FILE* f=fopen(file.c_str(),"r")){if(fscanf(f,"%d",&best)!=1)best=0;fclose(f);}
    const int radius=arcade_scaled(73);
    const int margin=radius+27;
    pad.place(margin,900-margin,radius);
    buttons[0]=arcade_close(450,900);
    buttons[0].action=ArcadePad::Exit;
    buttons[1]={450-buttons[0].x,buttons[0].y,buttons[0].r,AR_PAUSE};
    buttons[2]={450-arcade_scaled(48)-34,900-margin,arcade_scaled(48),AR_FIRE};
    Uint32 nextStep=0;
    bool running=true,hidden=false;
    Uint32 last=SDL_GetTicks();
    while(running){
        int w,h;SDL_GetWindowSize(win,&w,&h);
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT)running=false;
            if(e.type==SDL_WINDOWEVENT){
                int type=e.window.event;
                if(type==SDL_WINDOWEVENT_FOCUS_LOST || type==SDL_WINDOWEVENT_HIDDEN){
                    pad.cancel();arcade_cancel(&gestures);game.paused=game.started && game.lives;
                    hidden=true;
                }
                if(type==SDL_WINDOWEVENT_FOCUS_GAINED || type==SDL_WINDOWEVENT_SHOWN)hidden=false;
            }
            if(e.type==SDL_KEYDOWN)switch(e.key.keysym.sym){
                case SDLK_ESCAPE:running=false;break;
                case SDLK_SPACE:game.paused=!game.paused;break;
                case SDLK_UP:game.move(0,1);break;
                case SDLK_DOWN:game.move(0,-1);break;
                case SDLK_LEFT:game.move(-1,0);break;
                case SDLK_RIGHT:game.move(1,0);break;
            }
            bool touch=e.type==SDL_FINGERDOWN || e.type==SDL_FINGERUP || e.type==SDL_FINGERMOTION;
            bool mouse=(e.type==SDL_MOUSEBUTTONDOWN || e.type==SDL_MOUSEBUTTONUP) && e.button.which!=SDL_TOUCH_MOUSEID;
            bool motion=e.type==SDL_MOUSEMOTION && e.motion.which!=SDL_TOUCH_MOUSEID;
            if(!touch && !mouse && !motion)continue;
            int64_t id=touch?e.tfinger.fingerId:-1;
            int x=450*(touch?e.tfinger.x:float(motion?e.motion.x:e.button.x)/max(1,w));
            int y=900*(touch?e.tfinger.y:float(motion?e.motion.y:e.button.y)/max(1,h));
            if(e.type==SDL_FINGERDOWN || e.type==SDL_MOUSEBUTTONDOWN){
                if(!pad.down(id,x,y,SDL_GetTicks(),buttons,3))
                    arcade_down(&gestures,id,x,y,SDL_GetTicks());
            }else if(motion || e.type==SDL_FINGERMOTION){
                pad.motion(id,x,y);
            }else if(!pad.up(id)){
                auto f=arcade_find(&gestures,id);
                if(!f)continue;
                int dx=x-f->cx,dy=y-f->cy;
                arcade_up(&gestures,id);
                if(game.paused)game.paused=false;
                else if(abs(dx)>22 && abs(dx)>abs(dy))game.move(dx>0?1:-1,0);
                else game.move(0,dy>22?-1:1);
            }
            int pressed=pad.pressed;
            pad.pressed=0;
            if(pressed & ArcadePad::Exit)running=false;
            else if(pressed & AR_PAUSE)game.paused=!game.paused;
            else if(pressed){
                if(game.paused)game.paused=false;
                else steer(pad.held);
                nextStep=SDL_GetTicks()+300;
            }
        }
        if(hidden && !preview){SDL_Delay(80);last=SDL_GetTicks();continue;}
        Uint32 now=SDL_GetTicks();
        float dt=min(.08f,(now-last)*.001f);last=now;
        while(dt>0){game.tick(min(dt,.008f));dt-=.008f;}
        if(pad.held && game.lives && !game.paused && SDL_TICKS_PASSED(now,nextStep)){
            steer(pad.held);
            nextStep=now+195;
        }
        if(game.score()>best){
            best=game.score();
            if(FILE* f=fopen(file.c_str(),"w")){fprintf(f,"%d",best);fclose(f);}
        }
        SDL_GL_GetDrawableSize(win,&w,&h);
        glViewport(0,0,w,h);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);world();draw();
        glDisable(GL_DEPTH_TEST);hud();draw();
        if(preview){
            vector<unsigned char> data(w*h*4);
            glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
            fwrite(data.data(),1,data.size(),stdout);
            return glGetError()!=GL_NO_ERROR;
        }
        SDL_GL_SwapWindow(win);
    }
    SDL_Quit();
}
#endif
