#include "Buffer.h"

void Buffer::add_cloud_in_buffer(Cloud c) { clouds_in_buffer.push_back(c); }

Cloud Buffer::upload_cloud_from_buffer(int n)
{
    Cloud c = clouds_in_buffer.at(n);
    clouds_in_buffer.erase(clouds_in_buffer.begin() + n);
    return c;
}

int Buffer::get_number_clouds_in_buffer() { return static_cast<int>(clouds_in_buffer.size()); }

void Buffer::shift_cloud_in_buffer(int n, Point v) { clouds_in_buffer.at(n).shift_cloud(v); }

void Buffer::shift_all_clouds_in_buffer(Point v)
{
    for (auto& cloud : clouds_in_buffer) cloud.shift_cloud(v);
}

void Buffer::turn_cloud_in_buffer(int n, double phi) { clouds_in_buffer.at(n).turn_cloud(phi); }

void Buffer::turn_all_clouds_in_buffer(double phi)
{
    for (auto& cloud : clouds_in_buffer) cloud.turn_cloud(phi);
}

void Buffer::compression_cloud_in_buffer(int n, double lambda) { clouds_in_buffer.at(n).compression_cloud(lambda); }

void Buffer::compression_all_clouds_in_buffer(double lambda)
{
    for (auto& cloud : clouds_in_buffer) cloud.compression_cloud(lambda);
}
