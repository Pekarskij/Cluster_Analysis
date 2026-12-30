#include "Field.h"
#include "Histogram.h"

Field::Field() { number_clouds_in_field = number_points_in_field = 0; }

Field::Field(const Field& f)
{
    number_clouds_in_field = f.number_clouds_in_field;
    number_points_in_field = f.number_points_in_field;
    clouds_in_field = f.clouds_in_field;
    buffer = f.buffer;
    dist_mat = f.dist_mat;
}

const Field& Field::operator=(const Field& f)
{
    number_clouds_in_field = f.number_clouds_in_field;
    number_points_in_field = f.number_points_in_field;
    clouds_in_field = f.clouds_in_field;
    buffer = f.buffer;
    dist_mat = f.dist_mat;
    return *this;
}

void Field::add_cloud_in_field(Cloud c)
{
    int i, k = number_points_in_field;

    dist_mat.clear();
    number_clouds_in_field++;
    number_points_in_field = number_points_in_field + c.get_number_points_in_cloud();
    clouds_in_field.push_back(c);
    clouds_in_field[number_clouds_in_field - 1].assign_cloud_id(number_clouds_in_field - 1);//numeruem dobavlennoe oblako
    for (i = 0; i < clouds_in_field[number_clouds_in_field - 1].get_number_points_in_cloud(); i++)//numeruem tochki v dobavlennom oblake
    {
        clouds_in_field[number_clouds_in_field - 1].assign_point_id_in_cloud(i, k);
        k++;
    }
}

void Field::delete_cloud_from_field(int id)//udalyaem oblako s nomerom id
{
    int i, j, k = 0;

    dist_mat.clear();
    number_points_in_field = number_points_in_field - clouds_in_field.at(id).get_number_points_in_cloud();
    number_clouds_in_field--;
    clouds_in_field.erase(clouds_in_field.begin() + id);
    for (i = 0; i < number_clouds_in_field; i++) clouds_in_field[i].assign_cloud_id(i);
    for (i = 0; i < number_clouds_in_field; i++)
    {
        for (j = 0; j < clouds_in_field[i].get_number_points_in_cloud(); j++)
        {
            clouds_in_field[i].assign_point_id_in_cloud(j, k);
            k++;
        }
    }
}

void Field::print_field()
{
    OutputFile f("Field and histograms//Field.txt"),
        g("Field and histograms//Field.plt");

    for (int i = 0; i < number_clouds_in_field; i++) clouds_in_field[i].print_cloud(f);
    g << "set size square\n" << "set palette\n" << "plot 'Field.txt' palette\n";
    f.close();
    g.close();
}

vector <Point> Field::get_points_from_field()
{
    vector <Point> points;

    for (int i = 0; i < number_clouds_in_field; i++)
    {
        for (int j = 0; j < clouds_in_field[i].get_number_points_in_cloud(); j++) points.push_back(clouds_in_field[i].get_point_in_cloud(j));
    }
    return points;
}
int Field:: get_number_points_in_field()
{
    return number_points_in_field;
}

int Field::get_number_clouds_in_field()
{
    return number_clouds_in_field;
}
void Field::add_cloud_from_field_in_buffer(int id)
{
    buffer.add_cloud_in_buffer(clouds_in_field.at(id));
    delete_cloud_from_field(id);
}

Point Field::get_point_by_id(int id)
{
    if (id < 0 || id >= number_points_in_field) throw out_of_range("Unknown point id");
    for (auto& cloud : clouds_in_field) {
        if (id < cloud.get_number_points_in_cloud()) return cloud.get_point_in_cloud(id);
        id -= cloud.get_number_points_in_cloud();
    }
    throw out_of_range("Unknown point id");
}

vector<double> Field::get_dist_mat()
{
    return dist_mat;
}
void Field::create_dist_mat()
{
    vector<Point> points = Field::get_points_from_field();
    int n = Field::get_number_points_in_field();
    dist_mat.assign(static_cast<size_t>(n) * n, 0);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < i; ++j) {
            double d = (points[i] - points[j]).length();
            dist_mat[static_cast<size_t>(i) * n + j] = d;
            dist_mat[static_cast<size_t>(j) * n + i] = d;
        }
    }
}

void Field::add_all_clouds_from_field_in_buffer()
{
    for (const auto& cloud : clouds_in_field) buffer.add_cloud_in_buffer(cloud);
    clouds_in_field.clear();
    number_clouds_in_field = number_points_in_field = 0;
    dist_mat.clear();
}

void Field::upload_cloud_from_buffer_in_field(int n) { add_cloud_in_field(buffer.upload_cloud_from_buffer(n)); }

void Field::upload_all_clouds_from_buffer_in_field()
{
    int n = buffer.get_number_clouds_in_buffer();
    for (int i = 0; i < n; ++i) upload_cloud_from_buffer_in_field(0);
}

void Field::shift_cloud_in_buffer(int n, Point v) { buffer.shift_cloud_in_buffer(n, v); }

void Field::shift_all_clouds_in_buffer(Point v) { buffer.shift_all_clouds_in_buffer(v); }

void Field::turn_cloud_in_bufffer(int n, double phi) { buffer.turn_cloud_in_buffer(n, phi); }

void Field::turn_all_clouds_in_bufffer(double phi) { buffer.turn_all_clouds_in_buffer(phi); }

void Field::compression_cloud_in_buffer(int n, double lambda) { buffer.compression_cloud_in_buffer(n, lambda); }

void Field::compression_all_clouds_in_buffer(double lambda) { buffer.compression_all_clouds_in_buffer(lambda); }

void Field::creat_field_histogram(int number_of_columns)
{
    write_histograms(get_points_from_field(), number_of_columns, "Field");
}

void Field::creat_cloud_histogram(int id, int number_of_colunms) { clouds_in_field.at(id).creat_cloud_histogram(number_of_colunms); }
