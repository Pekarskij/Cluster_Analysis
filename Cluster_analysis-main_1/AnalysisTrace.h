#pragma once

#include "Cluster.h"
#include <functional>

namespace analysis_trace {
// Optional observers for the web frontend. The console retains its file output.
inline thread_local std::function<void(const std::vector<Cluster>&)> clusters;
inline thread_local std::function<void(int, int, int)> merge;
}
