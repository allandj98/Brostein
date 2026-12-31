// Original DRIV France models. All frame distances below are metres in the
// same projected coordinates as the riding lane, east / south / up.
namespace France48 {
static const C BlueFR=Tone(0x143977), IceFR=Tone(0x40dfca), AmberFR=Tone(0xffc471),
               CreamFR=Tone(0xf0dbb6), ZincFR=Tone(0x536171), BronzeFR=Tone(0x395450);
static V Axis(double T){return V(std::cos(T),std::sin(T),0.);}
static V ScreenRight(V Normal){return V::CrossProduct(Normal,Up).GetSafeNormal2D();}
static C Blend(C L,C R,double T){
    T=FMath::Clamp(T,0.,1.);
    return C(uint8(L.R+(R.R-L.R)*T),uint8(L.G+(R.G-L.G)*T),uint8(L.B+(R.B-L.B)*T));
}
enum class LandType { Paris,Nord,Coast,Provence,Oisans,Savoie };
static LandType Area(const FNetwork47& N){
    return N.Map==TEXT("paris48")?LandType::Paris:N.Map==TEXT("roubaix48")?LandType::Nord:
        N.Map==TEXT("azur48")?LandType::Coast:N.Map==TEXT("ventoux48")?LandType::Provence:
        N.Map==TEXT("oisans48")?LandType::Oisans:LandType::Savoie;
}
static int Season(){
    int S=0;FParse::Value(FCommandLine::Get(),TEXT("CitySeason="),S);return S;
}
static FString Printed(FString S){
    S=S.ToUpper();
    for(auto& Ch:S){
        switch(Ch){
        case 0xe9:case 0xe8:case 0xea:case 0xeb:case 0xc9:case 0xc8:case 0xca:case 0xcb:Ch='E';break;
        case 0xe0:case 0xe2:case 0xc0:case 0xc2:Ch='A';break;
        case 0xf4:case 0xd4:Ch='O';break;
        case 0xee:case 0xce:Ch='I';break;
        case 0x153:case 0x152:Ch='O';break;
        case 0xe7:case 0xc7:Ch='C';break;
        case 0x2019:Ch=39;break;
        default:break;
        }
    }
    return S;
}
static void Beam(Gfx& G,V P,V Q,double W,C Dye){
    const V X=(Q-P).GetSafeNormal();
    const V Y=V::CrossProduct(X,FMath::Abs(X.Z)<.9?Up:V(0,1,0)).GetSafeNormal();
    G.Box((P+Q)*.5,(Q-P)*.502,Y*W,V::CrossProduct(X,Y)*W,Dye);
}
static void Drape(Gfx& G,V P,V Fly,double L,int Style=0){
    V B=ScreenRight(Fly);
    Shaft(G,P-Up*.28,P+Up*3.67,.04,.026,Steel,6,true);
    auto Fabric=[&](double U,double T){
        return P+Up*3.6+(Fly*U+B*(.087*std::sin(8.*U-1.3*T))-Up*(T+.08*U*U))*L;
    };
    C Band[]={BlueFR,Snow,Red};
    for(int J=0;J<9;++J)for(int S:{-1,1}){
        const double A=J/9.,D=(J+1)/9.;
        C Dye=Band[J/3];
        if(Style){ // Monaco, or the Netherlands at virage 7
            for(int T=0;T<(Style==1?2:3);++T){
                double L0=T*.66/(Style==1?2.:3.),L1=(T+1)*.66/(Style==1?2.:3.);
                Dye=T==0?Red:T==1?Snow:BlueFR;
                G.Quad(Fabric(A,L0),Fabric(D,L0),Fabric(D,L1),Fabric(A,L1),B*S,Dye,Multiply(Dye,.92));
            }
        }else G.Quad(Fabric(A,0),Fabric(D,0),Fabric(D,.66),Fabric(A,.66),B*S,Dye,Multiply(Dye,.92));
    }
}
// French D-road marker. The numeric panel remains readable from the saddle.
static void Panneau(Gfx& G,Frame F,int Side,const FString& Text,const FString& Badge,bool Summit=false){
    V N=(-F.X-F.Y*(.21*Side)).GetSafeNormal(),R=ScreenRight(N);
    V O=F.Edge(Side,.93)+Up*2.12;
    const double W=FMath::Clamp(.107*Text.Len(),.65,1.77);
    const C Bg=Summit?BlueFR:Snow;
    for(int K:{-1,1})Shaft(G,O+R*(K*.64*W)-Up*2.84,O+R*(K*.64*W),.04,.036,Steel,5);
    G.Box(O,R*W,N*.05,Up*.40,Summit?Snow:Red);
    Face(G,O+N*.054,R*(W-.05),Up*.35,N,Bg);
    Label(G,O+N*.077,R,N,Printed(Text),1.83*W,.315,Summit?Snow:Ink,.086);
    if(Badge.Len()){
        V B=O+Up*.608;
        G.Box(B,R*(W*.72),N*.044,Up*.19,Sun);
        Label(G,B+N*.057,R,N,Printed(Badge),W*1.34,.218,Ink);
    }
}
static void Rail(Gfx& G,V A,V B,V In,int Id,bool Orange){
    const V T=(B-A)*.5,H=(A+B)*.5;
    // A sign's lettering and backdrop must share the same chord and normal.
    // Using the preceding road tangent buries the text as the barrier curves.
    V Flat=V::CrossProduct(Up,T).GetSafeNormal2D();
    if(V::DotProduct(Flat,In)<0.)Flat=-Flat;
    In=Flat;
    const V Right=ScreenRight(In);
    const C Dyes[]={BlueFR,IceFR,Snow,Tone(0x172d44),Red,BlueFR};
    const C Coat=Orange?Tone(0xf56414):Dyes[(Id/3)%6];
    const C Script=Orange || (Id/3)%6==1 || (Id/3)%6==2?Ink:Snow;
    G.Box(A+Up*.5,In*.035,Right*.03,Up*.59,Steel);
    G.Box(A+Up*.072,In*.24,Right*.065,Up*.05,Steel);
    G.Box(H+Up*1.075,T,In*.036,Up*.035,Steel);
    if(Id%21==9){
        for(int K=-6;K<=6;++K)Face(G,H+T*(K*.15)+Up*.53,Right*.016,Up*.53,In,Steel);
        return;
    }
    V P=H+Up*.64+In*.05;
    G.Panel(P,T,Up*.40,In,Multiply(Coat,.76),Coat);
    Face(G,P-In*.015,T,Up*.40,-In,Coat);
    Face(G,P+In*.015-Up*.34,T,Up*.034,In,Script);
    Label(G,P+In*.025+Up*.045,Right,In,Orange?TEXT("HUP"):(Id/3)%6==4?TEXT("ALLEZ"):(Id/3)%6==2?TEXT("FRANCE"):TEXT("BROSTEIN"),T.Size()*1.69,.328,Script,.087);
}
static void Archway(Gfx& G,Frame F,const FString& Banner,bool Check){
    V N=-F.X,R=F.Y,P=F.P;
    const double W=F.W+.57;
    for(int S:{-1,1}){
        V L=P+R*(S*W);
        G.Box(L+Up*2.52,N*.46,R*.45,Up*2.83,Ink);
        for(int J=0;J<3;++J){
            C D=J==0?BlueFR:J==1?Snow:Red;
            G.Box(L+Up*(.98+.59*J),N*.477,R*.458,Up*.283,D);
        }
        for(int J=0;J<3;++J)G.Box(L+Up*(3.7+.21*J),N*.487,R*.468,Up*.05,IceFR);
        Drape(G,L+R*S,F.X,1.09);
    }
    V T=P+Up*5.12;
    G.Box(T,N*.55,R*(W+.46),Up*.66,Ink);
    G.Box(T-Up*.654,N*.60,R*(W+.47),Up*.058,IceFR);
    G.Box(T+Up*.79,N*.35,R*(W*.50),Up*.218,BlueFR);
    for(int S:{-1,1}){
        Label(G,T+N*(S*.57),R*S,N*S,Printed(Banner),2.*W,.71,Snow,.092);
        Label(G,T+N*(S*.37)+Up*.80,R*S,N*S,TEXT("BROSTEIN"),W*.93,.275,IceFR,.09);
    }
    if(Check)for(int J=-12;J<12;++J)for(int K=0;K<3;++K){
        V Q=P+R*((J+.5)*F.W/12.)+N*(K*.209)+Up*.037;
        Face(G,Q,R*(F.W/24.),N*.105,Up,(J+K)%2?Ink:Snow);
    }
}
// Trees and shrubs assembled from irregular rings. The inner shade and sunlit
// crowns are coloured independently; no camera-facing leaf sprites.
static void Crown(Gfx& G,V O,double W,double H,C Leaf,int Seed){
    V Rim[9],Top[9];
    for(int J=0;J<9;++J){
        double A=UE_TWO_PI*J/9.+Seed*.173;
        V D=Axis(A)*W;
        Rim[J]=O+D*(.84+.156*std::cos(7.31*J+Seed))+Up*(H*.133*std::sin(Seed+J*4.));
        Top[J]=O+D*(.52+.11*std::sin(5.76*J+Seed))+Up*(H*(.62+.14*std::cos(Seed+J*3.)));
    }
    for(int J=0;J<9;++J){
        int K=(J+1)%9;V Out=Rim[J]-O;
        auto Tint=Multiply(Leaf,.94+.097*std::sin(Seed+J*2.6));
        G.Tri(O-Up*(H*.69),Rim[J],Rim[K],Multiply(Tint,.64),-Up);
        G.Quad(Rim[J],Rim[K],Top[K],Top[J],Out,Multiply(Tint,.78),Tint);
        G.Tri(Top[J],Top[K],O+Up*H,Multiply(Tint,1.10),Up);
    }
}
static void PlaneTree(Gfx& G,V O,int Seed,double H,bool Autumnal,bool Tall=false){
    const V Apex=O+Up*(H*.61)+Axis(Seed)*(.03*H);
    Shaft(G,O-Up*1.9,Apex,.029*H,.012*H,Tone(0x716248),7);
    const uint32 Leaf[]={0x597a39,0x668345,0x879d47,0x507e45,0x536f36};
    const uint32 Fall[]={0xb77529,0x9d4926,0xaa8f31,0x7a823c,0xc79e49};
    C Col=Tone((Autumnal?Fall:Leaf)[Seed%5]);
    const int Lim=Tall?4:5;
    for(int J=0;J<Lim;++J){
        V U=Axis(Seed+J*2.4);
        V Branch=O+Up*((.34+J*.043)*H);
        V P=Apex+U*(H*(J==Lim-1?.025:Tall?.095:.19))+Up*((J*.061-.044)*H);
        Shaft(G,Branch,P,H*.014,.005*H,Oak,5);
        Crown(G,P,H*(Tall?.147:.214),H*(Tall?.26:.19),Multiply(Col,.83+J*.066),Seed+J);
    }
}
static void Palm(Gfx& G,V O,int Seed,double H){
    const V Tilt=Axis(Seed*1.34)*.096;
    const V P=O+(Up+Tilt)*H;
    Shaft(G,O-Up*.57,P,.29,.21,Tone(0x8e6244),9,true);
    for(int J=0;J<9;++J){
        V A=P-(Up+Tilt)*(.46+.31*J);
        Shaft(G,A,A+(Up+Tilt)*.094,.236,.23,Tone(0x664835),7);
    }
    for(int J=0;J<15;++J){
        V D=Axis(J*2.4+Seed),T=ScreenRight(D);
        double Row=(J%4)*.56;
        V Mid=P+D*(1.8-.19*Row)+Up*(.28+Row);
        V Tip=P+D*(3.7-.51*Row)+Up*(Row*1.57-1.25);
        C Leaf=Tone(J%3?0x427548:0x82a44a);
        for(int S:{-1,1})for(int K:{-1,1}){
            V Side=Mid+T*(K*.436)-Up*.166;
            G.Tri(P,Mid,Side,Multiply(Leaf,.79),Up*S);
            G.Tri(Mid,Tip,Side,Leaf,Up*S);
        }
    }
}
static void Grass(Gfx& G,V P,V X,V Y,int K,C Dye){
    for(int J=0;J<6;++J){
        V D=Axis(K+2.34*J);
        V O=P+X*(.264*std::cos(K+J*2.85))+Y*(.09*J)+D*.11;
        V A=O+Up*(.13+.049*((J+K)%6))+D*.174;
        V N=ScreenRight(D);
        G.Tri(O-N*.046-Up*.092,O+N*.046-Up*.092,A,Multiply(Dye,.84+.061*J),-Y);
    }
}
static void Lamp(Gfx& G,V O,V Front,bool Warm,bool Old){
    V T=O+Up*(Old?4.67:6.12);
    Shaft(G,O-Up*.17,T,.081,.049,BronzeFR,6);
    if(Old){
        Shaft(G,O,O+Up*.78,.171,.103,BronzeFR,7,true);
        Shaft(G,T,T+Up*.17,.04,.177,BronzeFR,6);
        Shaft(G,T+Up*.17,T+Up*.70,.173,.287,Warm?AmberFR:CreamFR,6);
        Shaft(G,T+Up*.70,T+Up*.90,.329,.026,BronzeFR,6,true);
    }else{
        V T1=T+Front*1.68+Up*.36;
        Beam(G,T,T1,.037,Steel);
        G.Box(T1,Front*.43,ScreenRight(Front)*.19,Up*.074,Slate);
        Face(G,T1-Up*.077,Front*.36,ScreenRight(Front)*.15,-Up,Warm?AmberFR:Snow);
    }
}

