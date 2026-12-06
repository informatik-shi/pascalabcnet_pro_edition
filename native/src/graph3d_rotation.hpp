#pragma once

#include "abc/graph_command.hpp"
#include <cmath>
#include <numbers>

namespace abc::graph3d {

inline GraphRotation axis_rotation(GraphVector3 unit_axis,double degrees){
    const auto angle=std::remainder(degrees,360.0)*std::numbers::pi/360;
    const auto sine=std::sin(angle);
    return {std::cos(angle),unit_axis.x*sine,unit_axis.y*sine,unit_axis.z*sine};
}

inline GraphRotation compose_rotation(GraphRotation outer,GraphRotation inner){
    const GraphRotation q{
        outer.w*inner.w-outer.x*inner.x-outer.y*inner.y-outer.z*inner.z,
        outer.w*inner.x+outer.x*inner.w+outer.y*inner.z-outer.z*inner.y,
        outer.w*inner.y-outer.x*inner.z+outer.y*inner.w+outer.z*inner.x,
        outer.w*inner.z+outer.x*inner.y-outer.y*inner.x+outer.z*inner.w};
    const auto length=std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z);
    return {q.w/length,q.x/length,q.y/length,q.z/length};
}

inline GraphVector3 rotate_vector(GraphRotation q,GraphVector3 v){
    const GraphVector3 cross{2*(q.y*v.z-q.z*v.y),2*(q.z*v.x-q.x*v.z),2*(q.x*v.y-q.y*v.x)};
    return {
        v.x+q.w*cross.x+q.y*cross.z-q.z*cross.y,
        v.y+q.w*cross.y+q.z*cross.x-q.x*cross.z,
        v.z+q.w*cross.z+q.x*cross.y-q.y*cross.x};
}

inline GraphVector3 inverse_rotate_vector(GraphRotation q,GraphVector3 v){
    return rotate_vector({q.w,-q.x,-q.y,-q.z},v);
}

} // namespace abc::graph3d
