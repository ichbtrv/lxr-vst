// Host PPQ to MIDI clock: no clock sent twice or skipped over a long run, whatever the block size.
#include "HostClock.h"
#include <cstdio>

// parts > 1: the host hands each buffer over in that many calls, all reporting the buffer's start
// position, as some hosts do when they split a buffer.
static bool run (double rate, double bpm, int blockSize, double seconds, double loopQuarters, int parts = 1)
{
    HostClock clock;
    const double quartersPerSample = bpm / (60.0 * rate);
    const long blocks = (long) (seconds * rate) / blockSize;
    const int partSize = blockSize / parts;
    long sent = 0;
    double last = -1.0, end = 0.0;
    bool ordered = true;
    for (long b = 0; b < blocks; ++b)
    {
        // Each block's PPQ is computed afresh from its sample position, as hosts do.
        double ppq = (double) (b * blockSize) * quartersPerSample;
        if (loopQuarters > 0.0)
            ppq = std::fmod (ppq, loopQuarters);
        for (int p = 0; p < parts; ++p)
        {
            const double s = (double) (b * blockSize + p * partSize);
            clock.block (ppq, bpm, rate, partSize, [&] (double offset)
            {
                ordered = ordered && s + offset > last;
                last = s + offset;
                ++sent;
            });
        }
        end = (double) ((b + 1) * blockSize) * quartersPerSample * 24.0;
    }
    // A loop of whole clocks sends as many clocks as playing straight through.
    const auto expected = (long) std::ceil (end);
    const bool ok = ordered && sent == expected;
    std::printf ("%s rate=%g bpm=%g block=%d parts=%d loop=%g: %ld clocks, expected %ld%s\n",
                 ok ? "ok  " : "FAIL", rate, bpm, blockSize, parts, loopQuarters, sent, expected,
                 ordered ? "" : ", some sent twice or out of order");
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
    ok &= run (48000.0, 120.0, 1024, 300.0, 0.0, 4);
    ok &= run (48000.0, 120.0, 2048, 300.0, 0.0, 4);
    ok &= run (44100.0, 140.0, 2048, 300.0, 0.0, 2);
    ok &= run (48000.0, 120.0, 2048, 300.0, 16.0, 4);
    return ok ? 0 : 1;
}
