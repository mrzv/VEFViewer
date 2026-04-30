#include <memory>
#include <models/vertex-model.h>
#include <fmt/format.h>
#include <highfive/H5File.hpp>

extern unsigned char vertex_vrt[];
extern unsigned int  vertex_vrt_len;
extern unsigned char vertex_frg[];
extern unsigned int  vertex_frg_len;

namespace       ng = nanogui;

VertexModel::
VertexModel(const std::string&      name,
            const Points&           points,
            float                   point_size):
    Model(name, ng::Color(0.f,0.f,1.f,1.f)),
    point_size_(point_size)
{
    ng::Vector3f min = points[0], max = points[0];
    for (auto& p : points)
    {
        for (unsigned i = 0; i < 3; ++i)
        {
            if (p[i] > max[i])
                max[i] = p[i];
            if (p[i] < min[i])
                min[i] = p[i];
        }
    }

    bbox_ = BBox { min, max };

    shader_ = new ng::Shader(
        nullptr,
        name,
        std::string(vertex_vrt, vertex_vrt + vertex_vrt_len),
        std::string(vertex_frg, vertex_frg + vertex_frg_len)
    );

    n_ = points.size();
    std::vector<float> positions;
    positions.reserve(points.size() * 3);
    for (auto& p : points)
    {
        positions.push_back(p.x());
        positions.push_back(p.y());
        positions.push_back(p.z());
    }

    shader_->set_buffer("position", ng::VariableType::Float32, { points.size(), 3 }, positions.data());
}

void
VertexModel::
init_window(ng::Window* window)
{
    Model::init_window(window);

    auto panel = new ng::Widget(window);
    panel->set_layout(new ng::BoxLayout(ng::Orientation::Horizontal, ng::Alignment::Middle, 0, 20));

    auto slider = new ng::Slider(panel);
    slider->set_value(point_size_/max_point_size_);
    slider->set_tooltip("point size");

    auto textBox = new ng::TextBox(panel);
    textBox->set_fixed_size(ng::Vector2i(60, 25));
    textBox->set_value(fmt::format("{:.2f}", point_size_));

    slider->set_callback([this,textBox](float ps) { point_size_ = max_point_size_*ps; textBox->set_value(fmt::format("{:.2f}", point_size_)); });
}

void
VertexModel::
draw(const ng::Matrix4f& mvp) const
{
    if (visible())
    {
        shader_->set_uniform("modelViewProj", mvp);
        shader_->set_uniform("point_size", point_size_);
        shader_->set_uniform("color", color());
        shader_->begin();
        shader_->draw_array(ng::Shader::PrimitiveType::Point, 0, n_);
        shader_->end();
    }
}

std::unique_ptr<Model>
load_vertex_model(const std::string& fn)
{
    typedef     VertexModel::Points     Points;

    Points          points;
    zstr::ifstream  in(fn.c_str());
    std::string line;

    while (std::getline(in, line))
    {
        if (line[0] == '#') continue;
        std::istringstream  iss(line);
        float x,y,z;
        iss >> x >> y >> z;
        points.push_back({x,y,z});
    }

    return std::unique_ptr<Model>(new VertexModel(fn, points));
}

std::unique_ptr<Model>
load_vertex_hdf5_model(const std::string& fn)
{
    typedef     VertexModel::Points     Points;

    HighFive::File in(fn);

    HighFive::DataSet x = in.getDataSet("x");
    HighFive::DataSet y = in.getDataSet("y");

    std::vector<float> xs, ys, zs;
    x.read(xs);
    y.read(ys);

    if (in.exist("z"))
    {
        HighFive::DataSet z = in.getDataSet("z");
        z.read(zs);
    } else
        zs.resize(xs.size());

    if (xs.size() != ys.size() || xs.size() != zs.size())
        throw std::runtime_error(fmt::format("Dataset sizes don't match: {} {} {}\n", xs.size(), ys.size(), zs.size()));

    Points points;
    for (size_t i = 0; i < xs.size(); ++i)
        points.push_back({xs[i], ys[i], zs[i]});

    return std::unique_ptr<Model>(new VertexModel(fn, points));
}
