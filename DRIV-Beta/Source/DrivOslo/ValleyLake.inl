// The lake's four sauropods are fictional. Body and neck rotate about
// separate pivots in centimetres, the wake stays on the mapped waterline.
struct Swimmer { double X,Y,Heading,Size; uint32 Skin,Stripe; };
static const Swimmer Family[]={
    {1694.,-2087., 18.,1.16,0x267e79,0xf0ac53},
    {1716.,-2098.,157., .70,0x42a38b,0xffcf69},
    {1779.,-2087.,170., .79,0x597e9d,0xf29d51},
    {1793.,-2105., 28.,1.36,0x285f76,0xf6b760}
};
static void Lake(USceneComponent* Root,UMaterialInterface* Mat,TArray<TWeakObjectPtr<USceneComponent>>& Dinosaurs)
{
    using DrivStreetArt::Shape;
    Batch Wake;
    for(const auto& Spec:Family)
    {
        const V Origin(Spec.X,Spec.Y,145.05);
        const Tint Skin=Col(Spec.Skin), Belly=Col(0xe4c995), Gold=Col(Spec.Stripe), Dark=Col(0x102e3d);
        Shape Body,Neck;
        Body.Oval({0,0,-34},{542,224,259},Skin,30);
        Body.Oval({251,0,58},{264,191,189},Skin,26);
        for(int I=0;I<10;++I){
            double T=(I-4.5)/5.;
            V Spot(T*427.,0.,211.-135.*T*T);
            Body.Oval(Spot,{34.,47.,58.-26.*T*T},Gold,10);
            for(double S:{-1.,1.})
                Body.Oval(Spot+V(19.,S*(144.-60.*T*T),-66.),{25.,18.,20.},Col(Spec.Stripe,.91),9);
        }
        auto Tail=[](double T){return V(-355.-771.*T,120.*std::sin(T*4.5),-16.-160.*T+157.*std::sin(T*3.15));};
        for(int I=0;I<22;++I) Body.Tube(Tail(I/22.),Tail((I+1)/22.),126.-5.6*I,126.-5.6*(I+1),Skin,15);
        // Continuous rings along a curved centreline. The throat has a
        // lighter underside that runs all the way to the lower jaw.
        auto Spine=[](double T){return V(159.*T+46.*std::sin(T*6.3),0.,871.*T+68.*std::sin(T*2.85));};
        auto Rib=[&](double T,double Arc){
            const V D=(Spine(T+.001)-Spine(T-.001)).GetSafeNormal();
            const V Cross(D.Z,0.,-D.X);
            return Spine(T)+(Cross*std::cos(Arc)+V(0,1,0)*std::sin(Arc))*(46.+99.*std::pow(1.-T,2.));
        };
        for(int I=0;I<32;I++){
            const double A=I/32.,B=(I+1)/32.;
            for(int J=0;J<24;J++){
                const double L=J*UE_TWO_PI/24.,R=(J+1)*UE_TWO_PI/24.;
                const V U=Rib(A,L),W=Rib(B,L),Q=Rib(B,R),F=Rib(A,R);
                Neck.Quad(U,W,Q,F,(U+F)*.5-Spine(A),std::cos((L+R)*.5)>.58?Belly:Skin);
            }
            if(I%3==0 && I>2) Neck.Oval(Rib(A,UE_PI),{23.-9.*A,17.,26.},Gold,9);
        }
        const V Head=Spine(1.);
        Neck.Oval(Head,{92.,66.,77.},Skin,25);
        Neck.Oval(Head+V(65,0,-24),{85.,55.,32.},Belly,22);
        Neck.Oval(Head+V(68,0,-11),{86.,56.,22.},Dark,22);
        Neck.Oval(Head+V(77,0,10),{86.,57.,36.},Skin,22);
        for(double S:{-1.,1.}){
            Neck.Oval(Head+V(29,S*54,27),{25.,12.,24.},Gold,15);
            Neck.Oval(Head+V(34,S*63,28),{14.,8.,17.},Dark,14);
            Neck.Oval(Head+V(39,S*70,35),{5.,4.,5.},Col(0xffffff),9);
            Neck.Oval(Head+V(132,S*27,32),{9.,7.,7.},Dark,9);
        }
        auto* BodyMesh=Part(Root,Mat,850.);
        BodyMesh->SetRelativeLocationAndRotation(Origin*100.,FRotator(0.,Spec.Heading,0.));
        BodyMesh->SetRelativeScale3D(V(Spec.Size));
        Body.Submit(BodyMesh);BodyMesh->RegisterComponent();
        auto* NeckMesh=Part(BodyMesh,Mat,850.);
        NeckMesh->SetRelativeLocation(V(287.,0.,115.));
        Neck.Submit(NeckMesh);NeckMesh->RegisterComponent();
        Dinosaurs.Add(BodyMesh);Dinosaurs.Add(NeckMesh);
        V D=Dir(FMath::DegreesToRadians(Spec.Heading)),Y=V::CrossProduct(Z,D);
        for(int J=0;J<5;J++){
            auto Ring=[&](int I,double E){
                const double T=UE_TWO_PI*I/92.;
                return Origin+Z*.047+(D*((5.8+1.37*J+E)*std::cos(T)-.72*J)
                     +Y*((2.57+1.08*J+E)*std::sin(T)))*Spec.Size;
            };
            for(int I=0;I<92;I++)if((I*7+13*J)%47>J*6)
                Wake.Quad(Ring(I,.0),Ring(I,.18),Ring(I+1,.18),Ring(I+1,.0),Col(J<2?0xd4e8dd:0x7eb7ba));
        }
    }
    Wake.Submit(Root,Mat,720.);
}
static void Swim(const TArray<TWeakObjectPtr<USceneComponent>>& Dinosaurs,double Time)
{
    for(int I=0;I<UE_ARRAY_COUNT(Family);I++){
        const auto& Spec=Family[I];
        const double T=Time*(.87+.08*I)+3.72*I;
        if(auto* Body=Dinosaurs[2*I].Get())
            Body->SetRelativeLocationAndRotation(V(Spec.X*100.,Spec.Y*100.,14505.+14.*std::sin(T)),
                FRotator(1.5*std::cos(T),Spec.Heading+4.*std::sin(T*.38),1.8*std::sin(T*.81)));
        if(auto* Neck=Dinosaurs[2*I+1].Get())
            Neck->SetRelativeRotation(FRotator(-7.+10.*std::cos(T*.65),22.*std::sin(.49*T),4.*std::sin(T*.53)));
    }
}
