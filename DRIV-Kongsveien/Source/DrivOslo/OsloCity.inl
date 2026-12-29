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
        UV.Add(Road?FVector2D(P.X/512.,P.Y/512.):DrivLandscapeUV(P,B.Colors[K]));
    }
    if(Road) DrivLocalTextureOrigins(B.Points,B.Normals,B.Colors,B.Indices,UV);
    if(Road) for(int32 I=0;I<B.Points.Num();++I)
    {
        FColor& C=B.Colors[I];
        const FVector& N=B.Normals[I];
        // Match the tangent to world-space pavement UVs, including slopes.
        const FVector U=std::abs(N.X)>.985?FVector::RightVector:FVector::ForwardVector;
        T.Emplace((U-N*FVector::DotProduct(U,N)).GetSafeNormal(),false);
        const bool Paved=C.A<255;
        Param.Emplace(Paved?1.:.24,Paved?.82-double(C.A)/255.:.042);
        C.A=255;
    }
    Piece->CreateMeshSection(0,B.Points,B.Indices,B.Normals,UV,Param,Empty,Empty,B.Colors,T,false);
    Piece->RegisterComponent();
    B.Points.Reset(); B.Colors.Reset(); B.Indices.Reset(); B.Normals.Reset();
}

#include "KongTerrain.inl"
#include "KongPlaces.inl"
#include "KongFjord.inl"
static void OsloGround(FMemoryReader& R,FBatch& B,UProceduralMeshComponent* Parent,UMaterialInterface* Mat,FCityTerrain& Ground)
{
    int32 H=0,W=0; R<<H<<W;
    if(H!=741 || W!=601){R.SetError();return;}
    auto& Z=Ground.Z; auto& C=Ground.C;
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
        // Continuous fetch across tile boundaries. Steeper, darker water
        // below the headland grades into a pale band near the horizon.
        for(int32 X=0;X<=4;++X)for(int32 Y=0;Y<=4;++Y){
            const double A=4.*I+X,D=4.*J+Y;
            const double Fade=Ease((-D-1.)/38.);
            const double Gust=.56*std::sin(.57*A+1.52*D)+.44*std::cos(.87*A-.37*D);
            const FColor Water=Mix(Paint(0x235f73),Paint(0x7199a8),.15+.72*Fade+.115*Gust);
            const int32 V=B.Vertex(FVector(A,D,0.)*5000.,FVector(.014*Gust,.029*Gust,1.).GetSafeNormal(),Water);
            if(X && Y){B.Face(V-6,V-1,V);B.Face(V-6,V,V-5);}
        }
    }
    for(int32 K=0;K<3600;++K)
    {
        FVector P(-Rng.FRand()*190000.,-Rng.FRand()*146000.+35000.,5.);
        FVector A(13.+Rng.FRand()*351.,22.,0.), D(0.,2.+Rng.FRand()*20.,0.);
        B.Quad(P-A,P+A,P+A+D,P-A+D,Paint(0x68a2b0,.69+.47*Rng.FRand()));
    }
    KongFjord(B);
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
static void OsloBlocks(FMemoryReader& R,FBatch& B,UProceduralMeshComponent* Parent,UMaterialInterface* Mat,
                       const TArray<FVector>& Path,const FCityTerrain& Ground)
{
    int32 Count=0; R<<Count;
    if(Count>8000 || Count<0){R.SetError();return;}
    KongPlaces::Directory Directory(Path);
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
        if(D<126.)Directory.Observe(P,Kind,Height);
        FRandomStream Rand(Seed);
        constexpr uint32 Houses[]={0xe6dac6,0xe4ded2,0x914d35,0xcda465,0xb6b6a2,0xebe1cf,0xdbd5c5,0xbb8169,0xd3bb91,0xad6b54};
        constexpr uint32 Modern[]={0x87898a,0xcac9c1,0xa36e51,0x4c6774,0xb6baba,0xd8d3c9};
        const bool Glass=Kind==2 || Kind==6;
        const bool School=Kind==4;
        const FColor Walls=Paint(Kind==5?0xe0c893:Kind==6?0xeee6dc:Glass?Modern[Seed%6]:Houses[Seed%10]);
        const FColor Roof=Paint(Kind==5?0x43605a:Kind==1 && Seed%3==0?0x8e4530:0x50545a);
        const FVector H=Up*(Height*100.);
        TArray<int32> Tris;Tris.SetNumZeroed(Size);R.Serialize(Tris.GetData(),Size*4);
        if(School){
            // This part of city.bin used to create a generic hipped spire.
            // All three trips now use the same surveyed school and stairway.
            KongshavnSchool(B);
            continue;
        }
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
        const bool Detail=D<155. || Kind>=5;
        const bool Gable=Kind==1 && N<=7 && N>=4 && D<150.;
        // Name one front wall per nearby building. Keep all projecting
        // entrance furniture back from the carriageway and cycle lanes.
        int32 Facade=-1;
        if(D<100.){
            FVector ToStreet=FVector::ZeroVector;
            double Best=1.e30;
            for(int32 K=0;K<Path.Num();K+=4){
                const double Gap=FVector::DistSquared2D(Mean,Path[K]);
                if(Gap<Best){Best=Gap;ToStreet=(Path[K]-Mean).GetSafeNormal2D();}
            }
            double Score=.09;
            for(int32 K=0;K<N;++K){
                const FVector Delta=P[(K+1)%N]-P[K];
                if(Delta.Size2D()<430.)continue;
                const double Angle=FVector::DotProduct(ToStreet,FVector::CrossProduct(Delta.GetSafeNormal(),Up));
                const double Rank=Angle*FMath::Min(1.,Delta.Size2D()/890.);
                if(Rank>Score){Score=Rank;Facade=K;}
            }
        }
        for(int32 J=0;J<N;++J)
        {
            const FVector A=P[J],C=P[(J+1)%N],U=(C-A).GetSafeNormal();
            const FVector Out=FVector::CrossProduct(U,Up);
            const double L=(C-A).Size();
            // Softer bounced light near the roof, contact shade at grade.
            const double Light=.96+.05*std::sin(Seed*.381+J*1.4);
            const FColor Plinth=Shade(Walls,Light*.70),Cornice=Shade(Walls,Light*1.04);
            const int32 WallStart=B.Vertex(A-Up*1200.,Out,Plinth);
            B.Vertex(C-Up*1200.,Out,Plinth);
            B.Vertex(C+H,Out,Cornice);B.Vertex(A+H,Out,Cornice);
            B.Face(WallStart,WallStart+1,WallStart+2);B.Face(WallStart,WallStart+2,WallStart+3);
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
            const bool Front=J==Facade;
            if(Front && D<52.){
                // Fascia shadow, corner trim, rainwater pipes and seams.
                Panel(0.,H.Z-54.,L,25.,3.,Shade(Walls,.79));
                // Corner boards, belt course and dry-laid foundation.
                Panel(0.,55.,L,12.,8.,Shade(Walls,1.07));
                for(double End:{3.,L-19.})Panel(End,68.,16.,H.Z-103.,4.,Paint(Glass?0x52595a:0xe4dac8));
                if(!Glass && D<31.){
                    for(int32 Row=0;Row<4;++Row){
                        Panel(0.,57.-Row*33.,L,2.4,5.,Shade(Walls,.44));
                        for(double T=Row%2?54.:97.;T<L-4.;T+=103.)
                            Panel(T,25.-Row*33.,2.,31.,5.,Shade(Walls,.45));
                    }
                }
                for(double End:{32.,L-32.}){
                    const FVector Drain=A+U*End+Out*12.;
                    B.Pole(Drain+Up*28.,Drain+H-Up*21.,6.4,6.4,Paint(0x485052),6);
                    B.Pole(Drain+Up*28.,Drain+Up*9.+Out*19.,6.4,6.4,Paint(0x485052),6);
                    for(double T=96.;T<H.Z-42.;T+=215.)B.Pole(Drain+Up*T,Drain+Up*(T+6.),8.,8.,Paint(0x93968e),6);
                }
                if(Kind==1 && D<32.){
                    for(double T=87.;T<H.Z-55.;T+=24.)
                        Panel(0.,T,L,2.,2.7,Shade(Walls,.82));
                    if(Gable && L>520.){
                        const FVector Flue=Mean+H+Up*184.+(A-Mean)*.25;
                        B.Box(Flue,FVector(64.,71.,242.),Paint(0x834531),U);
                        B.Box(Flue+Up*121.,FVector(78.,84.,14.),Paint(0x3a3c40),U);
                    }
                }
            }
            const int32 Bays=FMath::Clamp(int32(L/(Glass?189.:320.)),1,54);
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
                    const bool Door=F==0 && M==Bays/2 && Front;
                    const double Start=M*Step+Step*(Glass?.06:.251),Wid=Step*(Glass?.88:.498);
                    const double Base=Door?0.:Sill,Top=Door?239.:WinH;
                    const double Sky=.20+.22*Rand.FRand()+.24*F/Floors+.12*Out.Y;
                    FColor Window=Rand.FRand()<.037?Paint(0xc49e72):Mix(Paint(0x203341),Paint(0x8cabb8),Sky);
                    if(D<79.)
                    {
                        Panel(Start-9.,Base-8.,Wid+18.,Top+16.,6.,Paint(Glass?0x24333b:0xe8e1d0));
                        Panel(Start,Base,Wid,Top,9.,Window);
                        Panel(Start,Base,Wid,Top*.24,10.,Shade(Window,.74));
                        if(D<46.)
                        {
                            if(Front)Panel(Start,Base+Top*.74,Wid,Top*.25,10.15,Mix(Window,Paint(0xc8d5df),.24));
                            Panel(Start+Wid*.5-2.5,Base,5.,Top,12.,Paint(Glass?0x35444a:0xc5c6bb));
                            Panel(Start,Base+Top*.7,Wid,5.,12.3,Paint(0xa7aaa4));
                            if(!Glass) B.Box(A+U*(Start+Wid*.5)+Out*11.+Up*Base,FVector(Wid+25.,35.,8.),Paint(0xd2ceb9),U);
                            if(Front && !Door && D>9. && D<41. && F<=2 && !Glass && Wid>85.){
                                const FVector Centre=A+U*(Start+Wid*.5)+Up*(Base+Top);
                                // Recessed vertical jambs. Light canvas and a
                                // narrow valance cast shade onto selected windows.
                                const FColor Lining=Paint(0xdedbc9);
                                for(double Side:{-1.,1.}){
                                    const FVector SidePoint=Centre+U*(Side*(Wid*.5+3.));
                                    const FVector First=SidePoint+Out*(Side>0.?8.:19.);
                                    const FVector Last=SidePoint+Out*(Side>0.?19.:8.);
                                    B.Quad(Last,First,First-Up*Top,Last-Up*Top,Shade(Lining,.82));
                                }
                                if(Seed%4==1 && (F==1 || F==0)){
                                    const FColor Weave=Paint(Seed%3?0x315959:0x963e28);
                                    for(int32 K=0;K<9;++K){
                                        const FVector P0=Centre+Out*16.+Up*11.+U*((K/9.-.5)*(Wid+21.));
                                        const FVector P1=P0+U*((Wid+21.)/9.);
                                        const FVector Reach=Out*79.-Up*46.;
                                        const FColor Col=K%2?Lining:Weave;
                                        B.Quad(P0,P0+Reach,P1+Reach,P1,Col);
                                        B.Quad(P0+Reach,P0+Reach-Up*14.,P1+Reach-Up*14.,P1+Reach,Shade(Col,.82));
                                    }
                                }else if(Kind==1 && F==0 && Seed%3==0){
                                    const FVector Tray=Centre-Up*(Top+10.)+Out*28.;
                                    B.Box(Tray,FVector(Wid*.87,27.,19.),Paint(0x95583b),U);
                                    for(int32 K=-2;K<=2;++K){
                                        const FVector Stem=Tray+U*(K*Wid*.156)+Up*10.;
                                        B.Pole(Stem,Stem+Up*16.,11.,15.,Paint(0x50713d),6,true);
                                        B.Pole(Stem+Up*14.,Stem+Up*24.,9.,6.,Paint(K%2?0xe5a59b:0xc94438),6,true);
                                    }
                                }
                            }
                            if(Door && D>8.){
                                const FVector Threshold=A+U*(Start+Wid*.5);
                                const FColor Trim=Paint(Glass?0x303f4d:Seed%2?0x844230:0x35575a);
                                if(!Glass){
                                    Panel(Start,0.,Wid,Top,13.,Trim);
                                    Panel(Start+Wid*.19,133.,Wid*.62,78.,14.,Window);
                                    Panel(Start+Wid*.81,93.,4.,22.,15.,Paint(0xc5a455));
                                }
                                B.Box(Threshold+Up*(Top+13.)+Out*51.,FVector(Wid+53.,108.,13.),Trim,U);
                                B.Box(Threshold+Out*43.-Up*12.,FVector(Wid+42.,91.,29.),Paint(0x9b988e),U);
                                for(double S:{-1.,1.}){
                                    const FVector Anchor=Threshold+U*(S*Wid*.47)+Up*(Top+5.);
                                    B.Pole(Anchor+Out*87.,Anchor-Up*35.+Out*12.,3.8,3.8,Paint(0x485153),5);
                                }
                            }else if(F>0 && F<5 && Front && Kind==3 && D>10. && (M+Seed)%3==1){
                                const FVector O=A+U*(Start+Wid*.5)+Up*(F*Pitch+5.);
                                B.Box(O+Out*61.,FVector(Wid+67.,122.,15.),Paint(0xc6c3bd),U);
                                const FVector Rail=O+Out*113.+Up*105.;
                                const double Span=Wid*.5+27.;
                                B.Pole(Rail-U*Span,Rail+U*Span,3.8,3.8,Paint(0x313a41),6);
                                for(int32 K=-5;K<=5;++K){
                                    const FVector Bar=Rail+U*(K*Span/5.);
                                    B.Pole(Bar-Up*99.,Bar,2.1,2.1,Paint(0x495059),4);
                                }
                            }
                        }
                    }
                    else Panel(Start,Base,Wid,Top,7.,Window);
                }
            }
        }
        if(Kind==5)
        {
            const FVector Mid=Mean+H;
            B.Box(Mid+Up*125.,FVector(690,636,330),Walls);
            B.Box(Mid+Up*310.,FVector(742,690,72),Roof);
            B.Pole(Mid+Up*340.,Mid+Up*973.,374.,61.,Roof,8,true);
            B.Pole(Mid+Up*961.,Mid+Up*1349.,16.,4.,Paint(0x36352e),8,true);
        }
        if(B.Points.Num()>132000)CommitCity(B,Parent,Mat);
    }
    Directory.Install(B,Ground);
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
    DrivScenery::FCityTerrain Ground;
    DrivScenery::OsloGround(R,Batch,Mesh,Mat,Ground);
    if(R.IsError())return;
    DrivScenery::OsloBlocks(R,Batch,Mesh,Mat,Path,Ground);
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
    DrivScenery::OsloRoad(Path,Batch,Mesh,Mat,bGravel,Ground,Lots);
}
