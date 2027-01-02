#include "FlandersScene.inl"
#include "FlandersHills.inl"
namespace DrivFlanders::Polder {
using namespace Art;
static void Poplar(Gfx& G,V O,V X,V Y,int J,bool Willow){
    const double H=Willow?5.8+J%5:9.+.94*(J%7);
    const double W=Willow?H*.31:H*.139;
    const auto Leaf=Tone(J%4==0?0x75863b:J%4==1?0x476536:J%4==2?0x648039:0x819848);
    Shaft(G,O-Up*2.,O+Up*(H*.71),.21,.085,Oak);
    for(int K=0;K<3;++K){
        const V Axis=(X*std::cos(K*2.1+J)+Y*std::sin(K*2.1+J))*(W*.47);
        const V A=O+Up*(H*(Willow?.43:.26)+K*.46)+Axis;
        const V B=O+Up*(H*(.63+.051*K))+Axis*1.31;
        Shaft(G,O+Up*(H*.31),A,.091,.053,Oak,4);
        Shaft(G,A,B,.054,.023,Oak,4);
        const double Height=H*(Willow?.24:.34);
        DrivAxarquia::Grove::Crown(G,B,.86*W,Height,J+.72*K,Multiply(Leaf,.88+.10*K),7);
        DrivAxarquia::Grove::Crown(G,B+Axis*.65-Up*(Height*.45),.52*W,Height*.61,
                                   J+K*1.8,Multiply(Leaf,.72+.09*K),5);
    }
}
static void PaveStones(Gfx& G,const Frame& A,const Frame& B,int Index){
    // Eleven irregular, staggered courses in every two metres. Dark mortar
    // underneath, brighter polished centre and worn earth against the kerb.
    const V L=A.P-A.Y*(A.W-.15),R=A.P+A.Y*(A.W-.15);
    const V U=B.P-B.Y*(B.W-.15),T=B.P+B.Y*(B.W-.15);
    auto Point=[&](double S,double X){return FMath::Lerp(FMath::Lerp(L,R,X),FMath::Lerp(U,T,X),S);};
    const int Blocks=FMath::Clamp(int((A.W+B.W)*3.95),11,37);
    const C Mortar=Tone(0x494542);
    G.Quad(L-Up*.018,R-Up*.018,T-Up*.018,U-Up*.018,Up,Mortar,Mortar);
    for(int Row=0;Row<11;Row++){
        const double Offset=(Row+Index)%2?.5:0.;
        const double Start=(Row+.03)/11.,Finish=(Row+.972)/11.;
        for(int K=0;K<=Blocks;++K){
            const int Id=(Index*97+K*37+Row*113)%193;
            const double X=FMath::Max(0.,(K-Offset+.023+.044*std::sin(K*16.7+Row))/Blocks);
            const double Y=FMath::Min(1.,(K+1.-Offset-.023+.044*std::sin((K+1)*16.7+Row))/Blocks);
            if(Y<X+.003)continue;
            const double Warm=.76+.0031*Id+.045*std::cos(K*.36);
            const auto Grey=Multiply(Tone(Id%9==0?0xb0957b:Id%5==1?0x818586:0x948e83),Warm);
            const V Lift=Up*(.005+.000046*Id);
            const V P0=Point(Start,X)+Lift, P1=Point(Start,Y)+Lift, P2=Point(Finish,Y)+Lift*.67, P3=Point(Finish,X)+Lift*.85;
            const V Irregular=Up*(.0016*(Id%4));
            G.Quad(P0,P1+Irregular,P2,P3+Irregular,Up,Multiply(Grey,.83),Grey);
        }
    }
}
// Limit each verge to its side of the bend. A higher road on a
// switchback must not project its field through the lane below.
static double FieldLimit(const TArray<V>& Route,int I,V P,V Normal,double W){
    const int Count=Route.Num()-1;
    double Limit=184.;
    for(int K=-264;K<=264;K+=3){
        if(K>=-6 && K<=6)continue;
        const V Delta=Route[(I+Count+K)%Count]*.01-P;
        const double Side=V::DotProduct(Delta,Normal);
        if(Side<=.1)continue;
        const double D2=Delta.X*Delta.X+Delta.Y*Delta.Y;
        Limit=FMath::Min(Limit,.515*D2/Side);
    }
    return FMath::Max(1.,Limit-W);
}
static void Countryside(Gfx& G,const TArray<V>& Road,int Begin,int End){
    const int Count=Road.Num()-1;
    auto FrameAt=[&](int J){
        const V P=Road[J]*.01;
        const V X=(Road[(J+1)%Count]-Road[(J+Count-1)%Count]).GetSafeNormal2D();
        return Frame{P,X,V::CrossProduct(Up,X),Width(J*2.)};
    };
    for(int I=Begin;I<End;++I){
        const Frame F=FrameAt(I),B=FrameAt(I+1);
        const bool Cobble=Stones(I*2.+1.);
        if(Cobble)PaveStones(G,F,B,I);
        const int Terrain=Drawing->Land[I];
        const bool Urban=(Terrain&1)!=0,Wood=(Terrain&2)!=0;
        const bool Markt=I<55 || I>Count-80;
        for(int Side:{-1,1}){
            const V Y=F.Y*Side,Next=B.Y*Side;
            const bool River=!Markt && (Terrain&(Side>0?4:8));
            const bool Cross=Terrain&(Side>0?16:32);
            const V A=F.P+Y*F.W,D=B.P+Next*B.W;
            if(Count==40200 && ((I<49 && Side<0) || (I>Count-50 && Side<0)))continue;
            const double RadiusA=FieldLimit(Road,I,F.P,Y,F.W);
            const double RadiusD=FieldLimit(Road,I+1,B.P,Next,B.W);
            auto Strip=[&](double A0,double A1,double H0,double H1,C Low,C High){
                if(A0>=RadiusA && A0>=RadiusD)return;
                auto Point=[](V P,V Dir,double Radius,double R,double Height){
                    const double Fade=FMath::SmoothStep(.7*Radius,Radius,R);
                    return P+Dir*FMath::Min(R,Radius)+Up*(Height-Fade*.53);
                };
                G.Quad(Point(A,Y,RadiusA,A0,H0),Point(D,Next,RadiusD,A0,H0),
                    Point(D,Next,RadiusD,A1,H1),Point(A,Y,RadiusA,A1,H1),Up,Low,High);
            };
            const C Border=Tone(I%3?0xa49d8d:0x9f988b);
            Strip(-.15,.01,-.006,-.024,Border,Multiply(Border,.8));
            if(!Cobble && F.W>2.7 && !Markt && !Cross)
                Strip(-.32,-.221,.018,.019,Tone(0xd7d4be),Tone(0xe7e4d1));
            if(Cross && !Markt){
                Strip(.0,12.,-.033,-.21,Tone(0x67666a),Tone(0x64646a));
            }else if(Urban || Markt){
                Strip(.0,.14,-.04,.101,Slate,Border);Strip(.14,2.27,.101,.085,Border,Multiply(Border,.9));
                Strip(2.27,18.,.085,-.71,Tone(0x9d998a),Tone(0x887e6f));
            }else{
                Strip(0.,.48,-.039,-.091,Tone(0x907759),Tone(0x9b8f54));
                const double Light=.93+.084*std::sin(.157*I+Side)+.05*std::cos(.41*I);
                Strip(.48,5.,-.091,-.16,Multiply(Tone(0x879641),Light),Multiply(Tone(0x768836),Light));
            }
            const C Crop=Wood?Tone(0x516532):Urban?Tone(0x91876b):Tone(((I/74)+(Side+1))%3==0?0x99a947:((I/83)%2?0x879939:0xbaac58));
            Strip(0.,6.,-.117,-.29,Crop,Multiply(Crop,.86));
            if(River){
                Strip(6.,9.,-.29,-1.89,Crop,Tone(0x666b39));Strip(9.,65.,-1.89,-1.89,Tone(0x497782),Tone(0x75a5b2));
                Strip(65.,77.,-1.89,-.69,Tone(0x677543),Crop);
            }else{
                Strip(6.,19.,-.29,-.94,Crop,Multiply(Crop,.89));
                Strip(19.,43.,-.94,-3.,Multiply(Crop,.89),Crop);
                Strip(43.,85.,-3.,-8.,Crop,Multiply(Crop,.93));
                Strip(85.,177.,-8.,-18.,Multiply(Crop,.93),Crop);
            }
            if(Urban || Markt || Cross || (Road.Num()==57901 && I>=27013 && I<=27094))continue;
            const int Key=I*3+Side+13;
            if(!River && ((Key/72)%4==0 || Wood) && !Race(2.*I)){
                const V O=F.P+Y*(F.W+1.84)+F.X+Up*.35;
                if(ClearPlot(Road,2.*I,O,Y,F.X,.48,1.,F.W+.15))
                    G.Box(O,F.X*1.055,Y*.49,Up*(.65+.045*(Key%4)),Tone(Key%3?0x596e2d:0x53682e));
            }
            if((Wood && Key%4==0) || (River && Key%8==1) || Key%23==2){
                const V O=F.P+Y*(F.W+4.+(River?0.:.7*(Key%6)));
                if(ClearPlot(Road,2.*I,O,Y,F.X,1.9,1.9,F.W+.3))Poplar(G,O,F.X,Y,Key,Wood || Key%4==1);
            }
            if(!River && (Wood?Key%5==1:Key%19==2)){
                const V O=F.P+Y*(15.+Key%17)-Up;
                if(ClearPlot(Road,2.*I,O,Y,F.X,2.,2.,F.W))Poplar(G,O,F.X,Y,Key+5,true);
            }
        }
    }
}
}
bool ADrivPawn::LoadFlanders(){
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    auto* Ground=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivGround.M_DrivGround"),nullptr,LOAD_NoWarn);
    if(!Paint || !Ronde)return false;
    DrivFlanders::Polder::Hills(Leaves,Paint,Ronde->DEM,Path);
    SpainBytes.Init(0,12+4*Path.Num());
    for(int32 I=0;I<Path.Num();++I)SpainBytes[15+I*4]=uint8(FMath::Clamp(Ronde->Half(I*2.)*50.,70.,250.));
    Ronde->Pavement=DrivFlanders::RoadClearance{};
    for(int32 I=1;I<Path.Num();++I){
        const FVector A=Path[I-1]*.01,B=Path[I]*.01;
        Ronde->Pavement.Add(A.X,A.Y,A.Z,B.X,B.Y,B.Z,FMath::Max(Ronde->Half(2.*I-2.),Ronde->Half(2.*I)));
    }
    SpainLoaded.Init(INDEX_NONE,DrivAxarquia::Slots);
    for(int32 I=0;I<DrivAxarquia::Slots;++I){
        auto* Tile=NewObject<UProceduralMeshComponent>(this);
        Tile->SetupAttachment(GetRootComponent());
        Tile->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Tile->SetMaterial(0,Paint);Tile->SetMaterial(1,Ground?Ground:Paint);Tile->SetMaterial(2,Paint);
        Tile->RegisterComponent();SpainTiles.Add(Tile);
    }
    return true;
}
void ADrivPawn::BuildFlanders(int32 Tile,UProceduralMeshComponent* Dest){
    const int32 Begin=Tile*(DrivAxarquia::TileLength/2),End=FMath::Min(Path.Num()-1,Begin+DrivAxarquia::TileLength/2);
    TGuardValue<const FFlandersCourse*> Guard(DrivFlanders::Drawing,Ronde.Get());
    for(int32 I=Begin;I<End;++I)SpainBytes[12+4*I]=DrivFlanders::Stones(2.*I+1.);
    DrivAxarquia::Pave(Dest,Path,Begin,End,SpainBytes.GetData(),true);
    DrivAxarquia::Town::Geometry G;
    DrivFlanders::Polder::Countryside(G,Path,Begin,End);
    G.Submit(Dest,0,Dest->GetMaterial(0));
    DrivFlanders::Scene(G,Path,Begin,End,FlandersId);
    G.Submit(Dest,2,Dest->GetMaterial(2));
}
