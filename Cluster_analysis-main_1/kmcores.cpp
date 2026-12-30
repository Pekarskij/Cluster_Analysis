#include "Lloyd.h"
#include "AnalysisTrace.h"
#include "Output.h"
#include "kmcores.h"

kmcores::kmcores() { k = 0; p = 0; }

kmcores::kmcores(const kmcores& km) { k = km.k; p = km.p; }

const kmcores& kmcores::operator=(const kmcores& km) { k = km.k; p = km.p; return *this; }

void kmcores::assing_k(int k_k) { k = k_k; }
void kmcores::assing_p(int p_p) { p = p_p; }

Find_cluster kmcores::find_clusters(Field *field, vector<vector<Point>>& cores)
{
    if (!field) throw invalid_argument("Field does not exist");
    const auto points = field->get_points_from_field();
    vector<int> labels;
    int last = 0;
    lloyd::validate(static_cast<int>(points.size()), k, p);
    cores.resize(k);
    auto centers = lloyd::fit(points, k, p, labels,
        [&](int j, const vector<Point>& group) {
            vector<int> inner;
            cores[j] = lloyd::means(group, p, inner);
            return lloyd::mean(cores[j]);
        },
        [&](int step, const auto& membership, const auto& means) {
            auto groups = lloyd::clusters(membership, means);
            if (analysis_trace::clusters) analysis_trace::clusters(groups);
            else print_iter(groups, field, step);
            last = step;
        });
    if (!analysis_trace::clusters) gif(last);
    Find_cluster result;
    for (const auto& c : lloyd::clusters(labels, centers)) result.add_cluster(c);
    return result;
}

void kmcores::print_iter(vector <Cluster> P, Field* field, int iter)
{
    string s_1 = to_string(iter),
        s_2("Algorithms//kmcores//kmcores_");
    s_2.append(s_1);
    s_2.append(".txt");
    OutputFile f(s_2);
    for (int i = 0; i < k; i++) P[i].print_cluster(f, field);
    f.close();
}
void kmcores::gif(int iter)
{
    string Animate = "Algorithms//kmcores//kmcores_Animate.plt";
    OutputFile Anim;
    Anim.open(Animate);
    Anim << "set xrange[-15:20] " << endl;
    Anim << "set yrange[-15:20] " << endl;
    Anim << "set term gif animate optimize delay 10 background \"#ffeedf\" font \" Times-Roman,10 \" " << endl;
    Anim << "set output \"Kmcores_algoritm.gif\" " << endl;
    Anim << "set size square" << endl;
    Anim << "set palette" << endl;
    Anim << "do for[i=0:" << iter << "]{" << endl;
    Anim << "plot ";
    Anim << "'kmcores_'.i.'.txt' palette notitle" << endl;
    Anim << "}" << endl;
    Anim.close();
}
