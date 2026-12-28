// Team helmets use the same rigid face frame as the character ornaments.
// Replace the stock shell indices only. Keep the authored chin straps and
// retain the selected glasses except under the integrated time-trial shield.
void BindTeamHelmet(const FDrivMotion& Clip,TArray<FVector>* P,TArray<FVector>* N,
    TArray<FVector2D>* UV,TArray<FColor>* Swatches,TArray<int32>* Faces)
{
    if(Clip.Verts!=23563 || Persona || Helmet<10 || Helmet>18)return;
    const bool Shield=Helmet>=16;
    TArray<int32> Retain;
    Retain.Reserve(Faces[0].Num());
    for(int32 I=0;I<Faces[0].Num();++I)
    {
        if(I>=65718 && I<86898)continue;
        if(Shield && ((I>=63846 && I<65718)||(I>=62358 && I<62574)||(I>=63630 && I<63846)))continue;
        Retain.Add(Faces[0][I]);
    }
    Faces[0]=std::move(Retain);
    Portrait.clear();
    PortraitStart=P[0].Num();
    const int32 Columns[]={0,11,17};
    for(int32 I=0;I<3;++I)PortraitAnchor[I]=int32(Clip.Index(55050+6*(11*22+Columns[I])));
    auto Landmark=[&](int32 I)
    {
        const auto* D=Clip.Samples+9*PortraitAnchor[I];
        return .01*FVector(FDrivMotion::Coord(D),FDrivMotion::Coord(D+2),FDrivMotion::Coord(D+4));
    };
    const FPortraitFrame Frame(Landmark(0),Landmark(1),Landmark(2));
    const int32 Index=Helmet-10;
    struct FTeamShape {double Front,Rear,Width,Rise;uint32 Enamel,Accent,Liner;};
    static constexpr FTeamShape Styles[]={
        {14.5,15.7,10.85,10.89,0xf8fafb,0x525969,0x141b24}, // Prevail
        {14.1,16.4,11.05,11.16,0x9fd5f7,0xf8ffff,0x273d5c}, // Aries
        {14.4,17.5,10.77,10.44,0x424858,0xc1c9d2,0x101725}, // Trenta
        {15.1,17.4,10.62,10.75,0xc1102b,0xffdbc8,0x211421}, // Evade
        {14.4,18.3,10.89,11.18,0xf9f8ef,0x9097a0,0x232732}, // Nirvana
        {14.8,17.2,10.85,10.51,0x283f69,0xcad9e8,0x111923}, // GameChanger
        {20.5,21.2,12.29,12.69,0xffcf15,0x202638,0x131925}, // Aerohead
        {15.3,18.8,11.26,11.88,0x30343d,0xd4d9df,0x161921}, // Bambino
        {17.1,19.1,11.81,11.15,0xf1f5fd,0x535e74,0x101520}  // TT
    };
    const FTeamShape& Form=Styles[Index];
    const FColor Enamel=FSwatch::Colour(Form.Enamel),Accent=FSwatch::Colour(Form.Accent);
    const FColor Liner=FSwatch::Colour(Form.Liner),SlotDark(9,13,20);
    constexpr double HalfTurn=3.141592653589793;
    auto Vertex=[&](FVector V,FColor C)
    {
        V.Y-=1.19;
        UV[0].Add(FVector2D(0.,0.)); Swatches[0].Add(C);
        N[0].Add(FVector::ZeroVector);
        return P[0].Add(V);
    };
    auto Face=[&](int32 A,int32 B,int32 C)
    {
        if(A==B || A==C || B==C)return;
        const FVector M=FVector::CrossProduct(P[0][C]-P[0][A],P[0][B]-P[0][A]);
        if(FVector::DotProduct(M,M)<1.e-13)return;
        for(int32 I:{A,B,C}){Faces[0].Add(I); N[0][I]=N[0][I]+M;}
    };
    auto Quad=[&](int32 A,int32 B,int32 C,int32 D){Face(A,B,C); Face(B,D,C);};

    // U travels from the brow across the crown to the tail. V runs
    // from one temple to the other. A normal offset forms recessed vents.
    auto Dome=[&](double U,double V,double ReliefCm)
    {
        const double C=std::cos(HalfTurn*.5*V);
        const double X=C*std::cos(HalfTurn*U),Y=std::sin(HalfTurn*.5*V);
        const double Z=C*std::sin(HalfTurn*U);
        const double Aft=std::max(0.,-X),Fore=std::max(0.,X);
        const double Tail=(Form.Rear-14.)*Aft*Aft;
        const double Nose=(Form.Front-14.)*Fore*Fore;
        const double LiftTail=(Helmet==16?1.6:Helmet==18?2.2:Helmet==14?1.4:-.85)*Aft*Aft;
        const double Tilt=(Helmet==16?-1.44:.68)*X;
        return FVector(39.5+14.*X-Tail+Nose+ReliefCm*X,
            Y*(Form.Width+ReliefCm+(.16+.22*Shield)*Aft),
            150.94+Tilt+LiftTail+Z*(Form.Rise+ReliefCm));
    };
    auto Intake=[&](double U,double V)
    {
        double Cut=0.;
        auto Slot=[&](double From,double To,double Axis,double W,double Bias=0.)
        {
            if(U<=From || U>=To)return;
            const double T=(U-From)/(To-From),D=T*2.-1.;
            const double End=std::sqrt(Sat(1.-D*D*D*D));
            const double Dist=std::abs(V-Axis-Bias*D);
            Cut=std::max(Cut,Sat((End*W-Dist)*32.));
        };
        switch(Helmet)
        {
            case 10:
                Slot(.026,.84,.115,.077,.013);
                Slot(.045,.586,.356,.102,.048);
                Slot(.048,.286,.602,.056,-.019);
                Slot(.754,.970,.437,.103,-.056);
                Slot(.745,.974,.155,.075,.025);
                break;
            case 11:
                Slot(.037,.307,0.,.225,-.157);
                Slot(.074,.933,.354,.095,-.014);
                Slot(.186,.759,0.,.102);
                Slot(.071,.692,.611,.105,.038);
                Slot(.778,.964,.629,.079,-.045);
                Slot(.856,.98,.089,.082);
                break;
            case 12:
                Slot(.03,.835,.154,.078,.04);
                Slot(.031,.892,.408,.082,.073);
                Slot(.116,.781,.629,.077,.052);
                Slot(.467,.586,0.,.066);
                Slot(.838,.979,.273,.105,.023);
                break;
            case 13:
                Slot(.045,.276,0.,.119);
                Slot(.048,.357,.363,.091,.015);
                Slot(.242,.751,.398,.036,.007);
                Slot(.057,.241,.649,.064);
                Slot(.781,.985,.10,.091);Slot(.794,.985,.33,.097);
                break;
            case 14:
                Slot(.051,.219,.441,.157,.016);
                Slot(.794,.982,.342,.254,-.133);
                Slot(.738,.974,0.,.101);
                break;
            case 15:
                Slot(.053,.587,.322,.089,.025);
                Slot(.043,.176,.331,.248,-.056);
                Slot(.551,.809,0.,.072);
                Slot(.717,.968,.368,.141,.064);
                Slot(.772,.966,.038,.079);
                break;
            case 16: Slot(.077,.126,0.,.087); break;
            case 17:
                for(int32 J=0;J<3;++J) Slot(.168+.092*J,.222+.092*J,.197,.068,.062);
                break;
            case 18: Slot(.221,.362,0.,.074);break;
        }
        return Cut;
    };

    constexpr int32 LengthSteps=76,WidthSteps=72;
    struct FTeamRow { int32 Value[WidthSteps+1]; int32& operator[](int32 I){return Value[I];} };
    std::vector<FTeamRow> Grid(LengthSteps+1);
    for(int32 I=0;I<=LengthSteps;++I)
    for(int32 J=0;J<=WidthSteps;++J)
    {
        if(I && (J==0 || J==WidthSteps)){Grid[I][J]=Grid[0][J];continue;}
        const double U=double(I)/LengthSteps,V=2.*J/WidthSteps-1.,W=std::abs(V);
        const double Cut=Intake(U,W);
        const double Channel=Cut*Cut*(3.-2.*Cut);
        const double Depth=Shield?.37:1.16;
        const double Raise=Helmet==15?.53*Sat((.37-W)*9.):Helmet==10?.17*std::cos(26.*W):0.;
        const FVector Vtx=Dome(U,V,Raise-Depth*Channel);
        FColor Tint=Dim(Enamel,.91+.09*std::sin(HalfTurn*U));
        if(Helmet==11)Tint=Mix(Tint,Accent,.34*Sat(.9-W+U*.45));
        if(Helmet==12)Tint=Mix(Tint,Accent,Sat(1.25-3.*std::abs(W-.286)-U*.55));
        if(Helmet==13)Tint=Mix(Tint,Liner,Sat((U-.82)*11.));
        if(Helmet==15)Tint=Mix(Tint,Liner,.4*Sat((W-.48)*12.));
        if(Helmet==16)Tint=Mix(Tint,Liner,Sat(.5+.87*(29.-Vtx.X+.52*(Vtx.Z-151.))));
        if(Helmet==17)Tint=Mix(Tint,Liner,Sat((W-.635)*8.)*.7);
        if(Helmet==18 && W<.099 && U<.535)Tint=Liner;
        if(Helmet==18)Tint=Mix(Tint,Liner,Sat(.5+.86*(153.-.24*(Vtx.X-38.)-Vtx.Z)));
        // Twin reflective bars on the side of the moulding.
        if(W>.71 && W<.85 && ((I==36 || I==37)||(I>=40 && I<=42)))Tint=Accent;
        if(!Shield && U>.955 && W<.18)Tint=Liner;
        if(Helmet==10 || Helmet==11 || Helmet==15)
        {
            const bool Bridge=Helmet==10?(I%9==0):(I%13==0 || I%13==1);
            if(Bridge && U<.70 && W<.65)Tint=Mix(Tint,FColor(67,77,88),Sat(Cut*3.));
            else Tint=Mix(Tint,SlotDark,Sat(Cut*1.27));
        }
        else Tint=Mix(Tint,SlotDark,Sat(Cut*1.27));
        Grid[I][J]=Vertex(Vtx,Tint);
    }
    for(int32 I=0;I<LengthSteps;++I)
    for(int32 J=0;J<WidthSteps;++J)
        Quad(Grid[I][J],Grid[I+1][J],Grid[I][J+1],Grid[I+1][J+1]);

    // The interrupted trim drops lower behind the ears. On time-trial
    // models the side panels cover the ear and meet the shield at the brow.
    auto Edge=[&](double V,bool Rear)
    {
        const double Side=std::abs(std::sin(HalfTurn*.5*V));
        const double Peak=std::pow(Side,6.);
        if(Helmet==16)return 1.63+5.76*Peak+(Rear?2.1*(1.-Peak):0.);
        if(Helmet==17)return 1.36+7.41*Peak+(Rear?4.6*Side*(1.-Peak):0.);
        if(Helmet==18)return 1.41+8.83*Peak;
        if(Helmet==14)return 1.31+1.1*Peak+(Rear?4.48*Side*(1.-Peak):0.);
        return 1.18+.18*Peak+(Rear?1.35*Side*(1.-Peak):0.);
    };
    constexpr int32 Around=WidthSteps*2;
    int32 Prev[Around],Curr[Around];
    for(int32 K=0;K<=6;++K)
    {
        constexpr double Scale[]={1.,1.008,1.005,.997,.977,.926,.849};
        constexpr double Lower[]={0.,.15,.49,.76,.91,1.,.92};
        for(int32 J=0;J<Around;++J)
        {
            const bool Rear=J>WidthSteps;
            const int32 Col=Rear?Around-J:J;
            const double V=2.*Col/WidthSteps-1.;
            FVector Q=Dome(Rear?1.:0.,V,0.);
            const double D=Edge(V,Rear);
            Q.X=39.5+(Q.X-39.5)*Scale[K];
            Q.Y*=Scale[K];
            Q.Z-=D*Lower[K];
            FColor Color=K>=4?Liner:Enamel;
            if(Helmet==18 || (Helmet==16 && Q.X<29.) || (Helmet==13 && Rear))Color=Liner;
            if(Helmet==11 && K>=2)Color=Liner;
            if(Helmet==14 && K==4)Color=Accent;
            if(K==0)Curr[J]=Grid[Rear?LengthSteps:0][Col];
            else Curr[J]=Vertex(Q,Color);
        }
        for(int32 J=0;K && J<Around;++J)
        {
            const int32 Next=(J+1)%Around;
            Quad(Prev[J],Prev[Next],Curr[J],Curr[Next]);
        }
        for(int32 J=0;J<Around;++J)Prev[J]=Curr[J];
    }
    if(Shield)
    {
        // One curved, opaque mirror for all three time-trial shells.
        constexpr int32 Rows=20;
        std::vector<FTeamRow> LensGrid(Rows+1);
        for(int32 I=0;I<=Rows;++I)
        for(int32 J=0;J<=WidthSteps;++J)
        {
            const double V=2.*J/WidthSteps-1.,W=std::abs(V),T=double(I)/Rows;
            FVector Q=Dome(0.,V,0.);
            const double Side=std::sin(HalfTurn*.5*W);
            const double Top=Q.Z-Edge(V,false)*.64;
            const double Bottom=140.95+2.15*Side+.62*Sat(1.-W*8.);
            Q.Z=Top+(Bottom-Top)*T;
            Q.X=39.5+(Q.X-39.5)*(.982+.016*std::sin(HalfTurn*T)-.056*T*T);
            Q.Y*=.979+.018*std::sin(HalfTurn*T)-.048*T*T;
            const double Glint=.44*std::exp(-Square((V+.28-.048*T)/.094))
                +.15*std::exp(-Square((V-.43)/.054));
            FColor Tint=Mix(FColor(20,36,61),FColor(131,185,207),.16+.60*T+.19*std::cos(4.1*V));
            Tint=Mix(Tint,FColor(230,248,255),Glint+.36*Sat(1.-std::abs(T-.27)*17.));
            if(I==0 || I==Rows || J==0 || J==WidthSteps)Tint=Liner;
            LensGrid[I][J]=Vertex(Q,Tint);
        }
        for(int32 I=0;I<Rows;++I)
        for(int32 J=0;J<WidthSteps;++J)
            Quad(LensGrid[I][J],LensGrid[I][J+1],LensGrid[I+1][J],LensGrid[I+1][J+1]);
    }
    Portrait.reserve(P[0].Num()-PortraitStart);
    for(int32 I=PortraitStart;I<P[0].Num();++I)
    {
        N[0][I]=N[0][I].GetSafeNormal();
        if(N[0][I].IsNearlyZero())N[0][I]=FVector::UpVector;
        Portrait.push_back({Frame.Project(P[0][I]-Frame.Origin),Frame.Project(N[0][I])});
    }
}
void PoseTeamHelmet(TArray<FVector>* P,TArray<FVector>* N) const {PosePortrait(P,N);}

