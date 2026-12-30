#include "Spanning_tree.h"
#include <limits>
Spanning_tree::Spanning_tree()
{
    delta = 0;
}
double Spanning_tree::get_delta()
{
    return delta;
}
vector <pair <double, pair <int, int>>> Spanning_tree::creat_spanning_tree(Field *field)
{
    if (!field || field->get_number_points_in_field() < 2)
        throw invalid_argument("STREE needs at least two points");
    const auto points = field->get_points_from_field();
    const int n = static_cast<int>(points.size());
    vector<pair<double, pair<int, int>>> edges;
    vector<bool> used(n);
    vector<double> best(n, numeric_limits<double>::infinity());
    vector<int> parent(n, -1);
    best[0] = 0;
    for (int step = 0; step < n; ++step) {
        int next = -1;
        for (int i = 0; i < n; ++i)
            if (!used[i] && (next < 0 || best[i] < best[next])) next = i;
        if (next < 0 || !isfinite(best[next])) throw runtime_error("No finite spanning edge");
        used[next] = true;
        if (parent[next] >= 0) edges.push_back({best[next], {parent[next], next}});
        for (int i = 0; i < n; ++i) {
            if (used[i]) continue;
            const double distance = (points[i] - points[next]).length();
            if (distance < best[i]) {
                best[i] = distance;
                parent[i] = next;
            }
        }
    }
    return edges;
}

Histogram Spanning_tree::edge_histogram(const vector<pair<double, pair<int, int>>>& edges)
{
    if (edges.empty()) throw invalid_argument("Empty spanning tree");
    auto histogram = make_histogram(edges, 14, [](const auto& edge) { return edge.first; });
    const auto smallest = min_element(histogram.counts.begin(), histogram.counts.end());
    delta = histogram.boundary(smallest - histogram.counts.begin());
    return histogram;
}

void Spanning_tree::print_spanning_tree(Field *field, vector <pair <double, pair <int, int>>>& edges)
{
    const auto histogram = edge_histogram(edges);
    OutputFile f("Algorithms//stree//Spanning tree (graph).txt"), g("Algorithms//stree//Spanning tree (graph).plt");

    g << "set nokey\n" << "set size square\n" << "plot 'Spanning tree (graph).txt' with linespoints title 'Spanning tree'\n";
    vector<Point> points = field->get_points_from_field();
    int q = points.size();
    for (int i = 0; i < q - 1; i++)
    {
        int i_1, j_1;
        i_1 = edges[i].second.first;
        j_1 = edges[i].second.second;
        points[i_1].print_Point(f);
        points[j_1].print_Point(f);
        f << "\n";
    }
    f.close();
    g.close();
    f.open("Algorithms//stree//Spanning tree (histogram).txt");
    g.open("Algorithms//stree//Spanning tree (histogram).plt");
    g << "set style data histogram\n" << "set style fill solid\n" << "set yrange [0:]\n" << "set autoscale x\n" << "set autoscale y\n" << "set boxwidth 2\n" << "plot 'Spanning tree (histogram).txt' with boxes\n";

    for (int count : histogram.counts) f << count << '\n';
    f.close();
    g.close();
}
