/* SPDX-License-Identifier: MPL-2.0
 * Sample-timed replay and WAV/stem/event capture of the exact device engine.
 * render FILE.wav SECONDS [tap=sec:velocity] [set=sec:index:value]
 * [cmd=sec:command:value] ... . Human units only at this non-realtime boundary. */
#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static Fetch f;
static float delays[2][F_DELAY];
typedef struct {unsigned at;int kind,index;float value;} Event;
static Event events[512];
static void u16(FILE *fp,unsigned v){fputc(v&255,fp);fputc(v>>8&255,fp);}
static void u32(FILE *fp,unsigned v){u16(fp,v&65535);u16(fp,v>>16);}
static void header(FILE *fp,unsigned n){fwrite("RIFF",1,4,fp);u32(fp,36+n*4);fwrite("WAVEfmt ",1,8,fp);u32(fp,16);u16(fp,1);u16(fp,2);u32(fp,F_RATE);u32(fp,F_RATE*4);u16(fp,4);u16(fp,16);fwrite("data",1,4,fp);u32(fp,n*4);}
static int cmp(const void *x,const void *y){const Event *a=x,*b=y;return a->at<b->at?-1:a->at>b->at?1:0;}
int main(int argc,char **argv){
    if(argc<3){fprintf(stderr,"render file.wav seconds [tap=sec:velocity] [set=sec:param:value] [cmd=sec:command:value]\n");return 2;}
    unsigned frames=(unsigned)(atof(argv[2])*F_RATE);int count=0;
    for(int i=3;i<argc;i++){
        double t=0;float v=0;int p=0,k;
        if(sscanf(argv[i],"tap=%lf:%f",&t,&v)==2){k=1;p=F_TAP;}
        else if(sscanf(argv[i],"set=%lf:%d:%f",&t,&p,&v)==3)k=0;
        else if(sscanf(argv[i],"cmd=%lf:%d:%f",&t,&p,&v)==3)k=1;
        else {fprintf(stderr,"bad event: %s\n",argv[i]);return 2;}
        if(count>=512||t<0){fprintf(stderr,"event bounds\n");return 2;}
        events[count++]=(Event){(unsigned)(t*F_RATE+.5),k,p,v};
    }
    qsort(events,count,sizeof events[0],cmp);
    FILE *wav=fopen(argv[1],"wb");if(!wav){perror(argv[1]);return 2;}
    char name[1024];snprintf(name,sizeof name,"%s.events.csv",argv[1]);FILE *log=fopen(name,"w");if(!log)return 2;
    fprintf(log,"seconds,bar,voice,event,cut,stage\n");header(wav,frames);fetch_init(&f,delays[0],delays[1]);fetch_command(&f,F_PLAY,0);
    double sq=0,ss[4]={0},bins[2][50]={{0}};float peak=0,maxJump=0,last=0;unsigned clips=0,ev=0,hits[4]={0};int previous=-1;
    for(unsigned n=0;n<frames;n++){
        while(ev<(unsigned)count&&events[ev].at==n){Event e=events[ev++];if(e.kind)fetch_command(&f,e.index,(int)e.value);else fetch_set(&f,e.index,e.value);}
        float x[2];fetch_render(&f,x,1);
        for(int c=0;c<2;c++) {if(!isfinite(x[c])){fprintf(stderr,"nonfinite at %u\n",n);return 1;}float y=fabsf(x[c]);if(y>peak)peak=y;if(y>=1)clips++;sq+=x[c]*x[c];int sample=(int)(fmaxf(-1,fminf(1,x[c]))*32767);u16(wav,(unsigned)sample);}
        float jump=fabsf(x[0]-last);if(jump>maxJump)maxJump=jump;last=x[0];
        if(n<F_BEAT)for(int v=0;v<2;v++)bins[v][n/441]+=f.stem[v]*f.stem[v];
        for(int v=0;v<4;v++){ss[v]+=f.stem[v]*f.stem[v];if(hits[v]!=f.hitCount[v]){hits[v]=f.hitCount[v];fprintf(log,"%.6f,%u,%d,%u,%d,%d\n",n/(double)F_RATE,f.bar,v,f.lastEvent[v],f.bank[f.current].id,f.bank[f.current].age);}}
        if(previous!=f.mode){previous=f.mode;fprintf(log,"%.6f,%u,scene,%d,%d,%d\n",n/(double)F_RATE,f.bar,f.mode,f.bank[f.current].id,f.bank[f.current].age);}
    }
    fclose(wav);fclose(log);
    printf("%s | %s | %.2fs peak %.6f (%+.2f dBFS), RMS %+.2f dBFS, clips %u, max sample step %.5f\n",FETCH_BUILD,argv[1],frames/(double)F_RATE,peak,20*log10(peak),10*log10(sq/(2*frames)),clips,maxJump);
    printf("stems RMS: kick %.6f sub %.6f wood %.6f creature %.6f; hits %u %u %u %u\n",sqrt(ss[0]/frames),sqrt(ss[1]/frames),sqrt(ss[2]/frames),sqrt(ss[3]/frames),hits[0],hits[1],hits[2],hits[3]);
    for(int v=0;v<2;v++){int best=0;for(int i=1;i<49;i++)if(bins[v][i]>bins[v][best])best=i;printf("first beat: %s energy peaks in %d-%d ms window\n",v?"sub":"kick",best*10,(best+1)*10);}
    return clips?1:0;
}
