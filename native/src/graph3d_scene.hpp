#pragma once

#include "abc/graph_command.hpp"
#include <vector>

namespace abc::graph3d {

using Vector=GraphVector3;
using Camera=GraphCamera;
std::vector<std::uint32_t> render_scene(int width,int height,const Camera& camera,
    std::span<const GraphSolid3D> solids,std::uint32_t background);

} // namespace abc::graph3d
