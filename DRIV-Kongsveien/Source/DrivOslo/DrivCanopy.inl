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

    void Foliage(const FVector& Root,double HalfWidth,double Height,double Heading,
                 int32 Tile,FColor Colour,int32 Count,double Wind,
                 const FVector& Sweep=FVector::ZeroVector)
    {
        if (bOmit) return;
        // For a two-plane tree, use the same eight triangles across four
        // directions. The first pair shares the trunk. Shorter angled
        // crowns start on the stem at different heights to interrupt the
        // straight edge visible when looking along either primary plane.
        if (Count==2 && (Tile<3 || Tile==4 || Tile==5))
        {
            const bool SpruceTile=Tile<3;
            for (int32 K=0; K<4; ++K)
            {
                const double Angle=Heading+Circle*.25*(K%2)+(K>1?.79:0.);
                const double Vary=std::sin(Angle*3.19);
                const FVector Dir=Direction(Angle), Cross=Direction(Angle+Circle*.25);
                const double Wide=HalfWidth*(K<2?.97:(SpruceTile?.77:.70))*(1.+.06*Vary);
                const FVector Wing=Dir*Wide;
                const FVector Drift=Cross*(HalfWidth*(K<2?.03:.23)*Vary);
                const double Start=K<2?0.:(SpruceTile?(Tile==1?.31:.23):.37)+.18*(K-2);
                const double End=K<2?1.-(SpruceTile?.075:.012)*K:(SpruceTile?.53:.64)+.18*(K-2);
                const FVector Stem=ZAxis*Height+Sweep;
                const FVector Base=Root+Stem*Start;
                const FVector Top=Root+Stem*End+Drift;
                const FVector Tilt=ZAxis*(Wide*(K<2?.025:.12)*Vary);
                const int32 Which=K<2 || !SpruceTile ? Tile : (Tile+K)%3;
                const double U=(Which%4)*.25+.125,V=(Which/4)*.25;
                const int32 I=P.Num();
                FColor Foot=Tone(Colour,.78+.20*Start), Tip=Tone(Colour,.81+.27*End);
                Foot.A=Byte(255.*Wind*Start); Tip.A=Byte(255.*Wind*End);
                // Crop the empty gutters in T_DrivCanopy. The atlas test
                // checks a transparent border of at least 12 source texels.
                // Use the same coordinate for width, UV and normal slope.
                const double Crop=SpruceTile?.87:(Which==4?.956:.91);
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
        for (int32 J=0; J<Count; ++J)
        {
            const double Angle=Heading+J*(Circle+.23)/(Count*2.);
            const FVector Span=Direction(Angle)*HalfWidth;
            const FVector Across=Direction(Angle+Circle*.25);
            if (Tile>=8)
            {
                Fan(Root-Span,Root+Span,ZAxis*Height+Across*(Height*.12),Tile,Colour,Wind);
                continue;
            }
            // Curve each pair around the central leader. Offset and rescale
            // the wings independently to keep the moving silhouette uneven.
            const double F=std::sin(3.73*Angle);
            const FVector Bend=Across*(HalfWidth*(.33+.12*F));
            const bool Conifer=Tile<3;
            const double Shape=Conifer ? .024 : (Tile==6?.103:.064);
            const FVector Rise=Sweep+ZAxis*(Height*(J==0?1.:1.-Shape*(1.-F)))+
                Across*((Conifer?.055:.16)*HalfWidth*F);
            // Vary the facing of each crown rather than stacking three
            // equally wide upright outlines at exactly the same height.
            const int32 Which=Conifer && J>0 && F<-.30 ? (Tile+1)%3 : Tile;
            const double U=(Which%4)*.25+.125, V=(Which/4)*.25;
            // Both wings have the same colour, wind, UV and normal on
            // their shared stem. Emit that pair once, never once per wing.
            const int32 Stem=P.Num();
            FColor Foot=Tone(Colour,.65), Tip=Tone(Colour,1.05);
            Foot.A=0; Tip.A=Byte(255.*Wind);
            P.Add(Root); P.Add(Root+Rise);
            UV.Emplace(U,V+.248); UV.Emplace(U,V+.002);
            N.Add(ZAxis); N.Add(ZAxis); C.Add(Foot); C.Add(Tip);
            for (int32 K=-1; K<=1; K+=2)
            {
                const FVector Wing=Span*(K*(1.+.14*F))+Bend;
                const double Twist=(Conifer?.137:(Tile==6?.32:.19))*K*std::sin(Heading*5.+K+J);
                const FVector Edge=Root+Wing;
                const FVector NEdge=(ZAxis+Wing.GetSafeNormal()*.72).GetSafeNormal();
                const int32 Base=P.Num();
                P.Add(Edge); P.Add(Edge+Rise+ZAxis*(Twist*HalfWidth));
                N.Add(NEdge); N.Add(NEdge);
                UV.Emplace(U+K*.123,V+.248); UV.Emplace(U+K*.123,V+.002);
                C.Add(Foot); C.Add(Tip);
                Index.Add(Stem); Index.Add(Base+1); Index.Add(Base);
                Index.Add(Stem); Index.Add(Stem+1); Index.Add(Base+1);
            }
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
    Width*=.82+.088*std::sin(Angle*6.19);
    const double Girth=H*(.0087+.0017*std::cos(Angle*2.16));
    const FColor Bark=Tone(Colour(0x6d5541),.68+G.Random()*.35);
    G.Limb(Root-ZAxis*25.,Root+Stem*.36,Girth*1.32,Girth*.81,Bark,7);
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
    // A slim irregular inner crown catches sightlines between the main boughs.
    const double Core=Bare*.91;
    Leaves.Foliage(Root+Stem*Core,Width*.77,H*(1.-Core),Angle,Species,
                   Tone(Tint,.94),2,.58,Lean*(1.-Core));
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
        const double BendOut=.92+.108*std::cos(Heading*2.+Angle)+.117*std::sin(31.*F+Angle);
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
    const double Radius=H*(bBirch?.0081:.0103);
    const FVector Elbow=Root+Stem*.37;
    G.Limb(Root-ZAxis*15.,Elbow,Radius*1.37,Radius*.81,Bark,9);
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
        const double Aspect=.92+.16*std::cos(Heading+Angle)+.18*std::sin(Angle-3.*Heading);
        const double Spread=Width*Aspect*(.56+G.Random()*.24)*(1.-.57*F);
        const FVector Mid=Joint+Axis*(Spread*.53)+ZAxis*(H*(.089+.021*std::sin(Angle+J*3.6)));
        const FVector End=Mid+Axis*(Spread*.47)+ZAxis*(H*(.045+.076*G.Random()));
        G.Limb(Joint,Mid,Radius*(.45-.25*F),.19*Radius,Twig,4);
        G.Limb(Mid,End,Radius*.22,.05*Radius,Twig,3);
        const double Size=Width*(.286+.202*G.Random())*(1.-.243*F);
        const double Lift=Size*(bBirch?1.14:.95);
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
            Leaves.Foliage(Tip,Size*.48,-.74*Lift,Heading+.51,6,
                           Tone(Tint,.84+.29*F),1,.57,Lateral*(Size*.52));
    }
}

