#pragma once

#include <algorithm>
#include <cmath>
#include <functional>

// Turns the host's PPQ position into MIDI clocks, one every 1/24 quarter note.
class HostClock
{
public:
    void reset() { counting = false; }

    // Calls emit (offset) for each clock in a block of numSamples starting at ppq, with offset
    // in host samples from the block start.
    template <typename Emit>
    void block (double ppq, double bpm, double sampleRate, int numSamples, Emit&& emit)
    {
        const double clocksPerSample = bpm * 24.0 / (60.0 * sampleRate);
        // Some hosts split a buffer into several calls that all report the buffer's start
        // position. A repeated position continues from where the last call ended.
        const bool repeated = counting && std::equal_to<double>() (ppq, lastPpq);
        lastPpq = ppq;
        const double start = repeated ? expectedStart : ppq * 24.0;
        const double end = start + numSamples * clocksPerSample;
        // Count on from the last block instead of starting again from each block's PPQ: a host's
        // block start differs from the last block's end by rounding, so a clock on the boundary
        // would be sent twice or never, and the sequencer drifts. A jump (loop, relocate) moves the
        // count by whole clocks, so none is repeated or lost across it.
        if (counting)
            next += std::round (start - expectedStart);
        else
            next = std::ceil (start);
        counting = true;
        expectedStart = end;
        for (; next < end; next += 1.0)
            emit (std::max (0.0, (next - start) / clocksPerSample));
    }

private:
    double next = 0.0, expectedStart = 0.0, lastPpq = 0.0;
    bool counting = false;
};
