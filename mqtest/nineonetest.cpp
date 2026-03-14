#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>

struct Vec3
{
    float x, y, z;
    Vec3(float v = 0) : x(v), y(v), z(v) {}
    Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    Vec3 operator+(const Vec3 &v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
    Vec3 operator-(const Vec3 &v) const { return Vec3(x - v.x, y - v.y, z - v.z); }
    Vec3 operator*(float f) const { return Vec3(x * f, y * f, z * f); }
    float dot(const Vec3 &v) const { return x * v.x + y * v.y + z * v.z; }
    Vec3 normalize() const { return *this * (1 / sqrt(x * x + y * y + z * z)); }
};

struct Sphere
{
    Vec3 center;
    float radius;
    Vec3 color;
    Sphere(const Vec3 &c, float r, const Vec3 &clr) : center(c), radius(r), color(clr) {}
    bool intersect(const Vec3 &rayorig, const Vec3 &raydir, float &t) const
    {
        Vec3 l = center - rayorig;
        float tca = l.dot(raydir);
        if (tca < 0)
            return false;
        float d2 = l.dot(l) - tca * tca;
        if (d2 > radius * radius)
            return false;
        float thc = sqrt(radius * radius - d2);
        t = tca - thc;
        return true;
    }
};

Vec3 trace(const Vec3 &rayorig, const Vec3 &raydir, const std::vector<Sphere> &spheres)
{
    Vec3 color(0);
    float tmin = 1e20f;
    const Sphere *hit = nullptr;

    for (const auto &sphere : spheres)
    {
        float t = 1e20f;
        if (sphere.intersect(rayorig, raydir, t) && t < tmin)
        {
            tmin = t;
            hit = &sphere;
        }
    }

    if (hit)
    {
        Vec3 phit = rayorig + raydir * tmin;
        Vec3 nhit = (phit - hit->center).normalize();
        float diffuse = std::max(0.f, nhit.dot(Vec3(0.7f, 0.7f, -0.7f).normalize()));
        color = hit->color * diffuse;
    }
    return color;
}

void render(const std::vector<Sphere> &spheres)
{
    const int width = 640, height = 480;
    Vec3 *image = new Vec3[width * height];

    Vec3 rayorig(0);
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            float xx = (2 * (x + 0.5f) / width - 1);
            float yy = (1 - 2 * (y + 0.5f) / height);
            Vec3 raydir(xx, yy, -1);
            raydir = raydir.normalize();
            image[y * width + x] = trace(rayorig, raydir, spheres);
        }
    }

    std::ofstream ofs("./render.ppm", std::ios::binary);
    ofs << "P6\n"
        << width << " " << height << "\n255\n";
    for (int i = 0; i < width * height; ++i)
    {
        ofs << (unsigned char)(std::min(1.f, image[i].x) * 255)
            << (unsigned char)(std::min(1.f, image[i].y) * 255)
            << (unsigned char)(std::min(1.f, image[i].z) * 255);
    }
    delete[] image;
}

int main()
{
    std::vector<Sphere> spheres = {
        Sphere(Vec3(0, 0, -5), 1, Vec3(1, 0, 0)),
        Sphere(Vec3(2, 0, -5), 1, Vec3(0, 1, 0)),
        Sphere(Vec3(-2, 0, -5), 1, Vec3(0, 0, 1))};
    render(spheres);
    return 0;
}
