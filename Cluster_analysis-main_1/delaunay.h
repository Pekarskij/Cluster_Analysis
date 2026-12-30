#pragma once
#include "Field.h"

class delaunay {
    vector<vector<bool>> Edge;
public:
    void delaunay_(const vector<Point>& points, bool save_steps = true);
    const vector<vector<bool>>& get_edge() const { return Edge; }
    void delaunay_fprintf(const vector<Point>& points);
    void delaunay_fprintf_iter(int iteration, const vector<Point>& points);
    void gif(int iter);
};
