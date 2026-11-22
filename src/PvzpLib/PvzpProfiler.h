#pragma once
#include "misc/PerfTimer.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <format>
#include "PvzpDebug.h"
#include <SDL3/SDL.h>

namespace Sexy {

struct ProfileSample {
    std::string name;
    double totalTimeMs = 0.0;
    int callCount = 0;
    int64_t mStart = 0;
    bool mRunning = false;
};

class PvzpProfiler {
public:
    static PvzpProfiler& Instance() {
        static PvzpProfiler sInstance;
        return sInstance;
    }

    void StartSample(const std::string& name) {
        auto& sample = mSamples[name];
        if (sample.name.empty()) sample.name = name;
        sample.mStart = SDL_GetPerformanceCounter();
        sample.mRunning = true;
    }

    void EndSample(const std::string& name) {
        auto it = mSamples.find(name);
        if (it == mSamples.end() || !it->second.mRunning) return;
        
        int64_t anEnd = SDL_GetPerformanceCounter();
        int64_t aFreq = SDL_GetPerformanceFrequency();
        double durationMs = ((anEnd - it->second.mStart) * 1000.0) / (double)aFreq;
        
        it->second.totalTimeMs += durationMs;
        it->second.callCount++;
        it->second.mRunning = false;
    }

    void PrintReport() {
        PvzpLogLn("========== PROFILER REPORT (60s average) ==========");
        double totalTrackedTime = 0.0;
        
        std::vector<ProfileSample*> sorted;
        for (auto& pair : mSamples) {
            if (pair.second.callCount > 0) {
                sorted.push_back(&pair.second);
                totalTrackedTime += pair.second.totalTimeMs;
            }
        }
        
        std::sort(sorted.begin(), sorted.end(), [](const ProfileSample* a, const ProfileSample* b) {
            return a->totalTimeMs > b->totalTimeMs;
        });

        double seconds = 60.0;
        for (const auto* sample : sorted) {
            double avgMsPerSec = sample->totalTimeMs / seconds;
            double percent = (totalTrackedTime > 0) ? (sample->totalTimeMs / totalTrackedTime) * 100.0 : 0.0;
            PvzpLogLn("{:<40} {:8.2f}ms/s ({:5.1f}%) - {} calls", 
                     sample->name, avgMsPerSec, percent, sample->callCount);
        }
        
        PvzpLogLn("Total tracked time: {:.2f}ms/s", totalTrackedTime / seconds);
        PvzpLogLn("===================================================");
    }

    void Reset() {
        mSamples.clear();
        mElapsedSeconds = 0.0;
    }

    void Update(float deltaSeconds) {
        mElapsedSeconds += deltaSeconds;
        if (mElapsedSeconds >= 60.0f) {
            PrintReport();
            Reset();
        }
    }

private:
    PvzpProfiler() = default;
    std::unordered_map<std::string, ProfileSample> mSamples;
    double mElapsedSeconds = 0.0;
};

// RAII helper for automatic timing
class ProfileScope {
public:
    ProfileScope(const std::string& name) : mName(name) {
        PvzpProfiler::Instance().StartSample(name);
    }
    ~ProfileScope() {
        PvzpProfiler::Instance().EndSample(mName);
    }
private:
    std::string mName;
};

#define PROFILE_SCOPE(name) Sexy::ProfileScope _profile_scope_##__LINE__(name)

} // namespace Sexy