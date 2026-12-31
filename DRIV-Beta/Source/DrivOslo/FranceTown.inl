// Haussmann limestone, Flemish brick, Riviera stucco, valley farms and
// timber hotel balconies share a street datum; each gets its own proportions.
static void Pavillon(Gfx& G,V O,V N,LandType Area48,int Key,double W,bool Lit,bool Small,bool ShopFront){
    const V R=ScreenRight(N);
    bool Paris=Area48==LandType::Paris,Coast=Area48==LandType::Coast;
    bool North=Area48==LandType::Nord,Vine=Area48==LandType::Provence;
    bool Alps=!Paris && !Coast && !North && !Vine;
    constexpr uint32 ParisColours[]={0xe1d5b8,0xe7d8c9,0xc3b5a6,0xebd1ac,0xddd4c6,0xd3bd99};
    constexpr uint32 SouthColours[]={0xf3c680,0xeaad91,0xf0dbb1,0xd88768,0xf2d2a1,0xf6dfca};
    constexpr uint32 BrickColours[]={0xa35e3e,0x864536,0xbc8c70,0xe1c0a3,0xb36842,0x9a513e};
    constexpr uint32 AlpColours[]={0xc5b99a,0xe7d8b5,0x9a7652,0xd18f61,0xe6c49f,0xcebeac};
    constexpr uint32 Shops[]={0x125451,0xa32d37,0x263758,0x452031,0x29586a,0x995332};
    C Plaster=Tone((Paris?ParisColours:North?BrickColours:Alps?AlpColours:SouthColours)[Key%6]);
    C Tile=Paris?ZincFR:Alps?Tone(0x4d4951):Tone(0xaa5437);
    C Paint=Tone(Shops[(Key/3)%6]);
    const double D=Paris?6.:4.3;
    const int Floors=Paris?(Small?2:4)+Key%2:Coast?(Small?2:3)+Key%4:Alps?(Small?1:3)+Key%2:1+Key%2;
    const double Floor=Paris?3.19:2.93,H=3.4+Floors*Floor;
    const V B=O-N*D,T=O+Up*H;
    G.Box(B+Up*(H*.5-2.),R*W,N*D,Up*(H*.5+2.),Plaster);
    if(Paris){
        V Top=B+Up*(H+3.85);
        for(int S:{-1,1}){
            V L=B+N*(S*(D+.29))+Up*H,Q=Top+N*(S*(D-1.52));
            G.Quad(L-R*W,L+R*W,Q+R*W,Q-R*W,N*S,Slate,Tile);
            G.Quad(L-R*W,L+R*W,L+R*W-Up*.336,L-R*W-Up*.336,N*S,CreamFR,Plaster);
            V A=B+R*(S*W)+Up*H;
            G.Quad(A-N*(D+.29),A+N*(D+.29),A+N*(D-1.52)+Up*3.85,A-N*(D-1.52)+Up*3.85,R*S,Plaster,Plaster);
        }
        Face(G,Top,R*W,N*(D-1.52),Up,Tile);
        for(int J=-2;J<=2;++J){
            V Dormer=T+R*(J*W*.38)+Up*1.18;
            G.Box(Dormer-N*.49,N*.54,R*.73,Up*.98,Plaster);
            G.Box(Dormer-N*.49+Up*.97,N*.69,R*.88,Up*.088,Slate);
            Window(G,Dormer+N*.076,N,R,.48,.66,Lit && (J+Key)%3==0,false);
        }
    }else{
        const double Pitch=Alps?2.96:North?3.16:1.59;
        V Peak=B+Up*(H+Pitch);
        for(int S:{-1,1}){
            V A=B+Up*H+N*(S*(D+.58));
            const V E=R*(W+.17);
            G.Quad(A-E,A+E,Peak+E,Peak-E,Up,Multiply(Tile,.76),Tile);
            G.Box(A,E,N*.091,Up*.103,Alps?Oak:Slate);
            G.Tri(B+R*(S*W)+Up*H-N*D,B+R*(S*W)+Up*H+N*D,Peak+R*(S*W),Plaster,R*S);
        }
    }
    V Chimney=B+R*(W*.76)+Up*(H+(Paris?4.37:3.06));
    G.Box(Chimney,R*.51,N*.38,Up*1.2,North?Plaster:Sand);
    G.Box(Chimney+Up*1.26,R*.61,N*.48,Up*.13,Tile);
    if(Paris)for(int J=-1;J<=1;++J)Shaft(G,Chimney+R*(J*.34)+Up*1.36,Chimney+R*(J*.34)+Up*1.92,.134,.118,Tone(0x9b4a32),6,true);
    G.Box(O+Up*3.26,R*W,N*.26,Up*.137,Alps?Oak:CreamFR);
    int Bays=FMath::Max(2,FMath::FloorToInt(W*.758));
    for(int J=0;J<Floors;++J){
        double Z=3.38+Floor*(J+.51);
        const bool Balcony=Paris?(J==0||J==3):Alps||Coast;
        for(int K=0;K<Bays;++K){
            V A=O+R*(W*((2.*K+1.)/Bays-1.))+Up*Z+N*.017;
            Window(G,A,N,R,.643,Paris?1.11:.885,Lit && (Key+2*J+K)%4<2);
            if(!Paris && !Alps && !North)for(int S:{-1,1})
                Face(G,A+R*(S*.902)+N*.053,R*.174,Up*.97,N,Paint);
            if(Paris){
                Face(G,A+Up*1.318+N*.071,R*.931,Up*.063,N,CreamFR);
                Face(G,A+Up*1.339+N*.087,R*.145,Up*.146,N,Snow);
            }
        }
        for(int S:{-1,1}){
            V Last=B+R*(S*(W+.07))+Up*Z;
            for(int I:{-1,0,1})Window(G,Last+N*(I*D*.62),R*S,N,.623,.9,Lit && (Key+I+S+J)%4==0,false);
        }
        if(Balcony){
            V E=O+Up*(Z-1.23)+N*.515;
            C Metal=Alps?Oak:BronzeFR;
            G.Box(E,R*(W-.12),N*.548,Up*.099,Alps?Oak:CreamFR);
            V A=E+N*.52;
            for(double L:{.21,.80,.965})Face(G,A+Up*L,R*(W-.14),Up*(Alps?.094:.029),N,Metal);
            for(int J0=-Bays*3;J0<=Bays*3;++J0)
                Face(G,A+R*((W-.21)*J0/(3.*Bays))+Up*.527,R*(Alps?.061:.026),Up*.475,N,Metal);
            if((Key+J)%3==1){
                V Q=A+R*(W*.44);
                G.Box(Q+Up*.285,R*.867,N*.126,Up*.14,Tone(0xa85532));
                Face(G,Q+Up*.498+N*.084,R*.913,Up*.134,N,Tone(0x457043));
                for(int U=-3;U<=3;++U)
                    Face(G,Q+R*(U*.225)+N*.124+Up*(.598+.066*(U%2)),R*.103,Up*.084,N,U%2?Snow:Red);
            }
        }
    }
    if(ShopFront){
        const TCHAR* Names[]={TEXT("CAFE DU COIN"),TEXT("BOULANGERIE"),TEXT("VELO CLUB"),TEXT("BRASSERIE"),TEXT("FLEURS"),TEXT("LIBRAIRIE")};
        G.Box(O+Up*1.443,R*W,N*.096,Up*1.589,Paint);
        for(int K=0;K<Bays;++K){
            V P=O+R*(W*((2.*K+1.)/Bays-1.))+N*.104;
            G.Panel(P+Up*1.26,R*(W/Bays-.127),Up*1.075,N,Lit?Tone(0xb97543):Ink,Lit?AmberFR:Glass);
            Face(G,P+N*.014+Up*1.85,R*(W/Bays-.107),Up*.029,N,Paint);
        }
        Label(G,O+Up*2.772+N*.137,R,N,Names[Key%6],1.75*W,.363,Snow);
        if(Key%3!=2){
            for(int J=-8;J<8;++J){
                V A=O+Up*2.49+N*.855+R*((J+.5)*W/8.);
                C Fabric=J%2?CreamFR:Paint;
                Face(G,A,R*(W/16.),N*.799-Up*.243,Up,Fabric);
                Face(G,A,R*(W/16.),N*.799-Up*.243,-Up,Multiply(Fabric,.82));
                Face(G,A+N*.798-Up*.353,R*(W/16.),Up*.11,N,Fabric);
            }
            if(Key%3==0)for(int K:{-1,0,1}){
                V A=O+N*1.24+R*(K*W*.572);
                Shaft(G,A,A+Up*.72,.068,.057,Slate,6);
                Shaft(G,A+Up*.71,A+Up*.774,.476,.476,CreamFR,10,true);
                Shaft(G,A+Up*.774,A+Up*.972,.056,.037,Glass,5,true);
                for(int S:{-1,1}){
                    V Chair=A+R*(S*.77);
                    G.Box(Chair+Up*.463,N*.218,R*.192,Up*.043,Tone(0xb07537));
                    G.Box(Chair+R*(S*.188)+Up*.72,N*.217,R*.021,Up*.231,Oak);
                    for(int Side:{-1,1})Shaft(G,Chair+N*(Side*.153),Chair+N*(Side*.142)+Up*.443,.028,.027,Oak,4);
                }
            }
        }
    }else{
        V Door=O+N*.086+Up*1.28;
        G.Box(Door,R*.852,N*.156,Up*1.285,Paint);
        G.Box(Door+N*.183+R*.59,R*.06,N*.063,Up*.104,Sun);
        G.Box(O+Up*2.62+N*.41,R*1.156,N*.62-Up*.14,Up*.069,Tile);
        for(int S:{-1,1})Window(G,O+R*(W*S*.581)+Up*1.52+N*.03,N,R,.814,.927,Lit && S>0);
    }
}
static void Metro(Gfx& G,V P,V N){
    V R=ScreenRight(N);
    const C Iron=Tone(0x275346);
    G.Box(P-N*1.4,R*1.27,N*1.49,Up*.187,Slate);
    for(int K:{-1,1}){
        V A=P+R*(K*1.27);
        Shaft(G,A,A+Up*3.8,.079,.041,Iron,7);
        Shaft(G,A+Up*3.8,A+R*(K*.32)+Up*4.3,.047,.071,Iron);
        Shaft(G,A+R*(K*.32)+Up*4.21,A+R*(K*.32)+Up*4.64,.178,.115,Red,8,true);
        G.Box(A-N*1.45+Up*1.12,N*1.5,R*.061,Up*.048,Iron);
        for(int I=0;I<9;++I)G.Box(A-N*(.32*I)+Up*.56,N*.03,R*.025,Up*.56,Iron);
    }
    G.Box(P+Up*3.36,R*1.45,N*.126,Up*.362,Iron);
    Face(G,P+Up*3.36+N*.131,R*1.308,Up*.289,N,CreamFR);
    Label(G,P+Up*3.36+N*.151,R,N,TEXT("METRO"),2.11,.389,BronzeFR);
}
static void Moulin(Gfx& G,V O,V N,bool RedMill){
    V X=ScreenRight(N);
    C Brick=RedMill?Tone(0xc13232):Tone(0x944532);
    const double H=RedMill?12.:15.5;
    Shaft(G,O-Up*3.,O+Up*H,4.1,2.66,Brick,16,true);
    Shaft(G,O+Up*H,O+Up*(H+3.53),3.59,.04,RedMill?Red:Slate,14);
    V Hub=O+Up*(H-.35)+N*4.4;
    Shaft(G,Hub-N*2.3,Hub+N*.35,.448,.47,Slate,8,true);
    for(int K=0;K<4;++K){
        double T=.64+K*UE_PI*.5;
        V D=X*std::cos(T)+Up*std::sin(T),A=V::CrossProduct(N,D);
        V Tip=Hub+D*10.6;
        Beam(G,Hub,Tip,.13,RedMill?Red:Oak);
        Beam(G,Hub+D*2.3+A*1.34,Tip+A*1.34,.049,CreamFR);
        for(int I=3;I<15;++I){
            V B=Hub+D*(.746*I);
            Beam(G,B,B+A*1.36,.044,RedMill?AmberFR:Sand);
        }
    }
    if(RedMill){
        V P=O+N*3.71+Up*3.17;
        G.Box(P,X*6.31,N*.77,Up*1.39,Brick);
        Label(G,P+N*.79,X,N,TEXT("MOULIN ROUGE"),11.7,.92,Snow);
    }
}
