#include "Lloyd.h"
#include "AnalysisTrace.h"
#include "Output.h"
#include "k_means.h"

k_means::k_means() { k = 0; }

k_means::k_means(const k_means& km) { k = km.k; }

const k_means& k_means::operator=(const k_means& km) { k = km.k; return *this; }

void k_means::assing_k(int k_k) { k = k_k; }

Find_cluster k_means::find_clusters(Field *field)
{
    if (!field) throw invalid_argument("Field does not exist");
    const auto points = field->get_points_from_field();
    vector<int> labels;
    int last = 0;
    auto centers = lloyd::fit(points, k, 1, labels,
        [](int, const vector<Point>& group) { return lloyd::mean(group); },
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

void k_means::print_iter(vector <Cluster> P, Field * field, int iter)
{
    string s_1 = to_string(iter),
        s_2("Algorithms//k means//k means_");
    s_2.append(s_1);
    s_2.append(".txt");
    OutputFile f(s_2);
    for (int i = 0; i < k; i++) P[i].print_cluster(f, field);
    f.close();
}
void k_means::gif(int iter)
{
    string Animate = "Algorithms//k means//K_means_Animate.plt";
    OutputFile Anim;
    Anim.open(Animate);
    Anim << "set xrange[-15:20] " << endl;
    Anim << "set yrange[-15:20] " << endl;
    Anim << "set term gif animate optimize delay 10 background \"#ffeedf\" font \" Times-Roman,10 \" " << endl;
    Anim << "set output \"K_means_algoritm.gif\" " << endl;
    Anim << "set size square" << endl;
    Anim << "set palette" << endl;
    Anim << "do for[i=0:" << iter << "]{" << endl;
    Anim << "plot ";
    Anim << "'k means_'.i.'.txt' palette notitle" << endl;
    Anim << "}" << endl;
    Anim.close();
}
