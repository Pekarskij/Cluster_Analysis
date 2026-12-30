#include "delaunay.h"
#include "Output.h"
#include <algorithm>
#include <limits>
#include <numeric>

namespace {
// Signed double area works for vertical as well as horizontal edges.
long double orient(const Point& a, const Point& b, const Point& c) {
    long double x = b.GetX() - a.GetX(), y = b.GetY() - a.GetY();
    return x * (c.GetY() - a.GetY()) - y * (c.GetX() - a.GetX());
}
}

void delaunay::delaunay_(const vector<Point>& points, bool save_steps) {
    const int n = static_cast<int>(points.size());
    Edge.assign(n, vector<bool>(n, false));
    if (n < 2) return;

    vector<int> order(n);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int i, int j) {
        if (points[i].GetX() != points[j].GetX()) return points[i].GetX() < points[j].GetX();
        if (points[i].GetY() != points[j].GetY()) return points[i].GetY() < points[j].GetY();
        return i < j;
    });
    vector<int> unique;
    for (int i : order) {
        if (!unique.empty() && (points[unique.back()] - points[i]).length() == 0) {
            // Coincident samples have the same location in the triangulation.
            Edge[i][unique.back()] = Edge[unique.back()][i] = true;
        } else unique.push_back(i);
    }

    int iter = 0;
    if (unique.size() > 1) {
        // Start on a supporting edge, with the remaining points on its left.
        int a = unique.front(), b = unique[1];
        for (int i : unique) {
            if (i == a) continue;
            auto side = orient(points[a], points[b], points[i]);
            if (side < 0 || (side == 0 && (points[a] - points[i]).length() <
                                         (points[a] - points[b]).length())) b = i;
        }
        vector<pair<int, int>> frontier;
        auto add_edge = [&](int u, int v) {
            if (Edge[u][v]) return;
            Edge[u][v] = Edge[v][u] = true;
            frontier.emplace_back(u, v);
        };
        add_edge(a, b);
        for (size_t head = 0; head < frontier.size(); ++head) {
            auto [u, v] = frontier[head];
            int third = -1;
            long double best = numeric_limits<long double>::infinity();
            for (int i : unique) {
                if (i == u || i == v) continue;
                long double cross = orient(points[u], points[v], points[i]);
                if (cross <= 0) continue;
                // The maximum subtended angle has the minimum cotangent.
                Point x = points[u] - points[i], y = points[v] - points[i];
                long double dot = static_cast<long double>(x.GetX()) * y.GetX()
                                + static_cast<long double>(x.GetY()) * y.GetY();
                if (dot / cross < best) {
                    best = dot / cross;
                    third = i;
                }
            }
            if (third >= 0) {
                add_edge(u, third);
                add_edge(third, v);
                if (save_steps) delaunay_fprintf_iter(iter++, points);
            } else if (head == 0) {
                // All locations are collinear. Connect consecutive locations only.
                for (size_t i = 1; i < unique.size(); ++i)
                    Edge[unique[i-1]][unique[i]] = Edge[unique[i]][unique[i-1]] = true;
            }
        }
    }
    if (save_steps) {
        if (!iter) delaunay_fprintf_iter(iter++, points);
        gif(iter - 1);
    }
}

void delaunay::delaunay_fprintf(const vector<Point>& points) {
    OutputFile edges("Algorithms//delaunay//dl.txt"), g("Algorithms//delaunay//dl.plt");
    int q = points.size();
    for (int i = 0; i < q; ++i) {
        for (int j = i + 1; j < q; ++j) {
            if (Edge[i][j]) {
                edges <<points[i].GetX() << " " <<points[i].GetY() << endl;
                edges << points[j].GetX() << " " << points[j].GetY() << endl << endl;
            }
        }
    }
    g << "set size square\n" << "set palette\n" << "plot 'dl.txt' with lines\n";
    g.close();
    edges.close();
}
void delaunay::delaunay_fprintf_iter(int iteration, const vector<Point>& points) {
    OutputFile edges("Algorithms//delaunay//dl_" + to_string(iteration) + ".txt");
    int q = points.size();
    for (int i = 0; i < q; ++i) {
        for (int j = i + 1; j < q; ++j) {
            if (Edge[i][j]) {
                edges << points[i].GetX() << " " << points[i].GetY() << endl;
                edges << points[j].GetX() << " " << points[j].GetY() << endl << endl;
            }
        }
    }
    edges.close();
}
void delaunay::gif(int iter)
{
    string Animate = "Algorithms//delaunay//delaunay_Animate.plt";
    OutputFile Anim;
    Anim.open(Animate);
    Anim << "set xrange[-15:20] " << endl;
    Anim << "set yrange[-15:20] " << endl;
    Anim << "set term gif animate optimize delay 10 background \"#ffeedf\" font \" Times-Roman,10 \" " << endl;
    Anim << "set output \"delaunay_algoritm.gif\" " << endl;
    Anim << "set size square" << endl;
    Anim << "set palette" << endl;
    Anim << "do for[i=0:" << iter << "]{" << endl;
    Anim << "plot ";
    Anim << "'dl_'.i.'.txt'  with lines" << endl;
    Anim << "}" << endl;
    Anim.close();
}
