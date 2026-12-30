#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace DrivMacInput
{
struct Frame
{
    std::int64_t Stamp = 0;
    int Watts = 0, Cadence = 0, Heart = 0;
    bool Live = false;
};

inline bool SessionName(const char* Leaf)
{
    if (!Leaf || std::strlen(Leaf) != 45 || std::strncmp(Leaf, "DRIV-BLE-", 9) != 0) return false;
    for (int Index = 0; Index < 36; ++Index)
    {
        const char C = Leaf[9 + Index];
        const bool Dash = Index == 8 || Index == 13 || Index == 18 || Index == 23;
        if (Dash ? (C != '-') : !((C >= '0' && C <= '9') || (C >= 'a' && C <= 'f') || (C >= 'A' && C <= 'F')))
            return false;
    }
    return true;
}

// Only whole decimal fields, no BOM, no header, optional terminal LF or CRLF.
inline Frame Parse(const char* Bytes, std::size_t Size, std::int64_t Now)
{
    if (!Bytes || Size > 64 || Now <= 0) return {};
    if (Size && Bytes[Size - 1] == '\n') --Size;
    if (Size && Bytes[Size - 1] == '\r') --Size;
    const std::int64_t Limits[5] = {9999999999999LL, 3500, 260, 250, 1};
    std::int64_t Values[5] = {};
    std::size_t Cursor = 0;
    for (int Field = 0; Field < 5; ++Field)
    {
        if (Field != 0 && (Cursor >= Size || Bytes[Cursor++] != ',')) return {};
        const auto Start = Cursor;
        while (Cursor < Size && Bytes[Cursor] >= '0' && Bytes[Cursor] <= '9')
        {
            Values[Field] = 10 * Values[Field] + (Bytes[Cursor++] - '0');
            if (Values[Field] > Limits[Field]) return {};
        }
        if (Cursor == Start) return {};
    }
    if (Cursor != Size || Values[0] > Now || Now - Values[0] >= 1500) return {};
    if (!Values[4]) return {Values[0], 0, 0, 0, false};
    return {Values[0], int(Values[1]), int(Values[2]), int(Values[3]), true};
}

struct State
{
    Frame Latest;
    std::int64_t LastStamp = 0;
    bool Started = false;
    bool Update(Frame Input, bool Paused)
    {
        // Once riding, Space and the existing pause menu always have priority.
        if (!Paused) Started = true;
        if (Input.Stamp < LastStamp) Input = {};
        if (Input.Stamp > LastStamp) LastStamp = Input.Stamp;
        Latest = Input;
        if (!Started && Input.Live && Input.Watts > 0)
        {
            Started = true;
            return true;
        }
        return false;
    }
};
}
