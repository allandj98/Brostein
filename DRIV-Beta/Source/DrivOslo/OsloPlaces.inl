// Load a single Oslo-wide catalogue, including for routes which chain several
// valleys. Spatial queries only run at build time. Geometry is batched by block.
struct FOsloPlaces
{
    TArray<Prop> Sites;
    TMap<FIntPoint,TArray<int32>> Nearby;
    static FIntPoint Cell(V P){
        return FIntPoint(FMath::FloorToInt(P.X/110.),FMath::FloorToInt(P.Y/110.));
    }
    explicit FOsloPlaces(const TArray<V>& Path,V Origin=V::ZeroVector,bool Enebakk=false){
        FString File=FPaths::ProjectContentDir()/TEXT("Rides/Norge/DrivData/oslo-places.csv");
        if(!FPaths::FileExists(File))File=FPaths::ProjectContentDir()/TEXT("DrivData/oslo-places.csv");
        TArray<FString> Lines,Values;
        if(!FFileHelper::LoadFileToStringArray(Lines,*File) || Lines.Num()>4000)return;
        TMap<FIntPoint,TArray<V>> Along;
        for(int I=0;I<Path.Num();I+=3){
            const V Point=Path[I]*.01;
            Along.FindOrAdd(Cell(Point)).Add(Point);
        }
        for(const FString& Line:Lines){
            if(Line.ParseIntoArray(Values,TEXT(","),false)!=9 || Values[0]!=TEXT("31") || Values[8].Len()>50)continue;
            auto D=[&](int I){return FCString::Atod(*Values[I]);};
            const V Pos=V(D(1),D(2),D(3))+Origin;
            if(Pos.ContainsNaN() || Pos.SizeSquared()>50000.*50000. || !(D(5)>=8. && D(5)<55. &&
                D(6)>=7. && D(6)<45. && D(7)>3. && D(7)<30.) || !FMath::IsFinite(D(4)))continue;
            // These two campuses already have dedicated architecture.
            if(Values[8]==TEXT("ST:Grefsenkollen") || Values[8].StartsWith(TEXT("SK:Kongshavn videregående")))continue;
            if(Enebakk && EnebakkRailClear(Pos,.42*FMath::Max(D(5),D(6))))continue;
            // The platforms and grills have their own surveyed models.
            if(Enebakk && (Values[8]==TEXT("SV:Haugerud") || Values[8]==TEXT("ST:Dr. Food") ||
                Values[8]==TEXT("ST:Green Foods") || Values[8]==TEXT("SV:Skullerud") ||
                Values[8]==TEXT("SV:Trosterud") || Values[8]==TEXT("SV:Bøler") ||
                Values[8]==TEXT("SV:Bogerud")))continue;
            const FIntPoint Key=Cell(Pos);
            double Nearest=1.e12;
            // Rural campuses in the eastern part of the race stand back
            // from the highway. Leave dense Oslo streets at the near range.
            const bool Campus=Enebakk && Pos.Y>19000. && (Values[8].StartsWith(TEXT("SK:")) || Values[8].StartsWith(TEXT("SV:")));
            const int R=Campus?3:1;
            for(int J=-R;J<=R;J++)for(int K=-R;K<=R;K++){
                if(const auto* Samples=Along.Find(Key+FIntPoint(J,K)))
                    for(const V& Point:*Samples)Nearest=FMath::Min(Nearest,V::DistSquared2D(Point,Pos));
            }
            if(Nearest>(Campus?260.*260.:100.*100.))continue;
            const int Id=Sites.Add({31,Pos,D(4),D(5),D(6),D(7),Values[8]});
            for(int J=-1;J<=1;J++)for(int K=-1;K<=1;K++)Nearby.FindOrAdd(Key+FIntPoint(J,K)).Add(Id);
        }
    }
    bool Occupied(const V& P,double Margin)const{
        const auto* Ids=Nearby.Find(Cell(P));
        if(!Ids)return false;
        for(int Id:*Ids){
            const Prop& Site=Sites[Id];
            const V Delta=P-Site.P;
            if(Delta.SizeSquared2D()>3600.)continue;
            const V Front=Dir(Site.Yaw),Across=V::CrossProduct(Z,Front);
            if(std::abs(V::DotProduct(Delta,Front))<.5*Site.B+Margin &&
               std::abs(V::DotProduct(Delta,Across))<.5*Site.A+Margin)return true;
        }
        return false;
    }
    void Build(USceneComponent* Root,UMaterialInterface* Mat)const{
        TMap<FIntPoint,TArray<int32>> Blocks;
        for(int I=0;I<Sites.Num();I++)Blocks.FindOrAdd(Cell(Sites[I].P)).Add(I);
        for(const auto& Row:Blocks){
            Batch B;
            for(int Id:Row.Value)OsloMarket(B,Sites[Id]);
            B.Submit(Root,Mat,800.);
        }
    }
};
