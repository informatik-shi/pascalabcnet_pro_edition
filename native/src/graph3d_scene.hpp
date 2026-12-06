#pragma once

#include "abc/graph_command.hpp"
#include <vector>

namespace abc::graph3d {

using Vector=GraphVector3;
using Camera=GraphCamera;
using Box=GraphBox3D;

std::vector<std::uint32_t> render_boxes(int width,int height,const Camera& camera,
    std::span<const Box> boxes,std::uint32_t background);

} // namespace abc::graph3d
