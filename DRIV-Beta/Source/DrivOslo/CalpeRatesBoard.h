#pragma once
#include "CoreMinimal.h"
#include "DrivSegment.h"
#include "CalpeRates.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

struct FCalpeBoard
{
    struct FRow { FString Name; int32 Ms=0, Number=0; bool Self=false; };
    TArray<FRow> Local,Room;
    FCalpeRates Clock;
    bool SignedSensor=false, Pinned=false, Unavailable=false;
    static bool Number(const FString& S,int32& N){
        if(!S.Len() || S.Len()>9)return false;
        for(TCHAR C:S)if(C<'0' || C>'9')return false;
        N=FCString::Atoi(*S);return true;
    }
    void Init()
    {
        const TCHAR* Cmd=FCommandLine::Get();
        SignedSensor=FParse::Param(Cmd,TEXT("DrivRatesLive"));
        Unavailable=FParse::Param(Cmd,TEXT("DrivRatesUnavailable"));
        FString Ranks;
        if(FParse::Value(Cmd,TEXT("DrivRatesBoard="),Ranks,false))Read(Ranks,false);
    }
    // Local names are stable anonymous slot numbers. Private-room nicknames
    // are supplied by other riders only for the lifetime of this room.
    void Read(const FString& Data,bool Online)
    {
        TArray<FString> Rows,Fields;
        Data.ParseIntoArray(Rows,Online?TEXT("\n"):TEXT("~"),true);
        if(Rows.Num()>4)return;
        TArray<FRow> Parsed;
        int32 Prev=0;
        bool HasSelf=false;
        for(const FString& Raw:Rows){
            if(Raw.ParseIntoArray(Fields,TEXT("|"),false)!=(Online?4:3))return;
            FRow Item;
            if(!Number(Fields[0],Item.Number) || Item.Number<=0 ||
               !Number(Fields[1],Item.Ms) || !FCalpeRates::Valid(Item.Ms) || Item.Ms<Prev ||
               (Fields[2]!=TEXT("1") && Fields[2]!=TEXT("0")))return;
            Item.Self=Fields[2]==TEXT("1");
            if(HasSelf && Item.Self)return;
            HasSelf|=Item.Self;
            if(Online){
                Item.Name=Fields[3];
                if(Item.Name.IsEmpty() || Item.Name.Len()>18)return;
                for(TCHAR C:Item.Name)if(C<32 || C==127)return;
            }
            for(const auto& Other:Parsed)if(Other.Number==Item.Number)return;
            Prev=Item.Ms;
            Parsed.Add(MoveTemp(Item));
        }
        if(Online) Room=MoveTemp(Parsed);
        else Local=MoveTemp(Parsed);
    }
    bool Show(double Station,bool Paused) const
    {
        return Pinned || Paused || Station<100. || (Station>=Clock.Start-500. && Station<=Clock.Finish+700.);
    }
    // The room receives only live qualification and current split time.
    // An invalid source cannot turn into a result after the start gate.
    int32 RoomClock(bool Moving) const
    {
        if(!SignedSensor || !Moving || Clock.Interrupted || ((Clock.Running || Clock.Done) && !Clock.Qualified))return -1;
        return Clock.Milliseconds();
    }
};
