// Metres along the sampled centre lines. All markers use the centreline station,
// independent of the selected lane and the wheel distance in the ride log.
FDrivValley::Marker ADrivPawn::ScenicTarget() const
{
    using FMark=FDrivValley::Marker;
    if(InNetwork()){
        if(bReturning)return {Network->Foot,Network->French?*Network->At(Network->Foot).Street:TEXT("ISTERDALEN")};
        for(const auto& M:Network->Places)if(M.S>Metres && !M.Name.IsEmpty())return {M.S,*M.Name};
        return {RouteLength(),*Network->Title};
    }
    if (InFlanders() && Ronde){
        for(const auto& M:Ronde->Marks)if(M.S>Metres)return {M.S,*M.Name};
        return {RouteLength(),TEXT("OUDENAARDE")};
    }
    if (bHamar){
        if (bHamarLong){
            static constexpr FMark Towns[]={{10783.,TEXT("STANGE")},{23043.,TEXT("TANGEN")},
                {39315.,TEXT("ROMEDAL")},{48925.,TEXT("RIDABU")}};
            for(const auto& M:Towns) if(Metres<M.Station) return M;
        }
        const double Foot=bHamarLong?53371.:DrivGasbu::Foot;
        const double Gate=bHamarLong?61944.:DrivGasbu::Gate;
        if(Metres<Foot) return {Foot,bHamarLong?TEXT("INGEBERG"):TEXT("GÅSBUBAKKEN")};
        if(Metres<Gate) return {Gate,TEXT("GÅSBU")};
        if(!bHamarLong && bHamarAgain && Metres<DrivGasbu::Decision)
            return {DrivGasbu::Decision,TEXT("RUNDKJØRINGA")};
        return {RouteLength(),TEXT("VIKINGSKIPET")};
    }
    if(InCalpe()){
        if(Metres<4300.)return {4300.,TEXT("LA FUSTERA")};
        if(CalpeId==TEXT("calpevall")){
            static constexpr FMark Vall[]={{12900.,TEXT("MORAIRA")},{18800.,TEXT("TEULADA")},{28120.,TEXT("GATA DE GORGOS")},{37760.,TEXT("LLÍBER")},{39296.,TEXT("XALÓ")}};
            for(const auto& M:Vall) if(Metres<M.Station)return M;
        }else if(OnRates()){
            static constexpr FMark RatesMarks[]={{16000.,TEXT("BENISSA")},{17906.,TEXT("SENIJA")},{22116.,TEXT("LLÍBER")},{23500.,TEXT("XALÓ")},{26620.,TEXT("ALCALALÍ")},{29726.,TEXT("PARCENT")},{36226.,TEXT("COLL DE RATES")},{44580.,TEXT("TÀRBENA")},{49960.,TEXT("BOLULLA")},{55180.,TEXT("CALLOSA")},{63900.,TEXT("ALTEA LA VELLA")}};
            for(const auto& M:RatesMarks) if(Metres<M.Station)return M;
        }else if(Metres<16456.)return {16456.,TEXT("BENISSA")};
        return {RouteLength(),TEXT("CALP")};
    }
    if(InSpain()){
        static constexpr FMark East[]={{1180.,TEXT("EL PEÑONCILLO")},{7020.,TEXT("NERJA")},
            {12630.,TEXT("FRIGILIANA")},{18620.,TEXT("SIERRA")},{26620.,TEXT("TORROX PUEBLO")}};
        static constexpr FMark West[]={{11760.,TEXT("ALGARROBO COSTA")},{15440.,TEXT("ALGARROBO")},
            {21024.,TEXT("SAYALONGA")},{28432.,TEXT("CÓMPETA")},{42020.,TEXT("TORROX PUEBLO")}};
        static constexpr FMark Long[]={{39230.,TEXT("PORTICHUELO")},{40258.,TEXT("CÓMPETA")},
            {47666.,TEXT("SAYALONGA")},{53250.,TEXT("ALGARROBO")},{57000.,TEXT("ALGARROBO COSTA")}};
        if(AxarquiaId==TEXT("torrox-competa")){
            for(const auto& M:West) if(Metres<M.Station)return M;
        }else{
            for(const auto& M:East) if(Metres<M.Station)return M;
            if(AxarquiaId==TEXT("torrox-gran-vuelta"))
                for(const auto& M:Long) if(Metres<M.Station)return M;
        }
    }
    return {RouteLength(),TEXT("EL PINO")};
}

const double* ADrivPawn::SpainViews() const
{
    if(InCalpe()){
        static constexpr double Costa[]={20.,778.,3400.,4260.,7670.,9710.,12500.,13998.,16400.,17300.,21600.,25180.};
        static constexpr double Vall[]={20.,778.,4800.,7600.,11820.,12700.,20436.,28120.,29720.,37730.,39296.,48160.};
        static constexpr double Pass[]={20.,778.,7100.,16120.,29726.,29702.,32060.,35160.,36198.,44200.,55920.,69160.};
        return OnRates()?Pass:CalpeId==TEXT("calpevall")?Vall:Costa;
    }
    static constexpr double East[]={20.,160.,1870.,3670.,7050.,10900.,12640.,15230.,18620.,21500.,25720.,27820.};
    static constexpr double West[]={20.,160.,4080.,8300.,11850.,15440.,21024.,23250.,28432.,29462.,36500.,43170.};
    static constexpr double Long[]={20.,160.,2530.,5460.,7050.,12630.,18620.,33900.,39230.,47666.,57200.,62218.};
    return AxarquiaId==TEXT("torrox-competa")?West:AxarquiaId==TEXT("torrox-gran-vuelta")?Long:East;
}
