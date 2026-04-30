#include <models/edge-model.h>
#include <zstr/zstr.hpp>

extern unsigned char edge_vrt[];
extern unsigned int  edge_vrt_len;
extern unsigned char edge_frg[];
extern unsigned int  edge_frg_len;

EdgeModel::
EdgeModel(const std::string&      name,
          const Points&           points,
          const Edges&            edges):
    Model(name, ng::Color(0.f, 1.f, 1.f, 1.f))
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
        std::string(edge_vrt, edge_vrt + edge_vrt_len),
        std::string(edge_frg, edge_frg + edge_frg_len)
    );

    n_ = edges.size() * 2;
    std::vector<uint32_t> indices;
    indices.reserve(n_);
    std::vector<float> positions;
    positions.reserve(points.size() * 3);
    for (auto& p : points)
    {
        positions.push_back(p.x());
        positions.push_back(p.y());
        positions.push_back(p.z());
    }

    for (auto& edge : edges)
    {
        indices.push_back(std::get<0>(edge));
        indices.push_back(std::get<1>(edge));
    }

    shader_->set_buffer("indices", ng::VariableType::UInt32, { indices.size() }, indices.data());
    shader_->set_buffer("position", ng::VariableType::Float32, { points.size(), 3 }, positions.data());
}

void
EdgeModel::
draw(const ng::Matrix4f& mvp) const
{
    if (visible())
    {
        shader_->set_uniform("modelViewProj", mvp);
        shader_->set_uniform("color", color());
        shader_->begin();
        shader_->draw_array(ng::Shader::PrimitiveType::Line, 0, n_, true);
        shader_->end();
    }
}

std::unique_ptr<Model>
load_edge_model(const std::string& fn)
{
    typedef     EdgeModel::Points      Points;
    typedef     EdgeModel::Edges       Edges;
    typedef     EdgeModel::Edge        Edge;

    Points          points;
    Edges           edges;

    zstr::ifstream  in(fn.c_str());
    std::string     line;

    size_t i = 0;
    while (std::getline(in, line))
    {
        if (line[0] == '#') continue;
        std::istringstream  iss(line);
        float x,y,z;
        iss >> x >> y >> z;
        points.push_back({x,y,z});

        if (i % 2 == 1)
            edges.push_back(Edge { i - 1, i });

        ++i;
    }

    return std::unique_ptr<Model>(new EdgeModel(fn, points, edges));
}

std::unique_ptr<Model>
load_stream_model(const std::string& fn)
{
    typedef     EdgeModel::Points      Points;
    typedef     EdgeModel::Edges       Edges;
    typedef     EdgeModel::Edge        Edge;

    Points          points;
    Edges           edges;

    zstr::ifstream  in(fn.c_str());
    std::string     line;

    size_t i = 0;
    while (std::getline(in, line))
    {
        if (line[0] == '#') continue;
        std::istringstream  iss(line);
        float x1,y1,z1;
        float x2,y2,z2;

        iss >> x1 >> y1 >> z1;
        points.emplace_back(x1,y1,z1);
        ++i;

        while(iss >> x2 >> y2 >> z2)
        {
            points.emplace_back(x2,y2,z2);
            edges.emplace_back(i - 1, i);
            ++i;

            x1 = x2; y1 = y2; z1 = z2;
        }
    }

    return std::unique_ptr<Model>(new EdgeModel(fn, points, edges));
}
