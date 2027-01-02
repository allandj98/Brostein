#pragma once

namespace DrivHub {
    bool MacTrackPlaying();
}

namespace RideAudio {
    // The ride mixer smooths each target on its sample clock. Only scale the
    // fresh per-frame copy, so stopping the track restores the rider's mix.
    inline void Balance(double (&bus)[9], bool playing) {
        if (!playing || bus[8] <= 0.) return;
        bus[1] *= .035; // tyres and drivetrain
        bus[2] *= .015; // wind
        bus[3] *= .025; // forest loop, surf and weather
        bus[4] *= .060; // traffic
        bus[5] *= .120; // nearby riders
        bus[6] *= .120; // crowds
        // Master (0), workout cues (7) and music (8) retain their settings.
    }
}
