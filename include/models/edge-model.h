#ifndef VEFVIEWER_EDGE_MODEL_H
#define VEFVIEWER_EDGE_MODEL_H

#include <memory>
#include "model.h"
#include <zstr/zstr.hpp>

extern unsigned char edge_vrt[];
extern unsigned int  edge_vrt_len;
extern unsigned char edge_frg[];
extern unsigned int  edge_frg_len;

namespace       ng = nanogui;

struct EdgeModel: public Model
{
    typedef         std::tuple<unsigned,unsigned>                       Edge;
    typedef         std::vector<ng::Vector3f>                           Points;
    typedef         std::vector<Edge>                                   Edges;

                    EdgeModel(const std::string&      name,
                              const Points&           points,
                              const Edges&            edges);

    virtual void            draw(const ng::Matrix4f& mvp) const override;
    virtual const BBox&     bbox() const override           { return bbox_; }

    private:
                        EdgeModel(const EdgeModel&)   = delete;
        EdgeModel&  operator=(const EdgeModel&)       = delete;

    private:
        BBox                    bbox_;
        size_t                  n_;
        mutable ng::ref<ng::Shader> shader_;
};

std::unique_ptr<Model>
load_edge_model(const std::string& fn);

std::unique_ptr<Model>
load_stream_model(const std::string& fn);

#endif
