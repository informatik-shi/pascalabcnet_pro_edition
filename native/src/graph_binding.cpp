#include "graph_binding.hpp"
#include "native_class_builder.hpp"

namespace abc {

std::optional<std::uint32_t> graph_named_color(std::string_view name){
    struct NamedColor {std::string_view name; std::uint32_t argb;};
    constexpr NamedColor colors[]{
#include "graphwpf_colors.inc"
    };
    const auto found=std::lower_bound(std::begin(colors),std::end(colors),name,
        [](const NamedColor& entry,std::string_view key){return entry.name<key;});
    if(found!=std::end(colors) && found->name==name)return found->argb;
    return {};
}

namespace {

std::size_t add_graph_record_factory(hir::Module& module, Type type, SourceLocation at,
    std::string name, std::vector<std::pair<Type,std::string>> parameters,
    std::string_view prefix="graphwpf", bool validate_dimensions=false) {
    if(module.routines.size()>=256 || module.locals.size()+parameters.size()+2>4096)
        throw Error("E_LIMIT",at,"GraphWPF record helper limit exceeded",
            "Превышен лимит помощников записей GraphWPF");
    NativeClassBuilder builder{module,at,type,Type::invalid,Type::invalid,0,0};
    builder.prefix=prefix;
    auto factory=builder.routine(std::move(name),type,std::move(parameters),false);
    const auto value=builder.local(factory,type,"$graph_record");
    for(std::size_t index=0;index<factory.signature.parameters.size();++index){
        const auto& parameter=factory.signature.parameters[index];
        auto field=builder.node(hir::ExprKind::field,parameter.type);
        field->left=builder.read(value);
        field->local=index;
        auto value=builder.read(parameter.local);
        if(validate_dimensions){
            std::vector<NativeExpr> args;
            args.push_back(std::move(value));
            value=builder.builtin("$graph3d_dimension",std::move(args));
        }
        factory.body.statements.push_back(builder.assign(std::move(field),std::move(value)));
    }
    factory.body.statements.push_back(builder.returned(builder.read(value)));
    return builder.add(std::move(factory));
}

} // namespace

std::size_t add_graph_color_factory(hir::Module& module, Type color, SourceLocation at) {
    return add_graph_record_factory(module,color,at,"argb",
        {{Type::byte,"a"},{Type::byte,"r"},{Type::byte,"g"},{Type::byte,"b"}});
}

std::size_t add_graph_point_factory(hir::Module& module, Type point, SourceLocation at) {
    return add_graph_record_factory(module,point,at,"pnt",{{Type::real,"x"},{Type::real,"y"}});
}

std::size_t add_graph_spatial_factory(hir::Module& module, Type type, SourceLocation at) {
    const auto& shape=module.types[static_cast<std::size_t>(type)-64];
    return add_graph_record_factory(module,type,at,shape.name,
        {{Type::real,"x"},{Type::real,"y"},{Type::real,"z"}}, "graph3d", shape.name=="$graph3d_size");
}

std::size_t add_graph_material_factory(hir::Module& module, Type type, SourceLocation at) {
    return add_graph_record_factory(module,type,at,"diffuse_material",{{Type::int64,"argb"}},"graph3d");
}

std::size_t add_graph_solid_constructor(hir::Module& module, Type type, SourceLocation at) {
    if(module.routines.size()>=256 || module.locals.size()+8>4096)
        throw Error("E_LIMIT",at,"Graph3D solid constructor limit exceeded");
    NativeClassBuilder builder{module,at,type,Type::invalid,Type::invalid,0,0};
    builder.prefix="graph3d";
    auto constructor=builder.routine(module.types[static_cast<std::size_t>(type)-64].name,Type::unit,
        {{Type::real,"x"},{Type::real,"y"},{Type::real,"z"},{Type::real,"length"},
         {Type::real,"width"},{Type::real,"height"},{Type::int64,"argb"}});
    constructor.signature.constructor=true;
    std::vector<NativeExpr> args;
    for(std::size_t n=1;n<constructor.signature.parameters.size();++n)
        args.push_back(builder.read(constructor.signature.parameters[n].local));
    const auto& name=module.types[static_cast<std::size_t>(type)-64].name;
    const bool ellipsoid=name=="$graph3d_sphere" || name=="$graph3d_ellipsoid";
    constructor.body.statements.push_back(builder.call(builder.builtin(
        ellipsoid ? "$graph3d_add_ellipsoid" : "$graph3d_add_box",std::move(args))));
    return builder.add(std::move(constructor));
}

std::size_t add_graph_color_packer(hir::Module& module, Type color, SourceLocation at) {
    if(module.routines.size()>=256 || module.locals.size()+2>4096)
        throw Error("E_LIMIT",at,"GraphWPF color helper limit exceeded",
            "Превышен лимит помощников цвета GraphWPF");
    NativeClassBuilder builder{module,at,color,Type::invalid,Type::invalid,0,0};
    builder.prefix="graphwpf";
    auto pack=builder.routine("pack_color",Type::int64,{{color,"color"}},false);
    auto value=builder.literal(Type::int64,std::int64_t{0});
    for(std::size_t channel=0;channel<4;++channel){
        auto field=builder.node(hir::ExprKind::field,Type::byte);
        field->left=builder.read(pack.signature.parameters.front().local);
        field->local=channel;
        auto converted=builder.node(hir::ExprKind::convert,Type::int64);
        converted->left=std::move(field);
        auto scale=builder.literal(Type::int64,std::int64_t{1}<<(8*(3-channel)));
        auto weighted=builder.binary("*",std::move(converted),std::move(scale),Type::int64);
        value=builder.binary("+",std::move(value),std::move(weighted),Type::int64);
    }
    pack.body.statements.push_back(builder.returned(std::move(value)));
    return builder.add(std::move(pack));
}

} // namespace abc
