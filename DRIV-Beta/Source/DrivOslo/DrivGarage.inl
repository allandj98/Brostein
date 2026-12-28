// Optional local conversion of Daniel Gaming Studio's Wooden Garage (Fab).
// DGR1 stores centimetres in 1/40 cm units, signed normals and baked RGB.
// Its front door is the negative Y face, with the sill on the driveway.
struct FDrivGarageModel
{
#if __has_include("Misc/FileHelper.h")
    struct FCorner
    {
        FVector Position,Normal;
        FColor Colour;
    };
    TArray<FCorner> Corners;

    FDrivGarageModel()
    {
        const FString File=FPaths::ProjectContentDir()/TEXT("DrivNature/Garage/Timber.dgr");
        TArray<uint8> Bytes;
        if (!FPaths::FileExists(File) || !FFileHelper::LoadFileToArray(Bytes,*File)) return;
        if (Bytes.Num()<8 || Bytes[0]!='D' || Bytes[1]!='G' || Bytes[2]!='R' || Bytes[3]!='1') return;
        const uint32 Count=uint32(Bytes[4])|(uint32(Bytes[5])<<8)|(uint32(Bytes[6])<<16)|(uint32(Bytes[7])<<24);
        if (Count==0 || Count>2600 || Bytes.Num()!=8+36*int32(Count)) return;
        Corners.Reserve(3*int32(Count));
        const auto Coord=[](const uint8* P)
        {
            const int32 V=int32(P[0])+int32(P[1])*256;
            return (V<32768 ? V : V-65536)*.025;
        };
        const auto Signed=[](uint8 V){ return V<128 ? int32(V) : int32(V)-256; };
        for (int32 I=8; I<Bytes.Num(); I+=12)
        {
            const uint8* P=Bytes.GetData()+I;
            const FVector Local(Coord(P),Coord(P+2),Coord(P+4));
            const FVector N(Signed(P[6]),Signed(P[7]),Signed(P[8]));
            if (std::abs(Local.X)>245. || std::abs(Local.Y)>345. ||
                Local.Z< -14. || Local.Z>365. || N.SizeSquared()<15500. || N.SizeSquared()>16800.)
            {
                Corners.Reset();
                return;
            }
            Corners.Add(FCorner{Local,N.GetSafeNormal(),FColor(P[9],P[10],P[11],255)});
        }
        UE_LOG(LogTemp,Display,TEXT("DRIV: Optional timber garage loaded (%u triangles)"),Count);
    }

    bool Place(const FDrivVilla& Garage,double Station) const
    {
        // Mix new and original garages without touching the village RNG.
        // Leave room for driveway, parked vehicle and the rest of the street.
        if (Corners.IsEmpty() || std::cos(Station*.293+Garage.Seed)>.05 ||
            !Garage.Mesh.Fits(Corners.Num()/3+3200)) return false;
        // A recessed plinth hides the downhill side of the foundation on
        // sloping lots. The garage floor sits above it at the gate.
        Garage.Block(0.,-7.,-178.,399.,602.,354.,Paint(0x858483));
        const int32 Base=Garage.Mesh.Points.Num();
        for (const FCorner& V:Corners)
        {
            const FVector N=Garage.Axis*V.Normal.X+Garage.Back*V.Normal.Y+Up*V.Normal.Z;
            Garage.Mesh.Vertex(Garage.P(V.Position.X,V.Position.Y,V.Position.Z),N,V.Colour);
        }
        // The conversion reflects the GLB axes. Lots on the opposite
        // side of the road introduce a second reflection.
        const bool Reverse=FVector::DotProduct(FVector::CrossProduct(Garage.Axis,Garage.Back),Up)>0.;
        for (int32 I=0; I<Corners.Num(); I+=3)
            Garage.Mesh.Face(Base+I,Base+I+(Reverse?2:1),Base+I+(Reverse?1:2));
        return true;
    }
#else
    bool Place(const FDrivVilla&,double) const { return false; }
#endif
};
