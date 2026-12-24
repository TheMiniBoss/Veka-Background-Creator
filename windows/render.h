#pragma once
#include <stdio.h>
#if defined(__SSE__)
#include <xmmintrin.h>
#endif
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// The editor supplies the actual sampled paths and gradient passes.
typedef struct { float r,g,b,a; } Pixel;
typedef struct { float width; Pixel stop[9]; } Pass;
// Premultiplied RGB and transmittance for the nested bands.
typedef float Vec __attribute__((vector_size(16)));
typedef struct { float y[161]; int n; Pass passes[33]; Vec band[33][9]; } Curve;
typedef struct {
    int w,h,seconds,fps,strength,palette,n,reverse,bg[3];
    Curve curves[79];
} Scene;

static int token(FILE *f, int expected){
    int c;
    do c=fgetc(f); while(c==' '||c=='\t'||c=='\r'||c=='\n');
    if(c==expected)return 1;
    if(c!=EOF)ungetc(c,f);
    return 0;
}
static int number(FILE *f,float *v,float lo,float hi){
    return fscanf(f,"%f",v)==1 && isfinite(*v) && *v>=lo && *v<=hi;
}
static int parse(FILE *f, Scene *s){
    static const int bg[][3]={{2,17,43},{24,11,42},{3,27,28},{32,12,23}};
    int version;
    if(fscanf(f,"ABYSSES%d %d %d %d %d",&version,&s->w,&s->seconds,&s->fps,&s->strength)!=5 ||
       !(s->w==1280||s->w==1920||s->w==2560||s->w==3840) ||
       !(s->fps==24||s->fps==30||s->fps==60) || s->seconds<2||s->seconds>30 ||
       s->strength<1||s->strength>100)return 0;
    if(version==1){
        if(fscanf(f,"%d",&s->palette)!=1||s->palette<0||s->palette>3)return 0;
        memcpy(s->bg,bg[s->palette],sizeof(s->bg));
        s->reverse=0;
    }else if(version==2){
        if(fscanf(f,"%d %d %d %d",&s->reverse,&s->bg[0],&s->bg[1],&s->bg[2])!=4 ||
           (s->reverse!=0 && s->reverse!=1))return 0;
        for(int i=0;i<3;i++)if(s->bg[i]<0||s->bg[i]>255)return 0;
    }else return 0;
    if(!token(f,'['))return 0;
    s->h=s->w*9/16;
    s->n=0;
    do{
        if(s->n>=79||!token(f,'[')||!token(f,'['))return 0;
        Curve *c=&s->curves[s->n++];
        for(int j=0;j<=160;j++){
            float x;
            if((j&&!token(f,','))||!token(f,'[')||!number(f,&x,0,1280)||x!=j*8||
               !token(f,',')||!number(f,&c->y[j],-4096,4096)||!token(f,']'))return 0;
        }
        if(!token(f,']')||!token(f,',')||!token(f,'['))return 0;
        c->n=0;
        do{
            if(c->n>=33||!token(f,'['))return 0;
            Pass *p=&c->passes[c->n++];
            if(!number(f,&p->width,0,2048)||!token(f,',')||!token(f,'['))return 0;
            for(int i=0;i<9;i++){
                Pixel *q=&p->stop[i];
                if((i&&!token(f,','))||!token(f,'[')||!number(f,&q->r,0,1)||!token(f,',')||
                   !number(f,&q->g,0,1)||!token(f,',')||!number(f,&q->b,0,1)||!token(f,',')||
                   !number(f,&q->a,0,1)||!token(f,']'))return 0;
                // Linear-light approximation, converted back before NV12 packing.
                int k=c->n-1;
                if(k && p->width>c->passes[k-1].width)return 0;
                Vec outer=k?c->band[k-1][i]:(Vec){0,0,0,1};
                Vec ink={q->r*q->r,q->g*q->g,q->b*q->b,0};
                c->band[k][i]=outer+(ink-outer)*q->a;
            }
            if(!token(f,']')||!token(f,']'))return 0;
        }while(token(f,','));
        if(!token(f,']')||!token(f,']'))return 0;
    }while(token(f,','));
    return s->n>=15 && token(f,']') && token(f,EOF);
}

typedef struct {
    const Scene *s;
    uint8_t *nv12;
    float height[79][161];
} Frame;

static void prepare(Frame *frame,const Scene *s,int index,uint8_t *nv12){
    frame->s=s;
    frame->nv12=nv12;
    int N=s->seconds*s->fps;
    int tick=index%N;
    if(s->reverse)tick=(N-tick)%N;
    double phase=6.283185307179586*tick/N;
    for(int k=0;k<s->n;k++)for(int j=0;j<=160;j++){
        double y=s->curves[k].y[j],x=j*8,a=x*.005+y*.004,b=x*.009-y*.003;
        double motion=.72*(sin(a+phase)-sin(a))+.28*(cos(b-2*phase)-cos(b));
        frame->height[k][j]=(float)((y+s->strength*motion)*s->w/1280.);
    }
}

// One sweep per side. Blend each background pixel only once per curve.
// The final stroke has a one-pixel antialiased edge even at grazing angles.
static inline Vec blend(Vec dst,Vec src){
    return dst*src[3]+src;
}
static inline void paint(Vec *col,int h,const Curve *c,float center,float radius,float scale,int m,float t){
    int last=c->n-1;
    float edge=radius*c->passes[last].width;
    // A tangent is accurate for a thin line. For broad halos it can stretch
    // a steep bend into a vertical flare. Bound the glow independently.
    float broad=.5f*scale;
    float extra=radius-broad;
    float outer=last?broad*c->passes[0].width+extra*12.f:edge+.5f;
    if(center+outer<0||center-outer>=h)return;
    Vec core=c->band[last][m]+(c->band[last][m+1]-c->band[last][m])*t;
    Vec clear={0,0,0,1};
    for(int side=-1;side<=1;side+=2){
        int y=side>0?(int)ceilf(center-.5f):(int)ceilf(center-.5f)-1;
        if(side>0 && y<0)y=0;
        if(side<0 && y>=h)y=h-1;
        if(y<0||y>=h)continue;
        float dist=side*(y+.5f-center);
        Vec prev=last?c->band[last-1][m]+(c->band[last-1][m+1]-c->band[last-1][m])*t:clear;
        while(dist<edge+.5f){
            float coverage=fminf(1.f,fminf(2*edge,edge+.5f-dist));
            col[y]=blend(col[y],prev+(core-prev)*coverage);
            y+=side; dist+=1;
            if(y<0||y>=h)break;
        }
        float start=edge+.5f;
        for(int l=last-1;l>=0 && y>=0 && y<h;l--){
            float width=c->passes[l].width;
            float stop=broad*width+extra*(12.f*width/(12.f+width));
            if(stop<=start)continue;
            Vec next=l?c->band[l-1][m]+(c->band[l-1][m+1]-c->band[l-1][m])*t:clear;
            if(dist<stop){
                Vec delta=(next-prev)*(1.f/(stop-start));
                Vec value=prev+delta*(dist-start);
                int run=(int)ceilf(stop-dist);
                int available=side>0?h-y:y+1;
                if(run>available)run=available;
                for(int i=0;i<run;i++,y+=side){
                    col[y]=blend(col[y],value);
                    value+=delta;
                }
                dist+=run;
            }
            start=stop;
            prev=next;
        }
    }
}

static void tile(const Frame *frame,int begin,int end){
    const Scene *s=frame->s;
    const int *rgb=s->bg;
    Vec base={rgb[0]*rgb[0]/65025.f,rgb[1]*rgb[1]/65025.f,rgb[2]*rgb[2]/65025.f,0};
    const int w=s->w,h=s->h;
    uint8_t *nv12=frame->nv12;
    const float scale=w/1280.f;
    Vec columns[2][2160];
    for(int x=begin;x<end;x++){
        Vec *col=columns[x%2];
        for(int y=0;y<h;y++)col[y]=base;
        float u=(x+.5f)*160/w,g=u/20;
        int j=(int)u,m=(int)g;
        float t=u-j;
        for(int k=0;k<s->n;k++){
            // Shared endpoint tangents keep both height and slope continuous.
            const float *z=frame->height[k];
            float b=z[j],c=z[j+1],a=j?z[j-1]:2*b-c,d=j<159?z[j+2]:2*c-b;
            float p=.5f*(c-a),q=.5f*(2*a-5*b+4*c-d),r=.5f*(3*b-3*c+d-a);
            float center=b+t*(p+t*(q+t*r));
            float slope=(p+t*(2*q+3*r*t))*.125f;
            paint(col,h,&s->curves[k],center,.5f*sqrtf(scale*scale+slope*slope),scale,m,g-m);
        }
        if(!(x%2))continue;
        for(int y=0;y<h;y+=2){
            float U=0,V=0;
            for(int d=0;d<4;d++){
                Vec c0=columns[d%2][y+d/2];
                #if defined(__SSE__)
                Vec color=_mm_sqrt_ps(_mm_max_ps(c0,_mm_setzero_ps()));
                float r=color[0],green=color[1],b=color[2];
#else
                float r=sqrtf(fmaxf(0,c0[0])),b=sqrtf(fmaxf(0,c0[2])),green=sqrtf(fmaxf(0,c0[1]));
#endif
                float Y=.299f*r+.587f*green+.114f*b;
                // Fixed spatial dithering, independent of frame time to avoid flicker.
                int off=(y+d/2)*w+x-1+d%2;
                uint32_t hash=(uint32_t)off*2654435761u;
                hash=(hash^(hash>>16))*2246822519u;
                nv12[off]=(uint8_t)(16.f+219*Y+(hash>>24)/256.f);
                U+=(b-Y)*31.6027f;
                V+=(r-Y)*39.943f;
            }
            int uv=w*h+y/2*w+x-1;
            nv12[uv]=(uint8_t)(128.5f+U);
            nv12[uv+1]=(uint8_t)(128.5f+V);
        }
    }
}
static void render(const Scene *s,int index,uint8_t *nv12){
    Frame f;
    prepare(&f,s,index,nv12);
    tile(&f,0,s->w);
}
