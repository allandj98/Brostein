// BE1. Distances, widths, offsets and heights are in metres.
// All surface decisions (including camera, HUD and audio) share one set of intervals.
namespace DrivFlanders {
struct Place { double S,Side; FString Type,Name; };
struct Span { double A,B; };
}
#include "DrivRoadClearance.h"
struct FFlandersCourse {
    DrivFlanders::RoadClearance Pavement;
    TArray<DrivFlanders::Place> Features, Marks;
    TArray<DrivFlanders::Span> Setts,Event;
    TArray<uint8> DEM,Land; TArray<float> HalfWidth;
    double View[12]={};
    double Half(double S)const{
        const double I=FMath::Clamp(.5*S,0.,double(HalfWidth.Num()-1));
        const int32 K=int32(I);
        return FMath::Lerp(double(HalfWidth[K]),double(HalfWidth[FMath::Min(K+1,HalfWidth.Num()-1)]),I-K);
    }
    static double Amount(const TArray<DrivFlanders::Span>& List,double S,double Ramp){
        for(const auto& R:List){
            if(S<R.A)break;
            if(S<R.B)return Ramp>0.?FMath::SmoothStep(0.,Ramp,FMath::Min(S-R.A,R.B-S)):1.;
        }
        return 0.;
    }
    bool Read(const FString& File,double End){
        TArray<FString> Lines,Fields;
        if(IFileManager::Get().FileSize(*File)>5000000 || !FFileHelper::LoadFileToStringArray(Lines,*File)
           || Lines.Num()<12 || Lines[0]!=TEXT("BE1"))return false;
        int32 Count=0;Land.Init(0,1+int32(End*.5));HalfWidth.Init(2.7f,1+int32(End*.5));
        for(int32 I=1;I<Lines.Num();++I){
            if(Lines[I].IsEmpty())continue;
            if(Lines[I].ParseIntoArray(Fields,TEXT("|"),false)!=4 || !Fields[1].IsNumeric() || !Fields[2].IsNumeric())return false;
            const double S=FCString::Atod(*Fields[1]),D=FCString::Atod(*Fields[2]);
            if(!FMath::IsFinite(S) || !FMath::IsFinite(D) || S<0. || S>End || Fields[3].Len()>100)return false;
            const FString& Key=Fields[0];
            if(Key==TEXT("dem")){
                if(Fields[3].Len()!=96 || DEM.Num()+48>324000 || int32(S)*48!=DEM.Num())return false;
                const int At=DEM.AddUninitialized(48);
                if(HexToBytes(Fields[3],DEM.GetData()+At)!=48)return false;
            }else if(Key==TEXT("land")){if(D<=S || D>End)return false; for(int32 K=int32(S*.5);K<int32(D*.5);++K)Land[K]=uint8(FCString::Atoi(*Fields[3]));} else if(Key==TEXT("stone") || Key==TEXT("race") || Key==TEXT("width")){
                if(D<=S || D>End)return false;
                if(Key==TEXT("width")){
                    const double Radius=FCString::Atod(*Fields[3]);
                    if(!FMath::IsFinite(Radius) || Radius<1.45 || Radius>6.)return false;
                    for(int32 K=int32(S*.5);K<=int32(D*.5);++K)HalfWidth[K]=float(Radius);
                }else{
                    auto& List=Key==TEXT("stone")?Setts:Event;
                    if(List.Num() && S<List.Last().B)return false;
                    List.Add(DrivFlanders::Span{S,D});
                }
            }else if(Key==TEXT("view")){
                if(Count>=12)return false;
                View[Count++]=S;
            }else if(Key==TEXT("mark"))Marks.Add(DrivFlanders::Place{S,D,Key,Fields[3]});
            else{
                if(FMath::Abs(D)>500.)return false;
                Features.Add(DrivFlanders::Place{S,D,Key,Fields[3]});
            }
        }
        for(int K=0;K<4;++K){
            const auto Old=HalfWidth;
            for(int J=1;J<Old.Num()-1;++J)HalfWidth[J]=.25f*(Old[J-1]+2*Old[J]+Old[J+1]);
        }
        auto ByStation=[](const DrivFlanders::Place& A,const DrivFlanders::Place& B){return A.S<B.S;};
        Marks.Sort(ByStation);Features.Sort(ByStation);
        return DEM.Num()==324000 && Count==12 && !Setts.IsEmpty() && !Event.IsEmpty() && !Marks.IsEmpty() && !Features.IsEmpty();
    }
};
namespace DrivFlanders {
// Only valid during a synchronous game-thread mesh build. No state is shared between rides.
static const FFlandersCourse* Drawing=nullptr;
inline const TArray<Place>& Places(){return Drawing->Features;}
inline double Width(double S){return Drawing->Half(S);}
inline bool Stones(double S){return FFlandersCourse::Amount(Drawing->Setts,S,0.)>0.;}
inline bool Race(double S){return FFlandersCourse::Amount(Drawing->Event,S,0.)>0.;}
}
bool ADrivPawn::OnCobbles()const{return InNetwork()?Network->At(Metres).Rock>0:Ronde && FFlandersCourse::Amount(Ronde->Setts,Metres,0.)>0.;}
double ADrivPawn::CobblesMotion()const{
    if(InNetwork()){
        const auto& Road=Network->At(Metres);
        return bPausedRide?0.:Road.Rock*.18*FMath::SmoothStep(.12,2.,Speed)*FMath::SmoothStep(0.,1.5,FMath::Min(Metres-Road.A,Road.B-Metres));
    }
    if(!Ronde || bPausedRide || Speed<.12)return 0.;
    // Make the surface perceptible even at climbing speeds on the steep
    // Muur. Both transitions occur strictly inside the recorded sector.
    const double Roll=FMath::SmoothStep(.12,1.5,Speed)*(.68+.32*FMath::SmoothStep(1.5,10.,Speed));
    return FFlandersCourse::Amount(Ronde->Setts,Metres,1.25)*Roll;
}
double ADrivPawn::FlandersCrowd()const{
    return Ronde?.87*FFlandersCourse::Amount(Ronde->Event,Metres,18.):0.;
}
const double* ADrivPawn::RondeViews()const{return Ronde->View;}
