#include "DBSCAN.h"
#include "AnalysisTrace.h"

DBSCAN::DBSCAN() { delta = k = 0; }

DBSCAN::DBSCAN(const DBSCAN& alg) { delta = alg.delta; k = alg.k; }

const DBSCAN& DBSCAN::operator=(const DBSCAN& alg) { delta = alg.delta; k = alg.k; return *this; }

void DBSCAN::assign_delta(double d_d) { delta = d_d; }

void DBSCAN::assign_k(int k_k) { k = k_k; }

double DBSCAN::get_delta() { return delta; }

int DBSCAN::get_k() { return k; }

Find_cluster DBSCAN::find_clusters(Field *field, vector<int>& cpd)
{
    if (!field || !isfinite(delta) || delta <= 0 || k < 1)
        throw invalid_argument("DBSCAN requires delta > 0 and k >= 1");
    auto points = field->get_points_from_field();
    const size_t n = points.size();
    const auto distances = field->get_dist_mat();
    if (!n || distances.size() != n * n) throw invalid_argument("Create MATRIX before DBSCAN");
    auto adjacent = [&](size_t i, size_t j) { return distances[i * n + j] <= delta; };

    // As in the original command, k counts neighbors other than the point itself.
    enum { Core, Border, Noise };
    cpd.assign(n, Noise);
    for (size_t i = 0; i < n; ++i) {
        int neighbors = 0;
        for (size_t j = 0; j < n; ++j)
            if (i != j && adjacent(i, j)) ++neighbors;
        if (neighbors >= k) cpd[i] = Core;
    }

    Find_cluster result;
    vector<bool> assigned(n, false);
    vector<Cluster> completed;
    for (size_t seed = 0; seed < n; ++seed) {
        if (cpd[seed] != Core || assigned[seed]) continue;
        vector<size_t> queue{seed};
        assigned[seed] = true;
        Cluster group;
        for (size_t i = 0; i < n; ++i) group.add_point_indicator(i == seed);
        size_t wave_end = 1;
        for (size_t head = 0; head < queue.size(); ++head) {
            for (size_t j = 0; j < n; ++j) {
                if (assigned[j] || !adjacent(queue[head], j)) continue;
                assigned[j] = true;
                group.assign_point_indicator(static_cast<int>(j), 1);
                if (cpd[j] == Core) queue.push_back(j);
                else cpd[j] = Border;
            }
            if (analysis_trace::clusters && head + 1 == wave_end) {
                completed.push_back(group);
                analysis_trace::clusters(completed);
                completed.pop_back();
                wave_end = queue.size();
            }
        }
        group.find_cluster_center(points);
        result.add_cluster(group);
        if (analysis_trace::clusters) completed.push_back(group);
    }
    return result; // Unassigned noise is exported separately to Dust.
}
