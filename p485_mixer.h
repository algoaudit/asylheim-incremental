#include "p485_bank.h"
// Core 1 exposes 24 voices in the bundled AUDSRV. The PCM bus uses core 0.
static audsrv_adpcm_t a485[18];
static bool loaded485[18];
static int motor485=-1, motorVol485=-1;
static void init485() {
    if (audsrv_adpcm_init()!=0) return;
    for(int k=0;k<18;k++) if(p485data[k]) {
        loaded485[k]=audsrv_load_adpcm(&a485[k],p485data[k],p485size[k])==0;
    }
}
// Only the audio worker touches the RPC buffer. Reserve 0 for speech,
// 1 for the loop, 2..7 for quiet steps, 8..15 for action, 16..23 for overflow.
static int play485(int k,int vol) {
    if(k<0 || k>=18 || !loaded485[k] || vol<=0) return -1;
    int start=k==4?0:k==11?1:(k==5||k==14||k==15)?2:8;
    int end=start<2?start+1:start==2?8:24;
    if(sifLockSema>=0) WaitSema(sifLockSema);
    int ch=-1;
    static unsigned rot[9]={0};
    for(int j=0;j<end-start && j<3;j++){
        int id=start+rot[start]++%(end-start);
        ch=audsrv_ch_play_adpcm(id,&a485[k]);
        if(ch==0){audsrv_adpcm_set_volume(id,vol);ch=id;break;}
        ch=-1;
    }
    if(sifLockSema>=0) SignalSema(sifLockSema);
    return ch;
}
static void engine485(bool on) {
    int vol=on?optVolSfx*76/100:0;
    if(motor485<0 && vol>0) motor485=play485(11,vol);
    if(motor485>=0 && vol!=motorVol485){
        if(sifLockSema>=0) WaitSema(sifLockSema);
        audsrv_adpcm_set_volume(motor485,vol);
        if(sifLockSema>=0) SignalSema(sifLockSema);
        motorVol485=vol;
    }
}
// Spatial sounds use the stereo bus because this IRX offers only mono gain.
// Decode one ADPCM block when the cursor crosses its boundary.
struct Spatial485 {
    int k,off,pos,l,r,a,b,priority;
    short sample[28];
    int next(){
        if(!k) return 0;
        if(pos==28){
            const unsigned char *p=p485data[k]+off;
            if(off+16>p485size[k] || (p[1]&1)){k=0;return 0;}
            static const int f[5][2]={{0,0},{60,0},{115,-52},{98,-55},{122,-60}};
            int ft=p[0]>>4, scale=4096>>(p[0]&15);
            for(int i=0;i<28;i++){
                int n=(p[2+i/2]>>(4*(i&1)))&15;
                int v=((n>=8?n-16:n)*scale)+((a*f[ft][0]+b*f[ft][1]+32)>>6);
                b=a; a=v>32767?32767:v< -32768?-32768:v; sample[i]=(short)a;
            }
            pos=0;off+=16;
        }
        return sample[pos++];
    }
};
static Spatial485 space485[4];
static void place485(int k,int l,int r){
    int pr=k==17?4:k==13?3:2;
    int slot=0;
    for(int i=0;i<4;i++){
        if(!space485[i].k){slot=i;break;}
        if(space485[i].priority<space485[slot].priority)slot=i;
    }
    Spatial485 &s=space485[slot];
    if(s.k && s.priority>pr)return;
    s.k=k;s.l=l;s.r=r;s.off=16;s.pos=28;s.a=s.b=0;s.priority=pr;
}
static short limit485(int x){
    int v=x<0?-x:x;
    if(v>14500)v=14500+(v-14500)*7500/(v-14500+7500);
    return (short)(x<0?-v:v);
}
