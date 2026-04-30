#include <models/sphere-model.h>
#include <nanogui/opengl.h>

extern unsigned char sphere_vrt[];
extern unsigned int  sphere_vrt_len;
extern unsigned char triangle_frg[];
extern unsigned int  triangle_frg_len;

SphereModel::
SphereModel(const std::string&      name,
            const Spheres&          spheres):
    Model(name, ng::Color(1.f, 1.f, 0.f, 1.f)),
    spheres_(spheres)
{
    ng::Vector3f min = ng::Vector3f { spheres[0][0], spheres[0][1], spheres[0][2] } - spheres[0][3] * ng::Vector3f { 1., 1., 1. },
                 max = ng::Vector3f { spheres[0][0], spheres[0][1], spheres[0][2] } + spheres[0][3] * ng::Vector3f { 1., 1., 1. };
    for (auto& s : spheres)
    {
        for (unsigned i = 0; i < 3; ++i)
        {
            if (s[i] + s[3] > max[i])
                max[i] = s[i] + s[3];
            if (s[i] - s[3] < min[i])
                min[i] = s[i] - s[3];
        }
    }

    bbox_ = BBox { min, max };

    shader_ = new ng::Shader(
        nullptr,
        name,
        std::string(sphere_vrt,   sphere_vrt   + sphere_vrt_len),
        std::string(triangle_frg, triangle_frg + triangle_frg_len)
    );

    // fill a sphere
    unsigned    rings   = 60;
    unsigned    sectors = 60;
    size_t      vertex_count = rings * sectors;
    n_ = vertex_count * 2 * 3;
    std::vector<uint32_t> indices;
    indices.reserve(n_);
    std::vector<float> positions;
    positions.reserve(vertex_count * 3);
    float const R = 1./(float)rings;
    float const S = 1./(float)sectors;

    for(int r = 0; r < rings; ++r)
    {
        for(int s = 0; s < sectors; ++s)
        {
            float const x = cos(2*M_PI * s * S) * sin(2*M_PI * r * R );
            float const y = sin(2*M_PI * s * S) * sin(2*M_PI * r * R );
            float const z = cos(2*M_PI * r * R);

            positions.push_back(x);
            positions.push_back(y);
            positions.push_back(z);
            {
                unsigned curRow  = r     * sectors;
                unsigned nextRow = ((r + 1) % rings) * sectors;

                indices.push_back(curRow + s);
                indices.push_back(nextRow + s);
                indices.push_back(nextRow + (s+1) % sectors);
                indices.push_back(curRow + s);
                indices.push_back(nextRow + (s+1) % sectors);
                indices.push_back(curRow  + (s+1) % sectors);
            }
        }
    }

    shader_->set_buffer("indices", ng::VariableType::UInt32, { indices.size() }, indices.data());
    shader_->set_buffer("position", ng::VariableType::Float32, { vertex_count, 3 }, positions.data());
}

void
SphereModel::
init_window(ng::Window* window)
{
    Model::init_window(window);

    auto b = new ng::Button(tools_, "", FA_SHARE);
    b->set_flags(nanogui::Button::ToggleButton);
    b->set_pushed(wireframe_);
    b->set_change_callback([this](bool state) { wireframe_ = state; });
    b->set_tooltip("wireframe");

}

void
SphereModel::
draw(const ng::Matrix4f& mvp) const
{
    if (visible())
    {
        if (wireframe_)
        {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            shader_->set_uniform("wireframe", 1.f);
        } else
            shader_->set_uniform("wireframe", 0.f);

        shader_->set_uniform("modelViewProj", mvp);
        shader_->set_uniform("color", color());

        for (auto& s : spheres_)
        {
            shader_->set_uniform("sphere", s);
            shader_->begin();
            shader_->draw_array(ng::Shader::PrimitiveType::Triangle, 0, n_, true);
            shader_->end();
        }

        if (wireframe_)
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

std::unique_ptr<Model>
load_sphere_model(const std::string& fn)
{
    typedef         std::vector<ng::Vector4f>   Spheres;
    Spheres         spheres;
    zstr::ifstream  in(fn.c_str());
    std::string line;

    while (std::getline(in, line))
    {
        if (line[0] == '#') continue;
        std::istringstream  iss(line);
        float x,y,z,r;
        iss >> x >> y >> z >> r;
        spheres.push_back({x,y,z,r});
    }

    return std::unique_ptr<Model>(new SphereModel(fn, spheres));
}
