// One translucent canvas batch, underneath the instruments. A fresh sample
// of distance and elapsed ride time drives each frame, with no lingering FX.
static void DrawFlandersDust(UCanvas* Canvas,double Distance,double Seconds,double Grit)
{
    if(!Canvas || Grit<=0. || Canvas->ClipX<=0.f || Canvas->ClipY<=0.f)return;
    using V=FVector2f;
    using C=FLinearColor;
    const float Scale=Canvas->ClipY/810.f,W=Canvas->ClipX/Scale;
    FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1.,1.),C::White);
    FCanvasTriangleItem Batch(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,White.Texture);
    Batch.BlendMode=SE_BLEND_Translucent;
    Batch.TriangleList.Reset(1600);
    // Feather each mote, from a warm centre down to invisible at the rim.
    auto Mote=[&](V P,float Width,float Height,C Tone){
        const V U(Width,-Height*.14f),D(.12f*Width,Height);
        const V Edge[]={U,(U+D)*.7071f,D,(D-U)*.7071f,-U,(U+D)*-.7071f,-D,(U-D)*.7071f};
        C Rim=Tone; Rim.A=0.f;
        for(int32 I=0;I<8;++I){
            auto& T=Batch.TriangleList.AddDefaulted_GetRef();
            T.V0_Pos=FVector2D(P*Scale);
            T.V1_Pos=FVector2D((P+Edge[I])*Scale);
            T.V2_Pos=FVector2D((P+Edge[(I+1)%8])*Scale);
            T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
            T.V0_Color=Tone; T.V1_Color=T.V2_Color=Rim;
        }
    };
    // Two plumes at the bottom of the lens, drifting apart as the rider
    // advances. Keep the road's vanishing point and the rider's back clear.
    const double Flow=Distance*.035+Seconds*.28;
    for(int32 N=0;N<146;++N){
        const bool Plume=N<18;
        const double A=double((N*971+43)%389)/389.;
        const double B=double((N*127+89)%283)/283.;
        const double Phase=FMath::Frac(Flow*(Plume?.39+.21*B:.64+.69*B)+.61713*N);
        const double Side=N%2?1.:-1.;
        const double Curl=FMath::Sin(N*47.3+Flow*.83+Phase*3.1);
        const double Spread=.072+.23*A+(.15+.11*B)*Phase+.024*Curl;
        const float X=float(W*(.5+Side*Spread)+26.*Phase*Phase);
        const float Y=float(810.*(1.01-.16*B-Phase*(.21+.32*A)+.028*Curl));
        const float Fade=float(Grit*FMath::Sin(Phase*UE_DOUBLE_PI));
        if(X< -85.f || X>W+85.f || Fade<.035f)continue;
        const V Point(X,Y);
        if(Plume){
            const float Radius=float(49.+90.*Phase+37.*B);
            Mote(Point,Radius,Radius*.64f,C(.82f,.63f,.40f,Fade*.155f));
        }else{
            const float R=float(1.22+2.46*B+1.24*Phase);
            Mote(Point,R*1.9f,R*1.68f,C(.13f,.079f,.038f,Fade*.26f));
            Mote(Point-V(.14f*R,.36f*R),R,R*.89f,C(1.f,.82f,.55f,Fade*.84f));
        }
    }
    if(!Batch.TriangleList.IsEmpty())Canvas->DrawItem(Batch);
}
