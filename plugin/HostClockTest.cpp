// Host PPQ to MIDI clock: no clock sent twice or skipped over a long run, whatever the block size.
#include "HostClock.h"
#include <cstdio>

static bool run (double rate, double bpm, int blockSize, double seconds, double loopQuarters)
{
    HostClock clock;
    const double quartersPerSample = bpm / (60.0 * rate);
    const long blocks = (long) (seconds * rate) / blockSize;
    long sent = 0;
    double last = -1.0, end = 0.0;
    bool ordered = true;
    for (long b = 0; b < blocks; ++b)
    {
        const double s = (double) (b * blockSize);
        // Each block's PPQ is computed afresh from its sample position, as hosts do.
        double ppq = s * quartersPerSample;
        if (loopQuarters > 0.0)
            ppq = std::fmod (ppq, loopQuarters);
        clock.block (ppq, bpm, rate, blockSize, [&] (double offset)
        {
            ordered = ordered && s + offset > last;
            last = s + offset;
            ++sent;
        });
        end = (s + blockSize) * quartersPerSample * 24.0;
    }
    // A loop of whole clocks sends as many clocks as playing straight through.
    const auto expected = (long) std::ceil (end);
    const bool ok = ordered && sent == expected;
    std::printf ("%s rate=%g bpm=%g block=%d loop=%g: %ld clocks, expected %ld\n",
                 ok ? "ok  " : "FAIL", rate, bpm, blockSize, loopQuarters, sent, expected);
    return ok;
}

int main()
{
    bool ok = true;
    // At 48 kHz and 120 BPM a clock lands exactly on a 512-sample block boundary every 2.7 s.
    ok &= run (48000.0, 120.0, 512, 300.0, 0.0);
    ok &= run (48000.0, 174.0, 128, 300.0, 0.0);
    ok &= run (44100.0, 120.0, 256, 300.0, 0.0);
    ok &= run (48000.0, 123.7, 512, 301.0, 0.0);
    ok &= run (48000.0, 120.0, 512, 300.0, 16.0);
    return ok ? 0 : 1;
}
