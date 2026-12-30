#pragma once
#include "Field.h"
#include <optional>

class prediction {
    std::optional<double> R;
    double f = 0;
public:
    struct Details {
        vector<vector<Point>> groups;
        vector<Point> neighbors;
    };
    int interpolation(Point p, Field* field, Details* details = nullptr);
    void find_R(Field* field);
    bool has_R() const { return R.has_value(); }
    double get_R() const { return R.value(); }
    double get_f() const { return f; }
    double Gauss(double x) { return exp(-(x * x) / 2); }
};
