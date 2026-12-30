#pragma once
#ifndef DRIV_LIVE_DRAFT_5A_H
#define DRIV_LIVE_DRAFT_5A_H
#include <cmath>

// Client-side aerodynamic relief for the validated, de-duplicated live roster.
// SI units. Never pass a replay, ghost, scripted encounter or map marker here.
// This is a game tuning curve, not a claim about an individual rider's CdA.
namespace LiveDraft5A
{
    inline constexpr int MaxPeers = 8;
    inline constexpr double MaxRelief = .44;

    struct Peer
    {
        double gapM;       // projected along our direction of travel, positive ahead
        double speedMps;   // unsigned ground speed
        double lateralM;   // lateral displacement from us in the rendered lane
        bool sameDirection;
    };

    inline double Fade(double t)
    {
        if (t <= 0.) return 0.;
        if (t >= 1.) return 1.;
        return t*t*(3.-2.*t);
    }

    // Preserve room beside our own bike for overtakes. Away from it, ride
    // closer to the centre line of our lane in the same two staggered files.
    inline double Lateral(int slot, double signedGapM)
    {
        const double gap = std::isfinite(signedGapM) ? std::abs(signedGapM) : 0.;
        return (slot%2 ? 1. : -1.) * (.93 - .58*Fade((gap-1.20)/1.20));
    }

    // Return only the fraction to subtract from positive aerodynamic drag.
    // An empty or stale roster cancels the effect immediately, including when
    // a pause, disconnect or time trial interrupts a previously sheltered ride.
    inline double Step(double previous, double dtSeconds, double ownSpeedMps,
                       bool enabled, double ageSeconds, const Peer* peers, int count)
    {
        if (!enabled || !peers || count <= 0 || count > MaxPeers ||
            !std::isfinite(dtSeconds) || dtSeconds < 0. ||
            !std::isfinite(ageSeconds) || ageSeconds < 0. || ageSeconds >= .65 ||
            !std::isfinite(ownSpeedMps) || ownSpeedMps <= 1.)
            return 0.;

        double strongest = 0., total = 0.;
        for (int i = 0; i < count; ++i)
        {
            const Peer& p = peers[i];
            if (!p.sameDirection || !std::isfinite(p.gapM) ||
                !std::isfinite(p.lateralM) || !std::isfinite(p.speedMps) ||
                p.gapM <= 1.20 || p.gapM >= 13. || std::abs(p.lateralM) >= 1.32 ||
                p.speedMps <= 1. || p.speedMps > 40.)
                continue;

            // Distances are centred on riders, not the gap between their wheels.
            const double length = Fade((p.gapM-1.20)/1.10) * (1.-Fade((p.gapM-2.30)/10.70));
            const double width = 1.-Fade((std::abs(p.lateralM)-.20)/1.12);
            const double wake = length * width * Fade((p.speedMps-1.)/6.);
            total += wake;
            if (wake > strongest) strongest = wake;
        }
        if (strongest <= 0.) return 0.;

        // A leading wheel accounts for up to 32%. Additional wheels have
        // diminishing returns independent of slot order; the cap is 44%.
        const double field = (MaxRelief-.32) * (1.-std::exp(-.70*(total-strongest)));
        const double target = (.32*strongest + field) * Fade((ownSpeedMps-1.)/6.)
                            * (1.-Fade((ageSeconds-.35)/.30));
        if (!std::isfinite(previous) || previous < 0. || previous > MaxRelief)
            previous = 0.;
        // Exponential response in seconds, independent of frame frequency.
        const double tau = target > previous ? .48 : .16;
        return previous + (target-previous)*(1.-std::exp(-dtSeconds/tau));
    }
}
#endif
