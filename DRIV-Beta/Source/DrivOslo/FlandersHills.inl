// A single 60 m regional height field. The nearby high-resolution road,
/* successive verges and town geometry are streamed separately. */
namespace DrivFlanders::Polder {
static void Hills(UProceduralMeshComponent* Part, UMaterialInterface* Paint,const TArray<uint8>& DEM,const TArray<FVector>& Route){
    using namespace Art;
    Gfx G;
    constexpr int NX=720,NY=450;
    if(DEM.Num()!=NX*NY)return;
    G.P.Reserve(NX*NY);G.N.Reserve(NX*NY);G.Colour.Reserve(NX*NY);
    G.I.Reserve(6*NX*NY);
    for(int Y=0;Y<NY;Y++)for(int X=0;X<NX;X++){
        const int I=X+Y*NX;
        const double Alt=double(DEM[I])-32.;
        const double Dx=double(DEM[FMath::Min(NX*NY-1,I+1)])-double(DEM[FMath::Max(0,I-1)]);
        const double Dy=double(DEM[FMath::Min(NX*NY-1,I+NX)])-double(DEM[FMath::Max(0,I-NX)]);
        const V Normal=V(-Dx,-Dy,120.).GetSafeNormal();
        const int J=(X/4)*37+(Y/3)*89;
        const uint32 Pal[]={0x718338,0x8b9c4b,0x8c923a,0x597435,0x9c9c48,0x879945,0xaf9f54};
        const C Hue=Tone(Alt>75. && J%4<2?0x466535:Pal[J%7]);
        G.Vertex(V(X*60.-13200.,Y*60.-10800.,Alt),Normal,Hue);
        if(X && Y)G.I.Append({I-NX-1,I-1,I,I-NX-1,I,I-NX});
    }
    G.Submit(Part,0,Paint);
    // Field boundaries, copses and hamlet silhouettes farther out.
    TBitArray<> Close(false,NX*NY);
    for(const V& Pt:Route){
        const int X=FMath::RoundToInt((Pt.X*.01+13200.)/60.);
        const int Y=FMath::RoundToInt((Pt.Y*.01+10800.)/60.);
        for(int K=-1;K<=1;K++)for(int J=-1;J<=1;J++){
            const int Cell=X+J+(Y+K)*NX;
            if(Cell>=0 && Cell<NX*NY)Close[Cell]=true;
        }
    }
    for(int I=1203;I<NX*NY-1203;I+=13){
        if(Close[I])continue;
        const int X=I%NX,Y=I/NX;
        const V O(X*60.-13200.,Y*60.-10800.,double(DEM[I])-33.);
        if(I%3==0 && O.Z<82.) {
            const auto A=V(1.,0.,0.),B=V(0.,1.,0.);
            const V P=O+Up*1.1;
            G.Box(P,A*7.4,B*4.8,Up*3.9,Tone(I%5?0xae7552:0xc4b494));
            G.Box(P+Up*4.34,A*7.81,B*5.27,Up*.89,I%3==1?Slate:Tone(0x885241));
        }else{
            const double Size=4.+I%6;
            const V Top=O+Up*Size;
            const C Hue=Tone(I%2?0x596f31:0x4c642f);
            for(int J=0;J<3;J++){
                const V A=V(12.-J*2.,J*4.,0.);
                const V Base=O+V(J*11.,-J*4.,-3.);
                const V Peak=Top+V(J*11.,-J*4.,double((I+J)%4));
                for(int S:{-1,1})G.Tri(Base-A,Base+A,Peak,Hue,V(0.,double(S),0.));
            }
        }
    }
    G.Submit(Part,1,Paint);Part->SetCastShadow(false);
}
}
