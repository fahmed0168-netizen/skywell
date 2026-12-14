#pragma once
#include <cstdio>
#include <cstdarg>
#include <string>
namespace sky {
void logInit(const char* path);
void logShutdown();
void logLine(const char* fmt, ...);
}
