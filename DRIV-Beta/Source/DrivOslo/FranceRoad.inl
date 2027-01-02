// A separate road mesh has real texture coordinates, asphalt normal maps,
// wetness parameters and tangent bases. Overlay cobbles keep their irregular
// joints and polished facets while sharing the same rain transition.
static double Camber(const FNetwork47& N,const TArray<V>& Road,int I){
    const double M=I*2.;
    if(N.At(M).Zone!=TEXT("track"))return 0.;
    const int Last=Road.Num()-1;
    int L=FMath::Max(0,I-4),R=FMath::Min(Last,I+4);
    V D0=(Road[I]-Road[L]).GetSafeNormal2D(),D1=(Road[R]-Road[I]).GetSafeNormal2D();
    double Bend=L==I || R==I?.0:FMath::Clamp((D1-D0).Size2D()*5.6,0.,1.);
    // Limit roll-in on the access lane, then grade up to 15.4 degrees on the turns.
    const double Enter=N.At(FMath::Max(0.,M-16.)).Zone==TEXT("track")?1.:FMath::SmoothStep(.0,16.,M-N.At(M).A);
    return (.018+.257*Bend)*Enter;
}
static double BankZ(double Y,double W,double Grade){
    return (Y-FMath::Min(1.52,.42*W))*Grade;
}
static bool RepeatedTrack(const FNetwork47& N,const TArray<V>& Road,int I){
    // The first 300 m and the final 300 m refer to the same physical track.
    // Both references lie inside the eight 160 m streamed tiles at the finish.
    return I>=250 && Road.Num()-1-I<151 && N.At(2.*I-500.).Zone==TEXT("track")
        && (Road[I]-Road[I-250]).SizeSquared2D()<300.*300.;
}
static void Surface(UProceduralMeshComponent* Dest,const FNetwork47& N,const TArray<V>& Road,int Begin,int End){
    Kopparen::RoadSection Deck;
    Gfx Pavers;
    constexpr int Columns=17;
    const double Offset=std::floor(Begin*2./5.12);
    for(int I=Begin;I<=End;++I){
        const auto& Row=N.At(2.*I+.4);
        const V T=(Road[FMath::Min(I+1,Road.Num()-1)]-Road[FMath::Max(I-1,0)]).GetSafeNormal();
        const V Right=V::CrossProduct(Up,T).GetSafeNormal();
        const double Grade=Camber(N,Road,I);
        const V Normal=V::CrossProduct(T,Right+Up*Grade).GetSafeNormal();
        const double W=N.Half(2.*I);
        const bool Track=Row.Zone==TEXT("track");
        const bool SkipStrip=Track && RepeatedTrack(N,Road,I);
        C Base=Row.Rock?Tone(0x574f48):Row.Gravel?Tone(0xa98e6b):Tone(0xa29889);
        for(int J=0;J<Columns;++J){
            double F=(J-8)/8.,Y=F*W;
            const int Id=Deck.Positions.Num();
            const V Location=Road[I]+Right*(100.*Y)+Up*(100.*BankZ(Y,W,Grade));
            if(!Row.Rock && !Row.Gravel && !Track){
                const auto Surface=DrivAsphalt::Sample(I*2.,Y,W,Offset);
                Deck.Vertex(Location,T,Normal,Surface.Colour,Surface.UV.X,Surface.UV.Y,Surface.Param);
            }else{
                double Wear=1.-FMath::SmoothStep(.09,.52,FMath::Abs(FMath::Abs(Y)-W*.53-.06*std::sin(I*.141)));
                double Edge=FMath::SmoothStep(.77,1.,FMath::Abs(F));
                double L=1.+.034*std::cos(I*.038+Y*.292)+.027*std::sin(I*.118-Y*.92)-.08*Wear-.21*Edge;
                Deck.Vertex(Location,T,Normal,Multiply(Base,L),
                    I*2./5.12-Offset+.07*std::sin(I*.24+Y*.17),Y/5.12+.058*std::cos(I*.21-Y*.108),
                    Row.Rock?.054:.01+.041*Wear);
            }
            if(!SkipStrip && J<Columns-1 && I<End)Deck.Quad(Id,Id+1,Id+1+Columns,Id+Columns);
        }
        if(I<End && Row.Rock){
            const auto F=FrameAt(N,Road,2.*I),F1=FrameAt(N,Road,2.*I+2.);
            DrivFlanders::Polder::PaveStones(Pavers,F,F1,I);
        }
    }
    if(Pavers.I.Num()){
        int Start=Deck.Positions.Num();
        for(int I=0;I<Pavers.P.Num();++I){
            const V Pt=Pavers.P[I],Normal=Pavers.N[I];
            const V T=V::CrossProduct(V(0.,1.,0.),Normal).GetSafeNormal();
            const C Tint=Pavers.Colour[I];
            Deck.Vertex(Pt,T,Normal,Tint,Pt.X/380.,Pt.Y/380.,.128);
        }
        for(int I:Pavers.I)Deck.Indices.Add(Start+I);
    }
    if(Deck.Indices.IsEmpty())Dest->ClearMeshSection(0);
    else Deck.Submit(Dest,0,Dest->GetMaterial(0));
}
static void StadiumEdge(Gfx& G,Frame A,Frame B,int I,double Remaining,bool Fans,double RollA,double RollB){
    // A 15.4 degree concrete banking rises on the right. Keep the ridden
    // stripe at the measured height and roll the bank in through the bend.
    auto AtBank=[](Frame F,double Y,double Grade){
        return F.P+F.Y*Y+Up*BankZ(Y,F.W,Grade);
    };
    const V A0=AtBank(A,A.W,RollA),B0=AtBank(B,B.W,RollB);
    V P=A0+A.Y*.63,Q=B0+B.Y*.63;
    G.Quad(A0,B0,Q,P,Up,Tone(0xa59f98),Tone(0xc7bcb0));
    for(int S:{1,-1}){
        const V L=AtBank(A,(A.W-.15)*S,RollA)+Up*.021,M=AtBank(B,(B.W-.15)*S,RollB)+Up*.021;
        G.Quad(L,M,M-(B.Y+Up*RollB)*(S*.137),L-(A.Y+Up*RollA)*(S*.137),Up,Snow,Snow);
    }
    for(int K=0;K<3;++K){
        const double Shift=K==0?.54:K==1?1.11:3.43;
        const V L=AtBank(A,Shift-A.W,RollA)+Up*.022,M=AtBank(B,Shift-B.W,RollB)+Up*.022;
        const C Paint=K==0?Ink:K==1?Red:BlueFR;
        G.Quad(L,M,M+(B.Y+Up*RollB)*.075,L+(A.Y+Up*RollA)*.075,Up,Paint,Paint);
    }
    const V Field=AtBank(A,-A.W,RollA),Field1=AtBank(B,-B.W,RollB);
    G.Quad(Field,Field1,Field1-B.Y*1.62,Field-A.Y*1.62,Up,Tone(0x498ba4),Tone(0x619bae));
    V TurfA=Field-A.Y*9.8,TurfB=Field1-B.Y*9.8;
    TurfA.Z=TurfB.Z=26.39;
    G.Quad(Field-A.Y*1.62,Field1-B.Y*1.62,TurfB,TurfA,Up,Tone(0x5d8d3c),Tone(0x6b963f));
    G.Tri(TurfA,TurfB,V(2508.42,-19801.45,26.26),Tone(0x6a953d),Up);
    if(Remaining>789. || (Remaining>=298. && Remaining<354.))return; // entry gate on the home straight
    Remaining=FMath::Fmod(Remaining,500.);
    V U=(P+Q)*.5,D=(Q-P)*.502;
    G.Box(U-Up*.38,D,A.Y*.15,Up*1.46,Tone(0xe2dad2));
    if(Fans)Rail(G,P-A.Y*.222,Q-B.Y*.222,-A.Y,I,false);
    const bool Tribune=Remaining<95. || (Remaining>253. && Remaining<345.);
    int Rows=Tribune?12:4;
    for(int J=0;J<Rows;++J){
        V L=U+A.Y*(.68+.816*J)+Up*(.463*J);
        G.Box(L,D,A.Y*.425,Up*.259,J%2?Steel:ZincFR);
        for(int K=-1;K<=1;++K){
            V Seat=L+0.62*D*K+Up*.44;
            if(Fans && (I+J+K)%5!=0){
                const C Kit[]={BlueFR,Snow,Red,Tone(0xd9a335),Tone(0x288576),Slate,Tone(0x91363d)};
                C Suit=Kit[(I*37+J*23+K*17)%7];
                Shaft(G,Seat,Seat+Up*.64,.194,.213,Suit,4,true);
                Shaft(G,Seat+Up*.64,Seat+Up*.924,.135,.112,(J+K)%4?Sand:Tone(0x915c42),5,true);
                Shaft(G,Seat+Up*.892,Seat+Up*1.01,.137,.091,(J+I)%4?Oak:Ink,5,true);
                if((I+J+K)%5==1){
                    for(int S:{-1,1})Beam(G,Seat+Up*.53+A.X*(S*.144),Seat+Up*1.086+A.X*(S*.32)-A.Y*.147,.064,Suit);
                }
            }else G.Box(Seat,A.X*.234,A.Y*.226,Up*.076,Snow);
        }
    }
    V Back=U+A.Y*(.68+.816*(Rows-.5))+Up*(.463*(Rows-.5));
    G.Box(Back-Up*(.234*Rows+2.),D,A.Y*.162,Up*(.234*Rows+2.03),Slate);
    if(Tribune){
        V Roof=U+Up*9.32+A.Y*4.8;
        G.Box(Roof,D,A.Y*6.-Up*.74,Up*.147,Slate);
        G.Box(Roof-A.Y*6.+Up*.74,D,A.Y*.159,Up*.319,BlueFR);
        if(I%5==0)Beam(G,U+A.Y*8.,Roof+A.Y*3.2-Up*.38,.13,Steel);
    }
    if(Remaining<5. || (Remaining>490. && Remaining<510.)){
        V Ctr=Field-A.Y*4.;
        G.Box(Ctr+Up*.5,A.X*1.,A.Y*.21,Up*.52,Snow);
    }
}
static void Tunnel(Gfx& G,Frame A,Frame B,int I){
    C Rock=Tone(0x736b61);
    for(int S:{-1,1}){
        V P=A.P+A.Y*((A.W+.71)*S),Q=B.P+B.Y*((B.W+.71)*S);
        G.Quad(P-Up*.48,Q-Up*.48,Q+Up*3.8,P+Up*3.8,A.Y*(-S),Slate,Rock);
        G.Quad(P-A.Y*(S*.02)+Up*.687,Q-B.Y*(S*.02)+Up*.687,Q-B.Y*(S*.02)+Up*.854,P-A.Y*(S*.02)+Up*.854,A.Y*(-S),CreamFR,CreamFR);
    }
    for(int K=0;K<12;++K){
        auto Q=[](Frame F,int J){double T=J*UE_PI/12.;return F.P+F.Y*((F.W+.71)*std::cos(T))+Up*(3.78+2.82*std::sin(T));};
        G.Quad(Q(A,K),Q(B,K),Q(B,K+1),Q(A,K+1),-Up,Rock,Slate);
    }
    if(I%5==0)G.Box(A.P+Up*6.46,A.X*.45,A.Y*.146,Up*.072,AmberFR);
}
static void Cultures(Gfx& G,V P,V Q,V Y,V Y1,double Limit,int I,bool Lavender,bool Wheat,bool Bloom){
    const C Leaf=Lavender?(Bloom?Tone(0x9372b8):Tone(0x72835d)):Wheat?Tone(0xd5ad59):Tone(0x608438);
    const C Soil=Lavender?Tone(0xa59377):Wheat?Tone(0xaa7b37):Tone(0x9b794b);
    double Step=Lavender?1.21:Wheat?1.17:2.63;
    for(int J=0;J<13;++J){
        double D=2.42+J*Step;
        if(D+Step>Limit)break;
        V A=P+Y*D-Up*.13,B=Q+Y1*D-Up*.13;
        double H=Lavender?.34:Wheat?.43:1.09;
        double W=Step*(Lavender?.34:Wheat?.44:.27);
        G.Quad(A-Y*(Step*.5),B-Y1*(Step*.5),B+Y1*(Step*.5),A+Y*(Step*.5),Up,Soil,Multiply(Soil,.86));
        for(int S:{-1,1})G.Quad(A+Y*(W*S),B+Y1*(W*S),B+Up*H,A+Up*H,Y*S+Up,Multiply(Leaf,.48),Multiply(Leaf,.9+.13*std::cos(1.3*J+I*.3)));
        if(!Lavender && !Wheat && I%6==1)Shaft(G,A,A+Up*1.32,.062,.048,Oak,4,true);
    }
}
static void SnowCut(Gfx& G,V P,V Q,V Y,V Y1){
    auto H=[](V O){return FMath::Clamp(.83+.36*std::sin(O.X*.138+O.Y*.067)+.3*std::sin(O.Y*.08)+.0016*(O.Z-2280.),.16,2.7);};
    V A=P+Y*.72,B=Q+Y1*.72,C0=A+Y*.61+Up*H(A),D=B+Y1*.61+Up*H(B);
    G.Quad(A-Up*.25,B-Up*.25,D,C0,-Y,Tone(0x95a1ab),Tone(0xdbdfde));
    G.Quad(C0,D,D+Y1*2.8-Up*.27,C0+Y*2.8-Up*.27,Up,Snow,Tone(0xe0e6eb));
}
// Weathered outcrops have irregular shoulders and a fractured top. Sink
// adjacent pieces into the same bank so they read as one broken stratum.
static void Granite(Gfx& G,V O,int K,double W,C Dye){
    const V X=Axis(K*.621),Y=ScreenRight(X);
    const double H=W*(.31+.091*(K%7));
    V Cap=O+Up*(H*1.08)+X*(W*.157);
    V Foot[7],Brow[7];
    const double Lean=.13*std::cos(K*1.4),Narrow=.51+.051*(K%7);
    for(int J=0;J<7;++J){
        const double T=J*UE_TWO_PI/7.;
        V Span=(X*std::cos(T)+Y*(Narrow*std::sin(T)))*(W*(.85+.20*std::sin(17.*J+K)));
        Foot[J]=O+Span+Up*(W*(.125*std::sin(3.*T+K)-.22));
        Brow[J]=O+Span*(.62+.174*std::sin(K*T+3.2))+Up*(H*(.754+.19*std::sin(K*.613+J)))+X*(W*Lean);
    }
    for(int J=0;J<7;++J){
        int L=(J+1)%7;
        C Side=Multiply(Dye,.71+.15*std::cos(K+J));
        G.Tri(Brow[J],Brow[L],Cap,Multiply(Dye,.94+.108*std::cos(1.03*K+J)),Up);
        G.Quad(Foot[J],Foot[L],Brow[L],Brow[J],Foot[J]-O,Multiply(Side,.72),Side);
        G.Tri(Foot[J],Foot[L],O-Up*(W*1.24),Multiply(Dye,.49),Foot[J]-O);
    }
}
// Minute irregularities in the branch tips break up the conical skyline.
static void Fir(Gfx& G,V O,double H,int Seed){
    const V Lean=Axis(Seed*.73)*(H*.037),Stem=Up*H+Lean;
    C Leaf=Tone(Seed%4==0?0x335849:Seed%4==1?0x4c693d:Seed%4==2?0x34584d:0x526b39);
    Shaft(G,O-Up*2.9,O+Stem*.89,H*.017,H*.005,Oak,6);
    for(int J=0;J<7;++J){
        double Frac=J/6.,Phase=J*2.39+Seed*.167;
        const double W=H*(.114+.012*(Seed%6))*(1.-.729*Frac);
        V B=O+Stem*(.178+.664*Frac),Tip=B+Up*(H*(.29-.113*Frac));
        C Hue=Multiply(Leaf,.63+.52*Frac);
        V Points[14];
        for(int L=0;L<14;++L){
            V D=Axis(Phase+L*UE_TWO_PI/14.);
            double F=(L%2?.69:1.0)+.12*std::sin(Seed+L*15.3+J*.828);
            Points[L]=B+D*(W*F)+Up*(W*((L%2?.18:-.132)+.137*std::cos(Phase+L*5.3)));
        }
        for(int L=0;L<14;++L){
            V P=Points[L],Q=Points[(L+1)%14];
            G.Tri(P,Q,Tip,Multiply(Hue,L%2?1.03:.92),Up);
            G.Tri(P,Q,B+Up*(W*.24),Multiply(Hue,.59),-Up);
        }
    }
}
