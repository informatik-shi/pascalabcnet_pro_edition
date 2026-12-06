#include "graph3d_scene.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <numbers>
#include <stdexcept>

namespace abc::graph3d {
namespace {

constexpr double near_plane=0.1;

Vector operator-(Vector a,Vector b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vector operator+(Vector a,Vector b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vector operator*(Vector v,double s){return {v.x*s,v.y*s,v.z*s};}
double dot(Vector a,Vector b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vector cross(Vector a,Vector b){
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}

Vector unit(Vector v){
    const auto length=std::hypot(v.x,v.y,v.z);
    if(!std::isfinite(length) || length==0)throw std::invalid_argument("Invalid Graph3D camera direction");
    return {v.x/length,v.y/length,v.z/length};
}

struct Projection {
    double x,y,inverse_z;
};

struct Canvas {
    int width,height;
    std::vector<std::uint32_t> pixels;
    std::vector<float> depths;
};

double edge(Projection a,Projection b,double x,double y){
    return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
}

void raster_triangle(Canvas& canvas,const std::array<Projection,3>& v,std::uint32_t color){
    const auto area=edge(v[0],v[1],v[2].x,v[2].y);
    if(!std::isfinite(area) || area==0)return;
    const auto x0=static_cast<int>(std::clamp(std::floor(std::min({v[0].x,v[1].x,v[2].x})),0.0,double(canvas.width)));
    const auto x1=static_cast<int>(std::clamp(std::ceil(std::max({v[0].x,v[1].x,v[2].x})),0.0,double(canvas.width)));
    const auto y0=static_cast<int>(std::clamp(std::floor(std::min({v[0].y,v[1].y,v[2].y})),0.0,double(canvas.height)));
    const auto y1=static_cast<int>(std::clamp(std::ceil(std::max({v[0].y,v[1].y,v[2].y})),0.0,double(canvas.height)));
    for(int y=y0;y<y1;++y){
        for(int x=x0;x<x1;++x){
            const auto a=edge(v[1],v[2],x+0.5,y+0.5)/area;
            const auto b=edge(v[2],v[0],x+0.5,y+0.5)/area;
            const auto c=1-a-b;
            if(a<0 || b<0 || c<0)continue;
            const auto depth=static_cast<float>(a*v[0].inverse_z+b*v[1].inverse_z+c*v[2].inverse_z);
            const auto i=static_cast<std::size_t>(y)*canvas.width+x;
            if(depth<=canvas.depths[i])continue;
            canvas.depths[i]=depth;
            canvas.pixels[i]=color;
        }
    }
}

struct ClippedTriangle {
    std::array<Vector,4> vertices{};
    std::size_t count=0;
};

ClippedTriangle clip_near(std::array<Vector,3> input){
    ClippedTriangle result;
    auto a=input.back();
    for(const auto b:input){
        const auto inside_a=a.z>=near_plane,inside_b=b.z>=near_plane;
        if(inside_a!=inside_b){
            auto cut=a+(b-a)*((near_plane-a.z)/(b.z-a.z));
            cut.z=near_plane;
            result.vertices[result.count++]=cut;
        }
        if(inside_b)result.vertices[result.count++]=b;
        a=b;
    }
    return result;
}

std::uint32_t lit_color(std::uint32_t color,Vector normal){
    // Default directions and intensities used by the Helix Toolkit WPF viewport.
    // https://github.com/helix-toolkit/helix-toolkit/blob/develop3/Source/HelixToolkit.Wpf/Visual3Ds/LightSetups/DefaultLights.cs
    static const std::array<Vector,4> directions{unit({1,1,1}),unit({-1,1,0.1}),unit({-0.1,-1,1}),unit({-0.1,-0.1,-1})};
    constexpr std::array<double,4> weights{180,120,60,50};
    double weight=30;
    for(std::size_t i=0;i<weights.size();++i)weight+=weights[i]*std::max(0.0,dot(normal,directions[i]));
    const auto factor=std::min(weight/255,1.0);
    auto result=color&0xff000000U;
    for(const int shift:{16,8,0})
        result|=static_cast<std::uint32_t>(std::lround(((color>>shift)&255U)*factor))<<shift;
    return result;
}

const std::array<Vector,8> corners{{
    {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
    {-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1},
}};

struct Face {
    std::array<std::size_t,4> index;
    Vector normal;
};

constexpr Face faces[]{
    {{1,2,6,5},{1,0,0}},{{0,4,7,3},{-1,0,0}},
    {{3,7,6,2},{0,1,0}},{{0,1,5,4},{0,-1,0}},
    {{4,5,6,7},{0,0,1}},{{0,3,2,1},{0,0,-1}},
};

} // namespace

std::vector<std::uint32_t> render_boxes(int width,int height,const Camera& camera,
    std::span<const Box> boxes,std::uint32_t background){
    if(width<=0 || height<=0 || width>4096 || height>4096)
        throw std::invalid_argument("Invalid Graph3D viewport size");
    if(!std::isfinite(camera.field_of_view) || camera.field_of_view<=0 || camera.field_of_view>=180)
        throw std::invalid_argument("Invalid Graph3D field of view");
    const auto forward=unit(camera.look_direction);
    const auto right=unit(cross(forward,camera.up_direction));
    const auto up=cross(right,forward);
    const auto focal=width/(2*std::tan(camera.field_of_view*std::numbers::pi/360));
    const auto count=static_cast<std::size_t>(width)*height;
    Canvas canvas{width,height,std::vector<std::uint32_t>(count,background),std::vector<float>(count)};
    const auto project=[&](Vector p){
        return Projection{width*0.5+focal*p.x/p.z,height*0.5-focal*p.y/p.z,1/p.z};
    };
    for(const auto& box:boxes){
        std::array<Vector,8> world{},view{};
        for(std::size_t i=0;i<corners.size();++i){
            const auto p=corners[i];
            world[i]=box.center+Vector{p.x*box.size.x/2,p.y*box.size.y/2,p.z*box.size.z/2};
            const auto offset=world[i]-camera.position;
            view[i]={dot(offset,right),dot(offset,up),dot(offset,forward)};
        }
        for(const auto& face:faces){
            const auto& i=face.index;
            if(dot(face.normal,camera.position-world[i[0]])<=0)continue;
            const auto color=lit_color(box.argb,face.normal);
            for(const auto& triangle:{std::array{view[i[0]],view[i[1]],view[i[2]]},
                                      std::array{view[i[0]],view[i[2]],view[i[3]]}}){
                const auto clipped=clip_near(triangle);
                for(std::size_t n=1;n+1<clipped.count;++n)
                    raster_triangle(canvas,{project(clipped.vertices[0]),project(clipped.vertices[n]),
                        project(clipped.vertices[n+1])},color);
            }
        }
    }
    return std::move(canvas.pixels);
}

} // namespace abc::graph3d
