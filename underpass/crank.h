/* SPDX-License-Identifier: MPL-2.0 */
/* Third side. The axle is phase in sixteenths; a turn advances both the
 * teeth and the tape. UI writes wants, audio owns the wheel and the pin roll. */
enum { TENSION,GRIND,GRAVITY,WASH,PUNCH,RATIO,GRIT,REED,LENGTH,DRIFT,SCALE,MUTATE,
       AUTODROP,FLOOR_C,CEIL_C,COAST,CR_N };
static const int cr_max[CR_N]={100,100,100,100,100,2,3,100,8,4,3,2,1,100,100,100};
static volatile int cr_param[CR_N]={42,29,59,44,55,0,0,60,7,1,1,1,0,15,74,45};
static volatile int cr_root,cr_drop,cr_spin,cr_lock;
static volatile uint32_t cr_push,cr_touch,cr_mutate,cr_roll,cr_save,cr_load;
static volatile int cr_bpm=130,cr_energy,cr_head,cr_angle,cr_beat,cr_dropped,cr_saved,cr_changed;
static volatile uint32_t cr_pins[8];
typedef struct { int degree,shift,gate,accent; } Pin;
typedef struct { Pin pins[8]; uint32_t wow,flutter,drone,grind,random; } Roll;
static Roll home_roll;
static float spindle[12288] PLAT_POOL,box[2][2101] PLAT_POOL;
static struct {
    Roll roll;
    uint32_t phase,rate,step,push,touch,mutate,reroll,save,load,frame;
    int ready,head,ratchet,boxpos[2],cell;
    float g[4],energy,root,warp,shake,slow,bias,drop,base;
    float kick,kp,sweep,p[2],hum,lp,freq,op,mp,env,attack,accent,feedback,cut;
    float held,echo_lp,wall[2],tone[2];
} cr;
static int cr_bound(int x,int a,int b) { return x<a?a:x>b?b:x; }
static uint32_t cr_rand(void)
{
    cr.roll.random=cr.roll.random*1664525u+1013904223u;
    return cr.roll.random>>16;
}
static float cr_sine(uint32_t p) { return fm_sin_turns((float)(p>>8)*(1.0f/16777216)); }
static void cr_pattern(int fresh)
{
    static const int degrees[]={0,4,0,2,1,4,2,0};
    static const int gates[]={255,64,210,239,40,245,162,94};
    for (int i=0;i<8;i++) {
        Pin *p=&cr.roll.pins[i];
        p->degree=fresh && i?(int)(cr_rand()%6):degrees[i]; p->shift=0;
        p->gate=fresh && i?60+(int)(cr_rand()%196):gates[i];
        p->accent=i==0 || i==5?95:38+(i*19)%37;
    }
}
static void cr_change(void)
{
    int n=cr_param[LENGTH];
    /* The downbeat pin is a landmark. No unbounded octave walk. */
    int i=1+(int)(cr_rand()%(n-1)),what=cr_rand()%10;
    Pin *p=&cr.roll.pins[i];
    if (what<5) p->shift=p->shift?0:(cr_rand()&1?7:12);
    else if (what<8) {
        int dir=cr_rand()&1?32:-32;
        if (p->gate+dir<16 || p->gate+dir>255) dir=-dir;
        p->gate=cr_bound(p->gate+dir,16,255);
    }
    else {
        Pin *q=&cr.roll.pins[i+1<n?i+1:1];
        if (q->accent==p->accent) p->shift=p->shift?0:12;
        else { int a=q->accent; q->accent=p->accent; p->accent=a; }
    }
    cr_changed++;
}
static float cr_pitch(int key)
{
    static const uint8_t offsets[4][7]={{0,2,3,5,7,9,10},{0,1,3,5,7,8,10},{0,2,3,5,7,8,11},{0,1,2,3,4,5,6}};
    int s=cr_param[SCALE];
    return s==3?(float)key:(float)(offsets[s][key%7]+12*(key/7));
}
static void cr_play(int idx,float strength)
{
    const Pin *pin=&cr.roll.pins[idx];
    cr.freq=104.65f*fm_exp2f((cr_pitch(pin->degree)+pin->shift)*(1.0f/12));
    cr.accent=pin->accent*0.01f; cr.attack=0;
    cr.env=strength*(0.43f+0.57f*cr.accent);
}
static void cr_init(void)
{
    cr.ready=1; cr.roll.random=1183; cr_pattern(0);
    cr.root=1; cr.energy=0.25f; cr.head=0; cr.cell=-1;
    cr.rate=844060u;
}
static void cr_control(void)
{
    uint32_t press=cr_push,hit=cr_touch;
    float surge=(float)(press-cr.push)*0.041f; cr.push=press;
    cr.energy=fm_minf(1,cr.energy+surge);
    cr.energy+=(0.25f-cr.energy)*(0.00051f-0.000043f*cr_param[COAST]*0.1f);
    if (cr_spin) cr.energy=1;
    cr_energy=(int)(100*cr.energy+0.5f);
    if (cr.mutate!=cr_mutate) { cr.mutate=cr_mutate; cr_change(); }
    if (cr.reroll!=cr_roll) { cr.reroll=cr_roll; cr_pattern(1); cr_changed++; }
    if (cr.save!=cr_save) { cr.save=cr_save; home_roll=cr.roll; cr_saved=1; }
    if (cr.load!=cr_load) { cr.load=cr_load; if (cr_saved) cr.roll=home_roll; }
    if (cr.touch!=hit) { cr.touch=hit; cr_play(hit&7,1); }
    for (int i=0;i<4;i++) cr.g[i]+=0.043f*(cr_param[i]*0.01f-cr.g[i]);
    float boost=(cr.energy-0.25f)*(4.0f/3);
    cr.roll.wow+=(uint32_t)(535000+1280000*boost);
    cr.roll.flutter+=(uint32_t)(18700000+14100000*boost);
    cr.warp=cr_sine(cr.roll.wow)+0.30f*cr_sine(2u*cr.roll.wow);
    cr.shake=cr_sine(cr.roll.flutter);
    cr.slow=cr_sine(cr.roll.drone);
    float walk=cr_sine(cr.roll.grind);
    float spin=1+0.058f*boost+cr.g[GRIND]*(0.007f*cr.warp+0.0014f*cr.shake);
    cr_bpm=(int)(130*spin+0.5f);
    /* Q32 / 16 clock: 130 sixteenths per 15 seconds at 44100 Hz. */
    cr.rate=(uint32_t)(844060.09f*spin);
    cr.root+=0.038f*(fm_exp2f(cr_pitch(cr_root)/12)-cr.root);
    cr.base=cr.root*(1+cr.g[GRIND]*(0.0056f*cr.warp+0.0009f*cr.shake));
    int floor=cr_param[FLOOR_C],ceil=cr_param[CEIL_C];
    float raw=0.56f*cr.g[TENSION]+0.11f*walk+0.32f*boost+0.10f;
    cr.bias+=0.046f*(fm_minf(ceil*0.01f,fm_maxf(floor*0.01f,raw))-cr.bias);
    if (!(cr.frame&255u)) {
        for (int i=0;i<8;i++) {
            Pin *p=&cr.roll.pins[i];
            cr_pins[i]=(uint32_t)(p->degree+8*(p->shift!=0)+16*p->gate+4096*p->accent);
        }
        cr_angle=(int)(((cr.step&7)<<5)+(cr.phase>>27));
        cr_beat=(int)(100*cr.kick);
    }
}
static void cr_tooth(void)
{
    int n=cr_param[LENGTH];
    uint32_t bar=cr.step>>4;
    if (!(cr.step&15) && bar && !cr_lock && cr_param[MUTATE] &&
        bar%(cr_param[MUTATE]==1?16u:8u)==0) cr_change();
    cr_dropped=cr_drop || (cr_param[AUTODROP] && bar%112>=108);
    if (!(cr.step&3) && !cr_dropped) { cr.kick=cr.sweep=1; cr.kp=0; }
    cr.head%=n; cr_head=cr.head;
    int gate=cr.roll.pins[cr.head].gate+(int)(54*(cr.g[TENSION]-0.42f)+42*(cr.energy-0.25f));
    if (!cr.head || (int)(cr_rand()%255)<gate) cr_play(cr.head,1);
    cr.head=(cr.head+1)%n; cr.ratchet=0;
}
static void cr_sample(int32_t *lr,float master)
{
    if (!cr.ready) { cr_init(); cr_control(); cr_tooth(); }
    else if (!(cr.frame&31u)) cr_control();
    cr.frame++;
    if (cr_spin && !cr.ratchet && cr.phase>=0x80000000u) { cr_play(cr_head,0.51f); cr.ratchet=1; }
    float gravity=cr.g[GRAVITY],grind=cr.g[GRIND],bias=cr.bias;
    float punch=cr_param[PUNCH]*0.01f;
    /* The 52 Hz pedal used to mask a 63 Hz sine. Give the head of the
     * drum a pitched octave and third harmonic, not a broadband click. */
    float k=up_osc(&cr.kp,(68+6*cr.kick+(34+100*punch)*cr.sweep*cr.sweep)/44100);
    float knock=(1-2*k*k)*(0.16f+0.19f*punch)+k*(3-4*k*k)*(0.08f+0.14f*punch);
    float kick=(k+cr.kick*knock)*cr.kick*(1.34f-0.53f*gravity)*(1-cr.sweep*cr.sweep);
    float pocket=cr.kick*(1-cr.sweep);
    cr.kick*=0.99984f-0.000067f*cr.energy; cr.sweep*=0.996f-0.002f*punch;
    cr.drop+=0.00015f*((cr_dropped?1:0)-cr.drop);
    static const float octave[]={0.5f,0.25f,1.4983f};
    float f=cr.base*(104.65f/44100);
    float a=up_osc(cr.p,f),b=up_osc(cr.p+1,f*octave[cr_param[RATIO]]*(1+0.0019f*cr.slow));
    cr.hum+=(0.023f+0.011f*cr.slow+0.029f*bias)*(0.50f*a+0.55f*b-cr.hum);
    float drone=(0.11f+0.39f*gravity+0.13f*cr.drop)*cr.hum*(1-0.91f*pocket);
    static const float ratios[]={1,1.4142f,2.76f,3.5f};
    float hz=cr.freq*cr.base*(1.0f/44100);
    float mod=up_osc(&cr.mp,hz*(ratios[cr_param[GRIT]]+0.055f*grind));
    float carrier=up_osc(&cr.op,hz);
    float reed=fm_sin_turns(cr.op+(0.04f+0.31f*bias*cr.accent)*(mod+cr.feedback*0.19f));
    cr.feedback=reed;
    /* Gentle sine fold confined to the reeds; bass never touches it. */
    float pipe=0.45f*carrier+0.55f*reed;
    pipe+=bias*0.32f*(fm_sinf(pipe*(1.18f+1.85f*bias))-pipe);
    cr.attack+=0.014f*(1-cr.attack);
    cr.env*=0.99981f-0.00023f*cr.energy;
    cr.cut+=(0.064f+0.21f*bias)*(pipe*cr.attack*cr.env*(0.12f+0.0042f*cr_param[REED])-cr.cut);
    /* 4096 cells per sixteenth. Advance at most one cell per sample.
     * Read old material before replacing it, exactly three steps later. */
    int cell=(int)((cr.step%3u)*4096u+(cr.phase>>20));
    float wash=cr.g[WASH];
    if (cell!=cr.cell) {
        cr.cell=cell; cr.held=spindle[cell];
        spindle[cell]=cr.cut*wash+(0.27f+0.50f*wash)*cr.echo_lp;
    }
    cr.echo_lp+=0.18f*(cr.held-cr.echo_lp);
    float wet=cr.echo_lp*(0.47f+0.50f*wash+0.25f*cr.drop);
    for (int j=0;j<2;j++) {
        int idx=cr.boxpos[j];
        cr.wall[j]+=0.30f*(box[j][idx]-cr.wall[j]);
        box[j][idx]=wash*(cr.cut+wet)+0.61f*cr.wall[j];
        cr.boxpos[j]=idx==(j?2086:1600)?0:idx+1;
        float y=drone+(1-0.44f*pocket)*(cr.cut+wet*(j?0.86f:0.54f)+cr.wall[j]*0.28f);
        cr.tone[j]+=(0.14f+0.31f*bias+0.12f*(1-gravity))*(y-cr.tone[j]);
        y=kick+cr.tone[j]; lr[j]=(int32_t)(master*y/(1+0.61f*fm_fabsf(y)));
    }
    if (!cr_lock) {
        uint32_t drift=(uint32_t)cr_param[DRIFT];
        cr.roll.drone+=(cr.rate*drift)/272u; cr.roll.grind+=(cr.rate*drift)/464u;
    }
    cr.phase+=cr.rate;
    if (cr.phase<cr.rate) { cr.step++; cr_tooth(); }
}
