// All events are hit tested in the same logical canvas as the Slate draw calls.
struct FZone {
    float X,Y,W,H; FString Id;
    bool Contains(FVector2f P)const{return P.X>=X && P.X<X+W && P.Y>=Y && P.Y<Y+H;}
};
struct FInk {
    const FGeometry& Geo;
    FSlateWindowElementList& List;
    int32 Layer;
    float S,X0,Y0;
    FVector2f Mouse;
    TArray<FZone>& Zones;
    FInk(const FGeometry& G,FSlateWindowElementList& L,int32 Z,FVector2f M,TArray<FZone>& Hot)
        :Geo(G),List(L),Layer(Z),Mouse(M),Zones(Hot){
        FVector2f Sz=G.GetLocalSize();
        S=FMath::Max(.01f,FMath::Min(Sz.X/1440.f,Sz.Y/810.f));
        X0=(Sz.X/S-1440)*.5f;Y0=(Sz.Y/S-810)*.5f;
        Zones.Reset();
    }
    FPaintGeometry Rect(float X,float Y,float W,float H)const{
        return Geo.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,FVector2f((X+X0)*S,(Y+Y0)*S)));
    }
    void Box(float X,float Y,float W,float H,Col C,float Radius=0){
        if(W<=0||H<=0)return;
        FSlateRoundedBoxBrush Brush(Col::White,Radius);
        FSlateDrawElement::MakeBox(List,++Layer,Rect(X,Y,W,H),Radius>0?&Brush:FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")),ESlateDrawEffect::None,C);
    }
    void Fade(float X,float Y,float W,float H,Col C,Col D,bool Across=true){
        TArray<FSlateGradientStop> Stops;
        Stops.Emplace(FVector2f(0,0),C); Stops.Emplace(FVector2f(W,H),D);
        FSlateDrawElement::MakeGradient(List,++Layer,Rect(X,Y,W,H),MoveTemp(Stops),Across?Orient_Vertical:Orient_Horizontal);
    }
    void Path(TArray<FVector2f> Points,Col Color,float Thickness=2){
        FSlateDrawElement::MakeLines(List,++Layer,Rect(0,0,1440,810),MoveTemp(Points),ESlateDrawEffect::None,Color,true,Thickness);
    }
    void Seg(float X,float Y,float X1,float Y1,Col C,float Width=1){
        Path({{X,Y},{X1,Y1}},C,Width);
    }
    void Arrow(float X,float Y,Col C,int Dir=1,float D=6){
        Path({{X-D*Dir,Y-D},{X,Y},{X-D*Dir,Y+D}},C,2.3f);
    }
    void TickMark(float X,float Y,Col C){
        Path({{X-6,Y},{X-2,Y+4},{X+6,Y-5}},C,2.3f);
    }
    void Label(float X,float Center,const FString& Text,float Size,Col Color=Paper,int Weight=0,float Limit=0,int Align=0){
        if(English())RawLabel(X,Center,Translate(Text),Size,Color,Weight,Limit,Align);
        else RawLabel(X,Center,Text,Size,Color,Weight,Limit,Align);
    }
    void RawLabel(float X,float Center,const FString& Text,float Size,Col Color=Paper,int Weight=0,float Limit=0,int Align=0){
        if(Text.IsEmpty())return;
        const auto& Metrics=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const FName Face=Weight==2?FName(TEXT("BoldItalic")):Weight==1?FName(TEXT("Bold")):FName(TEXT("Regular"));
        auto Font=FCoreStyle::GetDefaultFontStyle(Face,Size*.75f);
        FVector2f Dim=Metrics->Measure(Text,Font);
        FString Value=Text;
        if(Limit>0 && Dim.X>Limit){
            Font.Size*=FMath::Max(.82f,(Limit-2.f)/Dim.X);
            Dim=Metrics->Measure(Text,Font);
            if(Dim.X>Limit){
                int32 Lo=0, Hi=Value.Len();
                while(Hi>Lo+1){
                    int32 M=(Lo+Hi)/2;
                    if(Metrics->Measure(Text.Left(M)+TEXT("…"),Font).X<Limit) Lo=M; else Hi=M;
                }
                Value=Text.Left(Lo)+TEXT("…"); Dim=Metrics->Measure(Value,Font);
            }
        }
        FSlateDrawElement::MakeText(List,++Layer,Rect(X-Dim.X*.5f*Align,Center-Dim.Y*.5f,Dim.X+5,Dim.Y+3),Value,Font,ESlateDrawEffect::None,Color);
    }
    bool Hit(float X,float Y,float W,float H,const FString& Id){
        FZone Zone={X,Y,W,H,Id};
        Zones.Add(Zone);
        return Zone.Contains(Mouse);
    }
    void Button(float X,float Y,float W,float H,const FString& Text,const FString& Cmd,int Style=0,float Font=18.f){
        if(English())RawButton(X,Y,W,H,Translate(Text),Cmd,Style,Font);
        else RawButton(X,Y,W,H,Text,Cmd,Style,Font);
    }
    void RawButton(float X,float Y,float W,float H,const FString& Text,const FString& Cmd,int Style=0,float Font=18.f){
        bool Over=!Cmd.IsEmpty() && Hit(X,Y,W,H,Cmd);
        Col Fill=Style==1?(Over?Mint:Paper):(Style==2?Op(Blue,.16f):(Over?Line:Panel));
        if(Cmd.IsEmpty())Fill=Op(Panel,.65f);
        Box(X,Y,W,H,Fill,FMath::Min(W,H)*.5f);
        RawLabel(X+.5f*W,Y+.5f*H,Text,Font,Cmd.IsEmpty()?Muted:Style==1?Ink:Style==2?Blue:Paper,1,W-14,1);
    }
    void Block(float X,float Y,float W,float H,float A=.96f){
        Box(X,Y+6,W,H,Op(Ink,.19f),22);Box(X,Y,W,H,Op(Line,A*.65f),22);Box(X+1,Y+1,W-2,H-2,Op(Card,A),21);
    }
    const FSlateBrush* Mark=nullptr;
    void Brand(float X,float Y,float W=154.f){
        const float H=W*178.f/840.f;
        if(Mark)FSlateDrawElement::MakeBox(List,++Layer,Rect(X,Y-H*.5f,W,H),Mark,ESlateDrawEffect::None,Col::White);
        else RawLabel(X,Y,TEXT("BROSTEIN"),28,Paper,2,W);
    }
    void Statistic(float X,float Y,const FString& Name,const FString& Value,float W,Col Tint=Paper,float Size=29){
        Label(X,Y,Name,14,Muted,1,W-5);
        Label(X,Y+34,Value,Size,Tint,1,W-5);
    }
    void Graph(float X,float Y,float W,float H,const Arr& A,Col Tone,bool Zero=false){
        if(A.Num()<2){Label(X+W*.5f,Y+H*.5f,TEXT("Ingen målepunkter"),15,Muted,0,W,1);return;}
        double Hi=-DBL_MAX,Lo=DBL_MAX;
        for(const auto& V:A){double N=0.; if(V->TryGetNumber(N)){Hi=FMath::Max(Hi,N); Lo=FMath::Min(Lo,N);}}
        if(Lo==DBL_MAX)return;
        if(Zero)Lo=0.;
        TArray<FVector2f> Points;
        for(int j=0;j<=3;++j)Seg(X,Y+j*H/3,X+W,Y+j*H/3,Op(Muted,.16f));
        int Max=FMath::Min(A.Num(),240);
        for(int j=0;j<Max;++j){
            double N=Lo;if(!A[j*(A.Num()-1)/(Max-1)]->TryGetNumber(N)){if(Points.Num()>1)Path(MoveTemp(Points),Tone,2.6f);Points.Reset();continue;}
            float Z=float((N-Lo)/FMath::Max(1.,Hi-Lo));
            float D=W/(Max-1),U=X+D*j,V=Y+H*(.95f-.9f*Z);
            if(j<Max-1)Box(U,V,D+.4f,Y+H-V,Op(Tone,.14f));
            Points.Emplace(U,V);
        }
        if(Points.Num()>1)Path(MoveTemp(Points),Tone,2.6f);
    }
};
