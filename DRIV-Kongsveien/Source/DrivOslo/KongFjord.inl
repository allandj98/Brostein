// Vessel hulls sit in open water checked against the local terrain grid.
// Keep the dockside bathing area and the bridge clear of standing rigging.
static void KongFjord(FBatch& G)
{
    const FColor White=Paint(0xedece3),Steel=Paint(0x384552),Blue=Paint(0x184364);
    auto Vessel=[&](double X,double Y,double Angle,double Size,bool Ferry,int32 Seed){
        const FVector O=FVector(X,Y,0.)*100.,U=Radial(Angle),V=FVector::CrossProduct(Up,U);
        auto P=[&](double A,double B,double H){return O+(U*A+V*B+Up*H)*Size;};
        auto BoxAt=[&](double A,double B,double H,double L,double W,double Z,FColor C){
            G.Box(P(A,B,H),FVector(L,W,Z)*Size,C,U);
        };
        constexpr double Length[]={-4.8,-4.,-2.,1.,3.3,4.9};
        constexpr double Beam[]={.88,1.27,1.49,1.39,.96,.02};
        for(int32 K=0;K<5;++K){
            auto Hull=[&](int32 J,double Side,double H){
                return P(Length[J]+(J==5?.52*H:0.),Side*Beam[J]*(.94+.09*H),H);
            };
            for(double Side:{-1.,1.}){
                const int A=Side<0.?K:K+1,B=Side<0.?K+1:K;
                for(int L=0;L<3;++L){
                    const double Z[]={-.32,.17,.74,.92};
                    G.Quad(Hull(A,Side,Z[L]),Hull(B,Side,Z[L]),Hull(B,Side,Z[L+1]),Hull(A,Side,Z[L+1]),
                           L==0?Blue:L==1?White:Ferry?Paint(0xc53925):Steel);
                }
            }
            G.Quad(Hull(K,-1.,.92),Hull(K+1,-1.,.92),Hull(K+1,1.,.92),Hull(K,1.,.92),Paint(0xbda98a));
        }
        BoxAt(-4.77,0,.3,.09,1.75,1.21,White);
        if(Ferry){
            BoxAt(-.48,0,1.41,7.28,2.50,1.04,White);
            BoxAt(-.46,0,1.98,7.73,2.69,.16,Steel);
            BoxAt(1.63,0,2.38,2.37,2.17,.73,White);
            BoxAt(1.63,0,2.79,2.62,2.39,.10,White);
            BoxAt(2.84,0,2.44,.05,1.93,.37,Blue);
            for(double L:{-1.,1.}){
                for(int32 K=0;K<12;++K)BoxAt(-3.65+K*.57,L*1.26,1.54,.495,.035,.54,Blue);
                BoxAt(1.64,L*1.10,2.44,2.09,.03,.42,Blue);
                for(int32 K=0;K<8;++K)BoxAt(-3.93+K*.595,L*1.24,2.18,.026,.03,.31,Steel);
                BoxAt(-1.83,L*1.24,2.34,4.22,.03,.03,White);
                BoxAt(-3.29,L*.96,2.46,.54,.38,.82,Paint(0xd7492f));
                BoxAt(-3.29,L*.96,2.88,.56,.40,.11,Steel);
            }
            G.Pole(P(1,0,2.8),P(1,0,3.79),.042*Size,.025*Size,White,5);
        }else{
            BoxAt(-.65,0,1.08,4.1,2.21,.38,White);
            BoxAt(-.74,0,1.19,3.68,2.26,.12,Blue);
            G.Pole(P(.45,0,.88),P(.45,0,11.8),.092*Size,.05*Size,Steel,6);
            G.Pole(P(.45,0,2.),P(-3.95,-.58,2.),.07*Size,.07*Size,Steel,5);
            auto Sail=[&](FVector A,FVector B,FVector C,FColor Colour){
                const FVector M=(A+B)*.5+V*(Size*.38);
                G.Tri(A,M,C,Colour);G.Tri(M,B,C,Shade(Colour,.95));
                G.Tri(C,M,A,Colour);G.Tri(C,B,M,Shade(Colour,.95));
            };
            Sail(P(.35,0,2.1),P(-3.92,-.58,2.1),P(.35,0,11.54),White);
            Sail(P(.73,.06,1.54),P(4.51,0,1.12),P(.68,0,10.54),Seed%2?Paint(0xf2c378):Paint(0xc5dae5));
        }
        for(int32 I=0;I<38;++I){
            const double S=I%2?1.:-1.,A=-6.+.257*I,D=S*(1.68+.15*std::cos(5.37*I));
            const double W=.25+.14*std::sin(I*2.19);
            G.Quad(P(A-W,D,.035),P(A+W,D,.035),P(A+W,D+.066,.035),P(A-W,D+.066,.035),
                   I%3?Paint(0x77a4ae):Paint(0xa7c0be));
        }
    };
    Vessel(-340,-60,-.69,89.,false,0);
    Vessel(-465,-119,.31,114.,false,1);
    Vessel(-670,-228,-.45,83.,false,2);
    Vessel(-879,158,1.83,342.,true,0);
    Vessel(-1150,72,2.49,118.,false,3);
    Vessel(-1510,-25,1.01,99.,false,4);
}
