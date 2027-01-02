#pragma once
#include "CoreMinimal.h"
#include "DrivMotion.h"
#include <vector>
#ifndef DRIV_KIT_EXTERNAL
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif

// The profile is read once when binding the local DRV2 model. Other riders
// and launches without profile arguments continue to use the authored kit.
struct FDrivOutfit
{
    bool Enabled=false;
    int32 Bike=0, Helmet=0, Glasses=0, Jersey=0, Bibs=0, Gloves=0, Socks=0, Shoes=0;
    double Height=185.;
    int32 Build=1, Persona=0;
    // Both Studio and the ride use signed, 32-bit equipment choices. The
    // negative range is cosmetic only. A legacy client falls back to ID 0.
    static bool IsDye(int32 Id) { return Id>=-0x1ffffff && Id<=-0x1000000; }
    static bool IsCollection(int32 Id)
    {
        return Id>=-108 && Id<=-101;
    }
    void Read()
    {
#ifndef DRIV_KIT_EXTERNAL
        const TCHAR* Args=FCommandLine::Get();
        Enabled|=FParse::Value(Args,TEXT("KitBike="),Bike);
        Enabled|=FParse::Value(Args,TEXT("KitHelmet="),Helmet);
        Enabled|=FParse::Value(Args,TEXT("KitGlasses="),Glasses);
        Enabled|=FParse::Value(Args,TEXT("KitJersey="),Jersey);
        Enabled|=FParse::Value(Args,TEXT("KitBibs="),Bibs);
        Enabled|=FParse::Value(Args,TEXT("KitGloves="),Gloves);
        Enabled|=FParse::Value(Args,TEXT("KitSocks="),Socks);
        Enabled|=FParse::Value(Args,TEXT("KitShoes="),Shoes);
        Enabled|=FParse::Value(Args,TEXT("RiderHeight="),Height);
        Enabled|=FParse::Value(Args,TEXT("RiderBuild="),Build);
        Enabled|=FParse::Value(Args,TEXT("DrivPersona="),Persona);
#endif
        if(!IsDye(Helmet) && (Helmet<0 || Helmet>18)) Helmet=0;
        for(int32* Id:{&Jersey,&Bibs})
            if(!IsDye(*Id) && !IsCollection(*Id)) *Id=std::clamp(*Id,0,9);
        if(Bike<0 || Bike>=int32(UE_ARRAY_COUNT(BikePalette))) Bike=0;
        for(int32* Id:{&Glasses,&Gloves,&Socks,&Shoes})
            *Id=std::clamp(*Id,0,9);
        if(!std::isfinite(Height)) Height=185.;
        Height=std::clamp(Height,135.,225.);
        Build=std::clamp(Build,0,2);
        if(Persona<0 || Persona>8) Persona=0;
    }

private:
    #include "DrivKitPalette.inl"
    struct FSwatch
    {
        FColor Main,Dark,Trim;
        static FColor Colour(uint32 V){return FColor(uint8(V>>16),uint8(V>>8),uint8(V));}
        explicit FSwatch(const uint32* A):Main(Colour(A[0])),Dark(Colour(A[1])),Trim(Colour(A[2])){}
    };
    static double Sat(double A){return std::clamp(A,0.,1.);}
    static double Square(double A){return A*A;}
    static FColor Mix(FColor A,FColor B,double Alpha)
    {
        const double T=Sat(Alpha);
        auto Lerp=[T](int32 L,int32 R){return uint8(L+(R-L)*T+.5);};
        return FColor(Lerp(A.R,B.R),Lerp(A.G,B.G),Lerp(A.B,B.B));
    }
    static FColor Dim(FColor V,double Amount){return Mix(FColor(0,0,0),V,Amount);}
    // Read() runs both before the bike is built and when binding the kit.
    // Resolve the finishes once, after a character's fixed kit takes priority.
    struct FFinish
    {
        int32 Rgb=-1, Pattern=0;
        void Resolve(int32& Id)
        {
            Rgb=IsDye(Id)?-Id-0x1000000:-1;
            Pattern=IsCollection(Id)?-Id-100:0;
            if(Id<0) Id=Pattern;
        }
        FSwatch Palette(const uint32* Base,bool Shorts=false) const
        {
            // Main, contrast panel, binding. Each half works independently.
            static constexpr uint32 P[][6]={
                {0xF5F3EB,0x22242B,0xB7C1C2, 0x17191F,0x2A2D36,0xF5F3EB},
                {0xCD2135,0x86142E,0xFF785A, 0x20171E,0x461A2A,0xCD2135},
                {0x375996,0x1D3463,0x93BFEA, 0x14253D,0x213961,0x77A4D9},
                {0xB9A7DA,0x765D94,0xF7E7DB, 0x302336,0x463052,0xB9A7DA},
                {0x12625E,0x103E42,0xB9CB9D, 0x29342A,0x1A2520,0x7D9E7B},
                {0xE51320,0x99151D,0xFFD000, 0x11131B,0x272A31,0xE51320},
                {0xDB1028,0x99151D,0xFFFEFA, 0x11131B,0x272A31,0xDB1028}
            };
            if(Pattern)
            {
                // Norway and Denmark share the red base, with different crosses.
                static constexpr int32 Rows[]={0,5,1,2,6,6,3,4};
                const int32 Row=Rows[Pattern-1];
                return FSwatch(P[Row]+(Shorts?3:0));
            }
            FSwatch S(Base);
            if(Rgb>=0)
            {
                S.Main=FSwatch::Colour(uint32(Rgb));
                S.Dark=Mix(S.Main,FColor(10,14,22),.23);
                S.Trim=Mix(S.Main,FColor(237,241,243),.22);
            }
            return S;
        }
    };
    FFinish HelmetFinish,ShirtFinish,BibFinish;
    // For moving surfaces, keep local IDs and weights only. No positional
    // test during pedalling and no changes to the authored DRV2 data.
    struct FBody { int32 I; float Reach,Lift,Width; };
    struct FLens { int32 I; FVector Delta; };
    struct FThread { int32 I,A,B,C; float X,Y; };
    std::vector<FBody> Body;
    std::vector<FLens> Shell;
    std::vector<FThread> Threads;
    struct FSeam { int32 I,Left,Right,Lower,Upper; float HeightCm; };
    std::vector<FSeam> Seams;
    std::vector<double> Torso;
    double TorsoWidth=1.,Reach=0.,Lift=0.;
    int32 ShirtCount=0;

    #include "DrivPersona.inl"
    #include "DrivLegs.inl"
    #include "DrivPersonaHead.inl"
    #include "DrivTeamHelmet.inl"

    FColor PanelFabric(const FSwatch& S,double X,double V) const
    {
        const double T=std::abs(X), Side=std::abs(T-1.);
        FColor Dye=S.Main;
        switch(ShirtFinish.Pattern)
        {
        case 1: // Soft ivory body, narrow piping, curved black gusset.
            Dye=Mix(Dye,S.Dark,Sat((.055+.15*Square(1.-V)-Side)*24.));
            if(T<.68 && V>.316 && V<.343) Dye=S.Dark;
            if(T<.04 && V>.79) Dye=S.Trim;
            break;
        case 2:
        case 5:
        case 6:
        {
            // One sample per knitted column. Centre the wordmark between
            // the shoulder seams, above the pockets on the back.
            const double Centre=std::min(T,2.-T);
            const double Across=T<1.?X:(X<0.?X+2.:X-2.);
            const bool Club=ShirtFinish.Pattern==2;
            // Match the Calpe team and national champion strips on the
            // higher-resolution player mesh. The cross wraps at the zip.
            if(!Club){
                const double Pole=std::abs(Across+.37),Bar=std::abs(V-.62);
                if(Pole<.16 || Bar<.106) Dye=S.Trim;
                if(ShirtFinish.Pattern==5 && (Pole<.083 || Bar<.056)) Dye=FColor(3,36,94);
            }else if(V>.47 && V<.759) Dye=S.Trim;
            else if(V>.15 && V<.19) Dye=S.Trim;
            else Dye=Mix(S.Main,S.Dark,.21*Square(std::sin(24.*X+V*2.)));
            if(Centre<.56){
                constexpr int Glyphs[5][7]={
                    {17,17,17,17,17,17,14},{17,25,25,21,19,19,17},
                    {14,17,17,17,17,17,14},{0,0,0,31,0,0,0},{17,17,10,4,10,17,17}
                };
                const double Top=Club?.71:.46;
                const int Col=int(std::round(Across*32.))+14,Row=int((Top-V)*(Club?35.:58.));
                if(Col>=0 && Col<29 && Col%6<5 && V<=Top && Row>=0 && Row<7 &&
                    (Glyphs[Col/6][Row] & (16>>(Col%6)))) Dye=Club?FColor(17,19,27):S.Trim;
            }
            break;
        }
        case 3: // Scarlet centre fading into an arched wine-red yoke.
        {
            const double Line=.72+.1*std::cos(3.14159*T);
            Dye=Mix(S.Main,S.Dark,.9*Sat((V-Line)*6.)+.39*Sat(1.-V*2.));
            Dye=Mix(Dye,S.Trim,Sat(1.12-std::abs(V-Line)*41.)*Sat((.7-Side)*14.));
            Dye=Mix(Dye,S.Dark,Sat((.14+.08*V-Side)*25.));
            break;
        }
        case 4: // Two angled ribs wrapping from the side to the back.
        {
            const double Rib=V-.19*X;
            Dye=Mix(S.Dark,S.Main,Sat(1.65*V+.14));
            Dye=Mix(Dye,S.Dark,Sat((1.15-T)*16.)*Sat((Rib-.438)*42.)*Sat((.582-Rib)*42.));
            Dye=Mix(Dye,S.Trim,Sat((1.15-T)*16.)*Sat(1.1-std::abs(Rib-.61)*40.));
            break;
        }
        case 7: // Tonal shoulders and a fine horizontal welt above the pockets.
            Dye=Mix(S.Main,S.Dark,.36*Sat((V+.09*T-.7)*6.));
            if(V>.365 && V<.412) Dye=S.Trim;
            if(V>.343 && V<=.365) Dye=S.Dark;
            if(T>.84 && T<1.14 && V<.34) Dye=S.Dark;
            break;
        case 8: // Petroleum centre panel, olive piping, ventilated side panels.
        {
            const double Edge=.71+.14*V;
            Dye=Mix(S.Main,S.Dark,Sat((T-Edge)*6.)*Sat((1.54-T)*5.));
            Dye=Mix(Dye,S.Trim,Sat(1.03-std::abs(T-Edge)*27.)*Sat((V-.35)*28.)*Sat((.86-V)*33.));
            if(Side<.115) Dye=Mix(Dye,S.Main,.22+.18*std::cos(142.*V+4.*X));
            break;
        }
        }
        return Dye;
    }
    FColor Fabric(const FSwatch& S,double U,double V) const
    {
        // V runs from hem to collar. U starts and finishes on the zip.
        const double X=(U-.5)*4., T=std::abs(X), Edge=std::abs(T-1.);
        const double Band=std::sin(6.28318530718*U);
        FColor Dye=S.Main;
        if(Persona) return Signature(U,V);
        if(ShirtFinish.Pattern) Dye=PanelFabric(S,X,V);
        else if(ShirtFinish.Rgb<0) switch(Jersey)
        {
            case 0:
                if(T<.37 && V>.43 && V<.75) Dye=S.Dark;
                if(T<.37 && V>.43 && V<.47) Dye=S.Trim;
                if(T<.18 && std::abs(V-.605+.19*X)<.025) Dye=S.Trim;
                break;
            case 1:
                if(Edge<.07) Dye=S.Dark;
                if(T<.25 && std::abs(V-.62)<.015) Dye=S.Dark;
                break;
            case 2:
                if(V<.54-.4*Band) Dye=S.Dark;
                if(std::abs(V-.54+.4*Band)<.051) Dye=S.Trim;
                break;
            case 3:
            {
                const double Ridge=.72-.26*std::abs(std::sin(7.0*X));
                if(V<Ridge) Dye=S.Dark;
                if(V<Ridge && V>Ridge-.074) Dye=S.Trim;
                break;
            }
            case 4:
            {
                const double Wave=V+.071*std::sin(8.*X);
                Dye=Mix(S.Dark,S.Main,Wave*1.7);
                if(std::abs(Wave-.50)<.024 || std::abs(Wave-.62)<.035) Dye=S.Trim;
                break;
            }
            case 5:
                if(V>.405 && V<.68) Dye=S.Dark;
                if(V>.47 && V<.61) Dye=S.Trim;
                break;
            case 6:
                Dye=Mix(S.Dark,S.Main,1.25*V+.24*std::cos(8.*V+3.*X)-.13);
                if(std::abs(V-.57-.24*std::cos(3.*X))<.026) Dye=S.Trim;
                break;
            case 7:
                Dye=Mix(Mix(S.Dark,S.Main,1.65*V),S.Trim,2.8*(V-.61));
                break;
            case 8:
                if(T<.16) Dye=S.Dark;
                if(T<.049) Dye=S.Trim;
                break;
            default:
                Dye=Mix(S.Dark,S.Main,(V-.28)*2.5);
                if(Square(X/.385)+Square((V-.58)/.187)<1. && (V>.56 || std::sin(110.*V)>-.12))
                    Dye=S.Trim;
        }
        if(Edge<.135) Dye=Mix(Dye,S.Dark,.48);
        // Zipped collar, reinforced hems, three stitched rear pockets.
        if(T>1.97 || V>.955 || V<.032) Dye=S.Dark;
        if(T<.68 && V<.34)
        {
            Dye=Mix(Dye,S.Dark,.27);
            if(V>.316 || std::abs(T-.22)<.016 || T>.645) Dye=Dim(Dye,.64);
            if(T>.43 && T<.59 && V>.1 && V<.13) Dye=S.Trim;
        }
        if(T<.13 && V>.812 && V<.87 && std::abs(X+.13-3.*(V-.81))<.109) Dye=S.Trim;
        // Subtle tension folds at the waist and under the arms, fixed
        // to the fabric coordinates so they follow the pedalling motion.
        const double Waist=Sat(1.-std::abs(V-.22)*3.8);
        const double Ripple=std::sin(V*67.-T*6.+1.4*std::sin(X*5.+V*8.));
        const double Gusset=Sat(1.-Edge*3.8)*Sat((.87-V)*4.);
        const double Fold=(.038*Waist+.055*Gusset)*Ripple;
        const double Stitch=Sat(1.-std::abs(Edge-.19-.09*V)*39.)*Sat((.96-V)*12.);
        return Dim(Dye,.96-.06*Square(Band)+.03*std::cos(8.*X)+Fold-.14*Stitch);
    }

    // Subdivide on each original triangle, preserving the UV seam and
    // skinned animation exactly. No external shader or texture is required.
    void Knit(const FDrivMotion& Clip,TArray<FVector>& P,TArray<FVector>& N,
              TArray<FColor>& Paint,TArray<FVector2D>& UV,TArray<int32>& Faces)
    {
        constexpr int32 Zoom=4,Width=32*Zoom+1,HeightRows=22*Zoom+1;
        const FSwatch Dye=ShirtFinish.Palette(JerseyPalette[Jersey]);
        Threads.clear(); Seams.clear();
        ShirtCount=Paint.Num();
        Torso.resize(ShirtCount);
        std::vector<int32> Map(Width*HeightRows);
        double RiseAtRow[HeightRows]{};
        const int32 First=int32(Clip.Shirt);
        auto V=[&](int32 I){return 1.-FDrivMotion::Real(Clip.UV+8*I+4);};
        auto Id=[&](int32 K){return int32(Clip.Index(K))-First;};
        Faces.SetNumUninitialized(0);
        for(int32 Row=0;Row<HeightRows;++Row)
        for(int32 Col=0;Col<Width;++Col)
        {
            const int32 R=std::min(21,Row/Zoom),Q=std::min(31,Col/Zoom);
            const float X=float(Col-Q*Zoom)/Zoom,Y=float(Row-R*Zoom)/Zoom;
            const int32 Base=int32(Clip.Split)+6*(32*R+Q);
            const int32 A=Id(Base),B=Id(Base+1),C=Id(Base+2),D=Id(Base+4);
            const int32 Index=Row*Width+Col;
            const double U=double(Col)/(Width-1),T=V(A)+(V(C)-V(A))*Y;
            RiseAtRow[Row]=T;
            if(Row%Zoom==0 && Col%Zoom==0)
            {
                Map[Index]=X==0.f?(Y==0.f?A:C):(Y==0.f?B:D);
                Paint[Map[Index]]=Fabric(Dye,U,T);
                Torso[Map[Index]]=Sat(T/.875);
            }
            else
            {
                const int32 L=Paint.Add(Fabric(Dye,U,T));
                Map[Index]=L;
                P.Add(FVector::ZeroVector); N.Add(FVector::UpVector); UV.Add(FVector2D(U,1.-T));
                if(X+Y<=1.f) Threads.push_back({L,A,B,C,X,Y});
                else Threads.push_back({L,D,C,B,1.f-X,1.f-Y});
            }
            if(!Row || !Col) continue;
            const int32 I=Map[Index-Width-1],J=Map[Index-Width],K=Map[Index-1],L=Map[Index];
            Faces.Add(I);Faces.Add(J);Faces.Add(K);
            Faces.Add(J);Faces.Add(L);Faces.Add(K);
        }
        // Keep the waist and zipper closed. The three rear compartments
        // billow independently between the stitches, below a rolled lip.
        for(int32 Row=1;Row<HeightRows-1;++Row)
        for(int32 Col=1;Col<Width-1;++Col)
        {
            const int32 J=Row*Width+Col;
            const double X=(double(Col)/(Width-1)-.5)*4., T=std::abs(X);
            const double H=RiseAtRow[Row];
            if(H<.026 || H>.75 || T>1.55)continue;
            const double Pocket=Sat((.68-T)*19.)*Sat((H-.028)*19.)*Sat((.349-H)*35.);
            const double Lip=.23*Sat(1.-std::abs(H-.323)*65.);
            const double Cell=Square(std::cos(6.93*X));
            const double Fill=Sat((.321-H)*13.)*(X<-.22?.58:(X>.22?.78:1.04));
            const double Side=Sat(1.-std::abs(T-1.06)*2.6)*Sat(1.-std::abs(H-.30)*2.28)*Sat((H-.026)*15.);
            const double Fold=std::sin(67.*H-6.*T+1.4*std::sin(5.*X+H*8.));
            const double HeightCm=Pocket*(Lip+.08+Fill*(.18+.82*Cell))+.155*Side*Fold;
            if(std::abs(HeightCm)>.001)
                Seams.push_back({Map[J],Map[J-1],Map[J+1],Map[J-Width],Map[J+Width],float(HeightCm)});
        }
    }
public:
    void SetStroke(double Cycle,double Torque,double Standing)
    {
        if(Enabled)LoadStroke(Cycle,Torque,Standing);
    }
    void AdjustCuff(TArray<FVector>* P,TArray<FVector>* N) const
    {
        if(Enabled && Persona==1) PoseTrim(P,N);
    }
    int32 ShadeStart=0, ShadeEnd=0;

    void SetPower(double Watts,TArray<FColor>* Swatches,double Dt=1.) { ChangeJacket(Watts,Swatches,Dt); }
    void Bind(const FDrivMotion& Clip,TArray<FVector>* P,TArray<FVector>* N,
              TArray<FVector2D>* UV,TArray<FColor>* Swatches,TArray<int32>* Faces);
    void Fit(TArray<FVector>* P) const;
    void ApplyKnit(TArray<FVector>* P,TArray<FVector>* N) const;
    void Pose(TArray<FVector>* P,TArray<FVector>* N) const { Fit(P); ApplyKnit(P,N); }
};
#include "DrivOutfit.inl"
