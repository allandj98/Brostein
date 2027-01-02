// DrawHUD supplies the anchor and Live as Stats2. Minimal adds no overlay.
if(Stats2.View>0){
    const auto& Readout=Stats2;
    const float SX2=XStats2,SY2=YStats2;
    const bool Advanced=Readout.View==3;
    const bool Custom=Readout.View==4;
    const int Standard[]={1,5,6,7,11},Interval[]={1,7,8,9,12,14},Detail[]={7,8,9,15};
    const int* Fields=Custom?Readout.Cfg.Custom:Advanced?Detail:Readout.View==2?Interval:Standard;
    const int ColCount=Custom||Readout.View==2?3:Advanced?4:5;
    const float CellW=426.f/float(ColCount);
    Box(SX2,SY2,442.f,Advanced||ColCount==3?110.f:62.f,Ink,13.f);
    for(int N2=0;N2<(ColCount==3?6:ColCount);N2++){
        const int FieldN=Fields[N2];
        const double Reading=Readout.Value(FieldN);
        const float DX=SX2+8+(N2%ColCount)*CellW,DY=SY2+6+(N2/ColCount)*49;
        const bool Ratio=FieldN==5||FieldN==8||FieldN==19;
        const FString ValueText=Reading<0.?FString(TEXT("–")):Ratio?FString::Printf(TEXT("%.2f"),Reading):
            FieldN==9?FString::Printf(TEXT("%.1f"),Reading):FString::FromInt(FMath::RoundToInt(Reading));
        const auto Tone2=Reading<0.?Ash:(FieldN==17||FieldN==18)?U2::Tint(int(Reading)-1):
            FieldN<5?U2::Tint(Readout.Cfg.Zone(Reading)):Ice;
        Label(DX,DY,U2::Caption(FieldN,English),Ash,13.f,CellW,true);
        Label(DX,DY+16,ValueText,Tone2,23.f,CellW,true,true);
    }
    if(Advanced){
        for(int J2=0;J2<2;J2++){
            const float Y2=SY2+56+J2*23;
            Label(SX2+14,Y2,J2?(English?TEXT("HR"):TEXT("Puls")):TEXT("Watt"),Ash,14.f);
            for(int I2=0;I2<(J2?5:7);I2++){
                const double Sec=J2?Readout.HeartZone[I2]:Readout.WattsZone[I2];
                const float X2=SX2+58+I2*54;
                const FString Stamp2=FString::Printf(TEXT("%d:%02d"),int(Sec)/60,int(Sec)%60);
                Label(X2,Y2,Stamp2,U2::Tint(I2),14.f,53.f,true,true);
            }
        }
        Label(SX2+335,SY2+79,English?TEXT("min:sec"):TEXT("min:sek"),Ash,13.f,95.f,true);
    }
}
