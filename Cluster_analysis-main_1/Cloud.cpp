#include "Cloud.h"
#include "Histogram.h"
#include <random>

Cloud::Cloud() : Cloud(0, 0, 0, 0, 0) {}

Cloud::Cloud(double mean_x, double mean_y, double sigma_x, double sigma_y, int n)
    : mean_value_for_X(mean_x), mean_value_for_Y(mean_y),
      dispersion_for_X(sigma_x), dispersion_for_Y(sigma_y),
      radius(0), diameter(0), number_points_in_cloud(n), cloud_id(0)
{
    if (n < 0 || sigma_x < 0 || sigma_y < 0 || !isfinite(mean_x) || !isfinite(mean_y)
        || !isfinite(sigma_x) || !isfinite(sigma_y))
        throw invalid_argument("Invalid cloud parameters");

    static thread_local mt19937 generator(random_device{}());
    normal_distribution<double> standard;
    points_in_cloud.reserve(n);
    for (int i = 0; i < n; ++i) {
        double x = mean_x + sigma_x * standard(generator);
        double y = mean_y + sigma_y * standard(generator);
        points_in_cloud.emplace_back(x, y);
        points_in_cloud.back().assign_Point_id(i);
    }

    // Only the maximum distance from each point is needed.
    vector<double> farthest(n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < i; ++j) {
            double d = (points_in_cloud[i] - points_in_cloud[j]).length();
            farthest[i] = max(farthest[i], d);
            farthest[j] = max(farthest[j], d);
        }
    }
    if (n) {
        radius = *min_element(farthest.begin(), farthest.end());
        diameter = *max_element(farthest.begin(), farthest.end());
    }
}

Point Cloud::get_cloud_center() { return Point(mean_value_for_X, mean_value_for_Y); }

Point Cloud::get_dispersions() { return Point(dispersion_for_X, dispersion_for_Y); }

double Cloud::get_radius() { return radius; }

double Cloud::get_diameter() { return diameter; }

int Cloud::get_number_points_in_cloud() { return number_points_in_cloud; }

int Cloud::get_cloud_id() { return cloud_id; }

Point Cloud::get_point_in_cloud(int point_id) { return points_in_cloud.at(point_id); }

void Cloud::assign_cloud_id(int id) { cloud_id = id; }

void Cloud::assign_point_id_in_cloud(int n, int id) { points_in_cloud.at(n).assign_Point_id(id); }

void Cloud::print_cloud(ofstream& file)
{
    for (int i = 0; i < number_points_in_cloud; i++)
        file << points_in_cloud[i].GetX() << " " << points_in_cloud[i].GetY() << " " << cloud_id << endl;
}

void Cloud::creat_cloud_histogram(int number_of_columns)
{
    write_histograms(points_in_cloud, number_of_columns, to_string(cloud_id) + "-th cloud");
}

static void move_point(Point& point, Point position)
{
    position.assign_Point_id(point.get_Point_id());
    point = position;
}

void Cloud::shift_cloud(Point v)
{
    mean_value_for_X += v.GetX();
    mean_value_for_Y += v.GetY();
    for (auto& point : points_in_cloud) move_point(point, point + v);
}

void Cloud::turn_cloud(double phi)
{
    const double radians = phi * (acos(-1.0) / 180);
    const double c = cos(radians), s = sin(radians);
    const Point center = get_cloud_center();
    for (auto& point : points_in_cloud) {
        Point d = point - center;
        move_point(point, center + Point(c * d.GetX() - s * d.GetY(),
                                         s * d.GetX() + c * d.GetY()));
    }
    const double xx = dispersion_for_X * dispersion_for_X;
    const double yy = dispersion_for_Y * dispersion_for_Y;
    dispersion_for_X = sqrt(max(0.0, c*c*xx + s*s*yy - 2*c*s*covariance_xy));
    dispersion_for_Y = sqrt(max(0.0, s*s*xx + c*c*yy + 2*c*s*covariance_xy));
    covariance_xy = c*s*(xx - yy) + (c*c - s*s)*covariance_xy;
}

void Cloud::compression_cloud(double lambda)
{
    const Point center = get_cloud_center();
    for (auto& point : points_in_cloud) move_point(point, center + lambda * (point - center));
    radius *= abs(lambda);
    diameter *= abs(lambda);
    dispersion_for_X *= abs(lambda);
    dispersion_for_Y *= abs(lambda);
    covariance_xy *= lambda * lambda;
}
