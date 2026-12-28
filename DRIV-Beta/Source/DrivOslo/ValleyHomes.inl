// Width, depth and roof direction come from the map. Detailing uses a
// shared palette of painted timber, rendered concrete, slate and metal.
static void Home(Batch& B,const Prop& A)
{
    const V P=A.P,X=Dir(A.Yaw),Y=V::CrossProduct(Z,X);
    const double L=A.A*.5,W=A.B*.5,H=A.C;
    bool Block=A.Kind==6, Barn=A.Kind==5, Small=A.Kind==7;
    const int Seed=int(std::abs(A.P.X*12.+A.P.Y*31.));
    const uint32 Tones[]={0xb74839,0xf6ebd4,0xd6a55b,0xd0d6cc,0x454b4d,0xe5decf,0x889787};
    const Tint Wall=Col(A.Label==TEXT("Bogstad")?0xf1e8cf:Block?0xd6d4c9:Barn?0x9c3026:Tones[Seed%7]);
    const Tint Trim=Col(0xf2ead4),Dark=Col(0x2f343c),Glass=Col(0x385367),Stone=Col(0x8b8c86);
    const Tint Roof=Col((Seed%3==0 && !Block)?0x944430:0x353b40);
    B.Box(P-Z*1.3,X*L,Y*W,Z*1.62,Stone);
    const int Floors=Block?FMath::Clamp(int(H/2.9),3,9):H>5.2&&!Barn?2:1;
    const double Step=H/Floors;
    for(int J=0;J<Floors;++J){
        const double Recess=Block?.55*J:0.;
        const V C=P+Z*(Step*J);
        const double Deep=FMath::Max(2.,W-Recess);
        B.Box(C+Z*(Step*.5),X*L,Y*Deep,Z*(Step*.5),Wall);
        for(double S:{-1.,1.}){
            V O=Y*S,Q=X*(-S);
            V Side=C+O*Deep;
            if(Block){
                B.Box(Side+O*.76+Z*.08,X*(L+.12),Y*.86,Z*.12,Trim);
                B.Box(Side+O*1.56+Z*.58,X*L,Y*.07,Z*.49,Col(0x95968d));
                B.Box(Side+O*1.56+Z*1.08,X*L,Y*.09,Z*.036,Dark);
            }
            int Bays=FMath::Clamp(int(A.A/(Barn?5.2:3.05)),1,12);
            for(int I=0;I<Bays;++I){
                V Mid=Side+Q*(L*((2.*I+1.)/Bays-1.));
                if(I==Bays/2 && S>0. && !J){
                    const double Dw=Barn?FMath::Min(L*.75,1.85):.62;
                    const double Dh=Barn?FMath::Min(H*.45,2.04):1.12;
                    B.Panel(Mid+Z*Dh+O*.026,Q*(Dw+.10),Z*(Dh+.1),Trim);
                    B.Panel(Mid+Z*Dh+O*.04,Q*Dw,Z*Dh,Dark);
                    B.Box(Mid+O*.55+Z*.09,X*(Dw+.28),Y*.56,Z*.12,Stone);
                    if(!Barn)B.Panel(Mid+Z*1.67+O*.06,Q*.36,Z*.29,Glass);
                    continue;
                }
                const double R=Barn?.42:Block?1.16:.69, Height=Barn?.44:.74;
                V Win=Mid+Z*(Barn?Step*.73:Step*.54);
                B.Panel(Win+O*.027,Q*(R+.075),Z*(Height+.086),Trim);
                B.Panel(Win+O*.034,Q*R,Z*Height,(Seed+I+J)%5?Glass:Col(0x839498));
                B.Panel(Win+O*.05,Q*.032,Z*Height,Trim);
                B.Panel(Win+O*.05+Z*(Height*.37),Q*R,Z*.026,Trim);
                B.Box(Win-Z*(Height+.11)+O*.05,X*(R+.12),Y*.118,Z*.047,Trim);
            }
            for(double End:{-1.,1.}){
                V Gable=C+X*(L*End);
                B.Box(Gable+Y*(Deep*S)+Z*(Step*.5),X*.088,Y*.09,Z*(Step*.5),Trim);
                if(!Small && Deep>2.45){
                    V Win=Gable+X*(.032*End)+Y*(Deep*.46*S)+Z*(Step*.54);
                    B.Panel(Win,Y*(.65*End),Z*.78,Trim);
                    B.Panel(Win+X*(.02*End),Y*(.57*End),Z*.69,Glass);
                    B.Panel(Win+X*(.03*End),Y*(.03*End),Z*.7,Trim);
                }
            }
        }
    }
    if(A.Label==TEXT("Bogstad")){
        for(double S:{-1.,1.}){
            V O=P+Y*(S*(W+1.3));
            B.Box(O+Z*(H*.8),X*4.1,Y*1.65,Z*.21,Trim);
            for(int J=-3;J<=3;J+=2)B.Pole(O+X*double(J)+Y*S-Z*.1,O+X*double(J)+Y*S+Z*(H*.8),.23,.19,Trim,8);
            V End=O+Y*(S*1.65)+Z*(H*.8+.15);
            B.Tri(End+X*(4.1*S),End-X*(4.1*S),End+Z*2.3,Trim);
        }
    }
    if(Block){
        B.Box(P+Z*(H+.11),X*(L+.16),Y*FMath::Max(2.3,W-.55*(Floors-1)+.22),Z*.165,Dark);
        B.Box(P+Z*(H+.6),X*(L*.29),Y*1.45,Z*.55,Stone);
        return;
    }
    const double Rise=FMath::Min(5.7,W*.53);
    const V Ridge=P+Z*(H+Rise);
    for(double S:{-1.,1.}){
        const V Edge=P+Y*((W+.43)*S)+Z*(H-.18);
        const V Span=X*((L+.45)*S);
        B.Quad(Edge+Span,Edge-Span,Ridge-Span,Ridge+Span,Roof);
        B.Box(Edge,X*(L+.48),Y*.08,Z*.105,Trim);
        V End=P+X*(L*S)+Z*H;
        B.Tri(End-Y*(W*S),End+Y*(W*S),End+Z*Rise,Wall);
        for(double K:{-1.,1.})B.Pole(Edge+Span*K,Ridge+Span*K,.102,.102,Trim,4);
        if(Barn)for(int I=1;I<18;++I){
            V Shift=Span*(I/9.-1.);
            B.Pole(Edge+Shift,Ridge+Shift,.028,.028,Col(0x566069),3);
        }
    }
    if(!Barn&&!Small)B.Box(Ridge+X*(L*.43)-Y*.6,X*.29,Y*.31,Z*.94,Col(0x6a4134));
}
static void Church(Batch& B,const Prop& A)
{
    V X=Dir(A.Yaw),Y=V::CrossProduct(Z,X);
    Prop Hall=A; Hall.Kind=4;Hall.A=22.;Hall.B=10.;Hall.C=7.;
    Home(B,Hall);
    V O=A.P-X*10.;
    B.Box(O+Z*7.,X*2.7,Y*2.7,Z*7.8,Col(0xb25f46));
    B.Box(O+Z*14.,X*2.86,Y*2.86,Z*.19,Col(0xede1c8));
    B.Pole(O+Z*14.8,O+Z*26.,4.24,.05,Col(0x303b3b),4);
    B.Pole(O+Z*25.6,O+Z*27.2,.06,.06,Col(0xc29952));
    B.Pole(O+Z*26.7-X*.45,O+Z*26.7+X*.45,.06,.06,Col(0xc29952));
}
static void Cabin(Batch& B,const Prop& A)
{
    V X=Dir(A.Yaw),Y=V::CrossProduct(Z,X),O=A.P;
    B.Box(O+Z*1.48,X*2.86,Y*1.16,Z*1.07,Col(0xebe8d7));
    B.Box(O+Z*2.53,X*2.74,Y*1.13,Z*.11,Col(0xd4d4ce));
    B.Box(O+Z*1.11,X*2.88,Y*1.18,Z*.08,Col(0x305468));
    for(double S:{-1.,1.}){
        B.Panel(O+Z*1.76+Y*(S*1.177)-X,X*(-S*1.17),Z*.396,Col(0x263d49));
        B.Panel(O+Z*1.74+X*(S*2.88),Y*(S*.9),Z*.42,Col(0x263d49));
        B.Pole(O+Z*.34+Y*(S*.95),O+Z*.34+Y*(S*1.18),.35,.35,Col(0x191e23),11);
        B.Box(O+Z*.31+Y*(S*1.15),X*.19,Y*.055,Z*.19,Col(0x5f6262));
    }
}
static void Detail(Batch& B,const Prop& A)
{
    const V P=A.P,X=Dir(A.Yaw),Y=V::CrossProduct(Z,X);
    if(A.Kind==14){
        V Q=P+X*A.A+Z*A.B;
        Tint Timber=Col(A.C>0.?0xd8d4bd:0x70503a);
        B.Box(P+Z*.32,X*.06,Y*.06,Z*.78,Timber);
        for(double H:{.43,.92})B.Pole(P+Z*H,Q+Z*H,.058,.058,Timber,4);
    }else if(A.Kind==15){
        B.Pole(P-Z*.35,P+Z*7.3,.093,.052,Col(0x657076),8);
        V Cap=P+Z*7.32+X*1.75;
        B.Pole(P+Z*6.97,Cap,.057,.04,Col(0x777e7f));
        B.Box(Cap,X*.42,Y*.155,Z*.074,Col(0x47535a));
        B.Box(Cap-Z*.07,X*.34,Y*.13,Z*.03,Col(0xf3edd3));
    }else if(A.Kind==16){
        // Gently ramped side roads meet the main carriageway at its edge.
        V L=P+X*A.A+Z*A.C,W=Y*(A.B*.5);
        B.Quad(P-W*1.55,L-W,L+W,P+W*1.55,Col(0x575958));
    }else if(A.Kind==17){
        for(double S:{-1.,1.})for(double K:{-1.,1.}){
            V Leg=P+X*(S*1.65)+Y*(K*.8);
            B.Pole(Leg-Z*.1,Leg+Z*2.37,.045,.045,Col(0x364953));
        }
        B.Box(P+Z*2.41,X*1.95,Y*1.02,Z*.102,Col(0x243b45));
        B.Box(P+Z*1.22-Y*.8,X*1.67,Y*.04,Z*1.08,Col(0x718e94));
        B.Box(P+Z*.48-Y*.37,X*1.38,Y*.3,Z*.067,Col(0xb48857));
    }else if(A.Kind==18){
        V Q=P+X*A.A+Z*A.B;
        B.Pole(P-Z*.7,P+Z*.78,.064,.058,Col(0x8e8c81),5);
        B.Pole(P+Z*.71,Q+Z*.71,.14,.14,Col(0x9eabae),6);
    }
}
