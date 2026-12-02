#pragma once

#include <Geode/Geode.hpp>

namespace layoutfeed::wave_trail {
    void sample(PlayLayer* playing);
    void reset();

    // Replace a stroke only for the monitor draw. Its scene order, camera
    // transform and player's visibility belong to the displayed level.
    class Pass final {
    public:
        Pass(PlayLayer* playing, PlayLayer* displayed, bool enabled);
        ~Pass();
        Pass(Pass const&) = delete;
        Pass& operator=(Pass const&) = delete;

    private:
        HardStreak* hidden[2]{};
    };
}
