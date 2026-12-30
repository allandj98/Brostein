// Distant Costa del Sol. The imported strips reach only about 72 m off
// the road. Keep a single landscape in route coordinates for the whole lap,
// shaped around the actual profile, so distant headlands do not move as
// the rider turns. Relief outside the route corridor is illustrative.
namespace DrivAxarquia
{
    static void Horizon(UProceduralMeshComponent* Part,const TArray<FVector>& Path,UMaterialInterface* Paint)
    {
        constexpr int32 NX=324,NY=420,Step=78,X0=-4200,Y0=-18200;
        struct FGuide
        {
            double Dist=1100.,Z=0.;
        };
        TArray<FGuide> Guide;
        Guide.SetNum(NX*NY);
        for(int32 I=0;I<Path.Num();I+=12)
        {
            const FVector P=Path[I]*.01;
            const int32 X=FMath::RoundToInt((P.X-X0)/Step),Y=FMath::RoundToInt((P.Y-Y0)/Step);
            for(int32 J=FMath::Max(0,Y-14);J<=FMath::Min(Y+14,NY-1);++J)
                for(int32 K=FMath::Max(0,X-14);K<=FMath::Min(X+14,NX-1);++K)
                {
                    const double D2=FMath::Square(X0+K*Step-P.X)+FMath::Square(Y0+J*Step-P.Y);
                    FGuide& Ref=Guide[J*NX+K];
                    if(D2<Ref.Dist*Ref.Dist){Ref.Dist=FMath::Sqrt(D2); Ref.Z=P.Z;}
                }
        }

        // Coastal bends west of Torrox and east towards Nerja.
        auto Coast=[](double Y)
        {
            constexpr double Ends[][2]={{-19000.,-1100.},{-9800.,485.},{-8200.,160.},{-6300.,150.},
                {-5100.,-35.},{-3600.,-610.},{-680.,-1680.},{450.,-1160.},{1300.,-1220.},
                {1820.,-640.},{2670.,-575.},{3250.,-70.},{3590.,285.},{3900.,565.},
                {4240.,580.},{4510.,465.},{4800.,362.},{5000.,670.},{5200.,745.},
                {5420.,695.},{6230.,1320.},{9000.,750.},{15000.,1640.}};
            for(int32 I=1;I<int32(UE_ARRAY_COUNT(Ends));++I)
            {
                const auto& A=Ends[I-1];const auto& B=Ends[I];
                if(Y<=B[0]) return FMath::Lerp(A[1],B[1],(Y-A[0])/(B[0]-A[0]));
            }
            return 1640.;
        };
        auto TintAt=[](int32 R,int32 G,int32 B,double Tone){
            return FColor(uint8(FMath::Clamp(R*Tone,0.,255.)),uint8(FMath::Clamp(G*Tone,0.,255.)),
                          uint8(FMath::Clamp(B*Tone,0.,255.)));
        };
        TArray<FVector> Vertices,Normals;
        TArray<int32> Indices;
        TArray<FColor> Colours;
        Vertices.Reserve(2*NX*NY);Colours.Reserve(2*NX*NY);Normals.Reserve(2*NX*NY);
        Indices.Reserve(9*NX*NY);
        auto Add=[&](const FVector& P,FColor C,const FVector& N)
        {
            Vertices.Add(P*100.);
            Colours.Add(C);
            Normals.Add(N);
        };
        auto Quad=[&](int32 A,int32 B,int32 C,int32 D)
        {
            Indices.Append({A,D,C,A,C,B});
        };
        const FVector Up=FVector::UpVector;
        auto Sin=[](double A){return FMath::Sin(A);};
        for(int32 J=0;J<NY;++J)
        {
            const double Y=Y0+J*Step,Line=Coast(Y);
            for(int32 I=0;I<NX;++I)
            {
                const int32 Id=J*NX+I;
                const double X=X0+I*Step,D=X-Line;
                const double Valleys=Sin(.0018*Y+.00049*X+.75*Sin(.0012*X))+.6*Sin(.00331*Y-.0015*X);
                const double Fine=Sin(.0093*X+.0037*Y)*Sin(.0112*Y-.004*X)+.46*Sin(.025*Y+.014*X);
                const double Sierra=FMath::SmoothStep(6900.,16600.,X);
                const double Rough=FMath::SmoothStep(0.,2100.,D);
                const double Natural=D*.051+Rough*(86.*Valleys+16.*Fine)+Sierra*(660.+176.*Valleys+33.*Fine);
                const FGuide& Ref=Guide[Id];
                const double Blend=FMath::SmoothStep(145.,1050.,Ref.Dist);
                const double Local=Ref.Z-37.+FMath::Max(0.,Ref.Dist-120.)*(.085*Valleys+.081*Fine);
                double H=FMath::Lerp(Local,Natural,Blend);
                if(D<0.) H=FMath::Min(H,.08*D-3.);
                else H=FMath::Max(H,FMath::Min(2.,.036*D));
                const bool Rock=H>1080. && Fine+.23*Valleys>-.55;
                const bool Orchard=H<740. && Sin(.0102*X+.0059*Y+Valleys)>-.25;
                const double Tone=.93+.067*Sin(.0145*X-.0022*Y)+.055*Fine+.041*Valleys;
                const FColor C=H<2.1?TintAt(192,158,105,Tone):Rock?TintAt(134,135,130,Tone):
                    Orchard?TintAt(65,103,69,Tone):TintAt(99,126,83,Tone);
                Add(FVector(X,Y,H),C,Up);
                if(I>0 && J>0) Quad(Id-NX-1,Id-NX,Id,Id-1);
            }
        }
        for(int32 J=1;J<NY-1;++J)for(int32 I=1;I<NX-1;++I)
        {
            const int32 Id=J*NX+I;
            Normals[Id]=FVector(Vertices[Id-1].Z-Vertices[Id+1].Z,
                Vertices[Id-NX].Z-Vertices[Id+NX].Z,200.*Step).GetSafeNormal();
        }

        // A continuous sea under the shore, from shallow green to deep blue.
        // Rows follow the coastline so the surf band stays parallel to it.
        constexpr int32 SeaCols=14;
        constexpr double Depths[SeaCols]={-510.,0.,17.,33.,60.,113.,180.,315.,510.,880.,1520.,3950.,8300.,29000.};
        FRandomStream Rand(834817);
        for(int32 J=0;J<=1060;++J)
        {
            const double Y=-24000.+J*40.,Line=Coast(Y);
            for(int32 I=0;I<SeaCols;++I)
            {
                const double D=Depths[I];
                const double Depth=FMath::SmoothStep(18.,520.,D);
                const double Light=.92+.054*Sin(.63*I+.069*Y)+.078*Rand.FRand();
                const int32 Id=Vertices.Num();
                Add(FVector(Line-D,Y,0.),TintAt(48,166-int32(66*Depth),176-int32(33*Depth),Light),Up);
                if(J && I) Quad(Id-SeaCols,Id-SeaCols-1,Id-1,Id);
            }
        }
        // Flecks of foam, sunlight and scattered sailing boats off the coast.
        auto Sail=[&](FVector A,FVector B,FVector C,FColor Colour)
        {
            const int32 Id=Vertices.Num();
            const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
            Add(A,Colour,N);Add(B,Colour,N);Add(C,Colour,N);
            Indices.Append({Id,Id+2,Id+1});
        };
        for(int32 I=0;I<3200;++I)
        {
            const double Y=Rand.FRand()*20500.-12100.,D=Rand.FRand();
            const FVector P(Coast(Y)-17.-870.*D*D,Y,.08);
            const double L=1.+Rand.FRand()*6.;
            Sail(P-FVector(.17*L,L,0.),P+FVector(.03*L,-.42*L,0.),P+FVector(.17*L,L,0.),
                 I%6==0?FColor(204,233,226):FColor(110,184,190));
        }
        for(int32 I=0;I<34;++I)
        {
            const double Y=-12300.+I*565.+Rand.FRand()*310.;
            const FVector P(Coast(Y)-250.-Rand.FRand()*1210.,Y,0.);
            const double L=.75+Rand.FRand()*.76;
            const FVector A=FVector(.28,1.,0.)*(I%2?-L:L),H=Up*L;
            Sail(P-7.*A+H,P,P+7.*A+H,FColor(62,74,105));
            Sail(P+H,P+6.*A+H,P+15.*H,I%4?FColor(254,245,213):FColor(206,88,50));
            Sail(P-5.9*A+H,P-.35*A+H,P+11.*H,FColor(233,231,222));
        }
        Part->SetCastShadow(false);
        Part->SetMaterial(0,Paint);
        Part->CreateMeshSection(0,Vertices,Indices,Normals,TArray<FVector2D>(),Colours,TArray<FProcMeshTangent>(),false);
    }
}
