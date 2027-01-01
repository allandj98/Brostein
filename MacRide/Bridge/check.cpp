#include "DrivMacSample.h"
#include <cassert>
#include <iostream>
#ifndef _WIN32
#include "DrivMacBridge.h"
#include <fstream>
#endif

int main()
{
    using namespace DrivMacInput;
    const char* Leaf = "DRIV-BLE-8C83386A-0970-47DB-9940-219ecb840a63";
    assert(SessionName(Leaf));
    assert(!SessionName("DRIV-BLE-../not-a-session"));
    assert(!SessionName("DRIV-BLE-8C83386A-0970-47DB-9940-219ecb840axx"));
    auto Read = [](const char* Text) { return Parse(Text, std::strlen(Text), 1700000000000LL); };
    const Frame Ride = Read("1700000000000,251,89,150,1\n");
    assert(Ride.Live && Ride.Watts == 251 && Ride.Cadence == 89 && Ride.Heart == 150);
    assert(!Read("1700000000001,251,89,150,1").Live);
    assert(!Read("1699999998500,251,89,150,1").Live);
    assert(!Read("1700000000000,-4,90,100,1").Live);
    assert(!Read("1700000000000,300,3000,100,1").Live);
    assert(!Read("1700000000000,251,89,150,1,0").Live);
    assert(!Read("1700000000000,251,89,150").Live);
    assert(!Read("1700000000000,999999999999999999999999,89,150,1").Live);
    State Session;
    assert(!Session.Update(Read("1699999999000,0,80,120,1"), true));
    assert(Session.Latest.Live);
    assert(Session.Update(Ride, true));
    assert(!Session.Update(Ride, true)); // explicit pause
    assert(!Session.Update(Read("1699999999800,400,80,130,1"), false));
    assert(!Session.Latest.Live); // stale replay
    assert(!Session.Update(Read("1700000000000,200,80,130,0"), true));
    assert(!Session.Latest.Live && Session.Latest.Watts == 0);
    assert(!Session.Update(Ride, true)); // reconnect does not resume an interrupted ride
#ifndef _WIN32
    const char* Temp = std::getenv("TMPDIR");
    const std::string Base = Temp && *Temp ? Temp : "/tmp";
    const std::string Dir = Base + "/" + Leaf;
    assert(::mkdir(Dir.c_str(), 0700) == 0);
    assert(OpenSession((Dir + "/bad").c_str()) < 0);
    const std::string Input = Dir + "/input.csv";
    const std::string Output = Dir + "/stats.csv";
    {
        Bridge Link(Dir.c_str());
        const auto Stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        std::ofstream(Input) << Stamp << ",250,88,120,1";
        // Reproduce the launcher replacing input between openat and fstat.
        const int Previous = ::open(Input.c_str(), O_RDONLY | O_NOFOLLOW);
        assert(Previous >= 0);
        const std::string Next = Dir + "/next";
        std::ofstream(Next) << Stamp << ",250,88,120,1";
        assert(::rename(Next.c_str(), Input.c_str()) == 0);
        assert(ReadOpenedSample(Previous).Watts == 250);
        assert(::close(Previous) == 0);
        assert(::link(Input.c_str(), Next.c_str()) == 0);
        assert(!Link.Poll(0., true) && !Link.Latest().Live);
        assert(::unlink(Next.c_str()) == 0);
        assert(Link.Poll(1., true));
        Link.Save(1., 14.532, 48.004, false);
        std::string Summary;
        std::getline(std::ifstream(Output), Summary);
        assert(Summary == "14.532,48.004,250,88,120,0");
        Link.Save(1.5, 15.032, 50.504, false, true, -1.45, 108., 5., true, true, 98., 3758.);
        std::getline(std::ifstream(Output), Summary);
        assert(Link.Valid() && Summary.starts_with("15.032,50.504,250,88,120,0,-145,108000,5000,"));
        assert(Summary.ends_with(",1,1,98000,3758000"));
        std::ofstream(Input) << Stamp << ",0,0,0,0";
        assert(!Link.Poll(2., false) && !Link.Latest().Live);
        Link.Save(2., 17., 58., true, true);
        std::getline(std::ifstream(Output), Summary);
        assert(Summary == "17.000,58.000,0,0,0,1");
        assert(::unlink(Input.c_str()) == 0 && ::unlink(Output.c_str()) == 0);
    }
    assert(::rmdir(Dir.c_str()) == 0);
#endif
    std::cout << "PASS trainer input, watchdog, one-shot start, pause, reconnect, statistics\n";
}
