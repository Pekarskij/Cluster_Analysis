#pragma once
#include "Cluster.h"
#include <limits>
#include <set>
#include <stdexcept>

namespace lloyd {
inline void validate(int n, int k, int minimum = 1) {
    if (k <= 0 || k > n) throw invalid_argument("Number of clusters must be in [1, N]");
    if (minimum <= 0 || minimum > n / k)
        throw invalid_argument("KMCORES requires p > 0 and k * p <= N");
}

inline vector<Cluster> clusters(const vector<int>& labels, const vector<Point>& centers) {
    vector<Cluster> groups(centers.size());
    for (size_t j = 0; j < groups.size(); ++j) {
        groups[j].assign_cluster_id(static_cast<int>(j));
        groups[j].assign_cluster_center(centers[j]);
        for (int label : labels) groups[j].add_point_indicator(label == static_cast<int>(j));
    }
    return groups;
}

// One label per sample. Keep its old label on ties, including identical centers.
inline vector<int> assign(const vector<Point>& points, const vector<Point>& centers,
                          const vector<int>& previous, int minimum) {
    int k = static_cast<int>(centers.size());
    vector<int> labels(previous), counts(k);
    for (size_t i = 0; i < points.size(); ++i) {
        int best = labels[i] < 0 ? 0 : labels[i];
        double distance = (points[i] - centers[best]).length();
        for (int j = 0; j < k; ++j) {
            double d = (points[i] - centers[j]).length();
            if (d < distance) {
                best = j;
                distance = d;
            }
        }
        labels[i] = best;
        ++counts[best];
    }
    // Move the least costly sample from a group with spare members. In
    // KMCORES each group needs at least one sample for each of its p cores.
    for (int j = 0; j < k; ++j) {
        while (counts[j] < minimum) {
            size_t choice = points.size();
            double cost = numeric_limits<double>::infinity();
            for (size_t i = 0; i < points.size(); ++i) {
                if (counts[labels[i]] <= minimum) continue;
                double from = (points[i] - centers[labels[i]]).length();
                double to = (points[i] - centers[j]).length();
                double increase = (to - from) * (to + from);
                if (increase < cost) {
                    cost = increase;
                    choice = i;
                }
            }
            if (choice == points.size()) throw runtime_error("Cannot fill an empty cluster");
            --counts[labels[choice]];
            labels[choice] = j;
            ++counts[j];
        }
    }
    return labels;
}

inline Point mean(const vector<Point>& group) {
    Point sum;
    for (const auto& p : group) sum = sum + p;
    return (1.0 / group.size()) * sum;
}

template<class Update, class Report>
vector<Point> fit(const vector<Point>& points, int k, int minimum, vector<int>& labels,
                  Update update, Report report) {
    validate(static_cast<int>(points.size()), k, minimum);
    vector<Point> centers(points.begin(), points.begin() + k);
    labels.assign(points.size(), -1);
    for (int j = 0; j < k; ++j) labels[j] = j;
    // With multiple cores per cluster their unweighted mean can oscillate.
    // Remember complete partitions so a cycle can be resolved deterministically.
    set<vector<int>> seen;
    vector<int> best;
    double best_loss = numeric_limits<double>::infinity();
    for (int step = 0; step < 500; ++step) {
        auto next = assign(points, centers, labels, minimum);
        if (step > 0 && next == labels) return centers;
        bool repeated = minimum > 1 && !seen.insert(next).second;
        if (repeated) next = best;
        labels = std::move(next);
        vector<vector<Point>> members(k);
        for (size_t i = 0; i < points.size(); ++i) members[labels[i]].push_back(points[i]);
        for (int j = 0; j < k; ++j) centers[j] = update(j, members[j]);
        report(step, labels, centers);
        if (repeated) return centers;
        if (minimum > 1) {
            double loss = 0;
            for (size_t i = 0; i < points.size(); ++i) {
                double d = (points[i] - centers[labels[i]]).length();
                loss += d * d;
            }
            if (best.empty() || loss < best_loss) {
                best_loss = loss;
                best = labels;
            }
        }
    }
    throw runtime_error("Clustering did not converge in 500 iterations");
}

inline vector<Point> means(const vector<Point>& points, int k, vector<int>& labels) {
    return fit(points, k, 1, labels,
               [](int, const vector<Point>& group) { return mean(group); },
               [](int, const auto&, const auto&) {});
}
}
