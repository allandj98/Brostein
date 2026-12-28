
void garage(){
 // The bench, oak face frames and powder coated cabinets.
 box({0,0,-4},{1200,1200,8},0x636367,5);
 box({0,0,0.25},{316,110,.5},0x222936,5);
 for(int i:{-1,1}){box({0,51.*i,.516},{308,.64,.05},0x445665);box({154.*i,0,.516},{.64,102,.05},0x445665);}
 for(int j=0;j<6;j++)box({-145.+j*5,-46,.54},{3,4,.04},j<2?orange:0x757a81);
 box({-142,210,154},{590,9,308},0x26333f);
 box({322,210,24},{338,9,48},0x52545a);
 for(int k=0;k<17;++k){box({156.+k*20,208,49},{19.25,7,8.0},0x8f6c56,6);}
 for(int i=-11;i<=2;i++){
   box({-70.+i*17,202,150},{16.2,5,300},i%2?0x966648:0x83563c,6);
 }
 box({14,179,86},{315,52,8},0x6c452b,6);box({14,179,88},{320,54,5},0xc5895b,6);
 box({14,201,152},{316,4,118},0x36434c,7);
 for(double k:{-144.,173.})box({k,198,148},{5,5,122},black);
 for(int j=0;j<5;j++){
   double xx=-109+j*61;
   box({xx,179,44},{60,46,80},0x191f27);
   for(int x:{-1,1})for(double y:{159.,199.})box({xx+x*25,y,4.5},{4,4,8},black);
   for(int i=0;i<5;++i){
    box({xx,155,13.+i*15},{57,3,14},j==0||j==3?0x91411f:0x313c44);
    box({xx,152.8,18.+i*15},{52,1.4,1.4},black);
    box({xx,152,18.3+i*15},{52,.5,.48},steel,1);
    if(i%2==0)box({xx+17,152.4,13.+i*15},{10,.46,3},0x7c848c);
   }
 }
 box({16,182,210},{322,46,4},oak,6);box({16,166,207},{308,8,4},black);
 box({16,161,206},{300,2,1.5},0xffc886,4);
 for(double xx:{-107.,8.,121.}){
  box({xx,163,202},{4,5,5},black);
  rod({xx,163,199},{xx,163,202},4,0xffb873,24,4);
 }
 // Rail with forged wrenches, T-handled bits, pliers and driver sockets.
 for(double z:{131.,188.})for(double x:{-99.,31.,118.}){
  box({x,196,z},{74,3.2,4},black);
  for(int j:{-1,1})rod({x+35*j,192,z},{x+35*j,195,z},.9,steel,12,1);
 }
 auto spanner=[this](double x,double z,double s){
   V p(x,192,z);
   rod(p-Z*(27*s),p,1.42*s,0xa6b0b5,8,1);
   ring(p-Z*(27*s),Y,2.8*s,1.05*s,steel,20,1);
   for(int j:{-1,1}){
      rod(p+X*(1.*s*j),p+X*(3.75*s*j)+Z*(3*s),1.6*s,steel,8,1);
      rod(p+X*(3.75*s*j)+Z*(2.8*s),p+X*(3.8*s*j)+Z*(6*s),1.23*s,steel,8,1);
   }
   rod(p-Y,p+Y,2.67*s,steel,16,1);
 };
 for(int i=0;i<7;i++)spanner(-128.+i*9.,185.,1.-.065*i);
 for(int i=0;i<8;i++)spanner(-3.+i*9.,127.,.52+.059*i);
 for(int i=0;i<9;i++){
   V p(87.+7*i,192,182.5);double h=10.+(i%3)*4;
   rod(p,p+Z*10,1.93,(i%3==0?orange:0x267699),12);
   rod(p,p-Z*h,.52,steel,8,1);
   V q(-129.+i*7,191,130);
   rod(q-Z*12,q+Z*4,1.26,steel,10,1);
   rod(q+Z*4-X*3,q+Z*4+X*3,1.5,i%2?0x1e6b87:orange,12);
 }
 for(double x:{2.,19.,36.,53.}){
  V p(x,192,181);for(int j:{-1,1}){
   rod(p,p+Z*8+X*j*1.5,1.63,steel,10,1);
   rod(p,p-Z*14+X*j*3.,1.65,x<20?0x1e6b87:orange,12);
  }rod(p+Y,p-Y,2.6,steel,12,1);
 }
 for(double x:{-36.,113.}){
  for(double r:{12.,14.,16.})ring({x,190,136},Y,r,1.25,0x1a1d26);
  box({x,189,152},{3,10,2},steel,1);
 }
 // Spare wheel and hook brackets.
 auto wheel=[this](V p){
   ring(p,Y,33.,1.63,rubber,88);ring(p,Y,31.,1.26,0x614f43,88);
   for(int i=0;i<4;i++)ring(p,Y,25.8+i*1.4,1.49,0x21242b,88);
   for(int i=0;i<20;i++){
    double a=i*pi/10.;V d=X*cos(a)+Z*sin(a);
    rod(p+Y*(i%2==0?3.:-3.),p+26*d,.13,steel,6,1);
    if(i%6==0)rod(p+28*d-Y*1.36,p+28*d-Y*1.56,1.,0x939a98,8);
   }
   rod(p-Y*5,p+Y*5,2.4,steel,24,1);
   rod(p+Z*32-Y*4,p+Z*32+Y*16,1.4,0x151a20);
 };
 wheel({-194,183,148});wheel({-193,183,68});
 auto can=[this](V p,double h,int col){
   rod(p,p+Z*h,h*.162,col,20);rod(p+Z*h,p+Z*h*1.09,h*.163,black,16);
   rod(p+Z*h*.23,p+Z*h*.29,h*.166,0xe7e4d2,16);
   rod(p+Z*h*1.09,p+Z*h*1.21,h*.083,steel,16,1);
 };
 for(int i=0;i<5;i++){can({138.+i*6.,177.,90.6},i%2?17.:20.,i%3?0x496785:orange);can({-56.+6.3*i,177.,90.6},i%2?10.:14.,i%3?0xe1d9cf:navy);}
 box({-103,174,99},{52,27,17},0xaa421f);box({-103,174,108},{53,28,5},0x1a222b);
 box({-103,174,114},{23,4,3},black);
 for(int j:{-1,1}){box({-103.+10*j,174,112},{3,4,4},black);box({-103.+18*j,160,105},{4,1.5,6},steel,1);}
 for(int i=0;i<6;++i){box({-109.+i*50,180,232},{48,42,38},0x293443);box({-109.+i*50,156,219},{25,2.5,2},steel,1);}
 for(double x:{-206.,208.})box({x,160,258},{6,570,13},black);
 // High window & daylight coming through the garage door.
 box({216,206,28},{122,8,56},0x26303b);
 for(int i=0;i<=5;i++)box({164.+i*62.,206,170},{4,8,245},0x2f3438);
 for(double z:{55.,141.,231.})box({320.,206,z},{320,8,5},0x333d40);
 box({321,204,51},{334,18,5},oak,6);
 // Radiant exterior sky is behind our directional shadow volume.
 box({680,813,280},{1500,4,1300},0xffd9a6,4);
 box({811,310,230},{2,1200,1000},0xffd6a1,4);
 box({425,110,24},{15,510,48},0x555459);
 for(int j=-2;j<10;j++){box({425.,-235.+60*j,181},{7,4,282},black);}
 for(double z:{57.,165.,267.})box({425.,13,z},{7,538,5},black);
 // Slim stand under the rear axle, mat strips and two low storage crates.
 for(double x:{-67.,-37.}){
  rod({x,5,.95},{x,21,.95},.95,black,10);
  rod({x,9,1.},{-51.4,9,34},1.25,0x232936,12);
 }
 rod({-51.4,1,34},{-51.4,11.,34},1.63,steel,16,1);
 for(int i=0;i<2;i++){
   box({205,162,15.+i*30},{53,43,29},0x303b42);
   box({205,162,28.+i*30},{55,45,3},0x404955);
   for(int j=0;j<6;j++)box({184.+8*j,140,14.+i*30},{1.2,1.8,25},0x46515c);
   box({205,139,23.+i*30},{15,2.5,4},black);
 }
}



void hose(V a,V b,V c,V d,double r,int col){
 V q=a;
 for(int i=1;i<=30;++i){double t=i/30.,s=1.-t;
 V p=a*s*s*s+b*3*t*s*s+c*3*t*t*s+d*t*t*t;
 rod(q,p+(p-q)*.015,r,col,10);q=p;}
}
void pump(V p,double h,double pressure){
 auto cylinder=[&](double a,double b,double r,int color,int mat=0){rod(p+Z*a,p+Z*b,r,color,32,mat);};
 box(p+Z*.55,{33,10,1.1},rubber);box(p+Z*1.25,{31,9,.5},steel,1);
 for(double sign:{-1.,1.})for(int i=0;i<6;++i)box(p+X*(7.+i*1.5)*sign+Z*1.63,{.63,8,.3},black);
 cylinder(1.4,5.2,3.5,black);cylinder(5,52,2.58,orange);cylinder(6,8,2.63,black);
 cylinder(50,54,2.72,black);cylinder(54,h,1.34,steel,1);cylinder(h-2,h+.8,2.1,black);
 rod(p+Z*h-X*18,p+Z*h+X*18,1.54,black,24);
 for(int s:{-1,1}){rod(p+Z*h+X*4*s,p+Z*h+X*17.8*s,1.89,rubber,24);
 rod(p+Z*h+X*17.8*s,p+Z*h+X*18.45*s,1.87,orange,24);}
 V g=p-Y*4+Z*46;
 rod(g+Y*3,g-Y*1.5,5.65,black,48);rod(g-Y*1.5,g-Y*2,5.4,steel,48,1);rod(g-Y*2,g-Y*2.5,4.99,white,48);
 for(int i=0;i<41;++i){
 double k=(i/40.-.5)*4.7;V d=-X*sin(k)+Z*cos(k);
 rod(g-Y*2.55+d*4.6,g-Y*2.55+d*(i%5==0?3.2:3.92),i%5==0?.11:.056,i>31?orange:navy,6);}
 double a=(pressure-.5)*4.7;rod(g-Y*2.7,g-Y*2.7+(-X*sin(a)+Z*cos(a))*4.1,.175,orange,8);
 rod(g-Y*2.62,g-Y*2.92,.55,black,12);
 V valve(75,0,34);
 hose(p+Z*3,p-X*13-Y*21,valve+X*5-Y*39,valve-Y*4,.63,black);
 rod(valve-Y*5,valve+X*1.5,.94,black);rod(valve+X*.5,valve+X*4.5,.58,steel,12,1);
 rod(valve-Y*3.8,valve-Y*4.6,.75,orange);rod(valve-Y*2,valve-Y*2+Z*3.4,.51,orange);
}
