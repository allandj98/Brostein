#include "../RideAudio.h"
#include "../../../DRIV-Beta/Source/DrivOslo/U3Mix.h"
#include <cassert>
#include <cstdio>
#include <fstream>

using Block = std::array<int16_t, FU3Mix::Block * 2>;

static double energy(const Block& samples) {
    double total = 0.;
    for (double sample : samples) total += sample * sample;
    return total;
}

int main() {
    std::ifstream forest("DRIV-Beta/Content/DrivData/forest.pcm", std::ios::binary);
    Block ambient{}, normal{}, music{};
    assert(forest.read(reinterpret_cast<char*>(ambient.data()), sizeof(ambient)));
    for (bool city : {false, true}) {
        for (double speed : {0., 7., 15., 25.}) {
            FU3Mix base;
            auto& c = base.In;
            c.Speed = speed;
            c.Drive = c.Rpm = speed ? 82. : 0.;
            c.Load = speed ? .37 : 0.;
            c.City = city ? .89 : 0.;
            c.Forest = 1. - c.City;
            c.Shore = city;
            c.Near = .9;
            const double settings[] = {.85,.84,.6,.75,.62,.7,.72,.8,1.};
            std::copy_n(settings,9,c.Bus);
            FU3Mix ride = base;
            for (int n = 0; n < 90; ++n) {
                const bool playing = n >= 10 && n < 60;
                std::copy_n(settings,9,ride.In.Bus);
                RideAudio::Balance(ride.In.Bus,playing);
                base.Render(normal.data(),FU3Mix::Block,ambient.data());
                ride.Render(music.data(),FU3Mix::Block,ambient.data());
                if (n < 10 || n > 80) assert(normal == music);
                // With music, keep the continuous bed at least 20 dB lower.
                if (n >= 20 && n < 60) {
                    assert(energy(music) > 0.);
                    assert(energy(music) < .01 * energy(normal));
                }
            }
        }
    }
    FU3Mix cues;
    cues.In.Bus[0] = cues.In.Bus[7] = cues.In.Bus[8] = 1.;
    cues.Cue(true);
    FU3Mix withMusic = cues;
    RideAudio::Balance(withMusic.In.Bus,true);
    cues.Render(normal.data(),FU3Mix::Block,nullptr);
    withMusic.Render(music.data(),FU3Mix::Block,nullptr);
    assert(normal == music && energy(normal) > 0.);
    double silentTrack[9] = {1,1,1,1,1,1,1,1,0};
    RideAudio::Balance(silentTrack,true);
    for (int i = 0; i < 8; ++i) assert(silentTrack[i] == 1.);
    std::puts("PASS Mac ride audio: city/forest, rest and speed, music on/off, silent track and workout cues");
}
