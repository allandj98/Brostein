// The 1.52 m wheel line is a mesh knot, using exactly the crown from
// ReadData(). Textures restart every 128 m (25 full 5.12 m repeats).
void Asphalt(int32 First,int32 End)
{
    TArray<FVector> V,N;
    TArray<FVector2D> UV,Params;
    TArray<FColor> C;
    TArray<int32> Faces;
    TArray<FProcMeshTangent> Tangents;
    static constexpr double Y[]={-3.42,-3.04,-2.16,-1.52,-.84,0.,.84,1.52,2.16,3.04,3.42};
    constexpr int32 Count=UE_ARRAY_COUNT(Y);
    const int32 Rows=(End-First+6)*Count;
    V.Reserve(Rows);N.Reserve(Rows);UV.Reserve(Rows);Params.Reserve(Rows);
    C.Reserve(Rows);Tangents.Reserve(Rows);Faces.Reserve(Rows*6);
    for(int32 Begin=First;Begin<End;Begin+=64)
    {
        const int32 Last=FMath::Min(End,Begin+64);
        for(int32 I=Begin;I<=Last;++I)
        {
            const int32 K=FMath::Clamp(I,0,P.Num()-1);
            const FVector T=(At(I+1)-At(I-1)).GetSafeNormal();
            const double TunnelLight=ShadeIn(I)*(.42+.18*std::cos(I*Turn/10.));
            const double Patch=.15*std::sin(.07*I)+.075*std::cos(.12*I);
            for(int32 J=0;J<Count;++J)
            {
                const double Y0=Y[J];
                const double Edge=Ease((std::abs(Y0)-3.)/.38);
                const double Sand=GroundPatch(I*.47,Y0*1.8);
                const double Wear=Ease((std::abs(std::abs(Y0)-1.52)-.15)/.56);
                FColor Color=Mix(Paint(0x343b42),Paint(0x696767),.54+Patch-.17*Wear+.18*Sand);
                if(bGravel) Color=Mix(Paint(0x91775b),Paint(0xc8aa82),.12+.21*Wear+.46*Sand+Patch);
                Color=Mix(Color,Paint(0x9d8d77),Edge*.78);
                const int32 A=V.Add(At(I,Y0,-.028*FMath::Square(Y0/3.35)));
                const FVector L=FVector::CrossProduct(T,Across[K]-Up*(.005*Y0)).GetSafeNormal();
                N.Add(L);
                const double Spread=.11*std::sin(I*.31+Y0*.16);
                UV.Emplace((I-Begin)*2./5.12+std::fmod(Begin*2./5.12,1.)+Spread,
                           Y0/5.12+.094*std::cos(I*.117-Y0*.28));
                Params.Emplace(1.,.092*Wear-.04*Sand+.147*TunnelLight-(bGravel?.095:0.));
                C.Add(Shade(Color,1.-TunnelLight));
                Tangents.Emplace(T,false);
                if(I==Last||J+1==Count)continue;
                Faces.Add(A); Faces.Add(A+Count+1); Faces.Add(A+Count);
                Faces.Add(A); Faces.Add(A+1); Faces.Add(A+Count+1);
            }
        }
    }
    auto* Component=Part(215000.f);
    const TArray<FVector2D> Empty;
    Component->CreateMeshSection(0,V,Faces,N,UV,Params,Empty,Empty,C,Tangents,false);
    Component->RegisterComponent();
}

bool Guard(int32 I,int32 Side) const
{
    if(I<=50||I>=P.Num()-34||Tunnel(I))return false;
    if(I<3900)
        return Side*FVector::DotProduct(Across[I],FVector(-.17,-1.,0.))>-.12;
    const double Wave=std::sin(.019*I)+.54*std::cos(.042*I);
    return Wave*Side>.83;
}

void Barrier(int32 I,int32 Side)
{
    const auto Place=[&](int32 K,double Offset,double Z){return At(K,(3.50+Offset)*Side,Z);};
    const auto Beam=[&](double L,double H,double O,double Q,FColor Tint)
    {
        const FVector A=Place(I,O,L), D=Place(I,Q,H);
        const FVector C=Place(I+1,Q,H), E=Place(I+1,O,L);
        if(Side>0)B.Quad(A,E,C,D,Tint);
        else B.Quad(D,C,E,A,Tint);
    };
    Beam(.44,.52,.045,-.04,Paint(0x697680));
    Beam(.52,.59,-.04,.025,Paint(0xb3bdbe));
    Beam(.59,.67,.025,-.04,Paint(0x818c94));
    Beam(.67,.75,-.04,.056,Paint(0xc9c9bd));
    Beam(.75,.44,.06,.06,Paint(0x656f75));
    if(!(I%2))
    {
        const FVector X=Axis(I);
        B.Box(Place(I,.115,.25),FVector(11.,10.,95.),Paint(0x737e85),X);
        if(!(I%10))
        {
            B.Box(Place(I,.105,.795),FVector(5.,10.,15.),Paint(0x242932),X);
            B.Box(Place(I,.105,.81),FVector(6.,7.,7.),Paint(0xffeba5),X);
        }
    }
}

void TurnSign(int32 I,int32 Side)
{
    const FVector A=At(I,Side*3.94,-.24);
    const FVector X=Axis(I),Y=Across[I];
    B.Pole(A-Up*45.,A+Up*210.,4.,3.,Paint(0x718187),5);
    B.Box(A+Up*175.,FVector(6.,85.,86.),Paint(0x131c23),X);
    for(int32 Face : {-1,1})
    {
        const auto Pt=[&](double H,double Z){return A+X*(4.*Face)+Y*(H*Side)+Up*(175.+Z);};
        for(int32 J : {-1,1})
        {
            const FVector U=Pt(-32.,0),V=Pt(-6.,0),W=Pt(28.,J*34.),T=Pt(2.,J*34.);
            if(Side*J*Face>0)B.Quad(U,V,W,T,Paint(0xffd13c));
            else B.Quad(T,W,V,U,Paint(0xffd13c));
        }
    }
}

void Road(int32 First,int32 End)
{
    const int32 Lo=First==0?-10:First, Hi=End==P.Num()-1?End+18:End;
    Asphalt(Lo,Hi);
    const auto Line=[&](int32 I,double L,double W,FColor Tint)
    {
        if(bGravel)return;
        const auto Dot=[&](int32 K,double Y){return At(K,Y,.0075-.028*FMath::Square(Y/3.35));};
        B.Quad(Dot(I,L),Dot(I+1,L),Dot(I+1,L+W),Dot(I,L+W),Tint);
    };
    for(int32 I=Lo;I<Hi;++I)
    {
        const FColor White=Paint(0xe2e0cd,(.94+R()*.06)*(1.-.17*ShadeIn(I)));
        if(Tunnel(I)&&!(I%3))Line(I,-.052,.104,Paint(0xe3af50));
        for(int32 S:{-1,1})
        {
            if(!(I%2)||Tunnel(I)||Guard(I,S))Line(I,S*2.88-.057,.114,White);
            const auto Bank=[&](int32 K,double W,double H)
            {
                const double Wave=GroundPatch(.33*K,.8*S);
                return At(K,S*(W+.18*Wave*Ease((W-3.42)/.6)),H-.13*Wave*Ease((W-3.42)/.85));
            };
            const auto Belt=[&](double W,double Z,double W1,double Z1,FColor Color)
            {
                const FVector A=Bank(I,W,Z),E=Bank(I+1,W,Z);
                const FVector C=Bank(I+1,W1,Z1),D=Bank(I,W1,Z1);
                if(S>0)B.Quad(A,E,C,D,Color);else B.Quad(D,C,E,A,Color);
            };
            const double Patch=GroundPatch(I*.17,2.1*S);
            FColor Earth=Mix(Paint(0x4f6840),Paint(0x9b9d58),Patch);
            if(I>3800)Earth=Mix(Earth,Paint(0xb4955b),.38);
            Earth.A=0;
            FColor Sand=Mix(Paint(0x86755e),Paint(0xb0a48a),Patch);
            Sand.A=8;
            Belt(3.42,-.028*FMath::Square(3.42/3.35),3.77,-.078,Sand);
            Belt(3.77,-.078,4.55,-.125,Earth);
            Belt(4.55,-.125,5.75,-1.7,Shade(Earth,.82));
            Belt(5.75,-1.7,5.81,(I>=Exit&&I<Exit+210)?-8.:-16.,Paint(0x58574c));
            if(I<0||I>=P.Num()-1||Tunnel(I))continue;
            if(Guard(I,S))Barrier(I,S);
            else if(I>130&&I%24==0)
            {
                const FVector A=At(I,S*3.67);
                B.Box(A+Up*23.,FVector(7.,9.,151.),Paint(0xe8e7d8),Axis(I));
                B.Box(A+Up*80.,FVector(8.,10.,22.),Paint(0x202832),Axis(I));
                B.Box(A+Up*80.,FVector(9.,6.,12.),Paint(0xf6de97),Axis(I));
            }
            if(I>16 && I<P.Num()-16 && !(I%6))
            {
                const double Cross=FVector::DotProduct(Axis(I+5)-Axis(I-5),Across[I]);
                if(Cross*S<-.89)TurnSign(I,S);
            }
        }
    }
}

// Close the terrain around the tube with an irregular rock shell. Portal
// rings have both faces for riders approaching the pass from either end.
void Passage(int32 First,int32 End)
{
    const int32 Start=FMath::Max(First,Portal), Stop=FMath::Min(End,Exit);
    if(Start>=Stop)return;
    const auto Shell=[&](int32 I,int32 J,double W)
    {
        const double T=FMath::Clamp((J-1)/10.,0.,1.)*Turn*.5;
        const double Outside=Ease((W-4.)/1.5);
        const double Texture=(.13+1.78*GroundPatch(.28*I,.67*J))*Outside;
        const double Y=-(W+Texture)*std::cos(T);
        const double Z=(J==0||J==12)?-1.8:(2.21+(W+Texture)*.83*std::sin(T));
        return At(I,Y,Z);
    };
    for(int32 I=Start;I<Stop;++I)
    {
        const bool Band=I%13==0||I==Portal||I+1==Exit;
        for(int32 J=0;J<12;++J)
        {
            const double k=.88+.24*GroundPatch(.61*I,.92*J);
            FColor Stone=Paint(Band?0x858982:0x535d63,k);
            if(J==0||J==11)Stone=Paint(Band?0x8e8f84:0x656760,k);
            Stone.A=8;
            const auto Ring=[&](int32 K,int32 U){return Shell(K,U,4.);};
            B.Quad(Ring(I,J+1),Ring(I+1,J+1),Ring(I+1,J),Ring(I,J),Stone);
            B.Quad(Shell(I,J,5.),Shell(I+1,J,5.),Shell(I+1,J+1,5.),Shell(I,J+1,5.),Paint(0x696c64,k));
            for(int32 K:{Portal,Exit})if(I==K || I+1==K)
            {
                const FVector A=Ring(K,J),D=Ring(K,J+1),C=Shell(K,J+1,5.),E=Shell(K,J,5.);
                if(K==Exit)B.Quad(A,D,C,E,Paint(0xa8aa9f));else B.Quad(E,C,D,A,Paint(0xa8aa9f));
                const double Direction=K==Exit?-1.:1.;
                const auto Wing=[&](int32 U,double Depth)
                {
                    const double T=FMath::Clamp((U-1)/10.,0.,1.)*Turn*.5;
                    const double W=11.91+.67*std::cos(U*3.);
                    const double Z=(U==0||U==12)?-4.2:2.+std::sin(T)*(W+1.);
                    return At(K,-W*std::cos(T),Z)+Axis(K)*(Direction*Depth*100.);
                };
                const FVector L=Wing(J,1.4),H=Wing(J+1,1.4),F=Wing(J,11.),G=Wing(J+1,11.);
                FColor Granite=Paint(0x71736a,k);Granite.A=8;
                if(K==Exit)
                {
                    B.Quad(E,C,H,L,Granite); B.Quad(F,L,H,G,Granite);
                }
                else
                {
                    B.Quad(L,H,C,E,Granite); B.Quad(G,H,L,F,Granite);
                }
            }
        }
        for(int32 S:{-1,1})
        {
            const auto Facet=[&](double Y,double H,double Y1,double H1,uint32 Tint)
            {
                const FVector A=At(I,S*Y,H),D=At(I,S*Y1,H1),C=At(I+1,S*Y1,H1),E=At(I+1,S*Y,H);
                if(S>0)B.Quad(A,E,C,D,Paint(Tint));else B.Quad(D,C,E,A,Paint(Tint));
            };
            Facet(3.29,-.18,3.29,.19,0xa1a095);
            Facet(3.29,.19,4.12,.19,0xd1cdbc);
            Facet(3.97,.82,3.97,.94,0xf2c459);
            Facet(3.97,1.01,3.97,1.11,0x292f36);
            if(I%5==0)B.Box(At(I,S*3.92,1.31),FVector(25.,9.,13.),Paint(0xffedba),Axis(I));
        }
        if(!(I%10))
        {
            B.Box(At(I,0.,5.34),FVector(246.,54.,14.),Paint(0x2f4049),Axis(I));
            B.Box(At(I,0.,5.24),FVector(220.,34.,7.),Paint(0xffedc9),Axis(I));
            // Local light pools read in the rock and the reflective bands.
            // Only the lights around the rider contribute to the view.
            auto* Light=NewObject<UPointLightComponent>(Land->GetOwner());
            Light->SetupAttachment(Land);
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocation(At(I,0.,4.92));
            Light->SetCastShadows(false);
            Light->SetAffectTranslucentLighting(false);
            Light->SetAffectReflection(false);
            Light->SetAffectGlobalIllumination(false);
            Light->SetIndirectLightingIntensity(0.f);
            Light->SetVolumetricScatteringIntensity(0.f);
            Light->SetUseInverseSquaredFalloff(true);
            Light->SetIntensityUnits(ELightUnits::Candelas);
            Light->SetLightColor(FLinearColor(1.f,.79f,.53f),true);
            Light->SetIntensity(58900.f);
            Light->SetSourceRadius(67.f);
            Light->SetAttenuationRadius(1175.f);
            Light->SetMaxDrawDistance(15600.f);
            Light->SetMaxDistanceFadeRange(4200.f);
            Light->RegisterComponent();
        }
    }
}
