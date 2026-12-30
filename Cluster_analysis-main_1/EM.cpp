#include "EM.h"
#include "Lloyd.h"
#include "AnalysisTrace.h"
#include "Output.h"
#include <algorithm>
EM::EM() { k = 0; }

EM::EM(const EM& em) { k = em.k; }

const EM& EM::operator=(const EM& em) { k = em.k; return *this; }

void EM::assign_k(int k_k) { k = k_k; }

namespace {
struct Covariance {
    double xx = 0, xy = 0, yy = 0;

    void accumulate(Point d, double weight) {
        xx += weight * d.GetX() * d.GetX();
        xy += weight * d.GetX() * d.GetY();
        yy += weight * d.GetY() * d.GetY();
    }

    // Add a small diagonal only for a singular or ill-conditioned component.
    double log_density(Point d) const {
        double a = xx, c = yy;
        double scale = max({1.0, a, c});
        if (a <= 0 || c <= 0 || a * c - xy * xy <= 1e-12 * scale * scale) {
            a += 1e-8 * scale;
            c += 1e-8 * scale;
        }
        double det = a * c - xy * xy;
        if (!(a > 0 && c > 0 && det > 0 && isfinite(det)))
            throw runtime_error("Invalid covariance in EM");
        double x = d.GetX(), y = d.GetY();
        double quadratic = (c*x*x - 2*xy*x*y + a*y*y) / det;
        return -log(2 * acos(-1.0)) - 0.5 * (log(det) + quadratic);
    }
};
}

double EM::N(Point a, vector<double> m, vector<double> Sgm) {
    if (m.size() != 2 || Sgm.size() != 4 || Sgm[1] != Sgm[2])
        throw invalid_argument("Expected a mean and a symmetric 2x2 covariance");
    Covariance cov{Sgm[0], Sgm[1], Sgm[3]};
    return exp(cov.log_density(a - Point(m[0], m[1])));
}

Find_cluster EM::find_clusters(Field *field) {
    if (!field) throw invalid_argument("Field does not exist");
    const auto points = field->get_points_from_field();
    int n = static_cast<int>(points.size());
    vector<int> labels;
    auto means = lloyd::means(points, k, labels);
    Covariance initial;
    Point center = lloyd::mean(points);
    for (const auto& point : points) initial.accumulate(point - center, 1.0 / n);
    vector<Covariance> covariance(k, initial);
    vector<double> weights(k, 1.0 / k);
    vector<vector<double>> responsibility(n, vector<double>(k));
    vector<double> scores(k);
    for (int step = 0; step < 500; ++step) {
        double change = 0;
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < k; ++j)
                scores[j] = log(weights[j]) + covariance[j].log_density(points[i] - means[j]);
            // Normalize in log space to avoid all densities underflowing to zero.
            double maximum = *max_element(scores.begin(), scores.end());
            if (!isfinite(maximum)) throw runtime_error("Non-finite EM likelihood");
            double total = 0;
            for (auto& score : scores) total += (score = exp(score - maximum));
            for (int j = 0; j < k; ++j) {
                double probability = scores[j] / total;
                change = max(change, abs(probability - responsibility[i][j]));
                responsibility[i][j] = probability;
                if (scores[j] > scores[labels[i]]) labels[i] = j;
            }
        }
        for (int j = 0; j < k; ++j) {
            double mass = 0;
            Point weighted;
            for (int i = 0; i < n; ++i) {
                mass += responsibility[i][j];
                weighted = weighted + responsibility[i][j] * points[i];
            }
            if (mass <= 1e-12) {
                means[j] = points[j];
                covariance[j] = initial;
                weights[j] = 1.0 / n;
                change = 1;
                continue;
            }
            means[j] = (1.0 / mass) * weighted;
            covariance[j] = {};
            for (int i = 0; i < n; ++i)
                covariance[j].accumulate(points[i] - means[j], responsibility[i][j] / mass);
            weights[j] = mass / n;
        }
        auto groups = lloyd::clusters(labels, means);
        if (analysis_trace::clusters) analysis_trace::clusters(groups);
        else print_iter(groups, field, step);
        if (change < EPS) {
            if (!analysis_trace::clusters) gif(step);
            Find_cluster result;
            for (const auto& group : groups) result.add_cluster(group);
            return result;
        }
    }
    throw runtime_error("EM did not converge in 500 iterations");
}

void EM::print_iter(vector <Cluster> P, Field* field, int iter)
{
    string s_1 = to_string(iter),
        s_2("Algorithms//em//em_");
    s_2.append(s_1);
    s_2.append(".txt");
    OutputFile f(s_2);
    for (int i = 0; i < k; i++) P[i].print_cluster(f, field);
    f.close();
}
void EM::gif(int iter)
{
    string Animate = "Algorithms//em//em_Animate.plt";
    OutputFile Anim;
    Anim.open(Animate);
    Anim << "set xrange[-15:20] " << endl;
    Anim << "set yrange[-15:20] " << endl;
    Anim << "set term gif animate optimize delay 10 background \"#ffeedf\" font \" Times-Roman,10 \" " << endl;
    Anim << "set output \"em_algoritm.gif\" " << endl;
    Anim << "set size square" << endl;
    Anim << "set palette" << endl;
    Anim << "do for[i=0:" << iter << "]{" << endl;
    Anim << "plot ";
    Anim << "'em_'.i.'.txt' palette notitle" << endl;
    Anim << "}" << endl;
    Anim.close();
}
