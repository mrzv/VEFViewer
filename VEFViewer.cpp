#include <list>

#include <nanogui/screen.h>
#include <nanogui/window.h>
#include <nanogui/layout.h>
#include <nanogui/label.h>
#include <nanogui/button.h>
#include <nanogui/textbox.h>
#include <nanogui/slider.h>
#include <nanogui/opengl.h>

#if defined(WIN32)
#include <windows.h>
#endif

#include <iostream>
#include <fstream>
#include <memory>

#include <opts/opts.h>
#include <fmt/format.h>
#include <fmt/ostream.h>

#include <controls.h>

#include <models/vertex-model.h>
#include <models/edge-model.h>
#include <models/triangle-model.h>
#include <models/sphere-model.h>
#include <models/stack.h>

bool ends_with(const std::string& s, const std::string& ending)
{
    if (s.length() >= ending.length())
        return (0 == s.compare(s.length() - ending.length(), ending.length(), ending));
    else
        return false;
}

std::unique_ptr<Model>
load_model_by_filetype(const std::string& fn)
{
    if (ends_with(fn, ".vrt") || ends_with(fn, ".vrt.gz"))
        return load_vertex_model(fn);
    else if (ends_with(fn, ".tri.h5"))
        return load_triangle_hdf5_model(fn);
    else if (ends_with(fn, ".h5"))
        return load_vertex_hdf5_model(fn);
    else if (ends_with(fn, ".edg") || ends_with(fn, ".edg.gz"))
        return load_edge_model(fn);
    else if (ends_with(fn, ".strm") || ends_with(fn, ".strm.gz"))
        return load_stream_model(fn);
    else if (ends_with(fn, ".tri") || ends_with(fn, ".tri.gz"))
        return load_triangle_model(fn);
    else if (ends_with(fn, ".obj") || ends_with(fn, ".obj.gz"))
        return load_object_model(fn);
    else if (ends_with(fn, ".stl") || ends_with(fn, ".stl.gz"))
        return load_stl_model(fn);
    else if (ends_with(fn, ".sph") || ends_with(fn, ".sph.gz"))
        return load_sphere_model(fn);
    else if (ends_with(fn, ".ply"))
        return load_ply_model(fn);

    fmt::print(std::cerr, "Unknown file type: {}\n", fn);
    return 0;
}

class VEFViewer: public ng::Screen
{
    public:
        VEFViewer():
            ng::Screen(ng::Vector2i(800, 600), "VEFViewer"),
            controls_(-2.)
        {
            using namespace nanogui;

            model_window_ = new Window(this, "Models");
            Window* window = model_window_;
            window->set_position(Vector2i(15, 15));
            window->set_layout(new GroupLayout());

            Widget* tools = new Widget(window);
            tools->set_layout(new BoxLayout(Orientation::Horizontal, Alignment::Middle, 0, 6));
            Button* b = new Button(tools, "Open");
            b->set_callback([&,window]
                           {
                               auto result = file_dialog(this, FileDialogType::Open, {
                                                            {"vrt", "Vertices"},
                                                            {"edg", "Edges"},
                                                            {"obj", "Object files"},
                                                            {"tri", "Triangles"}
                                                        });
                               if (result.empty())
                                   return;
                               const auto &fn = result.front();
                               auto&& m = load_model_by_filetype(fn);
                               m->init_window(window);
                               add_model(std::move(m));
                               recenter();
                               perform_layout();
                           });
            b = new Button(tools, "Recenter");
            b->set_callback([&] { recenter(true); });

            background_window_ = new Window(this, "Background");
            background_window_->set_layout(new GroupLayout());
            background_window_->center();
            auto color_wheel = new ng::ColorWheel(background_window_, background_);
            color_wheel->set_callback([this](const nanogui::Color& color) {
                background_ = ng::Vector3f(color.r(), color.g(), color.b());
                set_background(background_);
            });
            background_window_->set_visible(false);

            Screen::perform_layout();
            controls_.setSize(size());

            set_background(background_);
        }

        void            add_model(std::unique_ptr<Model> m)         { if (m) models_.emplace_back(std::move(m)); }
        void            perform_layout()                            { Screen::perform_layout(); }
        ng::Window*     model_window() const                        { return model_window_; }
        void            recenter(bool visible_only = false)
        {
            ng::Vector3f scene_min, scene_max;
            std::tie(scene_min, scene_max) = scene_bbox(visible_only);

            center_ = scene_min + (scene_max - scene_min)/2;
            range_  = scene_max - scene_min;

            if (controls_.scale() == 0. || visible_only)
                controls_.set_scale(1.);

            controls_.reset();
        }

        Model::BBox     scene_bbox(bool visible_only = false) const
        {
            auto it = models_.begin();
            while (it != models_.end() && !(*it)->visible())
                ++it;

            if (it == models_.end())
                return Model::BBox { ng::Vector3f(0.f), ng::Vector3f(0.f) };

            Model::BBox bbox = (*it)->bbox();
            ng::Vector3f& scene_min = std::get<0>(bbox);
            ng::Vector3f& scene_max = std::get<1>(bbox);
            for (auto& m : models_)
            {
                if (visible_only && !m->visible()) continue;

                ng::Vector3f min, max;
                std::tie(min,max) = m->bbox();
                for (unsigned i = 0; i < 3; ++i)
                {
                    if (min[i] < scene_min[i])
                        scene_min[i] = min[i];
                    if (max[i] > scene_max[i])
                        scene_max[i] = max[i];
                }
            }

            return bbox;
        }

        virtual void    draw(NVGcontext *ctx) override                          { Screen::draw(ctx); if (saving_) savePPM(); }

        virtual bool    resize_event(const ng::Vector2i& s) override
        {
            controls_.setSize(s);
            return true;
        }

        virtual bool    mouse_button_event(const nanogui::Vector2i &p, int button, bool down, int modifiers) override
        {
            if (Screen::mouse_button_event(p,button,down,modifiers))
                return true;

            controls_.mouseButtonEvent(p, button, down, modifiers);
            return true;
        }

        virtual bool    mouse_motion_event(const nanogui::Vector2i &p, const nanogui::Vector2i &rel, int button, int modifiers) override
        {
            controls_.mouseMotionEvent(p, rel, button, modifiers);
            return true;
        }

        virtual bool keyboard_event(int key, int scancode, int action, int modifiers) override
        {
            if (Screen::keyboard_event(key, scancode, action, modifiers))
                return true;

            if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
            {
                set_visible(false);
                return true;
            }

            if (key == GLFW_KEY_M && action == GLFW_PRESS && !saving_)
            {
                model_window_->set_visible(!model_window_->visible());
                return true;
            }

            if (key == GLFW_KEY_B && action == GLFW_PRESS && !saving_)
            {
                background_window_->set_visible(!background_window_->visible());
                return true;
            }

            if (key == GLFW_KEY_S && action == GLFW_PRESS)
            {
                if (saving_)
                {
                    saving_ = false;
                    model_window_->set_visible(model_visible_before_save_);
                    background_window_->set_visible(background_visible_before_save_);
                } else
                {
                    save_frame_ = 0;
                    auto result = ng::file_dialog(this, ng::FileDialogType::Save);
                    if (result.empty())
                        return true;
                    save_name_ = result.front();
                    saving_ = true;
                    model_visible_before_save_ = model_window_->visible();
                    background_visible_before_save_ = background_window_->visible();
                    model_window_->set_visible(false);
                    background_window_->set_visible(false);
                }

                return true;
            }

            return false;
        }

        virtual bool    scroll_event(const ng::Vector2i &p, const ng::Vector2f &rel) override
        {
            if (Screen::scroll_event(p, rel))
                return true;

            controls_.scrollEvent(p, rel);
            return true;
        }

        virtual void    draw_contents() override
        {
            glEnable(GL_DEPTH_TEST);
            clear();

            ng::Matrix4f projection(1.f);
            float scene_scale = ng::norm(range_) / 1.9f;
            if (scene_scale != 0.f) {
                for (int col = 0; col < 3; ++col)
                    for (int row = 0; row < 3; ++row)
                        projection[col][row] /= scene_scale;
            }
            for (int col = 0; col < 4; ++col)
                projection[col][0] *= (float) size().y() / (float) size().x();
            projection                       = controls_.projection(projection);

            ng::Matrix4f model(1.f);
            for (int i = 0; i < 3; ++i)
                model[3][i] = -center_[i];

            ng::Matrix4f view         = controls_.rotation_matrix();

            ng::Matrix4f mvp          = projection * view * model;

            for (auto& m : models_)
                m->draw(mvp);
        }

        void            savePPM()
        {
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            const ng::Vector2i &fb_size = framebuffer_size();
            std::vector<GLubyte> pixels(3 * fb_size.x() * fb_size.y());
            glReadPixels(0, 0, fb_size.x(), fb_size.y(), GL_RGB, GL_UNSIGNED_BYTE, &pixels[0]);
            auto outfn = fmt::format("{}-{:05}.ppm", save_name_, save_frame_++);
            fmt::print("Saving screenshot to {}\n", outfn);
            std::ofstream out(outfn, std::ios::binary);
            out << "P6\n" << fb_size.x() << ' ' << fb_size.y() << "\n255\n";
            out.write((char*) &pixels[0], pixels.size());
        }
    private:
        std::list<std::unique_ptr<Model>>       models_;
        Controls                                controls_;
        ng::Vector3f                            center_ = ng::Vector3f(0.f);
        ng::Vector3f                            range_;
        ng::Window*                             model_window_;
        ng::Window*                             background_window_;
        ng::Vector3f                            background_ = { .5, .5, .5 };

        // screenshot support
        bool        saving_ = false;
        size_t      save_frame_;
        std::string save_name_;
        bool        model_visible_before_save_,
                    background_visible_before_save_;

};

int main(int argc, char *argv[])
{
    using namespace opts;
    Options ops;

    std::vector<std::string>    vertex_filenames,
                                triangle_filenames,
                                edge_filenames,
                                stream_filenames,
                                object_filenames,
                                sphere_filenames;
    bool stack;

    ops
        >> Option('v', "vertex",    vertex_filenames,   "vertex file")
        >> Option('t', "triangle",  triangle_filenames, "triangle file")
        >> Option('e', "edge",      edge_filenames,     "edge file")
        >> Option(     "stream",    stream_filenames,   "stream file")
        >> Option('o', "object",    object_filenames,   "object file")
        >> Option('s', "sphere",    sphere_filenames,   "sphere file")
        >> Option(     "stack",     stack,              "stack models")
    ;
    bool help;
    ops >> Option('h', "help",      help,               "show help");

    if (!ops.parse(argc, argv) || help)
    {
        fmt::print("Usage: {} [OPTIONS] FILENAMES\n{}", argv[0], ops);
        return 1;
    }

    try
    {
        nanogui::init();

        VEFViewer* app = new VEFViewer();
        glEnable(GL_PROGRAM_POINT_SIZE);

        //glEnable(GL_BLEND);
        //glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


        std::vector<std::unique_ptr<Model>> models;

        for (auto& fn : vertex_filenames)
            models.emplace_back(load_vertex_model(fn));
        for (auto& fn : triangle_filenames)
            models.emplace_back(load_triangle_model(fn));
        for (auto& fn : edge_filenames)
            models.emplace_back(load_edge_model(fn));
        for (auto& fn : stream_filenames)
            models.emplace_back(load_stream_model(fn));
        for (auto& fn : object_filenames)
            models.emplace_back(load_object_model(fn));
        for (auto& fn : sphere_filenames)
            models.emplace_back(load_sphere_model(fn));

        std::string fn;
        while (ops >> PosOption(fn))
        {
            fmt::print("Reading {}\n", fn);
            models.emplace_back(load_model_by_filetype(fn));
        }

        if (!stack)
        {
            for (auto&& m : models)
            {
                m->init_window(app->model_window());
                app->add_model(std::move(m));
            }
        } else
        {
            std::unique_ptr<Stack> s { new Stack(models) };
            s->init_window(app->model_window());
            app->add_model(std::move(s));
        }

        app->recenter();
        app->perform_layout();

        app->draw_all();
        app->set_visible(true);

        nanogui::run();

        delete app;

        nanogui::shutdown();
    } catch (const std::runtime_error &e)
    {
        std::string error_msg = std::string("Caught a fatal error: ") + std::string(e.what());
        #if defined(WIN32)
            MessageBoxA(nullptr, error_msg.c_str(), NULL, MB_ICONERROR | MB_OK);
        #else
            fmt::print(std::cerr, "{}\n", error_msg);
        #endif
        return -1;
    }

    return 0;
}
