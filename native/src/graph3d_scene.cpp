#include "graph3d_scene.hpp"
#include "graph3d_rotation.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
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

struct ScreenBounds { int x0=0,x1=0,y0=0,y1=0; };

Vector rotated_extents(GraphRotation rotation,Vector extents){
    const auto x=rotate_vector(rotation,{extents.x,0,0});
    const auto y=rotate_vector(rotation,{0,extents.y,0});
    const auto z=rotate_vector(rotation,{0,0,extents.z});
    return {std::abs(x.x)+std::abs(y.x)+std::abs(z.x),std::abs(x.y)+std::abs(y.y)+std::abs(z.y),
        std::abs(x.z)+std::abs(y.z)+std::abs(z.z)};
}

ScreenBounds screen_bounds(const Canvas& canvas,const Camera& camera,Vector forward,Vector right,Vector up,
    double focal,Vector center,Vector extents){
    double xmin=canvas.width,xmax=0,ymin=canvas.height,ymax=0;
    bool clipped=false,visible=false;
    for(const auto corner:corners){
        const auto world=center+Vector{corner.x*extents.x,corner.y*extents.y,corner.z*extents.z};
        const auto offset=world-camera.position;
        const auto z=dot(offset,forward);
        if(z<near_plane){clipped=true;continue;}
        visible=true;
        const auto x=canvas.width*0.5+focal*dot(offset,right)/z;
        const auto y=canvas.height*0.5-focal*dot(offset,up)/z;
        xmin=std::min(xmin,x);
        xmax=std::max(xmax,x);
        ymin=std::min(ymin,y);
        ymax=std::max(ymax,y);
    }
    if(!visible)return {};
    if(clipped)return {0,canvas.width,0,canvas.height};
    return {
        static_cast<int>(std::clamp(std::floor(xmin),0.0,double(canvas.width))),
        static_cast<int>(std::clamp(std::ceil(xmax),0.0,double(canvas.width))),
        static_cast<int>(std::clamp(std::floor(ymin),0.0,double(canvas.height))),
        static_cast<int>(std::clamp(std::ceil(ymax),0.0,double(canvas.height)))};
}

void raster_ellipsoid(Canvas& canvas,const Camera& camera,Vector forward,Vector right,Vector up,
    double focal,const GraphSolid3D& shape){
    const auto radii=shape.dimensions;
    const auto scale=shape.uniform_scale;
    if(radii.x<=0 || radii.y<=0 || radii.z<=0)return;
    if(!std::isfinite(radii.x) || !std::isfinite(radii.y) || !std::isfinite(radii.z))return;
    // Scale positions and rays into the unit sphere to solve the intersection.
    const auto divide_by_radii=[&](Vector v){
        return Vector{v.x/radii.x,v.y/radii.y,v.z/radii.z};
    };
    const auto to_unit=[&](Vector v){
        const auto rotated=inverse_rotate_vector(shape.rotation,v);
        return divide_by_radii({rotated.x/scale,rotated.y/scale,rotated.z/scale});
    };
    const auto origin=to_unit(camera.position-shape.center);
    const auto c=dot(origin,origin)-1;
    if(!std::isfinite(c))return;
    const auto [x0,x1,y0,y1]=screen_bounds(canvas,camera,forward,right,up,focal,shape.center,
        rotated_extents(shape.rotation,radii)*std::abs(scale));
    const auto local_forward=to_unit(forward);
    const auto local_right=to_unit(right);
    const auto local_up=to_unit(up);
    for(int y=y0;y<y1;++y){
        const auto row_ray=local_forward+local_up*((canvas.height*0.5-y-0.5)/focal);
        for(int x=x0;x<x1;++x){
            const auto ray=row_ray+local_right*((x+0.5-canvas.width*0.5)/focal);
            const auto a=dot(ray,ray), b=dot(origin,ray);
            const auto discriminant=b*b-a*c;
            if(!(a>0) || !(discriminant>=0))continue;
            const auto root=std::sqrt(discriminant);
            auto z=(-b-root)/a;
            if(z<near_plane)z=(-b+root)/a;
            if(!std::isfinite(z) || z<near_plane)continue;
            const auto index=static_cast<std::size_t>(y)*canvas.width+x;
            const auto depth=static_cast<float>(1/z);
            if(depth<=canvas.depths[index])continue;
            // Transform the sphere normal back with the inverse scale.
            const auto normal=divide_by_radii(origin+ray*z);
            const auto length=std::hypot(normal.x,normal.y,normal.z);
            if(!(length>0) || !std::isfinite(length))continue;
            canvas.depths[index]=depth;
            canvas.pixels[index]=lit_color(shape.argb,
                rotate_vector(shape.rotation,normal*(std::copysign(1.0,scale)/length)));
        }
    }
}

void raster_truncated_cone(Canvas& canvas,const Camera& camera,Vector forward,Vector right,Vector up,
    double focal,const GraphSolid3D& shape){
    const auto [height,base,top,top_cap]=shape.cone;
    if(height<=0 || (base<=0 && top<=0))return;
    const auto scale=shape.uniform_scale;
    const auto slope=(top-base)/height;
    const auto radius=std::max(base,top);
    const auto [x0,x1,y0,y1]=screen_bounds(canvas,camera,forward,right,up,focal,
        shape.center+rotate_vector(shape.rotation,{0,0,height/2})*scale,
        rotated_extents(shape.rotation,{radius,radius,height/2})*std::abs(scale));
    const auto to_local=[&](Vector v){
        const auto rotated=inverse_rotate_vector(shape.rotation,v);
        return Vector{rotated.x/scale,rotated.y/scale,rotated.z/scale};
    };
    const auto origin=to_local(camera.position-shape.center);
    const auto local_forward=to_local(forward);
    const auto local_right=to_local(right);
    const auto local_up=to_local(up);
    const auto radius_at_origin=base+slope*origin.z;
    const auto c=origin.x*origin.x+origin.y*origin.y-radius_at_origin*radius_at_origin;
    constexpr std::uint32_t inside_material=0xffadd8e6;
    for(int y=y0;y<y1;++y){
        const auto row_ray=local_forward+local_up*((canvas.height*0.5-y-0.5)/focal);
        for(int x=x0;x<x1;++x){
            const auto ray=row_ray+local_right*((x+0.5-canvas.width*0.5)/focal);
            auto depth=std::numeric_limits<double>::infinity();
            Vector normal{};
            const auto side=[&](double candidate){
                if(candidate<near_plane || !(candidate<depth))return;
                const auto point=origin+ray*candidate;
                if(point.z<0 || point.z>height)return;
                const auto local_radius=base+slope*point.z;
                normal={point.x,point.y,-slope*local_radius};
                depth=candidate;
            };
            const auto growth=slope*ray.z;
            const auto a=ray.x*ray.x+ray.y*ray.y-growth*growth;
            const auto b=origin.x*ray.x+origin.y*ray.y-radius_at_origin*growth;
            const auto discriminant=b*b-a*c;
            if(a!=0 && discriminant>=0){
                const auto root=std::sqrt(discriminant);
                side((-b-root)/a);
                side((-b+root)/a);
            }else if(a==0 && b!=0)side(-c/(2*b));
            const auto cap=[&](double height_at_cap,double cap_radius,double z_normal){
                if(ray.z==0 || cap_radius<=0)return;
                const auto candidate=(height_at_cap-origin.z)/ray.z;
                if(candidate<near_plane || !(candidate<depth))return;
                const auto point=origin+ray*candidate;
                if(std::hypot(point.x,point.y)>cap_radius)return;
                normal={0,0,z_normal};
                depth=candidate;
            };
            cap(0,base,-1);
            if(top_cap)cap(height,top,1);
            if(!std::isfinite(depth))continue;
            const auto position=static_cast<std::size_t>(y)*canvas.width+x;
            const auto inverse_depth=static_cast<float>(1/depth);
            if(inverse_depth<=canvas.depths[position])continue;
            const auto length=std::hypot(normal.x,normal.y,normal.z);
            if(!(length>0) || !std::isfinite(length))continue;
            const auto back=dot(normal,ray)>0;
            canvas.depths[position]=inverse_depth;
            canvas.pixels[position]=lit_color(back ? inside_material : shape.argb,
                rotate_vector(shape.rotation,normal*((back ? -1 : 1)*std::copysign(1.0,scale)/length)));
        }
    }
}

} // namespace

std::vector<std::uint32_t> render_scene(int width,int height,const Camera& camera,
    std::span<const GraphSolid3D> solids,std::uint32_t background){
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
    const auto view_point=[&](Vector world){
        const auto offset=world-camera.position;
        return Vector{dot(offset,right),dot(offset,up),dot(offset,forward)};
    };
    const auto draw_triangle=[&](const std::array<Vector,3>& view,std::uint32_t color){
        const auto clipped=clip_near(view);
        for(std::size_t n=1;n+1<clipped.count;++n)
            raster_triangle(canvas,{project(clipped.vertices[0]),project(clipped.vertices[n]),
                project(clipped.vertices[n+1])},color);
    };
    for(const auto& solid:solids){
        if(!solid.visible || solid.uniform_scale==0)continue;
        if(solid.kind==GraphSolid3D::Kind::ellipsoid){
            raster_ellipsoid(canvas,camera,forward,right,up,focal,solid);
            continue;
        }
        if(solid.kind==GraphSolid3D::Kind::truncated_cone){
            raster_truncated_cone(canvas,camera,forward,right,up,focal,solid);
            continue;
        }
        if(solid.kind==GraphSolid3D::Kind::triangle){
            const auto& points=solid.triangle;
            const auto world=[&](Vector p){
                return solid.center+rotate_vector(solid.rotation,p)*solid.uniform_scale;
            };
            const auto a=world(points[0]), b=world(points[1]), c=world(points[2]);
            auto normal=cross(b-a,c-a);
            const auto norm=std::hypot(normal.x,normal.y,normal.z);
            if(!(norm>0) || !std::isfinite(norm))continue;
            normal=normal*((dot(normal,camera.position-a)<0 ? -1 : 1)/norm);
            draw_triangle({view_point(a),view_point(b),view_point(c)},lit_color(solid.argb,normal));
            continue;
        }
        std::array<Vector,8> world{},view{};
        const auto dimensions=solid.dimensions;
        for(std::size_t i=0;i<corners.size();++i){
            const auto p=corners[i];
            world[i]=solid.center+rotate_vector(solid.rotation,
                {p.x*dimensions.x/2,p.y*dimensions.y/2,p.z*dimensions.z/2})*solid.uniform_scale;
            view[i]=view_point(world[i]);
        }
        for(const auto& face:faces){
            const auto& i=face.index;
            const auto normal=rotate_vector(solid.rotation,face.normal)*std::copysign(1.0,solid.uniform_scale);
            if(dot(normal,camera.position-world[i[0]])<=0)continue;
            const auto color=lit_color(solid.argb,normal);
            draw_triangle({view[i[0]],view[i[1]],view[i[2]]},color);
            draw_triangle({view[i[0]],view[i[2]],view[i[3]]},color);
        }
    }
    return std::move(canvas.pixels);
}

} // namespace abc::graph3d
