/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>
#include "version.h"
#define F_RATE 44100u
/* A bar differs from exact 122 BPM by 0.098 sample; < 1 ms in ten minutes. */
#define F_BAR 86754u
#define F_BEAT (F_BAR/4u)
#define F_DELAY 16384u
#define F_MARKS 16
#define F_BANK 4
enum { F_WEIGHT,F_POCKET,F_FRICTION,F_DRIFT,F_KICK=4,F_SUB=16,F_WOOD=24,F_CREATURE=32,F_PARAMS=40 };
enum { F_PLAY,F_TAP,F_KEEP,F_RELEASE,F_THROW,F_BONES,F_MUTE,F_SOLO,F_EDIT,F_RECALL };
typedef struct {
    uint32_t t[F_MARKS],answer[F_MARKS],anchor,phase,cycles;
    float accent[F_MARKS],shade,progress;
    float locked[2][F_PARAMS];
    float lockedMaterial[F_MARKS];
    int n,valid,capture,age,rest,keep[2],patch[2],id;
} FetchPhrase;
typedef struct { float phase,other,env,attack,pinch,accent,material,lp,carry,last; int voice,bank,manual; } FetchHit;
typedef struct {
    float p[F_PARAMS],smooth[F_PARAMS],gain[4],target[4],stem[4],wet[2],dc[2];
    float *delay[2];
    float kp,ke,ks,ka,kclick,kfreq,sp,se,sa,subAccent,subLevel,subNote,subTarget,duck,duckEnv,output;
    float kdec,ksdec,kadec,kcdec,sdec,sadec,tempoGain,echoGain,wall,purr;
    float echoLP[2],echoHP[2],material,woodGain,creatureGain,subBorrow,bonesGain;
    FetchHit hit[6];
    FetchPhrase bank[F_BANK];
    float heardPatch[F_PARAMS],heardMaterial[F_MARKS];
    uint32_t frame,pos,bar,noise,delayPos,subAt,hitCount[4],lastEvent[4],lastTime[4];
    int playing,bones,mute,solo,editing,current,lastBank,lastKind,serial,mode,nextIn;
    int dropped,automatic,wake;
} Fetch;
typedef struct {
    uint32_t bar,pos,phase,t[F_MARKS],answer[F_MARKS],hits[4];
    float accent[F_MARKS],level[4],kickHz,kickEnv;
    int n,capture,age,kept,bank,bones,mute,solo,playing,mode,nextMode,nextIn,editing,dropped;
} FetchView;
extern const char *const fetch_names[F_PARAMS];
extern const float fetch_defaults[F_PARAMS];
extern const char *const fetch_modes[8];
void fetch_init(Fetch *f,float *left,float *right);
void fetch_set(Fetch *f,int parameter,float value);
void fetch_command(Fetch *f,int command,int value);
void fetch_render(Fetch *f,float *stereo,uint32_t frames);
void fetch_view(const Fetch *f,FetchView *v);
float fetch_kick_pitch(const float *p,float seconds);
