// Called inside DrivScenery. Overlay the shared directory on the surveyed
// walls in city.bin. No second set of buildings or extra road surfaces.
namespace KongPlaces
{
#if __has_include("../OsloStores.inl") || __has_include("../../../DRIV-Beta/Source/DrivOslo/OsloStores.inl")
using V=FVector;
using Tint=FColor;
static const V Z(0.,0.,1.);
static Tint Col(uint32 H){return Paint(H);}
struct Batch
{
    FBatch& Dest;
    void Tri(V A,V B,V C,Tint Colour)
    {
        Dest.Tri(A*100.,B*100.,C*100.,Colour);
    }
    void Panel(V O,V X,V Y,Tint Colour)
    {
        Dest.Quad((O-X-Y)*100.,(O+X-Y)*100.,(O+X+Y)*100.,(O-X+Y)*100.,Colour);
    }
};
// The Hub merges this project into the Kong subdirectory. In the original
// worktree the same type and vector font live in the sibling Oslo module.
#define DRIV_STORE_SIGNS_ONLY
#if __has_include("../OsloStores.inl")
#include "../OsloStores.inl"
#else
#include "../../../DRIV-Beta/Source/DrivOslo/OsloStores.inl"
#endif
#undef DRIV_STORE_SIGNS_ONLY

struct Place
{
    FString Label;
    V Centre,Street,Along;
    V Face=V::ZeroVector,Normal=V::ZeroVector;
    double Depth=0.,Width=0.,Height=0.,Rank=1.e30;
};

struct Directory
{
    TArray<Place> Entries;
    const TArray<V>& Path;
    explicit Directory(const TArray<V>& InPath):Path(InPath)
    {
        TArray<FString> Lines,Cell;
        const FString Filename=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/oslo-places.csv");
        if(!FFileHelper::LoadFileToStringArray(Lines,*Filename))return;
        for(const FString& Row:Lines){
            if(Row.ParseIntoArray(Cell,TEXT(","),false)!=9 || Cell[0]!=TEXT("31"))continue;
            const FString Label=Cell[8].TrimStartAndEnd();
            if(Label.IsEmpty() || Label.Contains(TEXT("Kongshavn")) || Label.Contains(TEXT("Deichman")) ||
               Label.Contains(TEXT("Operahuset")) || Label.Contains(TEXT("Ekebergparken")))continue;
            auto Value=[&](int I){return FCString::Atod(*Cell[I]);};
            const V Centre=(V(Value(1),Value(2),Value(3))-V(-4971.665,4259.7872,0.))*100.;
            if(Centre.ContainsNaN())continue;
            double Best=8500.*8500.;
            V Street=V::ZeroVector,Along=V::ZeroVector;
            for(int I=1;I<Path.Num();++I){
                const V A=Path[I-1],Delta=Path[I]-A;
                if(std::abs(A.X-Centre.X)>8700. || std::abs(A.Y-Centre.Y)>8700.)continue;
                const double Len=Delta.SizeSquared2D();
                if(Len<1.)continue;
                const V Relative=Centre-A;
                const double T=FMath::Clamp((Relative.X*Delta.X+Relative.Y*Delta.Y)/Len,0.,1.);
                const V Q=A+Delta*T;
                const double D=V::DistSquared2D(Q,Centre);
                if(D<Best){Best=D;Street=Q;Along=Delta.GetSafeNormal2D();}
            }
            if(Along.IsNearlyZero())continue;
            Place& L=Entries.AddDefaulted_GetRef();
            L.Label=Label;L.Centre=Centre;L.Street=Street;L.Along=Along;
            L.Depth=FMath::Clamp(Value(6)*72.,1000.,2200.);
        }
    }

    // Match a point to a real frontage, using the nearest part of the wall
    // rather than the building centroid. Long city blocks have many tenants.
    void Observe(const TArray<V>& Polygon,int Kind,double Height)
    {
        if(Kind>=4 || Height<3. || !Entries.Num())return;
        for(int I=0;I<Polygon.Num();++I){
            const V A=Polygon[I],Edge=Polygon[(I+1)%Polygon.Num()]-A;
            const double L=Edge.Size2D();
            if(L<420.)continue;
            const V U=Edge/L,Out=V::CrossProduct(U,Up);
            for(Place& Site:Entries){
                const double T=FMath::Clamp(V::DotProduct(Site.Centre-A,U),210.,L-210.);
                const V Centre=A+U*T;
                const double D=V::DistSquared2D(Site.Centre,Centre);
                if(D>Site.Depth*Site.Depth)continue;
                const V Aim=Site.Street-Centre;
                if(Aim.SizeSquared2D()<840.*840.)continue;
                const double Light=V::DotProduct(Out,Aim.GetSafeNormal2D());
                if(Light<.26)continue;
                const double Rank=std::sqrt(D)+900.*(1.-Light)+FMath::Max(0.,700.-L)*.54;
                if(Rank>=Site.Rank)continue;
                Site.Rank=Rank;
                Site.Normal=Out;
                Site.Width=FMath::Min(765.,L-44.);
                Site.Height=FMath::Clamp(Height*100.-42.,284.,357.);
                Site.Face=A+U*FMath::Clamp(T,Site.Width*.5+18.,L-Site.Width*.5-18.);
            }
        }
    }

    bool Safe(const V& P,double Radius)const
    {
        for(const V& Q:Path)if(V::DistSquared2D(Q,P)<Radius*Radius)return false;
        return true;
    }

    void Install(FBatch& G,const FCityTerrain& Ground)const
    {
        Batch Art{G};
        TArray<V> Used;
        for(const Place& Site:Entries){
            const OsloStoreArt::Shop S(Site.Label);
            auto Clear=[&](V Q,double Gap){
                for(const V& U:Used)if(V::DistSquared2D(U,Q)<Gap*Gap)return false;
                return true;
            };
            if(Site.Width>0. && Clear(Site.Face,810.) && Safe(Site.Face,775.)){
                const V N=Site.Normal,U=V::CrossProduct(Up,N);
                const bool Grocery=S.Kiwi || S.Rema;
                const double H=Grocery?141.:105.;
                const V Top=Site.Face+Up*Site.Height+N*34.;
                G.Box(Top,V(Site.Width+8.,42.,H+9.),OsloStoreArt::Coal,U);
                G.Box(Top-Up*(H*.5+7.),V(Site.Width+17.,50.,9.),S.Trim,U);
                S.Sign(Art,(Top+N*23.)*.01,N,Site.Width*.01,H*.01);
                if(Grocery || S.Store){
                    const double W=FMath::Min(480.,Site.Width*.84);
                    const V A=Site.Face+N*71.+Up*(Site.Height-H*.5-21.);
                    G.Box(A,V(W,134.,12.),S.Main,U);
                    G.Box(A+N*67.-Up*6.,V(W+3.,5.,17.),S.Trim,U);
                    for(double Side:{-1.,1.}){
                        const V Rod=A+U*(W*.46*Side);
                        G.Pole(Rod+N*59.,Rod-N*54.-Up*54.,3.,3.,OsloStoreArt::Zinc,5);
                    }
                }
                Used.Add(Site.Face);
                continue;
            }
            // No confident wall match. A modest two-sided blade beside
            // the correct approach leaves both lanes and trams unobstructed.
            const V Across=(Site.Centre-Site.Street).GetSafeNormal2D();
            const double Distance=(Site.Centre-Site.Street).Size2D();
            if(Distance<1060. || Across.IsNearlyZero())continue;
            V Base=Site.Street+Across*FMath::Clamp(Distance*.52,1050.,1430.);
            if(!Clear(Base,1630.) || !Safe(Base,960.))continue;
            FColor Earth;
            const double Grade=Ground.Height(Base,Earth);
            if(Grade<40. || std::abs(Grade-Site.Street.Z)>340.)continue;
            Base.Z=Grade;
            const bool Big=S.Kiwi || S.Rema || S.School || S.Fuel;
            const double Width=Big?318.:255.,H=Big?144.:105.;
            const V Top=Base+Up*(Big?379.:290.),Axis=Site.Along;
            const V Lateral=V::CrossProduct(Up,Axis);
            for(double J:{-1.,1.}){
                const V D=Lateral*(Width*.396*J);
                G.Pole(Base+D-Up*133.,Top+D,5.4,4.3,OsloStoreArt::Zinc,7);
            }
            G.Box(Top,V(22.,Width+7.,H+7.),OsloStoreArt::Coal,Axis);
            G.Box(Top-Up*(H*.5+6.),V(25.,Width+7.,9.),S.Trim,Axis);
            for(double J:{-1.,1.})
                S.Sign(Art,(Top+Axis*(13.*J))*.01,Axis*J,Width*.01,H*.01);
            Used.Add(Base);
        }
        UE_LOG(LogTemp,Display,TEXT("DRIV: %d mapped businesses and local signs in Kongsveien."),Used.Num());
    }
};
#else
// A standalone checkout of the Kongsveien source has no shared directory.
struct Directory
{
    explicit Directory(const TArray<FVector>&){}
    void Observe(const TArray<FVector>&,int,double){}
    void Install(FBatch&,const FCityTerrain&)const{}
};
#endif
}
