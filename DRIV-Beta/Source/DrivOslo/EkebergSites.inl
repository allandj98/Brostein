// The standalone Kongsveien world uses centimetres and oriented, full-size
// boxes. Adapt that interface to ValleyArt once, so changes to the original
// opera house and five-section Oslo tram carry across to all Oslo routes.
namespace EkebergGeometry
{
namespace DrivScenery
{
static FColor Paint(uint32 RGB,double Gain=1.){return Col(RGB,Gain);}
static FColor Shade(FColor C,double K){return Col((uint32(C.R)<<16)|(uint32(C.G)<<8)|C.B,K);}
static FColor Mix(FColor A,FColor B,double Weight)
{
    double T=FMath::Clamp(Weight,0.,1.);
    return FColor(uint8(A.R+(B.R-A.R)*T),uint8(A.G+(B.G-A.G)*T),uint8(A.B+(B.B-A.B)*T));
}
struct FBatch
{
    ValleyArt::Batch& Mesh;
    V Origin,Forward,Right,Vertical;
    FBatch(ValleyArt::Batch& In,V Start,V Along)
        : Mesh(In),Origin(Start),Forward(Along.GetSafeNormal()),
          Right(V::CrossProduct(V::UpVector,Forward).GetSafeNormal()),Vertical(V::CrossProduct(Forward,Right)) {}
    V Offset(V Delta) const {return (Forward*Delta.X+Right*Delta.Y+Vertical*Delta.Z)*.01;}
    V World(V P) const {return Origin+Offset(P);}
    int32 Vertex(V P,V Normal,FColor TintValue)
    {
        return Mesh.Vertex(World(P),Offset(Normal).GetSafeNormal(),TintValue);
    }
    void Face(int32 A,int32 B,int32 C){Mesh.Face(A,B,C);}
    void Box(V P,V Scale,FColor C,V X=V::ForwardVector)
    {
        Mesh.Box(World(P),Offset(X)*(.5*Scale.X),Offset(V::CrossProduct(V::UpVector,X))*(.5*Scale.Y),Vertical*(.005*Scale.Z),C);
    }
    void Tri(V A,V B,V C,FColor TintValue){Mesh.Tri(World(A),World(B),World(C),TintValue);}
    void Quad(V A,V B,V C,V D,FColor TintValue){Mesh.Quad(World(A),World(B),World(C),World(D),TintValue);}
    void Pole(V A,V B,double Base,double End,FColor C,int Sides=5,bool Cap=false)
    {
        Mesh.Pole(World(A),World(B),.01*Base,.01*End,C,Sides);
        if(Cap){
            V X,Y;
            const V Axis=(World(B)-World(A)).GetSafeNormal();
            Axis.FindBestAxisVectors(X,Y);
            Y=V::CrossProduct(Axis,X);
            V Last=X;
            for(int I=1;I<=Sides;++I){
                const double T=UE_TWO_PI*I/Sides;
                V Next=X*std::cos(T)+Y*std::sin(T);
                Mesh.Tri(World(B),World(B)+Last*(End*.01),World(B)+Next*(End*.01),C);
                Last=Next;
            }
        }
    }
};
using FKongBatch=FBatch;
}
namespace KongDrivScenery=DrivScenery;
// Kongsveien models use local scalar Z coordinates in centimetres. In this
// scope the outer ValleyArt::Z unit vector is intentionally hidden by those.
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable:4459)
#endif
// Merge-Worlds gives the same source a Kong prefix in the packaged client.
#if __has_include("Kong/KongDrivOpera.inl")
#include "Kong/KongDrivTram.inl"
static void Opera(DrivScenery::FBatch& Batch)
#include "Kong/KongDrivOpera.inl"
#include "Kong/KongKongshavn.inl"
#include "Kong/KongDrivNisse.inl"
static void Quays(DrivScenery::FBatch& Batch)
{
#include "Kong/KongDrivBjorvika.inl"
#include "Kong/KongDrivPlass.inl"
#include "Kong/KongDrivBarcode.inl"
#include "Kong/KongOsloPark.inl"
}
#else
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivTram.inl"
static void Opera(DrivScenery::FBatch& Batch)
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivOpera.inl"
#include "../../../DRIV-Kongsveien/Source/DrivOslo/Kongshavn.inl"
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivNisse.inl"
static void Quays(DrivScenery::FBatch& Batch)
{
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivBjorvika.inl"
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivPlass.inl"
#include "../../../DRIV-Kongsveien/Source/DrivOslo/DrivBarcode.inl"
#include "../../../DRIV-Kongsveien/Source/DrivOslo/OsloPark.inl"
}
#endif

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

static void Ekebergbanen(Batch& B,const TArray<V>& Path,int First,int End,double Offset,double Height,int Stop)
{
    auto Track=[&](double S,double Lateral,double Lift){
        const int I=int(S*.5);
        const V Along=(Path[I+1]-Path[I-1]).GetSafeNormal();
        const V Side=V::CrossProduct(V::UpVector,Along).GetSafeNormal();
        return FMath::Lerp(Path[I],Path[I+1],S*.5-I)*.01+Side*(Lateral-Offset)+Z*(Height+Lift);
    };
    const Tint Gravel=Col(0x666260),Steel=Col(0x989ca0),Stone=Col(0x8b8983),Wood=Col(0x56483b);
    for(int S=First;S<End;S+=4){
        auto A=[&](double D,double H){return Track(S,D,H);};
        auto C=[&](double D,double H){return Track(S+4,D,H);};
        // A stone retaining wall separates the raised line from the cycle lane.
        B.Quad(A(-5.54,-.15),C(-5.54,-.15),C(1.75,-.15),A(1.75,-.15),Gravel);
        B.Quad(A(1.75,-3.5),A(1.75,-.15),C(1.75,-.15),C(1.75,-3.5),Col(0x77746f,.90+.05*std::sin(S)));
        B.Quad(A(1.57,-.115),C(1.57,-.115),C(1.83,-.115),A(1.83,-.115),Stone);
        const V Tangent=(C(0.,0.)-A(0.,0.)).GetSafeNormal();
        const V Side=V::CrossProduct(Z,Tangent).GetSafeNormal();
        for(double D:{0.,-3.78}){
            for(int K=0;K<5;++K)
                B.Panel(Track(S+.4+.8*K,D,-.117),Tangent*.125,Side*1.21,Wood);
            for(double Rail:{-.718,.718}){
                V Start=A(D+Rail,-.04),Finish=C(D+Rail,-.04);
                B.Box((Start+Finish)*.5,(Finish-Start)*.506,Side*.049,Z*.063,Steel);
            }
        }
        if((S-First)%28==0){
            const V Foot=A(-1.89,-.15);
            B.Pole(Foot,Foot+Z*6.8,.095,.055,Col(0x454a4b),7);
            B.Pole(A(-4.29,5.77),A(.56,5.77),.042,.042,Stone,5);
            for(double D:{0.,-3.78}){
                B.Pole(A(-1.89,6.49),A(D,5.77),.027,.027,Steel,5);
                B.Pole(A(D,5.77),A(D,5.5),.049,.049,Col(0x544e4d),5);
            }
        }
        if((S-First)%14==0){
            for(double D:{0.,-3.78})
                B.Pole(A(D,5.5),Track(FMath::Min(S+14,End),D,5.5),.014,.014,Col(0x4b463e),4);
        }
    }
    // The articulated tram is stopped on the track nearest the road.
    constexpr double Centres[]={13.085,5.69,0.,-5.69,-13.085};
    for(int PartIndex=0;PartIndex<5;++PartIndex){
        const double S=Stop+Centres[PartIndex];
        DrivScenery::FBatch Tram(B,Track(S,0.,.033),Track(S+3.,0.,0.)-Track(S-3.,0.,0.));
        MakeOsloTram(Tram,PartIndex,true);
    }
}
}

// The surveyed facades supersede the block proxies from the valley baker.
// Remove only the corresponding buildings and trees in the stair corridor.
static bool EkebergPlaceholder(const Prop& A)
{
    const V Local=A.P-V(-4971.665,4259.7872,0.);
    if(A.Kind>=1 && A.Kind<=3)
        return Local.X< -1100. && Local.X> -1181. && Local.Y>462. && Local.Y<486.;
    if(A.Kind<4 || A.Kind>7)return false;
    if(V::DistSquared2D(Local,V(-1197.,471.,0.))<14.*14.)return true;
    if(V::DistSquared2D(Local,V(77.,145.,0.))<20.*20.)return true;
    if(V::DistSquared2D(Local,V(-254.,294.4,0.))<20.*20.)return true;
    const V From=Local-V(43.45,458.87,0.);
    const double Along=-.43051*From.X+.902586*From.Y;
    const double Across=-.902586*From.X-.43051*From.Y;
    return Along> -93. && Along<236. && Across> -65. && Across<39.;
}

// Translate from the common Kongsveien survey datum into the Oslo road
// network. Dawn Patrol starts partway through the same Ekeberg section.
static void EkebergSites(Batch& B,const TArray<V>& Path,int StationOffset=0)
{
    if(!Path.IsValidIndex((3480-StationOffset)/2))return;
    const V Datum(-4971.665,4259.7872,0.);
    EkebergGeometry::DrivScenery::FBatch City(B,Datum,V::ForwardVector);
    EkebergGeometry::KongshavnSchool(City);
    for(int S:{1576,1882,2230,2392,2986}){
        const int I=(S-StationOffset)/2;
        const V Axis=(Path[I+1]-Path[I-1]).GetSafeNormal2D();
        const V Foot=Path[I]+V::CrossProduct(Z,Axis)*(S<2296?432.:409.)+Z*9.;
        EkebergGeometry::KongshavnCycleSign(City,Foot-Datum*100.,Axis);
    }
    // The return connector cuts the eastern side of the traffic island.
    // Keep a clear swept path for both lanes and their chase cameras.
    const V Island=Datum+V(-620.818,955.748,13.42);
    EkebergGeometry::DrivScenery::FBatch Plinth(B,Island,V::ForwardVector);
    Plinth.Pole(Z*(-230.),V::ZeroVector,484.,484.,Col(0x9d9a8e),48,true);
    Plinth.Pole(Z*(-10.),Z*8.,468.,468.,Col(0x6d904b),48,true);
    Plinth.Pole(Z*7.,Z*37.,233.,218.,Col(0x41444a),36,true);
    Plinth.Pole(Z*36.,Z*45.,219.,219.,Col(0xbcb6ac),36,true);
    for(int K=0;K<36;++K){
        const V Axis=Dir(K*UE_TWO_PI/36.);
        B.Box(Island+Axis*4.76,Axis*.091,V::CrossProduct(Z,Axis)*.40,Z*.085,Col(0xbab6ad));
    }
    EkebergGeometry::DrivScenery::FBatch Santa(B,Island+Z*.45,V::ForwardVector);
    EkebergGeometry::MakeOsloSanta(Santa,.28);
    EkebergGeometry::Ekebergbanen(B,Path,1600-StationOffset,2160-StationOffset,7.66,1.94,1960-StationOffset);
    EkebergGeometry::Ekebergbanen(B,Path,2496-StationOffset,3364-StationOffset,10.75,2.23,2730-StationOffset);
    if(StationOffset || Path.Num()<4150)return;
    if(!FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/oslo-horizon.bin")) &&
       !FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("DrivData/oslo-horizon.bin"))){
        EkebergGeometry::Opera(City);
        EkebergGeometry::Quays(City);
    }
    // Surveyed pitches along Ekebergveien, using the common Oslo goals,
    // penalty boxes, alternating turf, corner lights and painted touchlines.
    for(V Centre:{V(-6656.1,5849.7,141.35),V(-6954.2,5971.4,139.37),V(-7021.8,6117.7,140.89)}){
        const Prop Ground={30,Centre,2.769,105.,68.,0.,TEXT("PITCH")};
        FGrefsenSite(B,Ground,105.,68.).Pitch();
    }
}
