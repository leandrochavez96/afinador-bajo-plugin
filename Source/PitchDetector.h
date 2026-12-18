#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

// Detector de afinacion YIN sobre senal diezmada a ~12 kHz (rango 26-500 Hz).
class PitchDetector
{
public:
    void prepare (double sampleRate)
    {
        ds   = std::max (1, (int) std::lround (sampleRate / 12000.0));
        sr2  = sampleRate / ds;
        lpc  = (float) (1.0 - std::exp (-2.0 * M_PI * 1000.0 / sampleRate));
        hpc  = (float) std::exp (-2.0 * M_PI * 20.0 / sampleRate);
        ring.assign (N, 0.0f);
        work.assign (N, 0.0f);
        dif.assign (N + 1, 0.0f);
        cmn.assign (N + 1, 0.0f);
        wpos = cnt = dsc = hn = 0;
        lp1 = lp2 = hpx = hpy = 0.0f;
        freq = 0.0f;
    }

    void push (float x)
    {
        hpy = hpc * (hpy + x - hpx); hpx = x;
        lp1 += lpc * (hpy - lp1);
        lp2 += lpc * (lp1 - lp2);
        if (++dsc >= ds)
        {
            dsc = 0;
            ring[(size_t) wpos] = lp2;
            if (++wpos >= N) wpos = 0;
            if (++cnt >= HOP) { cnt = 0; analyze(); }
        }
    }

    float getFrequency() const noexcept { return freq; }

private:
    static constexpr int N = 2048, HOP = 768;
    int ds = 4, wpos = 0, cnt = 0, dsc = 0, hn = 0;
    double sr2 = 12000.0;
    float lpc = 0, hpc = 0, lp1 = 0, lp2 = 0, hpx = 0, hpy = 0, freq = 0;
    std::vector<float> ring, work, dif, cmn;
    float hist[5] {};

    void analyze()
    {
        for (int i = 0, j = wpos; i < N; ++i, j = (j + 1) % N)
            work[(size_t) i] = ring[(size_t) j];

        double rms = 0;
        for (float v : work) rms += (double) v * v;
        rms = std::sqrt (rms / N);
        if (rms < 0.002) { hn = 0; freq = 0.0f; return; }

        const int maxLag = std::min ((int) (sr2 / 26.0), N / 2);
        const int minLag = (int) (sr2 / 500.0);
        const int W = N - maxLag;
        const float* w = work.data();

        for (int t = 1; t <= maxLag; ++t)
        {
            float s = 0;
            for (int i = 0; i < W; ++i) { const float v = w[i] - w[i + t]; s += v * v; }
            dif[(size_t) t] = s;
        }
        cmn[0] = 1.0f;
        double run = 0;
        for (int t = 1; t <= maxLag; ++t)
        {
            run += dif[(size_t) t];
            cmn[(size_t) t] = run > 0 ? (float) (dif[(size_t) t] * t / run) : 1.0f;
        }

        int tau = -1;
        for (int t = minLag; t <= maxLag; ++t)
            if (cmn[(size_t) t] < 0.12f)
            {
                while (t + 1 <= maxLag && cmn[(size_t) t + 1] < cmn[(size_t) t]) ++t;
                tau = t;
                break;
            }
        if (tau < 0)
        {
            float best = 1.0f; int bt = -1;
            for (int t = minLag; t <= maxLag; ++t)
                if (cmn[(size_t) t] < best) { best = cmn[(size_t) t]; bt = t; }
            if (best < 0.25f) tau = bt;
        }
        if (tau <= 1 || tau >= maxLag) return;

        const float a = cmn[(size_t) tau - 1], b = cmn[(size_t) tau], z = cmn[(size_t) tau + 1];
        const float den = a + z - 2 * b;
        const float shift = den != 0 ? (a - z) / (2 * den) : 0.0f;
        const float f = (float) (sr2 / (tau + shift));

        for (int i = 4; i > 0; --i) hist[i] = hist[i - 1];
        hist[0] = f;
        hn = std::min (hn + 1, 5);
        float s[5];
        std::copy (hist, hist + hn, s);
        std::sort (s, s + hn);
        freq = s[hn / 2];
    }
};
