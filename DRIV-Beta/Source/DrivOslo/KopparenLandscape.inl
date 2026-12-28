// Static Fosen survey and the short fictional ride out of the ice arena.
// World positions are centimetres. S in FScene always starts at Langliveien.
namespace Fosen
{
struct FFootprint
{
    FVector P,Axis;
    double L,B,H,S,Side;
};
struct FTree
{
    FVector P;
    double H,S,Side,Distance;
};

struct FScene
{
    FBatch& Batch;
    TArray<FVector> Path;
    TArray<FFootprint> Houses;
    TArray<FTree> Trees;
    TArray<FVector> Vertices;
    TArray<int32> Faces;
    TMap<FIntPoint,TArray<int32>> Grid;

    explicit FScene(FBatch& B,const TArray<FVector>& Course) : Batch(B)
    {
        Path.Append(Course.GetData()+100,Course.Num()-100);
    }
    FVector Centre(double S) const
    {
        const double U=FMath::Clamp(S*.5,0.,double(Path.Num()-1));
        const int32 I=FMath::Min(int32(U),Path.Num()-2);
        return FMath::Lerp(Path[I],Path[I+1],U-I);
    }
    FVector ForwardAt(double S) const {return (Centre(S+1.)-Centre(S-1.)).GetSafeNormal2D();}
    FVector Right(double S) const {return FVector::CrossProduct(Up,ForwardAt(S));}
    static FIntPoint Cell(FVector P){return FIntPoint(FMath::FloorToInt32(P.X/2000.),FMath::FloorToInt32(P.Y/2000.));}

    FVector Surface(FVector P) const
    {
        const auto* Bin=Grid.Find(Cell(P));
        if(Bin) for(int32 I:*Bin)
        {
            const FVector& A=Vertices[Faces[I]];
            const FVector U=Vertices[Faces[I+1]]-A,V=Vertices[Faces[I+2]]-A,D=P-A;
            const double Det=U.X*V.Y-U.Y*V.X;
            if(Det<=0.)continue;
            const double X=(D.X*V.Y-D.Y*V.X)/Det, Y=(D.Y*U.X-D.X*U.Y)/Det;
            if(X>=-.00001 && Y>=-.00001 && X+Y<=1.00001)
            {
                P.Z=A.Z+X*U.Z+Y*V.Z;
                return P;
            }
        }
        return P;
    }
    FVector Ground(double S,double Side) const { return Surface(Centre(S)+Right(S)*(Side*100.)); }
    double Clearance(FVector P) const
    {
        double Best=1.e20;
        for(const FVector& V:Path)Best=FMath::Min(Best,(P-V).SizeSquared2D());
        return std::sqrt(Best)*.01;
    }

    static FColor Sea(double X,double Y,double Depth)
    {
        const double Wind=GroundPatch(.0013*X+.0009*Y,.0047*Y-.0026*X);
        const double Chop=GroundPatch(.003*X,.022*Y+.004*X);
        const double Shoal=1.-Ease((Depth-5.)/195.);
        const FColor Foam=Mix(Paint(0x3c918e),Paint(0x7bb6a8),Wind*.72+Chop*.23);
        const FColor Fjord=Mix(Paint(0x174168),Paint(0x257699),.17+.65*Wind+.18*Chop);
        return Shade(Mix(Fjord,Foam,Shoal*.78),.87+.16*Wind+.12*Chop);
    }

    static FColor Earth(FVector P,double D,double Station,double Flat)
    {
        const double X=P.X*.01,Y=P.Y*.01,Z=P.Z*.01;
        const double A=GroundPatch(X*.071,Y*.071),B=GroundPatch(X*.012,Y*.012);
        const double Rock=Ease((Z-186.+100.*(A-.5))/180.);
        const double Meadow=Ease((Flat-.87)/.115);
        const bool Urban=Station<850. && D<72.;
        FColor Tint=Mix(Paint(0x425934),Paint(0x809446),Meadow*(.45+B*.55));
        if(D>250.) Tint=Mix(Tint,Paint(0x3a583e),.55*B);
        if(Urban && (D<8. || (B>.57 && D<45.))) Tint=Mix(Paint(0x797b72),Paint(0x9c9c87),A);
        if(Station<60. && D<18.) Tint=Paint(0x858580);
        if(D>360.)
        {
            // Distant forests are shaded in masses. Large, low-frequency
            // variation keeps headlands legible in the sea haze.
            const double Grove=GroundPatch(X*.0024,Y*.0038);
            Tint=Mix(Paint(0x243f36),Paint(0x65813d),Ease((Grove-.27)/.47)*Meadow);
            Tint=Mix(Tint,Paint(0x9e9d61),Meadow*Ease((Grove-.54)/.34)*.76);
        }
        const double Grain=GroundPatch(X*.24+Y*.13,Y*.55-X*.38);
        const double Seam=GroundPatch(X*.037+Y*.026,Y*.38-X*.32);
        const double Scar=Ease((Seam*.42+A*.39+B*.45-.48)*3.3);
        const FColor Heather=Mix(Paint(0x525428),Paint(0x997441),Grain*.5+.5*A);
        const FColor Granite=Mix(Paint(0x54575a),Paint(0xaaa59b),.38*A+.24*B+.38*Grain);
        Tint=Mix(Tint,Heather,Rock*.92);
        Tint=Mix(Tint,Granite,FMath::Max(1.-Ease((Flat-.60)/.34),Rock*Scar));
        if(Z>255.)Tint=Shade(Tint,.74+.32*Grain+.24*Seam);
        if(Z<1.2)Tint=Mix(Paint(0xab9e82),Tint,Ease((Z-.15)/1.05));
        const double Width=Station<1320.?3.5:Station<4208.?2.55:Station<4472.?2.21:1.85;
        Tint=Mix(Tint,Station<4472.?Paint(0x847e6b):Paint(0x96846f),1.-Ease((D-Width-.17)/1.16));
        return Shade(Tint,.80+.24*A+.16*GroundPatch(X*.83,Y*.84));
    }

    bool Read()
    {
        TArray<uint8> Data;
        FString File=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/kopparen-land.bin");
        if(!FPaths::FileExists(File))File=FPaths::ProjectContentDir()/TEXT("DrivData/kopparen-land.bin");
        if(!FFileHelper::LoadFileToArray(Data,*File) || Data.Num()<20)return false;
        int32 Header[5];
        FMemory::Memcpy(Header,Data.GetData(),20);
        const int32 N=Header[1],F=Header[2],L=Header[3],K=Header[4];
        if(Header[0]!=0x314e5346 || N<=0 || N>350000 || F<=0 || F>MaxTriangles ||
            L<0 || L>5000 || K<0 || K>40000 || Data.Num()!=20+N*20+F*12+L*36+K*24)return false;
        const uint8* Ptr=Data.GetData()+20;
        TArray<FVector2D> Map;
        for(int32 I=0;I<N;++I)
        {
            float V[5];FMemory::Memcpy(V,Ptr,sizeof V);Ptr+=sizeof V;
            for(float A:V) if(!FMath::IsFinite(A) || std::abs(A)>60000.)return false;
            Vertices.Emplace(100.*V[0],100.*V[1],100.*V[2]);
            Map.Emplace(V[3],V[4]);
        }
        Faces.SetNumUninitialized(3*F);
        FMemory::Memcpy(Faces.GetData(),Ptr,F*12);
        Ptr+=F*12;
        Batch.Points=Vertices;
        Batch.Normals.Init(FVector::ZeroVector,N);
        for(int32 I=0;I<Faces.Num();I+=3)
        {
            const int32 A=Faces[I],B=Faces[I+1],C=Faces[I+2];
            if(!Vertices.IsValidIndex(A)||!Vertices.IsValidIndex(B)||!Vertices.IsValidIndex(C))return false;
            const FVector Normal=FVector::CrossProduct(Vertices[B]-Vertices[A],Vertices[C]-Vertices[A]).GetSafeNormal();
            Batch.Normals[A]+=Normal;Batch.Normals[B]+=Normal;Batch.Normals[C]+=Normal;
            Batch.Face(A,B,C);
            if(FMath::Min3(Map[A].X,Map[B].X,Map[C].X)>360.)continue;
            const auto U=Cell(Vertices[A]),V=Cell(Vertices[B]),W=Cell(Vertices[C]);
            const int32 X0=FMath::Min3(U.X,V.X,W.X),X1=FMath::Max3(U.X,V.X,W.X);
            const int32 Y0=FMath::Min3(U.Y,V.Y,W.Y),Y1=FMath::Max3(U.Y,V.Y,W.Y);
            if(X1-X0>12 || Y1-Y0>12)return false;
            for(int32 X=X0;X<=X1;++X)for(int32 Y=Y0;Y<=Y1;++Y)Grid.FindOrAdd(FIntPoint(X,Y)).Add(I);
        }
        for(int32 I=0;I<N;++I)
        {
            Batch.Normals[I].Normalize();
            if(Map[I].Y<0.)
            {
                // Only the rendered sheet moves to sea level. Keep the
                // surveyed bottom in Vertices, used to ground nearby props.
                FVector& P=Batch.Points[I];
                P.Z=2.8;
                Batch.Normals[I]=Up;
                Batch.Colors.Add(Sea(P.X*.01,P.Y*.01,-Map[I].Y));
                continue;
            }
            FColor Soil=Earth(Vertices[I],Map[I].X,Map[I].Y,Batch.Normals[I].Z);
            Soil.A=0;
            Batch.Colors.Add(Soil);
        }
        for(int32 I=0;I<L;++I)
        {
            float V[9];FMemory::Memcpy(V,Ptr,sizeof V);Ptr+=sizeof V;
            for(float A:V)if(!FMath::IsFinite(A)||std::abs(A)>12000.)return false;
            Houses.Add(FFootprint{Surface(FVector(100.*V[0],100.*V[1],0.)),FVector(V[2],V[3],0.).GetSafeNormal(),V[4],V[5],V[6],V[7],V[8]});
        }
        for(int32 I=0;I<K;++I)
        {
            float V[6];FMemory::Memcpy(V,Ptr,sizeof V);Ptr+=sizeof V;
            for(float A:V)if(!FMath::IsFinite(A)||std::abs(A)>12000.)return false;
            Trees.Add(FTree{Surface(FVector(100.*V[0],100.*V[1],0.)),V[2],V[3],V[4],V[5]});
        }
        return true;
    }
};

#include "KopparenStart.inl"
#include "KopparenRace.inl"
#include "KopparenHouses.inl"
#include "KopparenDetails.inl"
#include "KopparenStreets.inl"
#include "KopparenRock.inl"
#include "KopparenHeath.inl"

static void Crossing(const FScene& W)
{
    FBatch& B=W.Batch;
    const FVector T=W.ForwardAt(0.),R=W.Right(0.);
    FVector O=W.Centre(0.)+T*1000.+R*6900.;
    O.Z=854.;
    const auto Point=[&](double X,double Y,double Z){return O+T*(100.*X)+R*(100.*Y)+Up*(100.*Z);};
    const FColor Steel=Paint(0x324b59),Silver=Paint(0xa4b9be),Wood=Paint(0xc69254);
    // The bridge edge stays clear of both lanes, also on the return.
    B.Box(Point(-64.,-48.5,-.23),FVector(1650.,405.,33.),Steel,R);
    for(double D:{-1.,1.})
    {
        const double X=-64.+1.86*D;
        B.Box(Point(X,-48.5,-.045),FVector(1650.,46.,12.),Silver,R);
        B.Box(Point(X,-48.5,-.38),FVector(1650.,24.,34.),Steel,R);
        for(double Y:{-42.,-55.})
        {
            B.Box(Point(X,Y,-2.5),FVector(66.,55.,465.),Paint(0x938f83),T);
            B.Box(Point(X,Y,-.65),FVector(107.,76.,45.),Paint(0xbcbcb3),T);
        }
        for(int32 J=0;J<=12;++J)
        {
            const double Y=-40.25-J*1.375;
            B.Box(Point(X,Y,.59),FVector(8.,9.,128.),Steel,R);
            if(J==12)continue;
            for(int32 K=1;K<7;++K)
                B.Box(Point(X,Y-K*1.375/7.,.57),FVector(2.5,2.5,94.),Silver,R);
        }
        for(double Z:{.12,1.03})B.Box(Point(X,-48.5,Z),FVector(1650.,6.,7.),Steel,R);
        B.Box(Point(X,-48.5,1.19),FVector(1664.,13.,10.),Wood,R);
    }
    // Concrete abutments and the paved pedestrian crossing under the deck.
    for(double Y:{-41.1,-55.9})
    {
        B.Box(Point(-64.,Y,-2.30),FVector(465.,125.,395.),Paint(0x92948f),T);
        B.Box(Point(-64.,Y,-.34),FVector(486.,132.,35.),Paint(0xababa1),T);
    }
    for(int32 J=0;J<32;++J)
    {
        const double X=-80.+J;
        const auto V=[&](double U,double A){return W.Surface(Point(U,-48.5+A,0.))+Up*6.;};
        B.Quad(V(X,-1.43),V(X+1.,-1.43),V(X+1.,1.43),V(X,1.43),Paint(0x777878));
    }
}

static void Lamps(const FScene& W,UProceduralMeshComponent* Mesh)
{
    const FVector T=W.ForwardAt(0.),R=W.Right(0.);
    for(double X:{-70.,-42.,-14.,14.,42.,70.})for(double Y:{-25.,22.})
    {
        UPointLightComponent* Lamp=NewObject<UPointLightComponent>(Mesh->GetOwner());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetCastShadows(false);
        Lamp->SetAttenuationRadius(2500.f);
        Lamp->SetLightColor(FLinearColor(.90f,.958f,1.f));
        Lamp->SetIntensity(320000.f);
        Lamp->SetWorldLocation(W.Centre(0.)+T*(100.*(10.+X))+R*(100.*(69.+Y))+Up*1060.);
        Lamp->RegisterComponent();
    }
}

// The water plane intersects the surveyed shore. Inland water is kept local
// to the two basins so a flat sheet never cuts through the route.
static void Water(FBatch& B)
{
    const auto Sheet=[&](double X0,double Y0,double X1,double Y1,double Z,double Step)
    {
        const int32 Cols=int32((X1-X0)/Step)+1,Rows=int32((Y1-Y0)/Step)+1;
        const int32 Start=B.Points.Num();
        for(int32 Y=0;Y<=Rows;++Y)for(int32 X=0;X<=Cols;++X)
        {
            const double U=FMath::Lerp(X0,X1,double(X)/Cols),V=FMath::Lerp(Y0,Y1,double(Y)/Rows);
            const double Wave=GroundPatch(U*.032,V*.095);
            const FColor C=Mix(Paint(0x24627b),Paint(0x5e9fa4),.5*Wave+.42*GroundPatch(U*.004,V*.008));
            const int32 I=B.Vertex(FVector(U*100.,V*100.,Z*100.+Wave*3.),Up,C);
            if(X && Y){B.Face(I-Cols-2,I-Cols-1,I);B.Face(I-Cols-2,I,I-1);}
        }
        check(B.Points.Num()-Start==(Cols+1)*(Rows+1));
    };
    Sheet(-87000.,-87000.,87000.,87000.,-.37,1800.);
    Sheet(-3350.,-2120.,-2170.,-1540.,11.66,32.);
    Sheet(-2950.,-4240.,-2790.,-3910.,136.48,12.);
    FRandomStream Random(137);
    for(int32 I=0;I<3600;++I)
    {
        const FVector P(-430000.+Random.FRand()*480000.,-96000.+Random.FRand()*201000.,6.);
        const FVector X(250.+Random.FRand()*1460.,-42.,0.),Y(0.,6.+Random.FRand()*22.,0.);
        B.Quad(P-X,P,P+X+Y,P+Y*2.,Shade(Paint(0x80b4bb),.7+.4*Random.FRand()));
    }
}

// A low, uneven ring under a second lighter ring forms either a leaf mass,
// heather tuft or weathered outcrop. Shared vertices soften the silhouettes.
static void Clump(FBatch& B,FVector P,double Radius,double H,FColor Color,double Seed,int32 N)
{
    const int32 Top=B.Vertex(P+Up*H,Up,Shade(Color,1.12));
    const int32 Bottom=B.Vertex(P-Up*(H*.69),-Up,Shade(Color,.54));
    for(int32 J=0;J<2;++J)for(int32 I=0;I<N;++I)
    {
        const double A=Turn*(I+.29*J)/N+Seed;
        const FVector D=Radial(A);
        const double V=std::sin(Seed+I*347.+J*277.);
        const auto Normal=(D+Up*(J?.63:-.37)).GetSafeNormal();
        B.Vertex(P+D*(Radius*(J?.74:.99)*(1.+.14*V))+Up*(H*((J?.53:-.12)+.19*V)),
            Normal,Shade(Color,(J?1.:.74)+.1*V));
    }
    for(int32 I=0;I<N;++I)
    {
        const int32 A=Bottom+1+I,C=Bottom+1+(I+1)%N;
        B.Face(Bottom,C,A);B.Face(A,C,A+N);B.Face(A+N,C,C+N);B.Face(A+N,C+N,Top);
    }
}

static void Woodland(const FScene& W)
{
    FRandomStream Rng(721483);
    auto R=[&](){return double(Rng.FRand());};
    FBatch& B=W.Batch;
    for(auto& Tree:W.Trees)
    {
        const FVector P=Tree.P;
        if(P.Z<5. || OnStreet(P) || !B.Fits(480))continue;
        const bool Near=Tree.Distance<24., Mid=Tree.Distance<65.;
        const double H=FMath::Clamp(Tree.H,3.,24.)*100.;
        const double A=R()*Turn,Radius=FMath::Min(H*.269,355.)*(.9+.29*R());
        const FVector Tilt=Radial(A)*(.039*H);
        const bool Pine=R()<(Tree.S<1250.?.20:.63);
        const FColor Needles=Mix(Paint(0x1b4031),Paint(0x547436),R()*.89);
        const FColor Leaves=Mix(Paint(0x416323),Paint(0x89a640),R());
        const FColor Bark=Pine ? Paint(0x604331) : R()>.57?Paint(0xd2ceb1):Paint(0x594637);
        B.Pole(P-Up*54.,P+Up*(H*.8)+Tilt,H*.018,H*.005,Bark,Near?7:4);
        if(Pine)
        {
            const int32 Levels=Near?8:Mid?5:3;
            for(int32 J=0;J<Levels;++J)
            {
                const double T=double(J)/Levels,Width=(.98-.67*T)*Radius;
                const FVector Root=P+Tilt*T+Up*(H*(.17+.68*T));
                const int32 Sides=Near?13:Mid?8:5;
                const int32 Top=B.Vertex(P+Tilt*T+Up*(H*FMath::Min(1.,.54+.53*T)),Up,Shade(Needles,1.28));
                const int32 Low=B.Vertex(Root,-Up,Shade(Needles,.46));
                for(int32 I=0;I<Sides;++I)
                {
                    const FVector D=Radial(Turn*(I+.48*J)/Sides+A);
                    const double Q=.72+.45*R();
                    B.Vertex(Root+D*(Width*Q)-Up*(Width*.31*R()),(D+Up*.35).GetSafeNormal(),
                        Shade(Needles,.59+.43*T+.28*R()));
                }
                for(int32 I=0;I<Sides;++I)
                {
                    const int32 U=Low+1+I,V=Low+1+(I+1)%Sides;
                    B.Face(U,V,Top);B.Face(Low,V,U);
                }
            }
        }
        else
        {
            const FVector Core=P+Up*(H*.705)+Tilt;
            Clump(B,Core,Radius,H*.315,Leaves,A,Near?9:6);
            const int32 Parts=Near?7:Mid?3:1;
            for(int32 J=0;J<Parts;++J)
            {
                const FVector Q=Core+Radial(A+J*2.399)*(Radius*(.58+.20*R()))+Up*(H*(.28*R()-.2));
                if(Near)B.Pole(P+Up*(H*.31)+Tilt*.36,Q,H*.009,H*.004,Bark,4);
                Clump(B,Q,Radius*(.46+.32*R()),H*(.145+R()*.10),Shade(Leaves,.84+.3*R()),A+J,Near?7:4);
            }
        }
    }
}

static void Margins(const FScene& W)
{
    // Birches at the foot of the rock cutting opposite the gate.
    const FVector T=W.ForwardAt(0.),SideAxis=W.Right(0.);
    for(int32 J=0;J<23;++J)
    {
        const double X=-89.+J*3.64, Y=-83.-3.6*std::sin(J*1.41);
        const FVector P=W.Surface(W.Centre(0.)+T*((10.+X)*100.)+SideAxis*((69.+Y)*100.));
        if(W.Clearance(P)<8. || OnStreet(P))continue;
        const double H=300.+265.*(.5+.5*std::sin(17.*J));
        W.Batch.Pole(P-Up*33.,P+Up*(H*.7),9.,4.,Paint(0x8a8071),6);
        for(int32 K=0;K<5;++K)
        {
            const FVector L=P+Up*(H*(.53+.075*K))+Radial(2.4*K+J)*(H*.13);
            Clump(W.Batch,L,H*.222,H*.245,Shade(Paint(0x5d863c),.67+.11*K),J+K,7);
        }
    }
    FRandomStream Rng(1483);
    auto R=[&](){return double(Rng.FRand());};
    FBatch& B=W.Batch;
    for(double S=98.;S<7400.;S+=.55+R()*1.75)
    {
        const double D=R()>.5?1.:-1.;
        const bool Alpine=W.Centre(S).Z>24800.;
        const bool Gravel=S>4472.;
        const double Width=S<1320.?3.5:S<4208.?2.55:Gravel?1.85:2.21;
        const double Offset=D*(Width+.55+R()*R()*(Gravel?7.:4.));
        const FVector P=W.Ground(S,Offset);
        if(!B.Fits(170)) break;
        if(P.Z<34. || (S<4600. && OnStreet(P)) || (S<790. && R()<.86) || W.Clearance(P)<Width+.35)continue;
        const FColor C=Mix(Paint(Alpine?0x906b45:0x506724),Paint(Alpine?0xa99450:0xacb44c),R());
        const double Q=R();
        if((Alpine && Q<.51) || (Gravel && Q<.23))
        {
            const double Size=9.+R()*R()*(FMath::Abs(Offset)>4.5?110.:43.);
            DrivStone(B,P,Size,Size*(.4+.52*R()),R()*Turn,8,Mix(Paint(0x54575a),Paint(0xb9b7a6),R()));
        }
        else if(Gravel && Q>.72)
        {
            const double Size=23.+R()*(Alpine?32.:71.);
            const FColor Brush=Alpine && R()<.29?Paint(0x744856):Shade(C,.83);
            for(int32 J=0;J<6 && B.Fits(22);++J)
                Clump(B,P+Radial(J*2.39)*(Size*.54),Size*(.28+.39*R()),Size*(.23+.44*R()),Shade(Brush,.83+R()*.31),R()*4.,5);
        }
        else
        {
            for(int32 J=0;J<8;++J)
            {
                const FVector D1=Radial(R()*Turn),Q1=P+D1*(R()*19.)-Up*7.;
                const double H=14.+R()*(Alpine?16.:32.);
                const FVector End=Q1+Up*H+D1*(H*.28);
                const FVector Across=FVector::CrossProduct(Up,D1)*(1.8+R()*2.);
                B.Tri(Q1-Across,Q1+Across,End,C);
                B.Tri(Q1+Across,Q1-Across,End,C);
                if(J==0 && R()<.34)Clump(B,End,3.6,2.2,R()<.65?Paint(0xf1ead4):Paint(0xe4b72e),R(),4);
            }
        }
    }
}

bool Build(UProceduralMeshComponent* Mesh,const TArray<FVector>& Course)
{
    if(Course.Num()!=4865)return false;
    FBatch B(350000);
    FScene W(B,Course);
    if(!W.Read())return false;
    UMaterialInterface* Colour=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    UMaterialInterface* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
    int32 Section=3;
    const auto Submit=[&](bool Landscape=false)
    {
        const bool Textured=Ground && Landscape;
        TArray<FVector2D> UV;
        if(Textured)
        {
            UV.Reserve(B.Points.Num());
            for(int32 I=0;I<B.Points.Num();++I)
            {
                const FVector& V=B.Points[I];
                // Broad terrain uses vertex colours beyond the texture's
                // useful range. No per-triangle UV splits at the horizon.
                const bool Far=Section==3 && (V.X < -385000. || V.X > 55000. || V.Y < -555000. || V.Y > 40000.);
                if(Far)B.Colors[I].A=255;
                UV.Add(Far ? FVector2D(0.,0.) : DrivLandscapeUV(V,B.Colors[I]));
            }
            DrivLocalTextureOrigins(B.Points,B.Normals,B.Colors,B.Indices,UV);
        }
        Mesh->CreateMeshSection(Section,B.Points,B.Indices,B.Normals,UV,B.Colors,TArray<FProcMeshTangent>{},false);
        Mesh->SetMaterial(Section++,Textured?Ground:Colour);
        B.Points.Reset();B.Normals.Reset();B.Colors.Reset();B.Indices.Reset();
    };
    Submit(true);
    Water(B);
    Submit();
    BuildFosenhallen(W);
    BuildIce(W);
    Crossing(W);
    Lamps(W,Mesh);
    Submit();
    BuildHouses(W);
    BuildStreets(W);
    BuildDetails(W);
    Submit();
    Woodland(W);
    Submit();
    Margins(W);
    Submit(true);
    BuildRock(W);
    Submit(true);
    BuildHeath(W);
    Submit(true);
    return true;
}

void Race(UProceduralMeshComponent* Mesh,const TArray<FVector>& Course,double Time,double Station)
{
    if(Station>155.)
    {
        if(Mesh->IsVisible())Mesh->SetVisibility(false);
        return;
    }
    if(!Mesh->IsVisible())Mesh->SetVisibility(true);
    const FVector T=(Course[101]-Course[100]).GetSafeNormal2D(),R=FVector::CrossProduct(Up,T);
    FVector O=Course[100]+T*1000.+R*6900.;
    O.Z=850.;
    FBatch B(20000);
    AnimateRace(B,O,T,R,Time);
    const auto* Current=Mesh->GetProcMeshSection(0);
    if(Current && Current->ProcVertexBuffer.Num()==B.Points.Num() && Current->ProcIndexBuffer.Num()==B.Indices.Num())
        Mesh->UpdateMeshSection(0,B.Points,B.Normals,TArray<FVector2D>{},B.Colors,TArray<FProcMeshTangent>{});
    else
        Mesh->CreateMeshSection(0,B.Points,B.Indices,B.Normals,TArray<FVector2D>{},B.Colors,TArray<FProcMeshTangent>{},false);
}
} // namespace Fosen
