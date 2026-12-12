/* Original second studies. Bar time runs independently of the bowed
 * ensemble's slow beating. The dry pulse never enters the room. */
static float rise(float t,float a,float b) { return ease((t-a)/(b-a)); }
static float passage(float t,float a,float b,float c,float d)
{
    return rise(t,a,b)*(1-rise(t,c,d));
}
static void study(int still,int n,int frames,float *left,float *right)
{
    /* Exact rational clock: 60*44100/126 = 21000, /102 = 441000/17. */
    int rate=still?17:21;
    int clock=n*rate,step=clock/110250;
    float t=clock/1764000.0f;
    float phase=(clock%441000)*(1.0f/441000);
    int beat=clock/441000,slot=step&15;
    static float p[6][2],swim,wow,slow,air,gate[6],bed[2],body[2];
    static float skin,kickphase,fall,tap,low,sub,under,breath;
    static float dust[2],thin[2],old[2],snap,grain,pressure;
    static float note[3],chime,attack,pitch[3],filter,delay[34000],fog,shade;
    static int cursor;
    float w=osc(&swim,0.0413f),flutter=osc(&wow,0.344f),v=osc(&slow,0.0121f);
    float random=noise(); air+=0.011f*(random-air);
    int start=clock%441000<rate;
    /* Two very different envelopes. The first leaves the back half of
     * the beat open; the second excites an already sounding pedal. */
    float drive=still?passage(t,5,6,85,91):passage(t,0,0.35f,96,98)*(1-passage(t,51.8f,52,55.8f,56));
    if (start) { skin=1; fall=1; tap=1; if (!still) kickphase=0; }
    float fundamental=still?65.406f:69.296f;
    float base=osc(&kickphase,fundamental+(still?55:82)*fall*fall+(still?0:8)*skin);
    float thud=base*(0.9f+0.12f*base*base)+0.13f*(2*base*base-1)*skin;
    float kick=drive*(still?(0.188f+0.35f*skin):0.64f*skin*rise(phase,0,0.004f))*thud;
    kick+=0.035f*drive*tap*air;
    skin*=still?0.99961f:0.999777f-0.000027f*w;
    tap*=0.991f; fall*=0.9976f;
    float reply=passage(t,30,37,85,92)*(1-passage(t,51,52,55.8f,56));
    float bump=passage(phase,0.54f,0.69f,0.83f,0.995f);
    low+=0.003f*((still?0.14f+0.04f*w:0.43f*reply*bump)-low);
    float bass=osc(&sub,still?97.999f:((beat%8)==7?92.499f:103.826f));
    under+=0.048f*(bass+0.24f*(2*bass*bass-1)-under);
    float bottom=kick+low*under*(still?0.44f:0.75f);

    /* D flat with the raised fourth rubbing against the fifth; C minor suspended
     * over a C pedal on the other side. Individual desks lean in and out.
     * The low-mid bow is present even in the breaks. */
    static const float voices[2][6]={{138.59f,207.65f,261.63f,311.13f,392,415.30f},
                                     {130.81f,196,233.08f,293.66f,311.13f,392}};
    float mass=still?0.68f+0.18f*v:0.12f+0.86f*passage(t,13,28,44,55)+0.8f*passage(t,60,78,103,112);
    float arch=still?passage(t,38,64,76,88):passage(t,17,34,40,58)+passage(t,68,82,96,109);
    float shade_target[6]={0.37f,0.49f,0.20f+0.44f*mass,0.47f*mass,0.43f*(1-arch),0.50f*arch};
    float pair[2]={0,0};
    for (int i=0;i<6;i++) {
        float target=shade_target[i]*(0.88f+0.12f*(i%2?w:-w));
        gate[i]+=0.000019f*(target-gate[i]);
        float hz=voices[still][i]*(1+0.0019f*w+0.00069f*flutter+0.0015f*air);
        for (int j=0;j<2;j++) {
            float a=osc(&p[i][j],hz*(j?1.0021f:0.9979f));
            float ramp=2*p[i][j]-1;
            float wave=(0.44f*a-0.65f*ramp+0.17f*(2*a*a-1))*gate[i];
            pair[j]+=0.71f*wave; pair[1-j]+=0.29f*wave;
        }
    }
    float cutoff=0.091f+0.12f*mass+0.082f*arch;
    for (int j=0;j<2;j++) {
        bed[j]+=cutoff*(pair[j]-bed[j]);
        body[j]+=0.024f*(bed[j]-body[j]);
        pair[j]=bed[j]-0.45f*body[j];
    }
    float hall[2]; room(pair[0],pair[1],hall,hall+1);
    float field=(still?0.172f:0.082f+0.15f*mass)*(1-0.13f*drive*skin);

    /* Grains in short late clusters, never a continuous white-noise layer.
     * One strand follows the beat. The other only catches on the seams. */
    int late=(slot&1)?rate*710:0;
    if ((clock%110250)>=late && (clock%110250)<late+rate) {
        if ((0x4444>>slot)&1) { snap=1; grain=slot==10?0.78f:0.56f; }
        if ((0x8208>>slot)&1) grain=0.34f;
        if (!(slot&3)) pressure=0.38f;
    }
    float flecks=still?passage(t,5,8,82,90):passage(t,9,13,42,46)+passage(t,56,62,86,91);
    float sand[2];
    for (int j=0;j<2;j++) {
        float r=noise();
        if (r>0.996f-0.042f*grain) dust[j]=noise();
        dust[j]*=0.87f;
        float x=grain*0.52f*r+dust[j]*(0.12f+grain)+pressure*random;
        thin[j]+=(still?0.69f:0.37f)*(x-thin[j]);
        old[j]+=0.145f*(thin[j]-old[j]);
        sand[j]=flecks*(thin[j]-old[j])*(0.37f+0.21f*snap);
    }
    snap*=0.9988f; grain*=0.99937f; pressure*=0.9983f;

    /* A distant three-note cut. Most of the time the send hears silence. */
    float window=still?passage(t,40,51,69,81):passage(t,27,34,49,56)+passage(t,64,73,87,97);
    if (clock%110250<rate && (step%64==11 || step%64==38 || step%64==41)) {
        float ratio=step%64==38?0.74915f:1;
        pitch[0]=voices[still][1]*ratio; pitch[1]=voices[still][3]*ratio; pitch[2]=voices[still][5]*ratio;
        chime=window*(step%64==41?0.42f:1); attack=0;
    }
    float key=0;
    for (int i=0;i<3;i++) key+=osc(&note[i],pitch[i]);
    attack+=0.006f*(1-attack); chime*=0.99979f;
    filter+=(0.044f+0.21f*chime)*(key*attack*chime*0.067f-filter);
    fog+=0.12f*(delay[cursor]-fog);
    shade+=0.008f*(fog-shade);
    delay[cursor]=filter+0.59f*(fog-shade);
    if (++cursor==(still?19456:15750)) cursor=0;
    breath+=0.00025f*(drive-breath);
    float gain=(still?0.63f:0.54f)*ease(n/14000.0f)*ease((frames-n)/210000.0f);
    float mid=bottom+filter+0.014f*breath*air;
    float centre=0.5f*field*(pair[0]+pair[1]+0.93f*(hall[0]+hall[1]));
    float spread=(still?0.22f:0.37f)*field*(pair[0]-pair[1]+0.93f*(hall[0]-hall[1]));
    *left=gain*(mid+centre+spread+sand[0]+0.37f*fog);
    *right=gain*(mid+centre-spread+sand[1]+0.78f*fog);
}
