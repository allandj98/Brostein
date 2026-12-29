// Included by DrivAutumn.cpp. Every plant has a fixed orientation in world
// space. Overlapping branch fans produce parallax and perforated shadows as
// the viewpoint changes. Vertex alpha measures flexibility for the wind shader.
struct FLeafLayer
{
    TArray<FVector> P,N;
    bool bOmit=false;
    TArray<FVector2D> UV;
    TArray<FColor> C;
    TArray<int32> Index;

    void Draw(UProceduralMeshComponent* Parent, UMaterialInterface* Material, float Limit)
    {
        if (Index.IsEmpty()) return;
        // Separate components let the renderer cull each short roadside strip
        // independently. All plants in one strip share a single draw section.
        UProceduralMeshComponent* Part=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
        Part->SetupAttachment(Parent);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetMaterial(0,Material);
        Part->SetCullDistance(Limit);
        const TArray<FProcMeshTangent> Tangents;
        Part->CreateMeshSection(0,P,Index,N,UV,C,Tangents,false);
        Part->RegisterComponent();
        P.Reset(); N.Reset(); C.Reset(); UV.Reset(); Index.Reset();
    }

    void Fan(const FVector& A,const FVector& B,const FVector& Rise,int32 Tile,
             FColor Tint,double Wind)
    {
        if (bOmit) return;
        // UV islands include a transparent gutter for texture filtering.
        const double U=(Tile%4)*.25, V=(Tile/4)*.25;
        constexpr double Lo=.002, Hi=.248;
        const FVector Axis=(B-A).GetSafeNormal();
        const FVector Crown=ZAxis*(Tile>=8 && Tile!=11?2.10:1.32);
        const FVector L=(Crown-Axis*.55).GetSafeNormal();
        const FVector R=(Crown+Axis*.55).GetSafeNormal();
        const int32 I=P.Num();
        P.Add(A); P.Add(B); P.Add(B+Rise); P.Add(A+Rise);
        N.Add(L); N.Add(R); N.Add(R); N.Add(L);
        UV.Emplace(U+Lo,V+Hi); UV.Emplace(U+Hi,V+Hi);
        UV.Emplace(U+Hi,V+Lo); UV.Emplace(U+Lo,V+Lo);
        FColor Root=Tone(Tint,.68), Tip=Tone(Tint,1.12);
        Root.A=0; Tip.A=Byte(255.*Wind);
        C.Add(Root); C.Add(Root); C.Add(Tip); C.Add(Tip);
        Index.Add(I); Index.Add(I+2); Index.Add(I+1);
        Index.Add(I); Index.Add(I+3); Index.Add(I+2);
    }

    // A single bent lateral shoot. Endpoints hug the branch axis and
    // the colour and wind gradient run from bole to tip. Atlas tile 3.
    void Bough(const FVector& Joint,const FVector& Tip,const FVector& Plume,FColor Tint)
    {
        if (bOmit) return;
        const int32 I=P.Num();
        const FVector Radial=(Tip-Joint).GetSafeNormal();
        const FVector A=Joint-Radial*(Plume.Size()*.067);
        const FVector B=Tip-ZAxis*(Plume.Size()*.08);
        const FVector BaseNormal=(ZAxis+Radial*.11).GetSafeNormal();
        const FVector TipNormal=(ZAxis+Radial*.39).GetSafeNormal();
        const FVector RootSpread=Plume*.41, TopSpread=Plume*.54;
        P.Add(A-RootSpread); P.Add(A+RootSpread);
        P.Add(B-TopSpread); P.Add(B+TopSpread);
        FColor Root=Tone(Tint,.91), Light=Tone(Tint,1.09);
        Root.A=15; Light.A=112;
        C.Add(Root); C.Add(Root); C.Add(Light); C.Add(Light);
        N.Add(BaseNormal); N.Add(BaseNormal); N.Add(TipNormal); N.Add(TipNormal);
        UV.Emplace(.753,.247); UV.Emplace(.753,.003);
        UV.Emplace(.997,.247); UV.Emplace(.997,.003);
        Index.Add(I); Index.Add(I+1); Index.Add(I+2);
        Index.Add(I+1); Index.Add(I+3); Index.Add(I+2);
    }

    void Spray(const FVector& Root,const FVector& Tip,const FVector& Lift,
               const FVector& Curve,int32 Tile,FColor Tint,double Wind)
    {
        if (bOmit) return;
        // Two articulated spans let the branch droop and curl naturally.
        // The lighter tips turn towards the sky at the end of the stem.
        const int32 Base=P.Num();
        for (int32 K=0; K<3; ++K)
        {
            const double V=(Tile/4)*.25, U=(Tile%4)*.25+.003+.122*K;
            const FVector Centre=Root+(Tip-Root)*(K==0?-.045:.5*K)+(K==1?Curve:FVector::ZeroVector);
            // Constrict the free end around the slender twig. At the root,
            // overlap the joint slightly so the atlas gutter does not form
            // a gap between the stem and its branches.
            const FVector Span=Lift*(K==1?.64:(K==0?.39:.245));
            const FVector N1=(ZAxis+(Tip-Root).GetSafeNormal()*(.14*K)).GetSafeNormal();
            const FVector N2=(N1+Lift.GetSafeNormal()*.19).GetSafeNormal();
            FColor Dark=Tone(Tint,.84+.08*K), Light=Tone(Tint,.95+.092*K);
            Dark.A=Light.A=Byte(K*127.*Wind);
            P.Add(Centre-Span); P.Add(Centre+Span);
            UV.Emplace(U,V+.247); UV.Emplace(U,V+.003);
            N.Add(N1); N.Add(N2); C.Add(Dark); C.Add(Light);
            if (K>0)
            {
                const int32 I=Base+2*K;
                Index.Add(I-2); Index.Add(I-1); Index.Add(I);
                Index.Add(I-1); Index.Add(I+1); Index.Add(I);
            }
        }
    }

    // An individual spray is laid along a real limb. Its two ends have
    // unequal axes and radii, with the free edge turned towards daylight.
    // The stem sits inside the lower atlas margin and shares the branch joint.
    void LeafSpray(const FVector& Root,const FVector& End,const FVector& Cross,
                   double Roll,int32 Tile,FColor Tint,double Wind)
    {
        if (bOmit) return;
        const int32 I=P.Num();
        const FVector Reach=End-Root;
        const FVector Across=Cross.GetSafeNormal();
        const FVector Out=Reach.GetSafeNormal();
        const FVector Foot=Root-Reach*.065;
        const FVector Axis=(Across+Out*(Roll*.37)).GetSafeNormal();
        const FVector Wide=Axis*Cross.Size()*(1.+.18*Roll);
        const FVector Normal=ZAxis*1.48+Out*.37;
        P.Add(Foot-Cross*.83); P.Add(Foot+Cross*.83);
        P.Add(End-Wide-Reach*(Roll*.12)); P.Add(End+Wide+Reach*(Roll*.12));
        N.Add((Normal-Across*.24).GetSafeNormal());
        N.Add((Normal+Across*.24).GetSafeNormal());
        N.Add((Normal-Axis*.55+Out*.26).GetSafeNormal());
        N.Add((Normal+Axis*.55+Out*.26).GetSafeNormal());
        const double U=(Tile%4)*.25;
        UV.Emplace(U+.003,.497); UV.Emplace(U+.247,.497);
        UV.Emplace(U+.003,.253); UV.Emplace(U+.247,.253);
        FColor Inner=Tone(Tint,.79), Edge=Tone(Tint,1.08);
        Inner.A=Byte(13.*Wind); Edge.A=Byte(255.*Wind);
        C.Add(Inner); C.Add(Inner); C.Add(Edge); C.Add(Edge);
        Index.Add(I); Index.Add(I+3); Index.Add(I+1);
        Index.Add(I); Index.Add(I+2); Index.Add(I+3);
    }

    void LeafFork(const FVector& Root,double Radius,double Height,double Yaw,
                  int32 Tile,FColor Tint,int32 Count,double Wind,const FVector& Sweep)
    {
        // Build a loose tapering volume instead of two symmetric folds.
        // Each shoot leaves the same stem at a slightly different height.
        const int32 Shoots=2*Count;
        const bool Bush=Tile==7;
        const FVector Rise=ZAxis*Height+Sweep;
        for (int32 J=0;J<Shoots;++J)
        {
            const double A=Yaw+2.39996*J;
            const double F=std::sin(A*3.173+.7*Yaw);
            const double HeightScale=J==0?1.05:(Bush?.80:.91)+F*.156;
            const FVector Offset=Direction(A)*(Radius*(J==0?.21:.56+.12*F));
            const FVector Spread=Direction(A+1.57)*(Radius*(Bush?.75:.70)*(1.+.16*F));
            const FVector Origin=Root+Rise*(.054*(J%3));
            LeafSpray(Origin,Root+Rise*HeightScale+Offset,Spread,F,Tile,
                      Tone(Tint,.976+.075*F),Wind);
        }
    }

    void CopseCrown(const FVector& Base,const FVector& Stem,double Radius,
                    double Angle,FColor Tint,bool Birch)
    {
        if (bOmit) return;
        const double Height=Stem.Size();
        // The surrounding tree line uses sixteen radial shoots rather
        // than several intersecting silhouettes of an entire birch.
        for (int32 J=0;J<16;++J)
        {
            const double F=J/16., A=Angle+2.39996*J;
            const double Q=std::sin(A*2.67+Angle);
            const double Branch=(Birch?.275:.248)+.48*F+.027*Q;
            const double Reach=Radius*(.70-.37*F)*(.92+.19*Q);
            const FVector End=Base+Stem*(Branch+.236+.021*Q)+Direction(A)*Reach;
            const FVector Width=Direction(A+1.54)*(Radius*(.357-.103*F));
            const FColor Shade=Tone(Tint,.811+.268*F+.105*Q);
            LeafSpray(Base+Stem*Branch,End,Width,Q,6,Shade,.49+.19*F);
            if (Birch && J%4==0)
            {
                const FVector Joint=Base+Stem*Branch;
                const FVector Fork=Joint+(End-Joint)*.74;
                LeafSpray(Fork,Fork+Direction(A+.53)*(Reach*.63)-ZAxis*(Height*.155),
                          Width*.81,-Q,6,Tone(Shade,1.09),.72);
            }
        }
    }

    void Foliage(const FVector& Root,double HalfWidth,double Height,double Heading,
                 int32 Tile,FColor Colour,int32 Count,double Wind,
                 const FVector& Sweep=FVector::ZeroVector)
    {
        if (bOmit) return;
        if (Tile==6 || Tile==7)
        {
            LeafFork(Root,HalfWidth,Height,Heading,Tile,Colour,Count,Wind,Sweep);
            return;
        }
        if (Tile<3)
        {
            // No two surfaces share a straight, full-height intersection.
            // The leader keeps its stem. Two shorter, staggered sprays
            // start inside it and bow outwards, each on its own axis.
            // Wind follows height on the common trunk.
            const FVector Tree=ZAxis*Height+Sweep;
            const double Twist=std::sin(Heading*3.41);
            for (int32 J=0;J<(Count==1?2:3);++J)
            {
                const double Angle=Heading+J*1.083+.114*J*Twist;
                const FVector Axis=Direction(Angle), Across=Direction(Angle+Circle*.25);
                const double Bias=std::sin(Angle*4.73);
                const int32 Kind=J==2?(Tile+1)%3:Tile;
                const double Centre=Kind*.25+.125;
                const double Bottom=J==0?0.:(J==1?.114:.246)+Bias*.039;
                const double Top=J==0?1.:(J==1?.922:.814)+Bias*.041;
                const double Width=HalfWidth*(.96-.064*J+.089*Bias);
                const double Bow=Width*(J==0?.052:(J==1?-.305:.354));
                const int32 Start=P.Num();
                for (int32 K=0;K<3;++K)
                {
                    const double T=K==0?0.:(K==2?1.:.507+.072*Bias);
                    const double Altitude=Bottom+(Top-Bottom)*T;
                    const double Side=K==1?Bow:(K==2?-.18*Bow:0.);
                    const FVector Joint=Root+Tree*Altitude+Across*Side;
                    const double Roll=K==1?.137*Bias:(K==0?.023:-.108*Twist);
                    const FVector Reach=(Axis+ZAxis*Roll+Across*(.133*Bias*T))*(Width*.87);
                    const FVector Normal=ZAxis+Across*(K==1?.12*Bias:.0);
                    FColor ToneAtHeight=Tone(Colour,.907+.216*Altitude+.037*Bias);
                    ToneAtHeight.A=Byte(255.*Wind*Altitude);
                    for (int32 Sign=-1;Sign<=1;Sign+=2)
                    {
                        P.Add(Joint+Reach*double(Sign));
                        UV.Emplace(Centre+Sign*(.123*.87),.248-.246*T);
                        N.Add((Normal+Axis*(Sign*.31)).GetSafeNormal());
                        C.Add(ToneAtHeight);
                    }
                    if (K>0)
                    {
                        const int32 I=Start+2*K;
                        Index.Add(I-2); Index.Add(I+1); Index.Add(I-1);
                        Index.Add(I-2); Index.Add(I); Index.Add(I+1);
                    }
                }
            }
            return;
        }
        // For a two-plane tree, use the same eight triangles across four
        // directions. The first pair shares the trunk. Shorter angled
        // crowns start on the stem at different heights to interrupt the
        // straight edge visible when looking along either primary plane.
        if (Tile==4 || Tile==5)
        {

            for (int32 K=0; K<4; ++K)
            {
                const double Angle=Heading+Circle*.25*(K%2)+(K>1?.79:0.);
                const double Vary=std::sin(Angle*3.19);
                const FVector Dir=Direction(Angle), Cross=Direction(Angle+Circle*.25);
                const double Wide=HalfWidth*(K<2?.97:.70)*(1.+.06*Vary);
                const FVector Wing=Dir*Wide;
                const FVector Drift=Cross*(HalfWidth*(K<2?.03:.23)*Vary);
                const double Start=K<2?0.:.37+.18*(K-2);
                const double End=K<2?1.-.012*K:.64+.18*(K-2);
                const FVector Stem=ZAxis*Height+Sweep;
                const FVector Base=Root+Stem*Start;
                const FVector Top=Root+Stem*End+Drift;
                const FVector Tilt=ZAxis*(Wide*(K<2?.025:.12)*Vary);
                const int32 Which=Tile;
                const double U=(Which%4)*.25+.125,V=(Which/4)*.25;
                const int32 I=P.Num();
                FColor Foot=Tone(Colour,.78+.20*Start), Tip=Tone(Colour,.81+.27*End);
                Foot.A=Byte(255.*Wind*Start); Tip.A=Byte(255.*Wind*End);
                // Crop the empty gutters in T_DrivCanopy. The atlas test
                // checks a transparent border of at least 12 source texels.
                // Use the same coordinate for width, UV and normal slope.
                const double Crop=Which==4?.956:.91;
                for(int32 L=-1;L<=1;L+=2)
                {
                    const double Q=Crop*L;
                    const FVector Edge=(ZAxis+Dir*(.51*Q)).GetSafeNormal();
                    P.Add(Base+(Wing+Tilt)*Q);
                    P.Add(Top+(Wing-Tilt+Cross*(Wide*(K<2?.045:.33)))*Q);
                    UV.Emplace(U+.123*Q,V+.248); UV.Emplace(U+.123*Q,V+.002);
                    N.Add(Edge); N.Add(Edge); C.Add(Foot); C.Add(Tip);
                }
                Index.Add(I); Index.Add(I+3); Index.Add(I+2);
                Index.Add(I); Index.Add(I+1); Index.Add(I+3);
            }
            return;
        }
        // Herbaceous tiles have individual, naturally anchored roots.
        // Vary inclination around the clump instead of an aligned cross.
        for (int32 J=0; J<Count; ++J)
        {
            const double Angle=Heading+J*(Circle+.23)/(Count*2.);
            const FVector Span=Direction(Angle)*HalfWidth;
            const FVector Across=Direction(Angle+Circle*.25);
            const double Scale=J==0?1.:.87+.16*std::sin(Angle*2.9);
            Fan(Root-Span,Root+Span,ZAxis*(Height*Scale)+Across*(Height*.12),Tile,Colour,Wind);
        }
    }
};

static void Spruce(FAutumn& G,FLeafLayer& Leaves,const FVector& Root,
                   double H,double Width,double Angle,FColor Tint,int32 Species)
{
    const FVector Lean=Direction(Angle)*(.025*H);
    const FVector Stem=ZAxis*H+Lean;
    // Tall spruce in a stand shed their shaded lower boughs. The top of
    // the slim inner crown coincides with the leader, never the ground.
    const double Bare=(Species==2?.256:(Species==1?.378:.321))+.045*std::sin(Angle*4.23);
    Width*=.892+.121*std::sin(Angle*6.19);
    const double Girth=H*(.0087+.0017*std::cos(Angle*2.16));
    const FColor Bark=Tone(Colour(0x6d5541),.68+G.Random()*.35);
    G.Bole(Root,Root+Stem*.36,Girth,Bark,Angle);
    G.Limb(Root+Stem*.358,Root+Stem*.99,Girth*.83,H*.00085,Tone(Bark,.84),5);
    // Short, broken snags are concentrated below the live crown.
    for(int32 J=0;J<5;++J)
    {
        const double V=J*.149+.211;
        const FVector Start=Root+Stem*(Bare*V);
        const FVector Twig=Direction(Angle+2.4*J)-ZAxis*(.12+.28*std::cos(Angle+J));
        const double Reach=Girth*(1.75+V*(3.98+1.39*std::sin(Angle*5.+J)));
        G.Limb(Start,Start+Twig*Reach,Girth*.217,1.15,Tone(Bark,.75),3);
    }
    // Restrict the compact leader to the last few years of growth. The
    // majority of the visible crown consists of independent 3D whorls.
    const double Core=.692+.044*std::sin(Angle*3.3);
    Leaves.Foliage(Root+Stem*Core,Width*.352,H*(1.-Core),Angle,Species,
                   Tone(Tint,1.07),1,.58,Lean*(1.-Core));
    const int32 Count=G.Stream.RandRange(58,77);
    for (int32 I=0; I<Count; ++I)
    {
        const double F=(I+G.Random())/Count;
        // Annual branch whorls with distinct pools of shade between them.
        const double Tier=std::floor(F*14.);
        const double Local=(Tier+.22+.50*(14.*F-Tier))/14.;
        const double T=Bare+(1.-Bare)*Local;
        const double Heading=Angle+I*2.399963+G.Random()*.38;
        const FVector Axis=Direction(Heading), Cross=Direction(Heading+Circle*.25);
        const double BendOut=.93+.119*std::cos(Heading*2.+Angle)+.182*std::sin(31.*F+Angle);
        const double R=Width*BendOut*(.69+G.Random()*.44)*(.043+.956*std::pow(1.-F,.71));
        const FVector A=Root+Stem*T;
        const FVector B=A+Axis*R+ZAxis*(R*(-.58+.63*F+.24*G.Random()));
        const double Flex=.32+.5*F;
        const FColor Variant=Tone(Tint,(.88+.26*F)*(.91+.22*G.Random()));
        const FVector UpFan=(ZAxis+Cross*((G.Random()-.5)*1.46))*(R*.68);
        const double Bend=G.Random()-.5;
        const FVector Curve=(Cross*(.28*Bend)-ZAxis*(.023+.041*F))*R;
        if (I%4!=1)
            Leaves.Spray(A,B,UpFan,Curve,3,Variant,Flex);
        else
        {
            const FVector SideTip=B+Cross*(R*.47*Bend)-ZAxis*(R*.065);
            const FVector SideLift=(ZAxis*.39+Cross*(Bend>0.?.55:-.55))*R;
            Leaves.Spray(A,SideTip,SideLift,Curve,11,Variant,Flex);
        }
        // Narrow sprays on the sides of lower branches make their ends
        // read as divided twigs from the road instead of solid wings.
        if (F<.69 && I%2==0)
        {
            const double Sign=I%4==0?1.:-1.;
            const FVector Joint=A+(B-A)*.46+Curve*.94;
            const FVector Split=A+(B-A)*.86+Cross*(Sign*R*.244)-ZAxis*(.24*R);
            Leaves.Spray(Joint,Split,(ZAxis*.35+Cross*(Sign*.17))*R,
                         Curve*.22,3,Tone(Variant,1.09),Flex);
        }
        if (I%3==0 && F<.86)
        {
            const double Shift=I%2==0?1.:-1.;
            const FVector Fork=A+(B-A)*.33+Curve*.64;
            const FVector Hanging=A+(B-A)*.786-Cross*(Shift*R*.27)-ZAxis*(R*.23);
            Leaves.Bough(Fork,Hanging,(ZAxis*.48-Cross*(Shift*.27))*R,Tone(Variant,1.05));
        }
        if (F<.52 && I%4==0)
            G.Limb(A,A+(B-A)*.68,.021*R,.004*R,Bark,3);
    }
}

static void Broadleaf(FAutumn& G,FLeafLayer& Leaves,const FVector& Root,
                      double H,double Width,double Angle,FColor Tint,bool bBirch)
{
    const FVector Lean=Direction(Angle)*(H*.057), Stem=ZAxis*H+Lean;
    const FColor Bark=Colour(bBirch?0xc5beb0:0x634837);
    const FColor Twig=Colour(bBirch?0x776756:0x524136);
    // Avoid round stamped crowns: use smaller sprays, a tall exposed
    // bole and a strong windward/leeward difference for each individual.
    Width*=.875+.096*std::cos(Angle*2.3);
    const double Radius=H*(bBirch?.0078:.0098);
    const FVector Elbow=Root+Stem*.37;
    G.Bole(Root,Elbow,Radius,Bark,Angle);
    G.Limb(Elbow,Root+Stem*.93,Radius*.84,Radius*.07,Twig,7);
    if (bBirch)
    {
        for (int32 K=0; K<17; ++K)
        {
            const double T=.13+.84*G.Random(), A=Angle+K*2.4;
            const FVector P=Root+Stem*(T*.37)+Direction(A)*(Radius*(1.34-.48*T));
            const FVector Side=Direction(A+Circle*.25)*(Radius*(.20+.48*G.Random()));
            G.Tri(P-Side,P+Side,P+ZAxis*(Radius*.33),Twig,Twig);
        }
    }
    const int32 Count=G.Stream.RandRange(10,14);
    for (int32 J=0; J<Count; ++J)
    {
        const double F=double(J)/Count, T=.31+.455*F+.039*std::sin(J*5.68+Angle);
        const double Heading=Angle+J*2.4+.246*std::sin(J*1.48+Angle);
        const FVector Axis=Direction(Heading);
        const FVector Joint=Root+Stem*T;
        const double Aspect=1.08+.20*std::cos(Heading+Angle)+.19*std::sin(Angle-3.*Heading);
        const double Spread=Width*Aspect*(.56+G.Random()*.24)*(1.-.57*F);
        const FVector Mid=Joint+Axis*(Spread*.53)+ZAxis*(H*(.089+.021*std::sin(Angle+J*3.6)));
        const FVector End=Mid+Axis*(Spread*.47)+ZAxis*(H*(.045+.076*G.Random()));
        G.Limb(Joint,Mid,Radius*(.45-.25*F),.19*Radius,Twig,4);
        G.Limb(Mid,End,Radius*.22,.05*Radius,Twig,3);
        const double Size=Width*(.245+.199*G.Random())*(1.-.162*F);
        const double Lift=Size*(bBirch?.98:.82);
        // Tile 6 includes the terminal twig. Grow it from the actual
        // fork, instead of stamping a vertical cut stem below the leaves.
        const FVector Start=Joint+(Mid-Joint)*.72;
        const FVector Reach=End-Start;
        Leaves.Foliage(Start,Size,Reach.Z+Lift,Heading,6,
                       Tone(Tint,.68+.28*F+G.Random()*.22),2,.37+.39*F,
                       Axis*(Spread*.62));
        const FVector Tip=Mid+Direction(Heading+1.38)*(.87*Size)+ZAxis*(.37*Lift);
        G.Limb(Mid,Tip,Radius*.18,Radius*.051,Twig,3);
        const FVector Lateral=Direction(Heading+1.38);
        Leaves.Foliage(Mid,Size*.65,Lift*1.18,Heading+.86,6,
                       Tone(Tint,.75+.29*F+G.Random()*.20),2,.32+.39*F,
                       Lateral*(.98*Size));
        // Small descending sprays hang from the ends of the outer birch
        // limbs. The stem starts on the limb even on the downward cards.
        if (J%2==0 && (bBirch || F<.74))
            Leaves.Foliage(Tip,Size*.56,-1.16*Lift,Heading+.51,6,
                           Tone(Tint,.84+.29*F),1,.57,Lateral*(Size*.52));
    }
}
