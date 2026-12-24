// cc -O3 windows/test-render.c -lm -o check-render && ./check-render < example.job
#include "render.h"
#include <assert.h>
int main(void){
    static Scene s;
    if(!parse(stdin,&s))return 1;
    size_t bytes=(size_t)s.w*s.h*3/2;
    uint8_t *a=malloc(bytes),*b=malloc(bytes);
    assert(a && b);
    int total=s.seconds*s.fps;
    render(&s,0,a);
    render(&s,total,b);
    assert(!memcmp(a,b,bytes));
    Frame f;
    prepare(&f,&s,0,b);
    memset(b,0,bytes);
    // Compare independent strips in reverse order to the unpartitioned frame.
    for(int end=s.w;end>0;end-=64)tile(&f,end-64,end);
    assert(!memcmp(a,b,bytes));
    render(&s,1,a);
    s.reverse=!s.reverse;
    render(&s,total-1,b);
    assert(!memcmp(a,b,bytes));
    free(a);
    free(b);
    return 0;
}
