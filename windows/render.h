#pragma once
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// The editor supplies the actual sampled paths and gradient passes.
typedef struct { float r,g,b,a; } Pixel;
typedef struct { float width; Pixel stop[9]; } Pass;
typedef struct { float y[161]; int n; Pass passes[33]; } Curve;
typedef struct {
    int w,h,seconds,fps,strength,palette,n;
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
    if(fscanf(f,"ABYSSES1 %d %d %d %d %d",&s->w,&s->seconds,&s->fps,&s->strength,&s->palette)!=5 ||
       !(s->w==1280||s->w==1920||s->w==2560||s->w==3840) ||
       !(s->fps==24||s->fps==30||s->fps==60) || s->seconds<2||s->seconds>30 ||
       s->strength<1||s->strength>100||s->palette<0||s->palette>3||!token(f,'['))return 0;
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
                q->r*=q->r; q->g*=q->g; q->b*=q->b;
            }
            if(!token(f,']')||!token(f,']'))return 0;
        }while(token(f,','));
        if(!token(f,']')||!token(f,']'))return 0;
    }while(token(f,','));
    return s->n>=15 && token(f,']') && token(f,EOF);
}

static Pixel mix(Pixel a, Pixel b, float t){
    return (Pixel){a.r+t*(b.r-a.r),a.g+t*(b.g-a.g),a.b+t*(b.b-a.b),a.a+t*(b.a-a.a)};
}
static void render(const Scene *s,int frame,uint8_t *nv12){
    static const int bg[][3]={{2,17,43},{24,11,42},{3,27,28},{32,12,23}};
    const int *rgb=bg[s->palette];
    Pixel base={rgb[0]*rgb[0]/65025.f,rgb[1]*rgb[1]/65025.f,rgb[2]*rgb[2]/65025.f,1};
    const int w=s->w,h=s->h,N=s->seconds*s->fps;
    const double phase=6.283185307179586*(frame%N)/N;
    const float scale=w/1280.f;
    float height[79][161];
    for(int k=0;k<s->n;k++)for(int j=0;j<=160;j++){
        double y=s->curves[k].y[j],x=j*8,a=x*.005+y*.004,b=x*.009-y*.003;
        double motion=.72*(sin(a+phase)-sin(a))+.28*(cos(b-2*phase)-cos(b));
        height[k][j]=(float)((y+s->strength*motion)*scale);
    }
    // A pair of columns at a time for 4:2:0 chroma subsampling.
    Pixel columns[2][2160];
    for(int x=0;x<w;x++){
        Pixel *col=columns[x%2];
        for(int y=0;y<h;y++)col[y]=base;
        float u=(x+.5f)*160/w, g=u/20;
        int j=(int)u,m=(int)g;
        for(int k=0;k<s->n;k++){
            const Curve *c=&s->curves[k];
            float delta=height[k][j+1]-height[k][j];
            float center=height[k][j]+(u-j)*delta;
            float radius=.5f*sqrtf(scale*scale+delta*delta/64);
            for(int l=0;l<c->n;l++){
                const Pass *p=&c->passes[l];
                float r=radius*p->width;
                int lo=(int)floorf(center-r),hi=(int)ceilf(center+r);
                if(hi<=0||lo>=h)continue;
                Pixel q=mix(p->stop[m],p->stop[m+1],g-m);
                if(q.a==0)continue;
                if(lo<0)lo=0;
                if(hi>h)hi=h;
                for(int y=lo;y<hi;y++){
                    float a=q.a;
                    if(y==lo||y==hi-1)a*=fminf(y+1,center+r)-fmaxf(y,center-r);
                    col[y]=mix(col[y],q,a);
                }
            }
        }
        if(!(x%2))continue;
        for(int y=0;y<h;y+=2){
            float U=0,V=0;
            for(int d=0;d<4;d++){
                Pixel c0=columns[d%2][y+d/2];
                float r=sqrtf(c0.r),b=sqrtf(c0.b),green=sqrtf(c0.g);
                float Y=.299f*r+.587f*green+.114f*b;
                nv12[(y+d/2)*w+x-1+d%2]=(uint8_t)(16.5f+219*Y);
                U+=(b-Y)*31.6027f;
                V+=(r-Y)*39.943f;
            }
            int uv=w*h+y/2*w+x-1;
            nv12[uv]=(uint8_t)(128.5f+U);
            nv12[uv+1]=(uint8_t)(128.5f+V);
        }
    }
}
