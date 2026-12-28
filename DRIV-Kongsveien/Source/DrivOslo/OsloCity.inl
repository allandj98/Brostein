#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "OsloStations.h"
#include "GameFramework/Actor.h"
namespace DrivScenery {
static void CommitCity(FBatch& B,UProceduralMeshComponent* Parent,UMaterialInterface* PaintMat,float Cull=0.f,bool Road=false)
{
    if (B.Points.Num()==0) return;
    UProceduralMeshComponent* Piece=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
    Piece->SetupAttachment(Parent);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->SetCanEverAffectNavigation(false);
    Piece->SetMaterial(0,PaintMat);
    if(Cull>0.) Piece->SetCullDistance(Cull);
    TArray<FVector2D> UV,Param,Empty;
    TArray<FProcMeshTangent> T;
    UV.Reserve(B.Points.Num());
    for(int32 K=0;K<B.Points.Num();++K)
    {
        const FVector& P=B.Points[K];
        UV.Add(DrivLandscapeUV(P,B.Colors[K]));
        if(Road)
        {
            UV.Last()=FVector2D(P.X/512.,P.Y/512.);
        }
    }
    if(Road) DrivLocalTextureOrigins(B.Points,B.Normals,B.Colors,B.Indices,UV);
    if(Road) for(FColor& C:B.Colors)
    {
        T.Emplace(FVector::ForwardVector,false);
        Param.Emplace((C.A==250)?1.:.36,.05);
        C.A=255;
    }
    Piece->CreateMeshSection(0,B.Points,B.Indices,B.Normals,UV,Param,Empty,Empty,B.Colors,T,false);
    Piece->RegisterComponent();
    B.Points.Reset(); B.Colors.Reset(); B.Indices.Reset(); B.Normals.Reset();
}

static void OsloGround(FMemoryReader& R,FBatch& B,UProceduralMeshComponent* Parent,UMaterialInterface* Mat)
{
    int32 H=0,W=0; R<<H<<W;
    if(H!=741 || W!=601){R.SetError();return;}
    TArray<float> Z; TArray<int32> C;
    Z.SetNumUninitialized(H*W); C.SetNumUninitialized(H*W);
    R.Serialize(Z.GetData(),Z.Num()*4);R.Serialize(C.GetData(),C.Num()*4);
    for (int32 I=0;I<H-1;I+=80)
    for (int32 J=0;J<W-1;J+=80)
    {
        int32 Rows=FMath::Min(H-1-I,80), Cols=FMath::Min(W-1-J,80);
        for (int32 X=0;X<=Rows;++X)
        for (int32 Y=0;Y<=Cols;++Y)
        {
            const int32 U=I+X,V=J+Y,Q=U*W+V;
            FVector N((Z[FMath::Min(U+1,H-1)*W+V]-Z[FMath::Max(U-1,0)*W+V])*.1,
                (Z[U*W+FMath::Max(0,V-1)]-Z[U*W+FMath::Min(W-1,V+1)])*.1,1.);
            FColor Col=Paint(C[Q],.945+.081*std::sin(.365*U+.29*V)*std::cos(.44*V));
            if(Col.G>Col.R+7) Col.A=121;
            int32 K=B.Vertex(FVector(650.-5.*U,5.*V-540.,Z[Q])*100.,N.GetSafeNormal(),Col);
            if(X<Rows && Y<Cols)
            {
                B.Face(K,K+1,K+Cols+2); B.Face(K,K+Cols+2,K+Cols+1);
            }
        }
        CommitCity(B,Parent,Mat);
    }
    // Fjord, distant silhouettes and highlights in the west.
    FRandomStream Rng(9114);
    for(int32 I=-20;I<14;++I)
    for(int32 J=-22;J<14;++J)
    {
        FVector P=FVector(I,J,0.)*20000.;
        B.Quad(P,P+FVector(20000,0,0),P+FVector(20000,20000,0),P+FVector(0,20000,0),Paint(0x21697d,.979+.023*Rng.FRand()));
    }
    for(int32 K=0;K<3600;++K)
    {
        FVector P(-Rng.FRand()*190000.,-Rng.FRand()*146000.+35000.,5.);
        FVector A(13.+Rng.FRand()*351.,22.,0.), D(0.,2.+Rng.FRand()*20.,0.);
        B.Quad(P-A,P+A,P+A+D,P-A+D,Paint(0x68a2b0,.69+.47*Rng.FRand()));
    }
    for(int32 K=0;K<3;++K)
    for(int32 I=0;I<432;++I)
    {
        auto Spine=[&](int32 L)
        {
            double A=Turn*L/432.,D=412000.+K*81000.+18000.*std::cos(4.*A);
            return FVector(-111000.,80000.,0.)+Radial(A)*D+Up*(10700.+K*8500.+4270.*std::sin(6.*A+K)+2230.*std::cos(15.*A)+861.*std::sin(47.*A)+314.*std::cos(181.*A));
        };
        FVector A=Spine(I),D=Spine(I+1);
        FVector F=FVector(-111000.,80000.,0.);
        FVector J0=F+(A-F)*.86,J1=F+(D-F)*.86;J0.Z=J1.Z=-12500.;
        B.Quad(J0,J1,D,A,Paint(0x496969,1.+K*.185));
        B.Quad(A,D,J1,J0,Paint(0x496969,1.+K*.185));
    }
    CommitCity(B,Parent,Mat);
}
static void OsloBlocks(FMemoryReader& R,FBatch& B,UProceduralMeshComponent* Parent,UMaterialInterface* Mat)
{
    int32 Count=0; R<<Count;
    if(Count>8000 || Count<0){R.SetError();return;}
    for(int32 I=0;I<Count;++I)
    {
        int32 Seed=0,N=0,Kind=0,Size=0;float D=0,G=0,Height=0;
        R<<Seed<<N<<Kind<<Size<<D<<G<<Height;
        if(N<3 || N>8000 || Size<0 || Size>N*3 || R.IsError()){R.SetError();return;}
        TArray<FVector> P;
        for(int32 J=0;J<N;++J)
        {
            float X=0,Y=0;R<<X<<Y;P.Emplace(100.*X,100.*Y,100.*G);
        }
        FRandomStream Rand(Seed);
        constexpr uint32 Houses[]={0xe6dac6,0xe4ded2,0x914d35,0xcda465,0xb6b6a2,0xebe1cf,0xdbd5c5,0xbb8169,0xd3bb91,0xad6b54};
        constexpr uint32 Modern[]={0x87898a,0xcac9c1,0xa36e51,0x4c6774,0xb6baba,0xd8d3c9};
        const bool Glass=Kind==2 || Kind==6;
        const bool School=Kind==4;
        const FColor Walls=Paint(School?0xd9af73:Kind==5?0xe0c893:Kind==6?0xeee6dc:Glass?Modern[Seed%6]:Houses[Seed%10]);
        const FColor Roof=Paint(School || Kind==5?0x43605a:Kind==1 && Seed%3==0?0x8e4530:0x50545a);
        const FVector H=Up*(Height*100.);
        TArray<int32> Tris;Tris.SetNumZeroed(Size);R.Serialize(Tris.GetData(),Size*4);
        for(int32 J=0;J+2<Size;J+=3)
        {
            const int32 A=Tris[J],C=Tris[J+1],E=Tris[J+2];
            if(!P.IsValidIndex(A)||!P.IsValidIndex(C)||!P.IsValidIndex(E)){R.SetError();return;}
            B.Tri(P[A]+H,P[C]+H,P[E]+H,Roof);
        }
        const int32 Floors=FMath::Clamp(FMath::RoundToInt(Height/(Glass?3.35f:3.17f)),1,24);
        const double Pitch=H.Z/Floors;
        FVector Mean(0.);
        for(int32 J=0;J<N;++J) Mean+=P[J]/N;
        const bool Detail=D<155. || School || Kind>=5;
        const bool Gable=Kind==1 && N<=7 && N>=4 && D<150.;
        for(int32 J=0;J<N;++J)
        {
            const FVector A=P[J],C=P[(J+1)%N],U=(C-A).GetSafeNormal();
            const FVector Out=FVector::CrossProduct(U,Up);
            const double L=(C-A).Size();
            B.Quad(A-Up*1200.,C-Up*1200.,C+H,A+H,Walls);
            if(Gable) B.Tri(A+H,C+H,Mean+H+Up*251.,Roof);
            if(L<145. || (D>260. && !Glass))continue;
            auto Panel=[&](double S,double T,double W,double Z,double Recess,FColor Col)
            {
                const FVector V=A+U*S+Up*T+Out*Recess;
                B.Quad(V,V+U*W,V+U*W+Up*Z,V+Up*Z,Col);
            };
            Panel(0.,-250.,L,320.,4.,Shade(Walls,.63));
            Panel(0.,H.Z-29.,L,29.,6.,Roof);
            if(D<60.)B.Box((A+C)*.5+H-Up*7.,FVector(L+8.,38.,19.),Shade(Roof,1.24),U);
            const int32 Bays=FMath::Clamp(int32(L/(Glass?189.:School?255.:320.)),1,54);
            const double Step=L/Bays;
            for(int32 F=0;F<Floors && F<26;++F)
            {
                double Sill=F*Pitch+(Glass?32.:87.),WinH=Pitch*(Glass?.78:.51);
                if(!Detail)
                {
                    Panel(19.,Sill,L-38.,WinH,8.,Mix(Paint(0x455a66),Walls,.21));
                    continue;
                }
                for(int32 M=0;M<Bays;++M)
                {
                    const bool Door=F==0 && M==Bays/2 && L>430. && D<100.;
                    const double Start=M*Step+Step*(Glass?.06:.251),Wid=Step*(Glass?.88:.498);
                    const double Base=Door?0.:Sill,Top=Door?239.:WinH;
                    FColor Window=Rand.FRand()<.078?Paint(0xd39957):Mix(Paint(0x233540),Paint(0x7497aa),.22+.33*Rand.FRand()+.28*F/Floors);
                    if(D<79. || School)
                    {
                        Panel(Start-9.,Base-8.,Wid+18.,Top+16.,6.,Paint(Glass?0x24333b:0xe8e1d0));
                        Panel(Start,Base,Wid,Top,9.,Window);
                        Panel(Start,Base,Wid,Top*.24,10.,Shade(Window,.74));
                        if(D<46. || School)
                        {
                            Panel(Start+Wid*.5-2.5,Base,5.,Top,12.,Paint(Glass?0x35444a:0xc5c6bb));
                            Panel(Start,Base+Top*.7,Wid,5.,12.3,Paint(0xa7aaa4));
                            if(!Glass) B.Box(A+U*(Start+Wid*.5)+Out*11.+Up*Base,FVector(Wid+25.,35.,8.),Paint(0xd2ceb9),U);
                        }
                    }
                    else Panel(Start,Base,Wid,Top,7.,Window);
                }
            }
        }
        if(School || Kind==5)
        {
            const FVector Mid=Mean+H;
            B.Box(Mid+Up*125.,FVector(690,636,330),Walls);
            B.Box(Mid+Up*310.,FVector(742,690,72),Roof);
            B.Pole(Mid+Up*340.,Mid+Up*973.,374.,61.,Roof,8,true);
            B.Pole(Mid+Up*961.,Mid+Up*1349.,16.,4.,Paint(0x36352e),8,true);
        }
        if(B.Points.Num()>132000)CommitCity(B,Parent,Mat);
    }
    CommitCity(B,Parent,Mat);
    UE_LOG(LogTemp,Display,TEXT("DRIV: %d mapped buildings and the waterfront set."),Count);
}
static void OsloRails(FMemoryReader& R,FBatch& B,UProceduralMeshComponent* Mesh,UMaterialInterface* Mat,bool Rail)
{
    int32 Count=0;R<<Count;
    if(Count<0 || Count>20000){R.SetError();return;}
    for(int32 I=0;I<Count;++I)
    {
        int32 Tram=0,N=0;R<<Tram<<N;
        if(N<1 || N>10000){R.SetError();return;}
        FVector A(0.),Side(0.);float Prev=0.f;FVector LastWire(0.);
        for(int32 J=0;J<N;++J)
        {
            float X=0,Y=0,Z=0,D=0;R<<X<<Y<<Z<<D;
            const FVector P=FVector(X,Y,Z)*100.;
            if(J>0 && ((Prev>4.6 && D>4.6) || Tram==2) && (P-A).Size2D()>14.)
            {
                const FVector U=(P-A).GetSafeNormal2D();
                const FVector V=FVector::CrossProduct(Up,U);
                const FVector V0=Side.IsNearlyZero()?V:Side;
                double Width=Rail?139.:295.;
                const bool Bed=Tram!=2 || (Prev>3.7 && D>3.7);
                if(Bed) B.Quad(A-V0*Width,P-V*Width,P+V*Width,A+V0*Width,Paint(Rail?0x685f54:0x525259));
                if(Rail)
                {
                    for(int32 L=-1;L<=1;L+=2)
                    {
                        B.Quad(A+V0*(72.*L-5.)+Up*12.,P+V*(72.*L-5.)+Up*12.,
                               P+V*(72.*L+5.)+Up*12.,A+V0*(72.*L+5.)+Up*12.,Paint(0xb5b7b8));
                    }
                    if((D<65.f || (Tram && D<120.f)))
                    {
                        const int32 Sleepers=Tram==2?2:6;
                        for(int32 J2=0;Bed && J2<Sleepers;++J2)
                        {
                            FVector At=A+(P-A)*((J2+.5)/Sleepers)+Up*4.;
                            B.Quad(At-U*12.-V*107.,At+U*12.-V*107.,At+U*12.+V*107.,At-U*12.+V*107.,Paint(0x4c463e));
                        }
                        const FVector Wire=P+Up*563.;
                        if(!LastWire.IsNearlyZero()) B.Pole(LastWire,Wire,1.55,1.55,Paint(0x313b40),4);
                        LastWire=Wire;
                        if(J%(Tram==2?36:9)==2 && D>5.4)
                        {
                            FVector Post=P+V*180.;
                            B.Pole(Post-Up*220.,Post+Up*660.,9.,7.,Paint(0x40505a),6);
                            B.Pole(Post+Up*623.,Wire,4.,3.,Paint(0x434b4f),4);
                        }
                    }
                    else LastWire=FVector::ZeroVector;
                }
                Side=V;
            }
            else {Side=FVector::ZeroVector;LastWire=FVector::ZeroVector;}
            Prev=D; A=P;
        }
        if(B.Points.Num()>170000)CommitCity(B,Mesh,Mat);
    }
    CommitCity(B,Mesh,Mat);
}
#include "OsloRoad.inl"
} // namespace DrivScenery
void BuildDrivScenery(UProceduralMeshComponent* Mesh,const TArray<FVector>& Path,double StartDistance,FDrivLots& Lots,bool bGravel)
{
    DrivScenery::FBatch Batch;
    UMaterialInterface* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"));
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("DrivData/city.bin"))))return;
    FMemoryReader R(Bytes);
    DrivScenery::OsloGround(R,Batch,Mesh,Mat);
    DrivScenery::OsloBlocks(R,Batch,Mesh,Mat);
    DrivScenery::OsloRails(R,Batch,Mesh,Mat,false);
    DrivScenery::OsloRails(R,Batch,Mesh,Mat,true);
    if(R.IsError() || R.Tell()!=R.TotalSize())UE_LOG(LogTemp,Error,TEXT("DRIV: Bad city mesh."));
    #include "DrivOpera.inl"
    #include "DrivBjorvika.inl"
    #include "DrivPlass.inl"
    #include "DrivBarcode.inl"
    #include "DrivSletta.inl"
    #include "OsloPark.inl"
    DrivScenery::CommitCity(Batch,Mesh,Mat);
    DrivScenery::OsloRoad(Path,Batch,Mesh,Mat,bGravel);
}
