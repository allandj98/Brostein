#pragma once

#include "DrivMacSample.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <limits.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

// Game thread only. All file access is relative to a pinned, user-owned
// temporary session directory. The launcher publishes input by atomic rename.
namespace DrivMacInput
{
inline int OpenSession(const char* Path)
{
    if (!Path || Path[0] != '/' || std::strlen(Path) >= PATH_MAX) return -1;
    std::string Absolute(Path);
    while (!Absolute.empty() && Absolute.back() == '/') Absolute.pop_back();
    const auto Slash = Absolute.rfind('/');
    if (Slash == std::string::npos || Slash == 0) return -1;
    const char* Leaf = Absolute.c_str() + Slash + 1;
    if (!SessionName(Leaf)) return -1;
    char ParentPath[PATH_MAX], Temp[PATH_MAX];
    const char* Root = std::getenv("TMPDIR");
    if (!Root || !*Root) Root = "/tmp";
    if (!::realpath(Root, Temp) || !::realpath(Absolute.substr(0, Slash).c_str(), ParentPath) ||
        std::strcmp(ParentPath, Temp) != 0) return -1;
    const int Parent = ::open(Temp, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    if (Parent < 0) return -1;
    const int Directory = ::openat(Parent, Leaf, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    ::close(Parent);
    if (Directory < 0) return -1;
    struct stat Info = {};
    if (::fstat(Directory, &Info) != 0 || Info.st_uid != ::geteuid() || (Info.st_mode & 0077) != 0)
    {
        ::close(Directory);
        return -1;
    }
    return Directory;
}

// An atomic rename can unlink the previous input after openat and before
// fstat. Its pinned descriptor still refers to a complete sample. Reject
// shared hard links, and apply the same owner, size and freshness checks.
inline Frame ReadOpenedSample(int Input)
{
    char Bytes[65];
    struct stat Info = {};
    const bool Regular = ::fstat(Input, &Info) == 0 && S_ISREG(Info.st_mode) &&
        Info.st_uid == ::geteuid() && Info.st_nlink <= 1 && Info.st_size > 0 && Info.st_size < 65;
    const auto Count = Regular ? ::read(Input, Bytes, sizeof(Bytes)) : -1;
    if (Count <= 0 || Count != Info.st_size) return {};
    const auto Stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return Parse(Bytes, static_cast<std::size_t>(Count), Stamp);
}

class Bridge
{
    int Directory;
    State Signal;
    double ReadAt = -1., WriteAt = -1.;
    bool WasPaused = true;

    Frame Read() const
    {
        if (Directory < 0) return {};
        const int Input = ::openat(Directory, "input.csv", O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
        if (Input < 0) return {};
        const Frame Sample = ReadOpenedSample(Input);
        ::close(Input);
        return Sample;
    }

public:
    explicit Bridge(const char* Path) : Directory(OpenSession(Path)) {}
    Bridge(const Bridge&) = delete;
    Bridge& operator=(const Bridge&) = delete;
    ~Bridge() { if (Directory >= 0) ::close(Directory); }

    bool Poll(double Now, bool Paused)
    {
        if (Now < ReadAt) return false;
        ReadAt = Now + .08;
        return Signal.Update(Read(), Paused);
    }

    bool Valid() const { return Directory >= 0; }
    const Frame& Latest() const { return Signal.Latest; }

    void Save(double Now, double Seconds, double Metres, bool Paused, bool Final = false,
              double Grade = 0., double Altitude = 0., double Speed = 0., bool Extended = false, bool Assisted = false,
              double Mass = 0., double Work = 0.)
    {
        if (Directory < 0 || (!Final && WasPaused == Paused && Now < WriteAt)) return;
        if (!(Seconds >= 0. && Seconds < 1.e8 && Metres >= 0. && Metres < 1.e9)) return;
        WriteAt = Now + .25;
        WasPaused = Paused;
        const auto Millis = std::llround(Seconds * 1000.);
        const auto Millimetres = std::llround(Metres * 1000.);
        const auto& Values = Latest();
        char Text[192];
        if (!std::isfinite(Grade) || !std::isfinite(Altitude) || !std::isfinite(Speed) ||
            !std::isfinite(Mass) || !std::isfinite(Work)) return;
        const auto Stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        int Length = std::snprintf(Text, sizeof(Text), "%lld.%03lld,%lld.%03lld,%d,%d,%d,%d",
            Millis / 1000LL, Millis % 1000LL, Millimetres / 1000LL, Millimetres % 1000LL,
            Values.Watts, Values.Cadence, Values.Heart, int(Paused));
        if (Length <= 0 || Length >= int(sizeof(Text))) return;
        // Decimal-independent telemetry, timestamped when produced by UE.
        // The old six-column format remains readable in a legacy pilot.
        const int Tail = Extended
            ? std::snprintf(Text+Length, sizeof(Text)-Length, ",%lld,%lld,%lld,%lld,%d,%d,%lld,%lld\n",
                std::llround(Grade*100.), std::llround(Altitude*1000.), std::llround(Speed*1000.),
                static_cast<long long>(Stamp), int(Values.Live), int(Assisted),
                std::llround(Mass*1000.), std::llround(Work*1000.))
            : std::snprintf(Text+Length, sizeof(Text)-Length, "\n");
        if (Tail <= 0 || Tail >= int(sizeof(Text))-Length) return;
        Length += Tail;
        const int Output = ::openat(Directory, ".stats.next", O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW, 0600);
        if (Output < 0) return;
        const bool Complete = ::write(Output, Text, static_cast<std::size_t>(Length)) == Length;
        if (::close(Output) != 0 || !Complete || ::renameat(Directory, ".stats.next", Directory, "stats.csv") != 0)
            ::unlinkat(Directory, ".stats.next", 0);
    }
};
}
