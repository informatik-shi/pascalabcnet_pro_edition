#pragma once

#include "abc/graph_command.hpp"
#include <vector>

namespace abc::graph3d {

using Vector=GraphVector3;
using Camera=GraphCamera;
using Box=GraphBox3D;
using Ellipsoid=GraphEllipsoid3D;

std::vector<std::uint32_t> render_scene(int width,int height,const Camera& camera,
    std::span<const Box> boxes,std::span<const Ellipsoid> ellipsoids,std::uint32_t background);

} // namespace abc::graph3d
