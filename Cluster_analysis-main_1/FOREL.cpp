#include "FOREL.h"
#include "AnalysisTrace.h"

FOREL::FOREL() { R = 0; }

FOREL::FOREL(const FOREL& f) { R = f.R; }

const FOREL& FOREL::operator=(const FOREL& f) { R = f.R;  return *this; }

void FOREL::assign_R(double r) { R = r; }


double FOREL::get_R() { return R; }


Find_cluster FOREL::find_clusters(Field *field)
{
    if (!field || !field->get_number_points_in_field() || !isfinite(R) || R < 0)
        throw invalid_argument("FOREL requires points and a non-negative radius");
    vector<Point> points = field->get_points_from_field();
    const int n = static_cast<int>(points.size());
    vector<bool> assigned(n, false);
    Find_cluster result;
    vector<Cluster> completed;
    for (int seed = 0; seed < n; ++seed) {
        if (assigned[seed]) continue;
        Point center = points[seed];
        vector<int> members;
        for (int step = 0; ; ++step) {
            if (step == 500) throw runtime_error("FOREL did not converge");
            members.clear();
            Point sum;
            for (int i = 0; i < n; ++i) {
                if (!assigned[i] && (points[i] - center).length() <= R) {
                    sum = sum + points[i];
                    members.push_back(i);
                }
            }
            if (members.empty()) throw runtime_error("Empty FOREL neighborhood");
            Point next = (1.0 / members.size()) * sum;
            double shift = (center - next).length();
            center = next;
            if (shift <= 0.01) break;
        }
        Cluster group;
        for (int i = 0; i < n; ++i) group.add_point_indicator(0);
        for (int i : members) {
            assigned[i] = true;
            group.assign_point_indicator(i, 1);
        }
        group.assign_cluster_center(center);
        result.add_cluster(group);
        if (analysis_trace::clusters) {
            completed.push_back(group);
            analysis_trace::clusters(completed);
        }
        if (!assigned[seed]) --seed; // The moving neighborhood can leave its seed behind.
    }
    return result;
}
