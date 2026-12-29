// Tryvann's four-by-four canopy atlas. Alpha controls gust response and
// each free edge has its own normal. All positions are in metres here.
static void OsloSpray(Batch& Leaves,V A,V B,V C,V D,int Tile,uint32 Hue,double Light,double Wind,bool Horizontal=false)
{
    const double U=.25*(Tile%4),W=.25*(Tile/4),Lo=.003,Hi=.247;
    const V Across=(B-A).GetSafeNormal();
    const V Up=Z+(C-B).GetSafeNormal()*.19;
    const V L=(Up-Across*.38).GetSafeNormal(),R=(Up+Across*.38).GetSafeNormal();
    const Tint Stem=Col(Hue,Light*.71,0),Tip=Col(Hue,Light*1.13,uint8(255.*Wind));
    // Only tile 3 is rooted on the left of the atlas island.
    const int I=Leaves.Vertex(A,L,Stem,FVector2D(U+Lo,W+Hi));
    Leaves.Vertex(B,R,Stem,FVector2D(U+(Horizontal?Lo:Hi),W+(Horizontal?Lo:Hi)));
    Leaves.Vertex(C,R,Tip,FVector2D(U+Hi,W+Lo));
    Leaves.Vertex(D,L,Tip,FVector2D(U+(Horizontal?Hi:Lo),W+(Horizontal?Hi:Lo)));
    Leaves.Face(I,I+1,I+2); Leaves.Face(I,I+2,I+3);
}

static void OsloTuft(Batch& Leaves,const V& P,const V& Across,const V& Rise,
                     int Tile,uint32 Hue,double Light,double Wind)
{
    OsloSpray(Leaves,P-Across,P+Across,P+Rise+Across,P+Rise-Across,Tile,Hue,Light,Wind);
}

// Scatter close-cut clover, grass seed heads, occasional blooms and shrubs
// along physical road strips only. A round trip shares one planting.
static void RoadsidePlants(USceneComponent* Root,UMaterialInterface* Canopy,const TArray<V>& Path,
                           const TArray<FDrivValley::FSpan>& Rows)
{
    if(!Canopy || Rows.Num()<4)return;
    auto* StoneMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/DrivMaterials/M_DrivColour.M_DrivColour"));
    const auto Centre=[&](int I){return Path[Rows[FMath::Clamp(I,0,Rows.Num()-1)].Index]*.01;};
    auto PlantBase=[&](int I,double Offset,int Side){
        const auto& Row=Rows[I];
        V Across=V::CrossProduct(Z,Centre(I+1)-Centre(I-1)).GetSafeNormal();
        const double Slope=Side<0?Row.Left:Row.Right;
        const double Blend=FMath::Clamp((Offset-.47)/(14.-Row.Width-.47),0.,1.);
        return Centre(I)+Across*(Side*(Row.Width+Offset))+Z*(Blend*Slope-.072);
    };
    // At a fixed seed the other side of a valley and every subsequent
    // patch stay unchanged when the road layout at one station is edited.
    for(int First=1;First<Rows.Num()-2;First+=54){
        Batch Leaves,Outcrop;
        const int End=FMath::Min(First+54,Rows.Num()-2);
        for(int I=First;I<End;++I){
            const int Flags=Rows[I].Flags;
            const int Mask=Rows[I-1].Flags|Flags|Rows[I+1].Flags|Rows[I+2].Flags;
            // The left verge of a dual carriageway is the opposing lane.
            // Never place greenery at a tunnel portal or on a painted crossing.
            if(Mask&(256|512|2048))continue;
            const bool Motor=(Mask&1024)!=0;
            V Along=(Centre(I+1)-Centre(I)).GetSafeNormal();
            if(V::DotProduct(Along,(Centre(I)-Centre(I-1)).GetSafeNormal())<.966)continue;
            const V Across=V::CrossProduct(Z,Along).GetSafeNormal();
            const V Station=Centre(I);
            const bool Kerb=(Flags&32)!=0;
            const bool Lake=(Station.Y<-1620. && Station.X<2700.) ||
                            (Station.X>1540. && Station.X<5310. && Station.Y>4170.);
            for(int Side:{-1,1}){
                if((Motor && Side<0) || (Flags&(Side<0?4096:8192)))continue;
                const bool Wood=(Flags&(Side<0?64:128))!=0;
                const int Seed=FMath::RoundToInt(Station.X)*13007+FMath::RoundToInt(Station.Y)*2309+Side*119;
                FRandomStream Scatter(Seed);
                auto R=[&](){return double(Scatter.FRand());};
                const double Band=.50+.29*std::cos(.040*Station.X+.067*Station.Y+Side)
                                    +.21*std::sin(.132*Station.X-.070*Station.Y+3.*Side);
                if(Kerb && !Wood && Band<.16)continue;
                const double Inner=Motor?1.74:(Kerb?2.41:.59);
                auto Clump=[&](double T,double Offset,double Radius,double Height,int Tile,uint32 Hue,double Gain){
                    const V P=FMath::Lerp(PlantBase(I,Offset,Side),PlantBase(I+1,Offset,Side),T)-Z*(.13*Height);
                    const double Angle=R()*UE_TWO_PI;
                    const double Slope=(Side<0?Rows[I].Left:Rows[I].Right)/(14.-Rows[I].Width-.47);
                    V Rise=Z*Height+Along*(Height*(.05+.11*R()));
                    for(int J=0;J<2;++J){
                        const double A=Angle+J*1.46;
                        const double Lateral=FMath::Clamp(Radius*std::sin(A),Inner-Offset,Offset-Inner);
                        const V Axis=Along*(Radius*std::cos(A))+(Across*Side+Z*Slope)*Lateral;
                        OsloTuft(Leaves,P,Axis,Rise,Tile,Hue,Gain,.23+.09*J);
                        Rise*=.84;
                    }
                };
                const int Count=Kerb?3+int(3.*Band):6+int(4.*Band);
                for(int J=0;J<Count;++J){
                    const double F=(J+R())/Count;
                    const double T=(J%2==0?F:1.-F);
                    const bool Inside=J%2==0;
                    const double Offset=Inner+(Inside?.21+.36*R():.84+1.26*R());
                    const double H=(Inside?.23:.45)*(.67+.58*Band+.59*R());
                    const int Tile=R()<.16?10:(J%2?8:9);
                    Clump(T,Offset,(Inside?.27:.43)+.22*R(),H,Tile,Wood?0x96ab84:0xb1b58d,.80+.31*R());
                }
                // Let a cluster cross the planting rows so flowers don't
                // repeat on a fixed grid when seen from a moving bike.
                if(!Kerb && !Wood && Band>.45 && R()<.75){
                    const int Bloom=Band>.82?12:(Band>.71?14:(Side>0?13:15));
                    const double Patch=Inner+.89+1.34*R();
                    Clump(.20+.60*R(),Patch,.32+.31*R(),.37+.24*R(),Bloom,0xdbd9be,.92+.17*R());
                    Clump(R(),Patch+.44,.32,.29+.16*R(),Bloom,0xc7ceae,.90+.22*R());
                }
                // Garden hedges, flower beds, saplings and brush blend the
                // verges into gardens and meadows. Their bases follow each
                // of the road cross sections, including the bank gradient.
                const double Thicket=.49+.31*std::sin(Station.X*.084+Station.Y*.096+Side*5.)
                                     +.20*std::cos(Station.X*.18-Station.Y*.21);
                if(!Wood && !Lake && !Motor && Thicket>(Kerb?.44:.62)){
                    const double H=Kerb?.72+.43*Thicket:.56+.73*Band+.34*R();
                    const double D=Kerb?3.45:3.76+.86*Band;
                    // Staggered shoulder, middle tier and high sunlit leaves.
                    Clump(.26,D+.24,1.20*H,H,7,0x546e3c,.91+.16*R());
                    Clump(.78,D-.13,.86*H,.84*H,6,0x74904c,.84+.15*R());
                    Clump(.62,D+.53,.65*H,1.19*H,7,0x708c47,.95+.18*R());
                    if(Kerb || R()<.54){
                        const int Bloom=Band>.71?12:Thicket>.83?15:13;
                        for(int K=0;K<3;K++)
                            Clump((K+R())/3.,Inner+.38+.22*R(),.35+.12*R(),.35+.18*R(),Bloom,0xd8dbbc,.89+.19*R());
                    }
                    if(Thicket>.76 && R()<.19){
                        const double Ht=3.45+2.66*R();
                        Clump(.56,5.2+.35*R(),.37*Ht,Ht,R()<.72?4:5,0x66824a,1.+.18*R());
                    }
                }
                if(!Kerb && !Lake && !Motor && !Wood && Band>.36){
                    const double H=.24+.27*R();
                    Clump(.43,3.83+1.61*R(),.68,H,10,0xa8b16b,.85+.16*R());
                    Clump(.90,3.93+.69*R(),.59,.87*H,8,0xa7ad74,.91+.16*R());
                }
                // The north and west approaches use the same atlas as
                // Tryvann. A graded understory closes the bare gap below
                // the branches without obscuring reservoirs and fields.
                if(Wood && !Lake && !Motor && Band>.15 && R()<.84){
                    const double H=.60+.58*Band+.49*R();
                    const double Bank=Inner+1.83+1.33*R();
                    Clump(.31,Bank,.86*H,H,7,0x688445,.83+.27*R());
                    Clump(.79,Bank+.63,.54*H,.81*H,7,0x79934b,.83+.27*R());
                    for(int K=0;K<3;++K){
                        const double W=.29+.36*R();
                        Clump((K+.25)/3.,Inner+.67+.57*R(),W,.46+.27*R(),K==1?11:7,0x879955,.92+.18*R());
                    }
                    if(Band>.49 && R()<.43){
                        const double Rise=2.10+2.61*R();
                        Clump(.55,Inner+3.27+.65*R(),.31*Rise,Rise,R()<.69?1:4,0x5b7847,.93+.16*R());
                    }
                }
                const double BankRise=(Side<0?Rows[I].Left:Rows[I].Right);
                if(Wood && !Lake && !Motor && !Kerb && BankRise>.69 && Band>.37 && R()<.48){
                    // A fractured gneiss face at the foot of uphill cuts.
                    // Randomised strata are anchored below the slope and
                    // never reach the carriageway or the grass shoulder.
                    for(int K=0;K<3;++K){
                        const double U=.23+.22*K;
                        const double Offset=Inner+1.11+.51*K+.65*R();
                        const double Rise=(.24+.24*BankRise)*(.48+.67*R());
                        const V Origin=FMath::Lerp(PlantBase(I,Offset,Side),PlantBase(I+1,Offset,Side),U);
                        const V X=Along*(.36+.69*R());
                        const V Y=Across*(.24+.33*R());
                        const V Top=Origin+Z*Rise+Y*(.48*Side);
                        const V Base=Origin-Z*.46;
                        const V A=Top-X*.61-Y*.49,B=Top+X*.71-Y*.46-Z*(Rise*.12);
                        const V C=Top+X*.48+Y*.6,D=Top-X*.47+Y*.62+Z*(Rise*.09);
                        const double Gain=.78+.26*R();
                        Outcrop.Quad(A,B,C,D,Col(K==1?0x788067:0x888780,Gain));
                        Outcrop.Quad(Base-X-Y,Base+X-Y,B,A,Col(0x66625e,Gain));
                        Outcrop.Quad(Base+X-Y,Base+X+Y,C,B,Col(0x565655,Gain));
                        Outcrop.Quad(Base+X+Y,Base-X+Y,D,C,Col(0x6c6864,Gain));
                        Outcrop.Quad(Base-X+Y,Base-X-Y,A,D,Col(0x646262,Gain));
                    }
                }
            }
        }
        Leaves.Submit(Root,Canopy,187.);
        if(StoneMaterial)Outcrop.Submit(Root,StoneMaterial,234.);
    }
}
