#pragma once
namespace sky {
struct App;
// Headless checks: no window, no GL, no audio device. Returns the number of failed checks.
int runSelftest(App& app, const char* cfgPath);
} // namespace sky
