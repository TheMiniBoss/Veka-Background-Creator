// Standalone renderer for exported .job files. Pipe stdout to FFmpeg.
#include "render.h"
int main(int argc, char **argv){
    static Scene s;
    if(argc!=2){fprintf(stderr,"Usage: render film.job\n");return 1;}
    FILE *job=fopen(argv[1],"rb");
    if(!job || !parse(job,&s)){fprintf(stderr,"Invalid job\n");return 1;}
    fclose(job);
    fprintf(stderr,"%dx%d %d fps, %d s\n",s.w,s.h,s.fps,s.seconds);
    size_t size=s.w*s.h*3/2;
    uint8_t *buf=malloc(size);
    if(!buf)return 1;
    for(int i=0;i<s.seconds*s.fps;i++){
        render(&s,i,buf);
        if(fwrite(buf,1,size,stdout)!=size)return 1;
    }
    free(buf);
    return fflush(stdout)!=0;
}
