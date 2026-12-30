#pragma once
#include "Output.h"
#include "Point.h"
#include <algorithm>

inline int histogram_bin(double value, double low, double high, int bins) {
    if (low == high) return 0;
    if (value >= high) return bins - 1;
    return std::clamp(static_cast<int>((value - low) / (high - low) * bins), 0, bins - 1);
}

struct Histogram {
    double low;
    double high;
    vector<int> counts;

    double boundary(size_t index) const {
        if (index == counts.size()) return high;
        const double width = (high - low) / counts.size();
        return low + index * width;
    }
};

template<class Sample, class Projection>
Histogram make_histogram(const vector<Sample>& samples, int bins, Projection value) {
    if (bins <= 0 || samples.empty())
        throw invalid_argument("Need values and a positive bin count");
    double low = value(samples.front()), high = low;
    for (const auto& sample : samples) {
        low = min(low, value(sample));
        high = max(high, value(sample));
    }
    Histogram result{low, high, vector<int>(bins)};
    for (const auto& sample : samples)
        ++result.counts[histogram_bin(value(sample), low, high, bins)];
    return result;
}

inline Histogram coordinate_histogram(const vector<Point>& points, int bins, bool use_y) {
    return make_histogram(points, bins, [use_y](const Point& point) {
        return use_y ? point.GetY() : point.GetX();
    });
}

inline void write_histograms(const vector<Point>& points, int bins, const string& prefix) {
    for (int axis = 0; axis < 2; ++axis) {
        const auto histogram = coordinate_histogram(points, bins, axis == 1);

        string name = prefix + " histogram for " + (axis ? "second" : "first") + " coordinate";
        string path = "Field and histograms/" + name;
        OutputFile data(path + ".txt"), script(path + ".plt");
        for (int count : histogram.counts) data << count << '\n';
        script << "set style data histogram\nset style fill solid\nset yrange [0:]\n"
               << "set boxwidth 2\nplot '" << name << ".txt'\n";
        data.close();
        script.close();
    }
}
