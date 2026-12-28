static void tile(Batch& Soil,const Prop& A)
{
    // Four sampled corners, stored once per cell. Positive X is north.
    double S=A.Yaw;
    V P=A.P,Q(P.X+S,P.Y,A.A),R(P.X+S,P.Y+S,A.B),T(P.X,P.Y+S,A.C);
    int32 Surface=FCString::Atoi(*A.Label);
    const uint32 Palette[]={0x688447,0x32553e,0x889947,0x467d38,0x65a14d,0x73ad57,0xd9c18c,0x467a89,0x74894b,0x657756,0x83984a};
    const bool Water=Surface==7;
    double Gain=Water?1.:.94+.04*std::sin(P.X*.043)+.06*std::cos(P.Y*.053);
    if(Surface==3 || Surface==4) Gain*=std::sin(.31*P.X+.24*P.Y)>0?1.055:.97;
    if(Water && std::abs(P.Z-145.05)<.04 && std::abs(Q.Z-P.Z)+std::abs(R.Z-P.Z)+std::abs(T.Z-P.Z)<.02){
        // Continuous colour at shared corners; hints of sky across the deeper water.
        const int I=Soil.P.Num();
        for(V Corner:{P,Q,R,T}){
            const double G=.89+.069*std::sin(Corner.Y*.28+Corner.X*.076)+.042*std::sin(Corner.X*.199-Corner.Y*.31);
            Soil.Vertex(Corner,Z,Col(0x467e96,G),FVector2D(Corner.X*.20,Corner.Y*.20));
        }
        Soil.Face(I,I+1,I+2);Soil.Face(I,I+2,I+3);
        if(P.X>1450. && P.X<2130. && P.Y>-2440. && P.Y<-2030.){
            FRandomStream Wave(int(P.X*107+P.Y*1513));
            for(int K=0;K<2;K++){
                V Mid=P+V(S*Wave.FRand(),S*Wave.FRand(),.038);
                V Long=V(.25,-1.,0.)*(.23+1.20*Wave.FRand()), Across=V(1.,.25,0.)*(.017+.062*Wave.FRand());
                Soil.Quad(Mid-Long,Mid-Across,Mid+Long,Mid+Across,Col(K?0x70adba:0x6297ac,.9+.22*Wave.FRand()));
            }
        }
        return;
    }
    Soil.Quad(P,Q,R,T,Col(Palette[FMath::Clamp(Surface,0,10)],Gain,Water?255:0));
}
static void Road(USceneComponent* Root,UMaterialInterface* Ground,const TArray<V>& Path,const TArray<FDrivValley::FSpan>& Rows)
{
    if(Rows.Num()<2)return;
    const auto Centre=[&](int I){return Path[Rows[FMath::Clamp(I,0,Rows.Num()-1)].Index]*.01;};
    auto Tangent=[&](int I){return (Centre(I+1)-Centre(I-1)).GetSafeNormal();};
    auto At=[&](int I,double D,double Lift=0.){
        const auto& Row=Rows[I];
        const V Across=V::CrossProduct(Z,Tangent(I)).GetSafeNormal();
        double A=FMath::Abs(D);
        double H=-.028*FMath::Square(FMath::Min(A/3.35,1.));
        if(A>Row.Width)H-=.044*FMath::Min(1.,(A-Row.Width)/.47);
        if(A>Row.Width+.47)H+=FMath::Clamp((A-Row.Width-.47)/(14.-Row.Width-.47),0.,1.)*(D<0?Row.Left:Row.Right);
        return Centre(I)+Across*D+Z*(H+Lift);
    };
    for(int Start=0;Start<Rows.Num()-1;Start+=96){
        Batch Roadway,Verge;
        const int End=FMath::Min(Start+96,Rows.Num()-1);
        for(int I=Start;I<=End;++I){
            const auto& Row=Rows[I];
            const V F=Tangent(I),Side=V::CrossProduct(Z,F).GetSafeNormal(),Up=V::CrossProduct(F,Side);
            const double Width=Row.Width;
            const double Tone=1.+.037*std::sin(I*.13)+.021*std::cos(I*.37);
            for(int J=-5;J<=5;++J){
                const double D=Width*J*.2;
                const double Wear=std::abs(J)==1 || std::abs(J)==4?.91:1.;
                int K=Roadway.Vertex(At(I,D),Up,Col(0x52545a,Tone*Wear),FVector2D((I-Start)*2./5.12,D/5.12));
                Roadway.Param.Emplace(1.,-.034);
                Roadway.T.Emplace(F,false);
                if(I!=End && J!=5){Roadway.Face(K,K+11,K+12);Roadway.Face(K,K+12,K+1);}
            }
            if(I==End)continue;
            const int Flags=Row.Flags;
            auto Strip=[&](double D,double E,double D2,double E2,double Lift,Tint T){
                Verge.Quad(At(I,D,Lift),At(I+1,D2,Lift),At(I+1,E2,Lift),At(I,E,Lift),T);
            };
            const double Next=Rows[I+1].Width;
            if(((Flags&1) && I%4!=3) || ((Flags&2) && I%4==0))
                Strip(-.055,.055,-.055,.055,.012,Col(0xf4bc32,.97+.035*std::sin(I)));
            for(int K:{-1,1}){
                double D=Width*K,E=Next*K;
                if((Flags&(K<0?4:8)) || ((Flags&16) && I%3==0))
                    Strip(D-.18*K-.05,D-.18*K+.05,E-.18*K-.05,E-.18*K+.05,.011,Col(0xe8e5d8,Tone));
                if(Flags&32){
                    double U=D+.01*K,W=E+.01*K;
                    Strip(U-.075,U+.075,W-.075,W+.075,.137,Col(0xb1ada4));
                    Strip(U-.075,U+.075,W-.075,W+.075,.059,Col(0x888782));
                    V A=At(I,U-.067*K),B=At(I+1,W-.067*K);
                    Verge.Quad(A,B,B+Z*.14,A+Z*.14,Col(0x92918c));
                    Verge.Quad(B,A,A+Z*.14,B+Z*.14,Col(0x92918c));
                    Strip(FMath::Min(U,U+1.8*K),FMath::Max(U,U+1.8*K),FMath::Min(W,W+1.8*K),FMath::Max(W,W+1.8*K),.115,Col(0x777879,Tone));
                }else Strip(FMath::Min(D,D+.48*K),FMath::Max(D,D+.48*K),FMath::Min(E,E+.48*K),FMath::Max(E,E+.48*K),0.,Col(0x857b69,Tone));
                if(Flags&256)continue;
                const double Off[]={0.,.48,2.,4.,7.,12.};
                for(int J=0;J<5;++J){
                    double Lo=Off[J],Hi=Off[J+1];
                    double L=K>0?Lo:-Hi,H=K>0?Hi:-Lo;
                    if(J==0 && !(Flags&32))continue;
                    const bool Dark=(Flags&(K>0?128:64))!=0;
                    Tint Grass=Col(Dark?0x476234:0x819541,Tone*(.97+.08*std::sin(I*.54+J)),0);
                    auto Q=[&](int S,double W,double O){
                        V R=At(S,W+O);
                        if(std::abs(O)>7.) R.Z-=2.1;
                        return R;
                    };
                    Verge.Quad(Q(I,D,L),Q(I+1,E,L),Q(I+1,E,H),Q(I,D,H),Grass);
                }
                if(!(Flags&(32|256))){
                    for(int J=0;J<10;J++){
                        double T=.5+.49*std::sin(179.*I+21.*J);
                        double Shift=.58+1.22*std::pow(.5+.5*std::sin(451.*I+311.*J),2.);
                        V P=FMath::Lerp(At(I,D+Shift*K),At(I+1,E+Shift*K),T);
                        P-=Z*.015;
                        V H=Z*(.045+.11*T);
                        V Blade=Side*.012;
                        Verge.Tri(P-Blade,P+Blade,P+H+F*.064,Col(0x738438,Tone));
                        Verge.Tri(P+Blade,P-Blade,P+H-F*.035,Col(0x80903c,Tone));
                        Verge.Tri(P-F*.014,P+F*.014,P+H*.98+Side*.069,Col(0x97a448,Tone));
                    }
                }
            }
            if(Flags&512)for(double D=-Width+.48;D<Width-.25;D+=.88)
                Strip(D-.235,D+.235,D-.235,D+.235,.018,Col(0xeeeade));
        }
        Roadway.Submit(Root,Ground);Verge.Submit(Root,Ground);
    }
}
