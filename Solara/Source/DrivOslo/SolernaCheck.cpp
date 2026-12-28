#include "DrivGameMode.h"

void ADrivPawn::CheckIsland()
{
    bool Good=IslandMap.IsValid()&&bMaterialReady;
    if(Good)
    {
        int32 Turns=0;
        double MaxOffset=0.;int32 WorstId=0,WorstJ=0;
        for(int32 Id=1;Id<=IslandMap->Edges.Num();++Id)
        {
            const auto& E=IslandMap->Edge(Id);
            for(int32 Direction:{-1,1})
            {
                TArray<FSolernaChoice> Options;
                int32 Pick=IslandMap->Options(Id*Direction,Options);
                Good&=Options.Num()>=1&&Options.Num()<=4&&IslandMap->From(Pick)==IslandMap->To(Id*Direction);
                for(auto Item:Options)
                {
                    Good&=IslandMap->From(Item.Id)==IslandMap->To(Id*Direction)&&Item.Id!=-Id*Direction;
                    ++Turns;
                }
            }
            for(int32 J=0;J<E.P.Num();J+=8)
            {
                const FVector V=E.P[J]*.01;
                const double Offset=FMath::Abs(V.Z-IslandMap->Height(V.X,V.Y)-.18);
                if(MaxOffset<Offset){MaxOffset=Offset;WorstId=Id;WorstJ=J;}
            }
        }
        UE_LOG(LogTemp,Display,TEXT("SOLERNA surface clearance max error %.4f m edge %d point %d"),MaxOffset,WorstId,WorstJ);
        Good&=MaxOffset<.06;
        UE_LOG(LogTemp,Display,TEXT("SOLERNA checked %d turns and terrain %d"),Turns,int32(Good));
        for(int32 I=12;I<21;++I)
        {
            if(!SetRoute(I)){Good=false;break;}
            const double Finish=CourseLength();
            double Peak=0.;
            bPausedRide=false;Power=360.;
            for(int32 J=0;J<420000&&!Island->Open;++J)
            {
                MoveRide(.1);
                Peak=FMath::Max(Peak,ElevationAt(Metres));
            }
            bool Ok=Island->Open&&Seconds>0.&&FMath::Abs(Climbing-Tours[I].Ascent)<1.&&Finish==Tours[I].Length&&
                (I!=13&&I!=16||FMath::Abs(Peak-2200.)<.01);
            const double BeforeRoll=Distance;
            for(int32 J=0;J<100;++J)MoveRide(.1);
            Ok&=Distance>BeforeRoll&&BeforeRoll>Finish*.97;
            Good&=Ok;
            UE_LOG(LogTemp,Display,TEXT("SOLERNA tour %d %s %.0f m, +%.2f m, max %.2f m ASL"),I,Ok?TEXT("PASS"):TEXT("FAIL"),Finish,Climbing,Peak);
        }
        if(SetRoute(11))
        {
            bool TurnsGood=true;
            bPausedRide=false;Power=320.;
            MoveRide(.1);
            for(int32 I=0;I<50;++I)
            {
                double Gate=CourseLength();
                int32 Pick=I%5==4?-Island->Current:Island->Choices[I%Island->Choices.Num()].Id;
                Island->Chosen=Pick;
                Metres=Gate-70.;Speed=10.;UpdateGrade();
                for(int32 J=0;J<3000 && Metres>Gate-80. && Metres<Gate+40.;++J)
                {
                    FVector A=LaneAt(Metres);
                    MoveRide(.05);
                    TurnsGood&=!LaneAt(Metres).ContainsNaN() && (A-LaneAt(Metres)).Size()<190.;
                }
                TurnsGood&=Island->Current==Pick&&!bFinished&&!bPausedRide;
            }
            Good&=TurnsGood;
            UE_LOG(LogTemp,Display,TEXT("SOLERNA 50 free turns incl U-turns %s"),TurnsGood?TEXT("PASS"):TEXT("FAIL"));
        }else Good=false;
    }
    UE_LOG(LogTemp,Display,TEXT("SOLERNA CHECK %s"),Good?TEXT("PASS"):TEXT("FAIL"));
    FPlatformMisc::RequestExitWithStatus(false,Good?0:1);
}