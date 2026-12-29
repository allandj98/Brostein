// One translucent, untextured canvas batch, behind the instruments. Event
// time is the ride clock so droplets stop in place when the ride is paused.
static void DrawRingSpray(UCanvas* Canvas,double Age,int Seed,FVector2D Nozzle)
{
    if(!Canvas || !(Age>=0. && Age<3.5) || Canvas->ClipX<=0.f || Canvas->ClipY<=0.f)return;
    using V=FVector2f;
    using C=FLinearColor;
    const float T=float(Age), Scale=Canvas->ClipY/810.f, W=Canvas->ClipX/Scale;
    const float Span=FMath::Min(W,1550.f);
    const V Centre(.5f*W,405.f);
    const C Ice(.78f,.95f,1.f), Sky(.34f,.71f,.97f), Shade(.016f,.052f,.097f);
    auto Alpha=[](C Tint,float A){Tint.A=A;return Tint;};
    auto Ease=[](float A,float B,float Time){return FMath::SmoothStep(A,B,Time);};
    FCanvasTileItem White(FVector2D::ZeroVector,FVector2D(1.,1.),C::White);
    FCanvasTriangleItem Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,White.Texture);
    Item.BlendMode=SE_BLEND_Translucent;
    Item.TriangleList.Reset(3600);
    auto Tri=[&](V A,V B,V D,C CA,C CB,C CD){
        auto& R=Item.TriangleList.AddDefaulted_GetRef();
        R.V0_Pos=FVector2D(A*Scale);R.V1_Pos=FVector2D(B*Scale);R.V2_Pos=FVector2D(D*Scale);
        R.V0_UV=R.V1_UV=R.V2_UV=FVector2D::ZeroVector;
        R.V0_Color=CA;R.V1_Color=CB;R.V2_Color=CD;
    };
    auto Streak=[&](V From,V To,float Width,C Colour){
        const V Axis=(To-From).GetSafeNormal(), Side(-Axis.Y*Width,Axis.X*Width);
        Tri(From,To+Side,To-Side,Alpha(Colour,0.f),Colour,Colour);
    };
    auto Glint=[&](V Point,V Size,C Light){
        const V U(Size.X,-.26f*Size.X), D(.18f*Size.Y,Size.Y);
        const C Edge=Alpha(Light,0.f);
        Tri(Point,Point-U,Point-D,Light,Edge,Edge);
        Tri(Point,Point-D,Point+U,Light,Edge,Edge);
        Tri(Point,Point+U,Point+D,Light,Edge,Edge);
        Tri(Point,Point+D,Point-U,Light,Edge,Edge);
    };

    // A very short pair of jets off the windshield, then a fan of finer
    // particles. Only the airborne phase follows the projected car.
    const V Source=V(Nozzle)/Scale;
    const bool Visible=Source.X>-.2f*W && Source.X<W*1.2f && Source.Y>0.f && Source.Y<970.f;
    const float Pulse=Ease(0.f,.026f,T)*(1.f-Ease(.17f,.30f,T));
    if(Visible && Pulse>0.f){
        for(float Side:{-1.f,1.f}){
            const V Base=Source+V(7.f*Side,0.f);
            const V Tip=Base+V(49.f+38.f*Side,-81.f+14.f*Side);
            const float Reach=Ease(0.f,.091f,T);
            const V Top=Base+(Tip-Base)*Reach;
            Streak(Base,Top,12.f,Alpha(Sky,.12f*Pulse));
            Streak(Base,Top,2.6f,Alpha(Ice,.33f*Pulse));
            Streak(Top,Base,.82f,Alpha(Ice,.84f*Pulse));
            Glint(Top,V(27.f,24.f),Alpha(Ice,.24f*Pulse));
        }
    }
    // Draws consume the same random numbers at every age. A frame skip
    // changes the sampled motion, never the position of a hit on the lens.
    FRandomStream Stream(Seed);
    auto R=[&](){return Stream.FRand();};
    for(int32 J=0;J<137;++J){
        const float U=R(),Vary=R(),Size=R(),Phase=R(),Run=R(),Delay=R(),Tilt=R(),Life=R();
        const bool Large=J<18, Mist=J>=60;
        const float Hit=.157f+Delay*.234f+U*.066f;
        const float A=T-Hit;
        const float X=(U*U*.42f+U*.43f-.47f)*Span;
        const float Y=(Vary-.55f)*575.f+(U-.33f)*126.f;
        const V Target=Centre+V(X,Y);
        const float Radius=Large?7.f+9.f*Size:Mist?1.15f+1.9f*Size:2.15f+3.9f*Size;
        // Keep the rider, vanishing point and navigation cues legible.
        const float Clear=.28f+.72f*Ease(.035f,.146f,FMath::Abs(X)/Span);
        if(A<0.f){
            if(!Visible || Pulse<=0.f || T<Delay*.119f)continue;
            const float P=(T-Delay*.119f)/(Hit-Delay*.119f);
            const V Wind(42.f+65.f*(Tilt-.5f),-121.f-84.f*Run);
            auto Arc=[&](float F){return Source+(Target-Source)*(F*F)+Wind*(3.f*F*(1.f-F));};
            const V End=Arc(P);
            const float Bright=Pulse*Clear*(.24f+Life*.64f);
            Streak(Arc(FMath::Max(0.f,P-.082f)),End,.57f+1.3f*P,Alpha(Ice,Bright));
            Glint(End,V(2.3f,2.8f),Alpha(Ice,Bright));
            continue;
        }
        const float EndTime=Mist?.61f+.76f*Life:Large?2.24f+.78f*Life:1.34f+1.31f*Life;
        if(A>=EndTime)continue;
        const float Opacity=Clear*(1.f-Ease(EndTime*.51f,EndTime,A));
        const float Impact=1.f-Ease(0.f,.094f,A);
        const float Slide=FMath::Max(0.f,A-.16f-.78f*Run);
        const float Travel=Slide*Slide*(Large?23.f+31.f*Run:6.f+12.f*Run);
        const float Drift=FMath::Sin(Travel*.045f+Phase*6.28f)-FMath::Sin(Phase*6.28f);
        const V Point=Target+V(Travel*(.18f*Tilt-.063f)+Drift*1.67f,Travel);
        const float Width=Radius*(1.f+Impact*.38f)*(.69f+.31f*Opacity);
        const float Height=Width*(.84f+.23f*Phase+FMath::Min(.58f,Slide*.37f));
        if(Point.Y-Height>810.f || Point.X+Width<0.f || Point.X-Width>W)continue;
        if(Mist){
            Glint(Point+V(.5f,.8f),V(Width*1.4f,Height*1.5f),Alpha(Shade,.52f*Opacity));
            Glint(Point,V(Width,Height),Alpha(Ice,.95f*Opacity));
            continue;
        }
        if(Travel>Height){
            const float Trail=Opacity*Ease(Height,4.f*Height,Travel);
            Streak(Target,Point,Width*.36f,Alpha(Sky,.15f*Trail));
            Streak(Target,Point-V(.37f*Width,0.f),.79f,Alpha(Ice,.33f*Trail));
        }
        // The top of each bead catches the sky. An asymmetrical inner
        // shadow and lower caustic suggest the rounded lens over the road.
        const int32 Count=Large?15:9;
        V LastInner=Point,LastEdge=Point;
        C LastTone=Shade;
        const C CentreTone=Alpha(Sky,Opacity*(.082f+Impact*.18f));
        for(int32 K=0;K<=Count;++K){
            const float Angle=6.2831853f*K/Count;
            const float Dx=FMath::Cos(Angle), Dy=FMath::Sin(Angle);
            const float Pinch=1.f+.074f*FMath::Sin(3.f*Angle+Phase*6.28f)+.14f*Dy;
            const V Ray(Width*(Dx*Pinch+Dy*(Tilt-.5f)*.28f),Height*Dy);
            const V Inner=Point+Ray*.81f, Edge=Point+Ray*1.09f;
            const float Bounce=Ease(.26f,.97f,Dy+.26f*Dx);
            C Tone=Shade+(Ice-Shade)*(Bounce*Bounce*.84f);
            Tone.A=(.41f+.29f*Bounce)*Opacity;
            if(K>0){
                Tri(Point,LastInner,Inner,CentreTone,LastTone,Tone);
                Tri(LastInner,LastEdge,Edge,LastTone,Alpha(LastTone,0.f),Alpha(Tone,0.f));
                Tri(LastInner,Edge,Inner,LastTone,Alpha(Tone,0.f),Tone);
            }
            LastInner=Inner;LastEdge=Edge;LastTone=Tone;
        }
        const V Highlight=Point-V(Width*.26f,Height*.53f);
        Glint(Highlight,V(.62f*Width,.27f*Height),Alpha(Ice,.95f*Opacity));
        if(Large)Glint(Highlight+V(.53f*Width,-.052f*Height),V(.14f*Width,.12f*Height),Alpha(Ice,.79f*Opacity));
    }
    if(!Item.TriangleList.IsEmpty())Canvas->DrawItem(Item);
}
