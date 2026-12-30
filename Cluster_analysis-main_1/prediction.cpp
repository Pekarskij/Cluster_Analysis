#include "prediction.h"
#include "Lloyd.h"
#include "delaunay.h"
#include <algorithm>
#include <limits>

namespace {
// Keep up to five neighborhoods. A validation point needs another sample
// in its group, even when the data set is small or unevenly distributed.
vector<vector<Point>> neighborhoods(const vector<Point>& points) {
    int n = static_cast<int>(points.size());
    int k = max(1, min(5, n / 3));
    vector<int> labels;
    lloyd::fit(points, k, min(2, n), labels,
               [](int, const vector<Point>& group) { return lloyd::mean(group); },
               [](int, const auto&, const auto&) {});
    vector<vector<Point>> groups(k);
    for (int i = 0; i < n; ++i) groups[labels[i]].push_back(points[i]);
    return groups;
}

double estimate(const vector<Point>& group, size_t index, const vector<bool>& neighbors) {
    long double sum = 0, weights = 0;
    for (size_t j = 0; j < group.size(); ++j) {
        if (j == index || !neighbors[j]) continue;
        double distance = (group[index] - group[j]).length();
        if (distance == 0) return group[j].get_function_value();
        long double weight = 1.0L / distance;
        sum += weight * group[j].get_function_value();
        weights += weight;
    }
    if (!(weights > 0) || !isfinite(sum / weights))
        throw runtime_error("Interpolation has no usable neighbors");
    return static_cast<double>(sum / weights);
}
}

int prediction::interpolation(Point p, Field* field, Details* details) {
    if (details) *details = {};
    R.reset();
    f = 0;
    if (!field || !field->get_number_points_in_field()) return -1;
    auto points = field->get_points_from_field();
    double nearest = numeric_limits<double>::infinity();
    for (const auto& point : points) {
        nearest = min(nearest, (point - p).length());
        if (nearest == 0) {
            f = point.get_function_value();
            if (details) {
                details->groups = neighborhoods(points);
                details->neighbors.push_back(point);
            }
            return 0;
        }
    }
    auto groups = neighborhoods(points);
    auto distance = [&](const auto& group) { return (lloyd::mean(group) - p).length(); };
    auto best = min_element(groups.begin(), groups.end(), [&](const auto& a, const auto& b) {
        return distance(a) < distance(b);
    });
    if (details) details->groups = groups;
    if (distance(*best) > 2 && nearest > 2) return -2;

    best->push_back(p);
    delaunay tri;
    tri.delaunay_(*best, false);
    const auto& adjacent = tri.get_edge().back();
    if (details) {
        for (size_t i = 0; i + 1 < best->size(); ++i)
            if (adjacent[i]) details->neighbors.push_back((*best)[i]);
    }
    f = estimate(*best, best->size() - 1, adjacent);
    return 0;
}

void prediction::find_R(Field* field) {
    R.reset();
    if (!field || field->get_number_points_in_field() < 2) return;
    auto points = field->get_points_from_field();
    if (all_of(points.begin(), points.end(), [&](const auto& point) {
            return point.get_function_value() == points.front().get_function_value();
        })) return;
    long double mean = 0;
    for (const auto& point : points) mean += point.get_function_value();
    mean /= points.size();

    long double total = 0, residual = 0;
    for (const auto& group : neighborhoods(points)) {
        delaunay tri;
        tri.delaunay_(group, false);
        for (size_t i = 0; i < group.size(); ++i) {
            long double actual = group[i].get_function_value();
            long double error = actual - estimate(group, i, tri.get_edge()[i]);
            total += (actual - mean) * (actual - mean);
            residual += error * error;
        }
    }
    // R² is undefined for a constant target. A negative value is valid.
    if (total > 0) R = static_cast<double>(1 - residual / total);
}
