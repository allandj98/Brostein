// All lens drops and particles share one alpha canvas submission.
// A fixed distribution on the ride clock survives replay, pause and seek.
void FOsloWeather::Overlay(ADrivPawn& P,UCanvas* Canvas)
{
    if(!Active || !Canvas || Rain<.015 || Indoors || Canvas->ClipY<20.f || Canvas->ClipX<20.f)return;
    using V=FVector2f;
    using C=FLinearColor;
    const float Scale=Canvas->ClipY/900.f,W=Canvas->ClipX/Scale,T=float(P.Seconds);
    const bool Snow=Season==2;
    FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1.,1.),C::White);
    FCanvasTriangleItem Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,White.Texture);
    Item.BlendMode=SE_BLEND_Translucent;
    Item.TriangleList.Reset(2350);
    auto Tri=[&](V A,V B,V D,C CA,C CB,C CD){
        auto& R=Item.TriangleList.AddDefaulted_GetRef();
        R.V0_Pos=FVector2D(A*Scale);R.V1_Pos=FVector2D(B*Scale);R.V2_Pos=FVector2D(D*Scale);
        R.V0_UV=R.V1_UV=R.V2_UV=FVector2D::ZeroVector;
        R.V0_Color=CA;R.V1_Color=CB;R.V2_Color=CD;
    };
    auto Glint=[&](V Point,V U,V D,C Colour){
        C Edge=Colour;Edge.A=0.f;
        for(float S:{-1.f,1.f}){
            Tri(Point,Point-U*S,Point-D*S,Colour,Edge,Edge);
            Tri(Point,Point-D*S,Point+U*S,Colour,Edge,Edge);
        }
    };
    FRandomStream Field(60913);
    const float Flow=float(FMath::Clamp(P.Speed*.036,0.,.8));
    const float Gust=float(Crosswind);
    const float Amount=float(Rain);
    for(int I=0;I<435;++I){
        const float A=Field.FRand(),B=Field.FRand(),Near=Field.FRand(),D=Field.FRand();
        const float Y=FMath::Frac(A+T*(Snow?.079f+.26f*Near:.97f+1.42f*Near));
        const float Drift=Snow?23.f*std::sin(5.1f*Y+B*51.f):0.f;
        const float X=W*(B-.5f)*(1.27f+Near*Flow*(Y-.25f))+W*.5f-Gust*44.f*(Y-.5f)+Drift;
        if(X<0.f || X>W)continue;
        const V Centre(X,950.f*Y-22.f);
        const float Fade=Amount*(.23f+.65f*D)*(.37f+.63f*Near);
        const float R=.42f+1.82f*Near*Near;
        if(Snow){
            Glint(Centre,V(R*1.6f,0.f),V(.22f,R*2.f),C(.97f,.995f,1.f,Fade));
        }else{
            const V Tail=Centre+V((X-W*.5f)*Flow*.029f-Gust*2.2f,6.f+24.f*Near);
            const V Edge(.37f+.33f*D,0.f);
            const C Ice(.71f,.84f,.96f,.53f*Fade);
            Tri(Centre,Tail-Edge,Tail+Edge,C(.58f,.76f,.92f,0.f),Ice,Ice);
        }
    }
    if(!Snow)for(int I=0;I<29;++I){
        const float X=Field.FRand(),Y=Field.FRand(),Size=Field.FRand(),Seed=Field.FRand();
        const float Age=FMath::Frac(Seed+T*(.105f+.18f*Size));
        const float Fade=Amount*FMath::SmoothStep(0.f,.045f,Age)*(1.f-FMath::SmoothStep(.62f,.94f,Age));
        const float Span=(2.f+8.f*Size*Size)*(.5f+.5f*Fade);
        const float Slide=Age*Age*Size;
        const V Mid(X*W+2.7f*std::sin(16.f*Slide),Y*880.f+Slide*164.f);
        if(FMath::Abs(Mid.X-.5f*W)<.15f*W && Mid.Y>250.f)continue;
        const V Across(Span,0.f),Down(0.f,Span*(1.f+.4f*Age));
        Glint(Mid-Down*.19f,Across,Down,C(.01f,.044f,.083f,.68f*Fade));
        Glint(Mid+Down*.33f,Across,Down*.77f,C(.7f,.91f,1.f,.44f*Fade));
        Glint(Mid-Down*.48f-Across*.23f,Across*.65f,Down*.31f,C(.99f,.99f,1.f,.97f*Fade));
        Glint(Mid+Down*.59f+Across*.18f,Across*.51f,Down*.21f,C(.67f,.85f,.96f,.73f*Fade));
    }
    if(!Item.TriangleList.IsEmpty())Canvas->DrawItem(Item);
}
