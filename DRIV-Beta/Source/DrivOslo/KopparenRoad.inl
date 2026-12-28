// Continuous route from the arena to Langliveien and the gravel ascent.
namespace Kopparen
{
struct RoadSection
{
    TArray<FVector> Positions,Normals;
    TArray<FVector2D> UV,Surface;
    TArray<FProcMeshTangent> Tangents;
    TArray<FColor> Colours;
    TArray<int32> Indices;

    void Vertex(const FVector& P,const FVector& T,const FVector& N,FColor Colour,
                double U,double V,double Roughness)
    {
        Positions.Add(P);
        Normals.Add(N);
        Tangents.Emplace(T,false);
        Colours.Add(Colour);
        UV.Emplace(U,V);
        Surface.Emplace(1.,Roughness);
    }
    void Quad(int32 A,int32 B,int32 C,int32 D)
    {
        Indices.Add(A);Indices.Add(B);Indices.Add(C);
        Indices.Add(A);Indices.Add(C);Indices.Add(D);
    }
    void Submit(UProceduralMeshComponent* Land,int32 Section,UMaterialInterface* Material)
    {
        const TArray<FVector2D> Empty;
        Land->CreateMeshSection(Section,Positions,Indices,Normals,UV,Surface,Empty,Empty,Colours,Tangents,false);
        Land->SetMaterial(Section,Material);
    }
};

inline void BuildRoad(UProceduralMeshComponent* Land,const TArray<FVector>& Path)
{
    UMaterialInterface* Ground=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
    UMaterialInterface* Paint=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    // Width fractions include both wheel tracks. The seam is a shared row with
    // separate UVs. Duplicating it prevents a two-metre colour or normal fade.
    constexpr double F[]={-1.,-.94,-.82,-.62,-.53,-.435,-.33,-.19,0.,.19,.33,.435,.53,.62,.82,.94,1.};
    constexpr int32 Columns=UE_ARRAY_COUNT(F);
    const int32 Cut=int32(GravelStart/2.), Last=Path.Num()-1;
    const FVector Up=FVector::UpVector;
    const auto Centre=[&](int32 I)->FVector
    {
        if (I<0) return Path[0]+(Path[1]-Path[0])*I;
        if (I>Last) return Path[Last]+(Path[Last]-Path[Last-1])*(I-Last);
        return Path[I];
    };
    const auto Right=[&](int32 I)->FVector
    {
        return FVector::CrossProduct(Up,Centre(I+1)-Centre(I-1)).GetSafeNormal();
    };
    // A short flare into a rounded gravel turning area. Only the visible
    // shoulder widens, leaving lane offsets and all measured stations intact.
    const auto DeckWidth=[&](double S)
    {
        return HalfWidth(S)+.92*Transition(S,Last*2.-4.,8.);
    };
    const auto Point=[&](int32 I,double Lateral,double Lift)
    {
        return Centre(I)+Right(I)*(100.*Lateral)+Up*(CrownCm(Lateral,DeckWidth(2.*I))+Lift);
    };

    RoadSection Trim;
    FRandomStream Seed(5057);
    for (int32 Part=0;Part<2;++Part)
    {
        RoadSection Deck;
        const bool Gravel=Part==1;
        const int32 First=Gravel?Cut:-8, End=Gravel?Last:Cut;
        const double Repeat=Gravel?9.6:5.12;
        for (int32 Begin=First;Begin<End;Begin+=64)
        {
            const int32 Stop=FMath::Min(End,Begin+64);
            for (int32 I=Begin;I<=Stop;++I)
            {
                const double S=2.*I,W=DeckWidth(S);
                const FVector T=(Centre(I+1)-Centre(I-1)).GetSafeNormal(),R=Right(I);
                const double Shift=Gravel ? .03*FMath::Sin(I*.172) : 0.;
                for (int32 J=0;J<Columns;++J)
                {
                    const double L=F[J]*W;
                    const double Track=FMath::Exp(-FMath::Square((FMath::Abs(F[J]-Shift)-.435)/.185));
                    const double Edge=FMath::SmoothStep(.78,1.,FMath::Abs(F[J]));
                    const double Variation=.035*FMath::Sin(.083*I)+.025*FMath::Cos(.49*I+J*.42);
                    const double Light=1.+Variation+(Gravel?.16:.065)*Track-.25*Edge;
                    const FColor Tint=S<118.?FColor(170,75,61):S<142.?FColor(130,126,117):
                        Gravel?FColor(147,123,96):FColor(74,80,88);
                    const FColor Colour(uint8(Tint.R*Light),uint8(Tint.G*Light),uint8(Tint.B*Light));
                    const FVector N=FVector::CrossProduct(T,R-Up*(.048*F[J]/W)).GetSafeNormal();
                    const int32 A=Deck.Positions.Num();
                    Deck.Vertex(Point(I,L,0.),T,N,Colour,(I-Begin)*2./Repeat+FMath::Frac(2.*Begin/Repeat),
                        L/Repeat,Gravel?.18-.09*Track:.062-.036*Track);
                    if (I<Stop && J+1<Columns) Deck.Quad(A,A+1,A+Columns+1,A+Columns);
                }
                if (I==Stop) continue;
                const double W2=DeckWidth(S+2.);
                // Road markings follow the crown. Borders are a slim solid
                // cross section so hairpins have a visible outer edge.
                const auto Strip=[&](double A,double B,double C,double D,FColor Tint,double Lift)
                {
                    const int32 V=Trim.Positions.Num();
                    const FVector N=FVector::CrossProduct(T,R).GetSafeNormal();
                    for (const FVector& P:{Point(I,A,Lift),Point(I,B,Lift),Point(I+1,D,Lift),Point(I+1,C,Lift)})
                        Trim.Vertex(P,T,N,Tint,0.,0.,0.);
                    Trim.Quad(V,V+1,V+2,V+3);
                };
                for (int32 Side:{-1,1})
                {
                    const int32 V=Trim.Positions.Num();
                    const double Lip=I==Last-1?.18:Gravel?.14+.06*Seed.FRand():.13;
                    const double Drop=S>=7440.?-42.:-14.;
                    const FColor Rim=Gravel?FColor(106,89,70):FColor(61,69,78);
                    for (const FVector& P:{Point(I,Side*W,0.),Point(I,Side*(W+Lip),Drop),
                                           Point(I+1,Side*(W2+Lip),Drop),Point(I+1,Side*W2,0.)})
                        Trim.Vertex(P,T,(Up+R*Side).GetSafeNormal(),Rim,0.,0.,0.);
                    if(Side>0) Trim.Quad(V,V+1,V+2,V+3);
                    else Trim.Quad(V,V+3,V+2,V+1);
                    if(S<118.)
                        Strip(Side*(W-.12)-.03,Side*(W-.12)+.03,
                              Side*(W2-.12)-.03,Side*(W2-.12)+.03,FColor(231,213,171),.35);
                    const double Road=S-Lead;
                    if(Road>=0. && S<TurnOff-9. && (Road<1310. || (I-100)%3==0) && (Road<257. || Road>333.))
                        Strip(Side*(W-.18)-.055,Side*(W-.18)+.055,
                              Side*(W2-.18)-.055,Side*(W2-.18)+.055,FColor(218,221,211),.52);
                }
                if(!Gravel && S>=Lead && S<Lead+1305. && (I-100)%6==0 && (S<Lead+239. || S>Lead+348.))
                    Strip(-.06,.06,-.06,.06,FColor(238,184,65),.53);
                if (!Gravel) continue;
                // A deterministic gravel texture made of embedded, angular
                // stones on top of the coarse normal map. Sparser in wheel ruts.
                for(int32 K=0;K<35;++K)
                {
                    const double F0=Seed.FRand()*1.95-.975;
                    const double U=.02+Seed.FRand()*.96;
                    if (FMath::Abs(FMath::Abs(F0)-.435)<.16 && Seed.FRand()<.7f) continue;
                    const FVector P=FMath::Lerp(Point(I,W*F0,.52),Point(I+1,W2*F0,.52),U);
                    const double A=Seed.FRand()*6.2831853, Size=.8+Seed.FRand()*2.9;
                    const FVector X=(T*FMath::Cos(A)+R*FMath::Sin(A))*Size;
                    const FVector Y=(R*FMath::Cos(A)-T*FMath::Sin(A))*(Size*.72);
                    const FVector N=(Up+X*.13).GetSafeNormal();
                    const int32 V=Trim.Positions.Num();
                    const uint8 Grey=uint8(84+Seed.FRand()*114);
                    const FColor Chip(Grey,Grey-15,Grey-33);
                    for(const FVector& Q:{P-X,P+Y,P+X*.77,P-Y*.53})
                        Trim.Vertex(Q,T,N,Chip,0.,0.,0.);
                    Trim.Quad(V,V+1,V+2,V+3);
                }
            }
        }
        if(Gravel)
        {
            const FVector T=(Centre(Last)-Centre(Last-1)).GetSafeNormal2D();
            const FVector R=Right(Last);
            const double W=DeckWidth(Last*2.);
            const int32 Row=Deck.Positions.Num()-Columns;
            const double U=Deck.UV[Row].X;
            // Join the actual last cross section. The rim slopes into the
            // terrain on the seaward side, even when seen from above.
            for(int32 J=0;J<Columns;++J)
            {
                const double Y=F[J],X=FMath::Sqrt(1.-Y*Y);
                const FVector D=T*X+R*Y;
                const FVector Edge=Point(Last,W*Y,0.)+T*(X*315.)-Up*(X*X*4.);
                // Wrap the shoulder back to the last 18 cm verge strip
                // on both sides, sharing its exact upper and lower edges.
                const double Blend=FMath::SmoothStep(0.,.88,X);
                const double Lip=.18+.36*Blend;
                const double Drop=FMath::Lerp(42.+CrownCm(W,W)-CrownCm(W+.18,W),18.,Blend);
                const double Skirt=Lip+.44*Blend;
                const int32 K=Deck.Positions.Num();
                Deck.Vertex(Edge,T,Up,FColor(124,104,79),U+3.15*X/Repeat,W*Y/Repeat,.18);
                Deck.Vertex(Edge+D*(100.*Lip)-Up*Drop,T,(Up+D*.34).GetSafeNormal(),FColor(104,91,69),
                            U+(3.15+Lip)*X/Repeat,(W+Lip)*Y/Repeat,.22);
                Deck.Vertex(Edge+D*(100.*Skirt)-Up*145.,T,(Up+D*2.).GetSafeNormal(),FColor(80,73,55),
                            U+(3.15+Skirt)*X/Repeat,(W+Skirt)*Y/Repeat,.26);
                if(J==0)continue;
                if(J<Columns-1)Deck.Indices.Append({Row+J-1,Row+J,K});
                if(J>1)Deck.Indices.Append({Row+J-1,K,K-3});
                Deck.Quad(K-3,K,K+1,K-2);
                Deck.Quad(K-2,K+1,K+2,K-1);
            }
        }
        Deck.Submit(Land,Part,Ground?Ground:Paint);
    }
    Trim.Submit(Land,2,Paint);
}
}
