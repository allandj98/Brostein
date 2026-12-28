#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include <cmath>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <iostream>
#include <bit>
#include <limits>
using int32=int;
using uint32=uint32_t;
using uint8=uint8_t;
#define UE_ARRAY_COUNT(x) (sizeof(x)/sizeof(*x))
template<class T> struct TArray:std::vector<T>{
 void SetNumUninitialized(int N){this->resize(N);} void SetNumZeroed(int N){this->resize(N);} int Num()const{return int(this->size());}
 const T& Last()const{return this->back();}
 void Reserve(int n){this->reserve(n);}
 int Add(const T& a){this->push_back(a);return Num()-1;}
 template<class...Args> int Emplace(Args... args){this->emplace_back(args...);return Num()-1;}
};
struct FMath{ static double Sin(double a){return std::sin(a);} static double Cos(double a){return std::cos(a);} static double Abs(double a){return std::abs(a);} static double Sqrt(double a){return std::sqrt(a);}
 template<class T> static T Min(T a,T b){return std::min(a,b);}
 template<class T> static T Max(T a,T b){return std::max(a,b);}
 template<class T> static T Clamp(T a,T b,T c){return std::clamp(a,b,c);}
 static bool IsFinite(double v){return std::isfinite(v);}
 static int FloorToInt32(double v){return int(std::floor(v));}
 static int RoundToInt32(double v){return int(std::round(v));}
};
struct FVector{double Size()const{return std::sqrt(X*X+Y*Y+Z*Z);}
 double X=0,Y=0,Z=0;
 FVector()=default;
 FVector(double x,double y,double z):X(x),Y(y),Z(z){}
 FVector operator+(const FVector &b)const{return {X+b.X,Y+b.Y,Z+b.Z};}
 FVector operator-(const FVector &b)const{return {X-b.X,Y-b.Y,Z-b.Z};}
 FVector operator-()const{return {-X,-Y,-Z};}
 FVector operator*(double k)const{return {X*k,Y*k,Z*k};}
 FVector operator/(double k)const{return (*this)*(1./k);}
 friend FVector operator*(double k,const FVector &b){return b*k;}
 static FVector CrossProduct(const FVector&a,const FVector&b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
 static double DotProduct(const FVector&a,const FVector&b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
 static double DistSquared2D(const FVector&a,const FVector&b){return (a.X-b.X)*(a.X-b.X)+(a.Y-b.Y)*(a.Y-b.Y);}
 bool ContainsNaN()const{return !std::isfinite(X+Y+Z);}
 bool IsNearlyZero()const{return std::abs(X)<.0001&&std::abs(Y)<.0001&&std::abs(Z)<.0001;}
 FVector GetSafeNormal()const{double s=DotProduct(*this,*this);return s<1e-8?FVector{}:*this*(1./std::sqrt(s));}
 static const FVector ZeroVector, UpVector, ForwardVector, RightVector;
};
inline const FVector FVector::ZeroVector{},FVector::UpVector{0,0,1},FVector::ForwardVector{1,0,0},FVector::RightVector{0,1,0};
struct FColor{uint8 R=0,G=0,B=0,A=255; FColor()=default; FColor(uint8 r,uint8 g,uint8 b,uint8 a=255):R(r),G(g),B(b),A(a){}};
struct FVector2D{double x,y;FVector2D()=default;FVector2D(double a,double b):x(a),y(b){}};
struct FProcMeshTangent{};
struct FRandomStream{
 uint32_t seed;
 FRandomStream(uint32_t a):seed(a){}
 float FRand(){seed=seed*196314165u+907633515u;return std::bit_cast<float>(0x3f800000u|(seed>>9))-1.f;}
 int RandRange(int a,int b){return a+std::min(b-a,(int)((b-a+1)*FRand()));}
};
class UMaterialInterface{}; class UProceduralMeshComponent{ public: void SetMaterial(int, UMaterialInterface*){}
 std::vector<FVector> P,N; std::vector<FColor>C; std::vector<int>I;
 void CreateMeshSection(int,const TArray<FVector>&p,const TArray<int>&i,const TArray<FVector>&n,const TArray<FVector2D>&uv,const TArray<FColor>&c,const TArray<FProcMeshTangent>&,bool){
  assert(p.Num()==n.Num()&&p.Num()==c.Num()&&i.Num()%3==0);
  int idx=int(P.size());
  for(const auto&v:p)assert(!v.ContainsNaN());
  for(const auto&v:n)assert(!v.ContainsNaN());
  for(int a:i){assert(a>=0&&a<p.Num());I.push_back(a+idx);}
  P.insert(P.end(),p.begin(),p.end());N.insert(N.end(),n.begin(),n.end());C.insert(C.end(),c.begin(),c.end());
  printf("OK %d triangles, %d vertices\n",i.Num()/3,p.Num());
 }
};
inline bool IsValid(UProceduralMeshComponent* p){return p!=nullptr;}


using FVector3f=FVector;
constexpr double UE_PI=3.141592653589793;

