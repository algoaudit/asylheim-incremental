# -*- coding: utf-8 -*-
"""579: Pattern49-Endueberstand-Kappung im Loader (beide Mains der Stage/des WTs).

Gleiche-Ebene-Nachbarbaender begrenzen die Laengserstreckung: ragt eine
First-/Endband-Ecke >0,25 m ueber die Endkante eines gestapelten
Nachbarbandes derselben Dachebene hinaus, wird das Quad entlang dieser
Kante beschnitten (Ring-Cache, Berechnung im 572-Lazy-Pass).
Aufruf: patch579_clip.py <verzeichnis>
"""
import glob, pathlib, sys

STAT_ANCHOR = "static unsigned int s_key572[MAX_CPU_BOXES-PAK_BOX_WIN_START]; static unsigned char s_glow572[MAX_CPU_BOXES-PAK_BOX_WIN_START];"
STAT_ADD = "\r\nstatic unsigned int s_clipKey579[256]; static short s_clipSlot579[256]; static signed char s_clipN579[256]; static unsigned char s_clipSide579[256]; static float s_clip579[256][6]; // 579: Pattern49-Endkappung (Ring-Cache, direktgemappt)"

FACE_ANCHOR = ("        if((viewEye[0]-A[0])*nx+(viewEye[1]-A[1])*ny+(viewEye[2]-A[2])*nz<=0){ // W7.2: Unterseite umgekehrt (GS-Windung)\r\n"
               "            float uvR[4][2]={{uv[0][0],uv[0][1]},{uv[3][0],uv[3][1]},{uv[2][0],uv[2][1]},{uv[1][0],uv[1][1]}};\r\n"
               "            face4(A,D,C,B,uvR,mat,r,g,bl);\r\n"
               "        }else face4(A,B,C,D,uv,mat,r,g,bl);")

CLIP_BEFORE = """        float clipPx579[8][3]; float clipUv579[8][2]; int nClip579=0; unsigned char clipSide579=0;
        bool under579=(viewEye[0]-A[0])*nx+(viewEye[1]-A[1])*ny+(viewEye[2]-A[2])*nz<=0;
        { int slot579=(int)(b-cpuBoxes)-PAK_BOX_WIN_START;
          if(slot579>=0&&slot579<(MAX_CPU_BOXES-PAK_BOX_WIN_START)&&b->hy>0.3f){
            unsigned int h579=2166136261u;
            h579=(h579^(unsigned int)(int)(b->cen[0]*4.0f))*16777619u; h579=(h579^(unsigned int)(int)(b->cen[1]*4.0f))*16777619u; h579=(h579^(unsigned int)(int)(b->cen[2]*4.0f))*16777619u;
            h579=(h579^(unsigned int)(int)(b->hx*16.0f))*16777619u; h579=(h579^(unsigned int)(int)(b->hy*16.0f))*16777619u;
            h579=(h579^(unsigned int)(int)(b->ax0[0]*64.0f))*16777619u; h579=(h579^(unsigned int)(int)(b->ax0[1]*64.0f))*16777619u; h579=(h579^(unsigned int)(int)(b->ax1[0]*64.0f))*16777619u; h579=(h579^(unsigned int)(int)(b->ax1[1]*64.0f))*16777619u;
            h579|=1u;
            int ci579=(int)((h579^(unsigned int)(slot579*40503))&255u);
            if(s_clipSlot579[ci579]==(short)slot579&&s_clipKey579[ci579]==h579&&s_clipN579[ci579]>0){
                clipSide579=s_clipSide579[ci579];
                float P579[8][3]={{A[0],A[1],A[2]},{B[0],B[1],B[2]},{C[0],C[1],C[2]},{D[0],D[1],D[2]}};
                int nP579=4; bool cut579=false;
                for(int li579=0;li579<s_clipN579[ci579]&&nP579>=3;li579++){
                    float lnx579=s_clip579[ci579][li579*3+0], lny579=s_clip579[ci579][li579*3+1], lc579=s_clip579[ci579][li579*3+2];
                    float Q579[8][3]; int nQ579=0;
                    for(int pi579=0;pi579<nP579;pi579++){
                        int qi579=(pi579+1)%nP579;
                        float dc579=(P579[pi579][0]-b->cen[0])*lnx579+(P579[pi579][1]-b->cen[1])*lny579-lc579;
                        float dn579=(P579[qi579][0]-b->cen[0])*lnx579+(P579[qi579][1]-b->cen[1])*lny579-lc579;
                        if(dc579<=0.02f){ Q579[nQ579][0]=P579[pi579][0]; Q579[nQ579][1]=P579[pi579][1]; Q579[nQ579][2]=P579[pi579][2]; nQ579++; if(dn579>0.02f)cut579=true; }
                        if((dc579<=0.02f)!=(dn579<=0.02f)){ float tt579=dc579/(dc579-dn579); Q579[nQ579][0]=P579[pi579][0]+(P579[qi579][0]-P579[pi579][0])*tt579; Q579[nQ579][1]=P579[pi579][1]+(P579[qi579][1]-P579[pi579][1])*tt579; Q579[nQ579][2]=P579[pi579][2]+(P579[qi579][2]-P579[pi579][2])*tt579; nQ579++; cut579=true; }
                    }
                    nP579=nQ579; for(int pi579=0;pi579<nP579;pi579++){ P579[pi579][0]=Q579[pi579][0]; P579[pi579][1]=Q579[pi579][1]; P579[pi579][2]=Q579[pi579][2]; }
                }
                if(cut579&&nP579>=3){ nClip579=nP579;
                    for(int pi579=0;pi579<nP579;pi579++){ clipPx579[pi579][0]=P579[pi579][0]; clipPx579[pi579][1]=P579[pi579][1]; clipPx579[pi579][2]=P579[pi579][2];
                        float du579=(P579[pi579][0]-b->cen[0])*b->ax0[0]+(P579[pi579][1]-b->cen[1])*b->ax0[1];
                        float dv579=(P579[pi579][0]-b->cen[0])*b->ax1[0]+(P579[pi579][1]-b->cen[1])*b->ax1[1];
                        clipUv579[pi579][0]=du579/tile; clipUv579[pi579][1]=-dv579/tile; } }
            }
          }
        }
        if(nClip579>=3){
            float pv579[8][3]; float nn579[3];
            for(int pi579=0;pi579<nClip579;pi579++)toView(clipPx579[pi579],pv579[pi579]);
            nn579[0]=-pv579[0][0]; nn579[1]=-pv579[0][1]; nn579[2]=-pv579[0][2];
            if(!under579){ for(int pi579=1;pi579+1<nClip579;pi579++)pushTriViewTex(pv579[0],pv579[pi579],pv579[pi579+1],clipUv579[0],clipUv579[pi579],clipUv579[pi579+1],nn579,r,g,bl,mat,128,128,128,1.0f,1.0f,1.0f); }
            else{ for(int pi579=1;pi579+1<nClip579;pi579++)pushTriViewTex(pv579[0],pv579[nClip579-pi579],pv579[nClip579-pi579-1],clipUv579[0],clipUv579[nClip579-pi579],clipUv579[nClip579-pi579-1],nn579,r,g,bl,mat,128,128,128,1.0f,1.0f,1.0f); }
        }else """

FACE_NEW = CLIP_BEFORE + FACE_ANCHOR

SKIRT_ANCHOR = "                if(!(bits572&(e572>0?4:8)))continue;"
SKIRT_ADD = "\r\n                if((e572>0&&(clipSide579&2))||(e572<0&&(clipSide579&1)))continue; // 579: gekappte Endkante ohne Schuerze"

GLOW_ANCHOR = "bits572=nb572; s_key572[slot572]=h572; s_glow572[slot572]=nb572;"
CLIP_CALC = GLOW_ANCHOR + """
                    { float best579[2]={0.0f,0.0f}; float line579[2][3]={{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f}}; unsigned char side579=0;
                      if(b->hy>0.3f){
                        float gqx579=b->ax1[0]*dz/(2.0f*b->hy), gqy579=b->ax1[1]*dz/(2.0f*b->hy);
                        float oq579=b->cen[2]-gqx579*b->cen[0]-gqy579*b->cen[1];
                        float corn579[4][3]={{A[0],A[1],A[2]},{B[0],B[1],B[2]},{C[0],C[1],C[2]},{D[0],D[1],D[2]}};
                        for(int sj3579=sj572-1;sj3579<=sj572+1;sj3579++){ if(sj3579<0||sj3579>135)continue;
                          for(int si3579=si572-1;si3579<=si572+1;si3579++){ if(si3579<0||si3579>151)continue;
                            for(int j3579=s_head572[sj3579*152+si3579];j3579!=0;j3579=s_next572[j3579-1]){
                              int qi3579=j3579-1; if(qi3579==slot572)continue;
                              CpuBox &q3579=cpuBoxes[PAK_BOX_WIN_START+qi3579];
                              if(q3579.pattern!=49||q3579.hy<=0.3f)continue;
                              float dx579=b->cen[0]-q3579.cen[0], dy579=b->cen[1]-q3579.cen[1];
                              if(dx579>40.0f||dx579<-40.0f||dy579>40.0f||dy579<-40.0f)continue;
                              float dz3579=(float)(signed char)q3579.col.blue*0.025f;
                              float gnx579=q3579.ax1[0]*dz3579/(2.0f*q3579.hy), gny579=q3579.ax1[1]*dz3579/(2.0f*q3579.hy);
                              if(fabsf(gnx579-gqx579)>0.03f||fabsf(gny579-gqy579)>0.03f)continue;
                              float on579=q3579.cen[2]-gnx579*q3579.cen[0]-gny579*q3579.cen[1];
                              if(fabsf(on579-oq579)>0.08f)continue;
                              float stack579=fabsf(dx579*b->ax1[0]+dy579*b->ax1[1]);
                              if(stack579>2.3f*(b->hy+q3579.hy)+0.6f)continue;
                              float along579=dx579*b->ax0[0]+dy579*b->ax0[1];
                              if(fabsf(along579)>b->hx+q3579.hx-0.25f)continue;
                              for(int s3579=-1;s3579<=1;s3579+=2){
                                float mx3579=q3579.cen[0]+s3579*q3579.ax0[0]*q3579.hx, my3579=q3579.cen[1]+s3579*q3579.ax0[1]*q3579.hx;
                                float nx3579=s3579*q3579.ax0[0], ny3579=s3579*q3579.ax0[1];
                                float ov579=-1.0e9f;
                                for(int c3579=0;c3579<4;c3579++){ float v3579=(corn579[c3579][0]-mx3579)*nx3579+(corn579[c3579][1]-my3579)*ny3579; if(v3579>ov579)ov579=v3579; }
                                int ei579=s3579>0?1:0;
                                if(ov579>0.25f&&ov579>best579[ei579]){ best579[ei579]=ov579; line579[ei579][0]=nx3579; line579[ei579][1]=ny3579; line579[ei579][2]=nx3579*(mx3579-b->cen[0])+ny3579*(my3579-b->cen[1]);
                                  if(nx3579*b->ax0[0]+ny3579*b->ax0[1]>0.0f)side579|=2; else side579|=1; }
                              }
                            }}}
                      }
                      int ci579=(int)((h572^(unsigned int)(slot572*40503))&255u);
                      int nn579=0;
                      float store579[6]={0.0f,0.0f,0.0f,0.0f,0.0f,0.0f};
                      for(int ei579=0;ei579<2;ei579++){ if(best579[ei579]>0.25f){ store579[nn579*3+0]=line579[ei579][0]; store579[nn579*3+1]=line579[ei579][1]; store579[nn579*3+2]=line579[ei579][2]; nn579++; } }
                      if(nn579>0){ s_clipKey579[ci579]=h572; s_clipSlot579[ci579]=(short)slot572; s_clipSide579[ci579]=side579; s_clipN579[ci579]=(signed char)nn579;
                        for(int li579=0;li579<nn579*3;li579++)s_clip579[ci579][li579]=store579[li579]; }
                    }"""

def patch_file(p):
    t = p.read_bytes().decode("utf-8", "surrogateescape")
    assert "579: Pattern49-Endkappung" not in t, p
    assert t.count(STAT_ANCHOR) == 1, (p, "stat")
    t = t.replace(STAT_ANCHOR, STAT_ANCHOR + STAT_ADD, 1)
    assert t.count(FACE_ANCHOR) == 1, (p, "face")
    t = t.replace(FACE_ANCHOR, FACE_NEW, 1)
    assert t.count(SKIRT_ANCHOR) == 1, (p, "skirt")
    t = t.replace(SKIRT_ANCHOR, SKIRT_ANCHOR + SKIRT_ADD, 1)
    assert t.count(GLOW_ANCHOR) == 1, (p, "glow")
    t = t.replace(GLOW_ANCHOR, CLIP_CALC, 1)
    # BOM-freie CRLF-Datei schreiben (vorhandene Zeilenenden bleiben CRLF;
    # eingefuegte Bloecke mit \n werden zu \r\n normalisiert)
    t = t.replace("\r\n", "\n").replace("\n", "\r\n")
    p.write_bytes(t.encode("utf-8", "surrogateescape"))
    print("patched", p.name)

def main():
    d = pathlib.Path(sys.argv[1])
    mains = sorted(glob.glob(str(d / "*_main.cpp")))
    assert mains, d
    for mp in mains:
        patch_file(pathlib.Path(mp))
    print("PATCH579 FERTIG", len(mains))

if __name__ == "__main__":
    main()
