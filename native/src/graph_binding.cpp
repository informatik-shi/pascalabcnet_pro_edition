#include "graph_binding.hpp"
#include "native_class_builder.hpp"
#include "abc/graph_command.hpp"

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
    std::string_view prefix="graphwpf",std::string_view dimension_check={},std::size_t dimensions_start=0) {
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
        if(!dimension_check.empty() && index>=dimensions_start){
            std::vector<NativeExpr> args;
            args.push_back(std::move(value));
            value=builder.builtin(dimension_check,std::move(args));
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

std::size_t add_plot_rect_factory(hir::Module& module,Type rectangle,SourceLocation at){
    return add_graph_record_factory(module,rectangle,at,"rect",
        {{Type::real,"x"},{Type::real,"y"},{Type::real,"width"},{Type::real,"height"}},"plotwpf");
}

std::size_t add_graph_rect_factory(hir::Module& module,Type rectangle,SourceLocation at){
    return add_graph_record_factory(module,rectangle,at,"rect",
        {{Type::real,"x"},{Type::real,"y"},{Type::real,"width"},{Type::real,"height"}},
        "graphwpf","$graph_rect_dimension",2);
}

std::size_t add_graph_random_point(hir::Module& module,Type point,std::size_t factory,SourceLocation at){
    if(module.routines.size()>=256 || module.locals.size()+2>4096)
        throw Error("E_LIMIT",at,"GraphWPF point helper limit exceeded",
            "Превышен лимит помощников для точек GraphWPF");
    NativeClassBuilder builder{module,at,point,Type::invalid,Type::invalid,0,0};
    builder.prefix="graphwpf";
    auto sample=builder.routine("randompoint",point,{{Type::real,"margin"}},false);
    const auto margin=sample.signature.parameters[0].local;
    auto value=builder.node(hir::ExprKind::user_call,point);
    value->local=factory;
    for(const auto builtin:{"$graph_canvas_width","$graph_canvas_height"}){
        std::vector<NativeExpr> bounds;
        bounds.push_back(builder.read(margin));
        bounds.push_back(builder.binary("-",builder.builtin(builtin),builder.read(margin),Type::real));
        value->arguments.push_back(builder.builtin("random",std::move(bounds)));
    }
    sample.body.statements.push_back(builder.returned(std::move(value)));
    return builder.add(std::move(sample));
}

std::size_t add_graph_random_points(hir::Module& module,Type point,Type points,std::size_t sampler,SourceLocation at){
    if(module.routines.size()>=256 || module.locals.size()+4>4096)
        throw Error("E_LIMIT",at,"GraphWPF point helper limit exceeded",
            "Превышен лимит помощников для точек GraphWPF");
    NativeClassBuilder builder{module,at,points,Type::invalid,Type::invalid,0,0};
    builder.prefix="graphwpf";
    auto samples=builder.routine("randompoints",points,{{Type::integer,"count"},{Type::real,"margin"}},false);
    const auto count=samples.signature.parameters[0].local,margin=samples.signature.parameters[1].local;
    const auto array=samples.signature.result_local;
    const auto index=builder.local(samples,Type::integer,"$index");

    auto allocated=builder.node(hir::ExprKind::array_new,points);
    allocated->arguments.push_back(builder.read(count));
    samples.body.statements.push_back(builder.assign(builder.read(array),std::move(allocated)));
    samples.body.statements.push_back(builder.assign(builder.read(index),builder.integer(0)));

    auto target=builder.node(hir::ExprKind::index,point);
    target->left=builder.read(array);
    target->right=builder.read(index);
    auto next=builder.node(hir::ExprKind::user_call,point);
    next->local=sampler;
    next->arguments.push_back(builder.read(margin));
    std::vector<hir::Stmt> steps;
    steps.push_back(builder.assign(std::move(target),std::move(next)));
    steps.push_back(builder.assign(builder.read(index),
        builder.binary("+",builder.read(index),builder.integer(1),Type::integer)));
    samples.body.statements.push_back(builder.loop(index,builder.read(count),std::move(steps)));
    samples.body.statements.push_back(builder.returned(builder.read(array)));
    return builder.add(std::move(samples));
}

PlotGridBinding make_plot_grid_binding(hir::Module& module,Type owner,SourceLocation at){
    if(module.routines.size()+10>256 || module.locals.size()+22>4096)
        throw Error("E_LIMIT",at,"PlotWPF grid member limit exceeded");
    NativeClassBuilder builder{module,at,owner,Type::int64,Type::invalid,0,0};
    builder.prefix="plotwpf.grid";
    PlotGridBinding result;
    const std::string_view names[]{"rows","columns","internalmargin"};
    constexpr int defaults[]{1,1,5};
    for(std::size_t count=0;count<=3;++count){
        std::vector<std::pair<Type,std::string>> parameters;
        for(std::size_t n=0;n<count;++n)parameters.emplace_back(Type::integer,names[n]);
        auto routine=builder.routine("create",Type::unit,std::move(parameters));
        routine.signature.constructor=true;
        std::vector<NativeExpr> args;
        for(std::size_t n=0;n<3;++n)
            args.push_back(n<count ? builder.read(routine.signature.parameters[n+1].local) : builder.integer(defaults[n]));
        routine.body.statements.push_back(builder.assign(builder.data(routine.signature.parameters[0].local),
            builder.builtin("$plot_grid_create",std::move(args))));
        result.constructors.push_back(builder.add(std::move(routine)));
    }

    const auto property=[&](std::string name,std::string display,Type type,
        std::string_view read_builtin,std::string_view write_builtin){
        auto getter=builder.routine(name+".get",type,{});
        std::vector<NativeExpr> args;
        args.push_back(builder.data(getter.signature.parameters[0].local));
        getter.body.statements.push_back(builder.returned(builder.builtin(read_builtin,std::move(args))));
        const auto read=builder.add(std::move(getter));
        auto setter=builder.routine(name+".set",Type::unit,{{type,"value"}});
        std::vector<NativeExpr> update;
        update.push_back(builder.data(setter.signature.parameters[0].local));
        update.push_back(builder.read(setter.signature.parameters[1].local));
        setter.body.statements.push_back(builder.call(builder.builtin(write_builtin,std::move(update))));
        const auto write=builder.add(std::move(setter));
        result.properties.push_back({owner,std::move(name),type,read,write,{},MemberAccess::public_member,false,std::move(display)});
    };
    property("rows","Rows",Type::integer,"$plot_grid_rows","$plot_grid_set_rows");
    property("columns","Columns",Type::integer,"$plot_grid_columns","$plot_grid_set_columns");
    property("internalmargin","InternalMargin",Type::real,"$plot_grid_margin","$plot_grid_set_margin");
    return result;
}

PlotChartBinding make_plot_chart_binding(hir::Module& module,const PlotLibraryTypes& types,
    std::size_t pack_color,SourceLocation at){
    const auto [owner,line,marker,series,rectangle,color,marker_type,reals,real_array,function]=types;
    if(module.routines.size()+32>256 || module.locals.size()+120>4096)
        throw Error("E_LIMIT",at,"PlotWPF chart member limit exceeded");
    NativeClassBuilder builder{module,at,owner,Type::int64,Type::invalid,0,0};
    builder.prefix="plotwpf.line_graph";
    PlotChartBinding binding;
    const auto member=[&](std::size_t object,Type type,std::size_t index){
        auto value=builder.node(hir::ExprKind::field,type);
        value->left=builder.read(object);
        value->local=index;
        return value;
    };
    const auto snapshot=[&](NativeExpr sequence){
        auto array=builder.node(hir::ExprKind::sequence_call,real_array);
        array->left=std::move(sequence);
        array->local=1;
        return array;
    };
    const auto packed_color=[&](std::size_t slot){
        auto value=builder.node(hir::ExprKind::user_call,Type::int64);
        value->local=pack_color;
        value->arguments.push_back(builder.read(slot));
        return value;
    };
    const auto marker_ordinal=[&](std::size_t slot){
        auto value=builder.node(hir::ExprKind::enum_call,Type::integer);
        value->operation_type=marker_type;
        value->local=static_cast<std::size_t>(EnumMethod::ordinal);
        value->arguments.push_back(builder.read(slot));
        return value;
    };
    const auto append_coordinates=[&](hir::RoutineBody& routine,hir::Expr& data,bool sampled){
        const auto first=routine.signature.parameters[1].local,second=routine.signature.parameters[2].local;
        auto x=builder.read(first),y=builder.read(second);
        if(sampled){
            auto partition=builder.node(hir::ExprKind::sequence_partition,reals);
            partition->arguments.push_back(std::move(x));
            partition->arguments.push_back(std::move(y));
            partition->arguments.push_back(builder.integer(200));
            const auto points=builder.local(routine,reals,"$points");
            routine.body.statements.push_back(builder.assign(builder.read(points),std::move(partition)));
            x=builder.read(points);
            y=builder.node(hir::ExprKind::sequence_transform,reals);
            y->left=builder.read(points);
            y->right=builder.read(routine.signature.parameters[3].local);
            y->operation="select";
        }
        data.arguments.push_back(snapshot(std::move(x)));
        data.arguments.push_back(snapshot(std::move(y)));
    };
    const auto complete_series=[&](hir::RoutineBody routine,NativeExpr plot,bool constructor,
        std::vector<std::size_t>& results){
        const auto self=routine.signature.parameters[0].local;
        if(constructor){
            routine.body.statements.push_back(builder.assign(builder.data(self),std::move(plot)));
            routine.body.statements.push_back(builder.assign(member(self,Type::string,1),builder.text(u"")));
        }else routine.body.statements.push_back(builder.call(std::move(plot)));
        results.push_back(builder.add(std::move(routine)));
    };
    for(bool constructor:{true,false}){
        builder.owner=constructor ? line : owner;
        for(bool sampled:{false,true}){
            for(bool specified_color:{false,true}){
                auto parameters=sampled
                    ? std::vector<std::pair<Type,std::string>>{{Type::real,"a"},{Type::real,"b"},{function,"f"}}
                    : std::vector<std::pair<Type,std::string>>{{reals,"xx"},{reals,"yy"}};
                if(specified_color)parameters.emplace_back(color,"color");
                auto routine=builder.routine(constructor ? "create" : "addlinegraph",Type::unit,std::move(parameters));
                routine.signature.constructor=constructor;
                const auto self=routine.signature.parameters[0].local;
                auto plot=builder.node(hir::ExprKind::array_operation,Type::int64);
                plot->operation_type=real_array;
                plot->local=static_cast<std::size_t>(ArrayOperation::plot_line);
                append_coordinates(routine,*plot,sampled);
                plot->arguments.push_back(constructor ? builder.literal(Type::int64,std::int64_t{0}) : builder.data(self));
                plot->arguments.push_back(specified_color ? packed_color(routine.signature.parameters.back().local)
                    : builder.literal(Type::int64,std::int64_t{0xffff0000}));
                complete_series(std::move(routine),std::move(plot),constructor,
                    constructor ? binding.line_constructors : binding.line_methods);
            }
        }
    }
    builder.prefix="plotwpf.marker_graph";
    enum MarkerArgument { use_color=1, use_shape=2, use_size=4 };
    for(bool constructor:{true,false}){
        builder.owner=constructor ? marker : owner;
        const std::array<int,6> masks{0,use_color,use_color|use_shape,use_color|use_shape|use_size,use_shape,
            constructor ? use_color|use_size : use_size};
        for(int mask:masks){
            std::vector<std::pair<Type,std::string>> parameters{{reals,"xx"},{reals,"yy"}};
            if(mask&use_color)parameters.emplace_back(color,"color");
            if(mask&use_shape)parameters.emplace_back(marker_type,"mtype");
            if(mask&use_size)parameters.emplace_back(Type::real,"markersize");
            auto routine=builder.routine(constructor ? "create" : "addmarkergraph",Type::unit,std::move(parameters));
            routine.signature.constructor=constructor;
            const auto& args=routine.signature.parameters;
            auto plot=builder.node(hir::ExprKind::array_operation,Type::int64);
            plot->operation_type=real_array;
            plot->local=static_cast<std::size_t>(ArrayOperation::plot_markers);
            plot->arguments.push_back(snapshot(builder.read(args[1].local)));
            plot->arguments.push_back(snapshot(builder.read(args[2].local)));
            plot->arguments.push_back(constructor ? builder.literal(Type::int64,std::int64_t{0}) : builder.data(args[0].local));
            std::size_t next=3;
            plot->arguments.push_back(mask&use_color ? packed_color(args[next++].local)
                : builder.literal(Type::int64,std::int64_t{0xff00ffff}));
            plot->arguments.push_back(mask&use_shape ? marker_ordinal(args[next++].local) : builder.integer(0));
            plot->arguments.push_back(mask&use_size ? builder.read(args[next].local) : builder.literal(Type::real,10.0));
            complete_series(std::move(routine),std::move(plot),constructor,
                constructor ? binding.marker_constructors : binding.marker_methods);
        }
    }
    builder.owner=owner;
    builder.prefix="plotwpf.base_graph";
    const auto add_property=[&](std::string name,std::string display,Type type,std::size_t index){
        auto getter=builder.routine(name+".get",type,{});
        getter.body.statements.push_back(builder.returned(member(getter.signature.parameters[0].local,type,index)));
        const auto read=builder.add(std::move(getter));
        auto setter=builder.routine(name+".set",Type::unit,{{type,"value"}});
        const auto self=setter.signature.parameters[0].local,value=setter.signature.parameters[1].local;
        std::vector<NativeExpr> args;
        args.push_back(builder.data(self));
        if(type==Type::string)args.push_back(builder.read(value));
        else for(std::size_t coordinate=0;coordinate<4;++coordinate)args.push_back(member(value,Type::real,coordinate));
        setter.body.statements.push_back(builder.call(builder.builtin(
            type==Type::string ? "$plot_title" : "$plot_range",std::move(args))));
        setter.body.statements.push_back(builder.assign(member(self,type,index),builder.read(value)));
        const auto write=builder.add(std::move(setter));
        binding.properties.push_back({owner,std::move(name),type,read,write,{},MemberAccess::public_member,false,std::move(display)});
    };
    add_property("title","Title",Type::string,1);
    add_property("plotrect","PlotRect",rectangle,2);

    builder.owner=series;
    builder.prefix="plotwpf.chart_series";
    auto constructor=builder.routine("create",Type::unit,{{Type::int64,"chart"},{Type::integer,"index"}});
    constructor.signature.constructor=true;
    constructor.signature.access=MemberAccess::private_member;
    const auto self=constructor.signature.parameters[0].local;
    const auto chart=constructor.signature.parameters[1].local,index=constructor.signature.parameters[2].local;
    std::vector<NativeExpr> validate;
    validate.push_back(builder.read(chart));
    validate.push_back(builder.read(index));
    constructor.body.statements.push_back(builder.call(builder.builtin("$plot_series_ref",std::move(validate))));
    constructor.body.statements.push_back(builder.assign(builder.data(self),builder.read(chart)));
    constructor.body.statements.push_back(builder.assign(member(self,Type::integer,1),builder.read(index)));
    const auto series_constructor=builder.add(std::move(constructor));

    builder.owner=owner;
    builder.prefix="plotwpf.base_graph";
    auto getter=builder.routine("graph.get",series,{{Type::integer,"i"}});
    auto wrapper=builder.node(hir::ExprKind::class_construct,series);
    wrapper->local=series_constructor;
    wrapper->arguments.push_back(builder.data(getter.signature.parameters[0].local));
    wrapper->arguments.push_back(builder.read(getter.signature.parameters[1].local));
    getter.body.statements.push_back(builder.returned(std::move(wrapper)));
    const auto graph=builder.add(std::move(getter));
    binding.properties.push_back({owner,"graph",series,graph,{},{Type::integer},MemberAccess::public_member,false,"Graph"});

    builder.owner=series;
    builder.prefix="plotwpf.chart_series";
    for(bool sampled:{false,true}){
        auto parameters=sampled
            ? std::vector<std::pair<Type,std::string>>{{Type::real,"a"},{Type::real,"b"},{function,"f"}}
            : std::vector<std::pair<Type,std::string>>{{reals,"xx"},{reals,"yy"}};
        auto routine=builder.routine("changedata",Type::unit,std::move(parameters));
        const auto self=routine.signature.parameters[0].local;
        auto update=builder.node(hir::ExprKind::array_operation,Type::unit);
        update->operation_type=real_array;
        update->local=static_cast<std::size_t>(ArrayOperation::plot_change);
        append_coordinates(routine,*update,sampled);
        update->arguments.push_back(builder.data(self));
        update->arguments.push_back(member(self,Type::integer,1));
        routine.body.statements.push_back(builder.call(std::move(update)));
        binding.change_methods.push_back(builder.add(std::move(routine)));
    }

    auto color_getter=builder.routine("color.get",color,{});
    const auto target=color_getter.signature.parameters[0].local,record=color_getter.signature.result_local;
    const auto packed=builder.local(color_getter,Type::int64,"$argb");
    const auto series_ref=[&](std::size_t object){
        std::vector<NativeExpr> args;
        args.push_back(builder.data(object));
        args.push_back(member(object,Type::integer,1));
        return args;
    };
    color_getter.body.statements.push_back(builder.assign(builder.read(packed),
        builder.builtin("$plot_series_color",series_ref(target))));
    for(std::size_t channel=0;channel<4;++channel){
        std::vector<NativeExpr> args;
        args.push_back(builder.read(packed));
        args.push_back(builder.integer(static_cast<std::int32_t>(channel)));
        color_getter.body.statements.push_back(builder.assign(member(record,Type::byte,channel),
            builder.builtin("$graph_color_channel",std::move(args))));
    }
    color_getter.body.statements.push_back(builder.returned(builder.read(record)));
    const auto read_color=builder.add(std::move(color_getter));

    const auto series_property=[&](std::string name,std::string display,Type type,std::string_view builtin,
        std::optional<std::size_t> read={}){
        auto setter=builder.routine(name+".set",Type::unit,{{type,"value"}});
        auto args=series_ref(setter.signature.parameters[0].local);
        const auto slot=setter.signature.parameters[1].local;
        if(type==color)args.push_back(packed_color(slot));
        else if(type==marker_type)args.push_back(marker_ordinal(slot));
        else args.push_back(builder.read(slot));
        setter.body.statements.push_back(builder.call(builder.builtin(builtin,std::move(args))));
        const auto write=builder.add(std::move(setter));
        binding.properties.push_back({series,std::move(name),type,read,write,{},MemberAccess::public_member,false,std::move(display)});
    };
    series_property("color","Color",color,"$plot_set_color",read_color);
    series_property("thickness","Thickness",Type::real,"$plot_set_thickness");
    series_property("markertype","MarkerType",marker_type,"$plot_set_marker");
    return binding;
}

std::size_t add_graph_point_factory(hir::Module& module, Type point, SourceLocation at) {
    return add_graph_record_factory(module,point,at,"pnt",{{Type::real,"x"},{Type::real,"y"}});
}

std::size_t add_graph_vector_factory(hir::Module& module,Type vector,SourceLocation at){
    return add_graph_record_factory(module,vector,at,"vect",{{Type::real,"x"},{Type::real,"y"}});
}

std::size_t add_graph_point_offset(hir::Module& module,Type point,SourceLocation at){
    if(module.routines.size()>=256 || module.locals.size()+3>4096)
        throw Error("E_LIMIT",at,"GraphWPF point helper limit exceeded","Превышен лимит помощников для точек GraphWPF");
    NativeClassBuilder b{module,at,point,Type::invalid,Type::invalid,0,0};b.prefix="graphwpf.point";
    auto routine=b.routine("offset",Type::unit,{{Type::real,"offsetX"},{Type::real,"offsetY"}});
    routine.signature.parameters[0].by_reference=true;
    for(std::size_t axis=0;axis<2;++axis){
        const auto field=[&]{auto value=b.node(hir::ExprKind::field,Type::real);
            value->left=b.read(routine.signature.parameters[0].local);value->local=axis;return value;};
        routine.body.statements.push_back(b.assign(field(),b.binary("+",field(),
            b.read(routine.signature.parameters[axis+1].local),Type::real)));
    }
    return b.add(std::move(routine));
}

std::size_t add_graph_point_add_assign(hir::Module& module,Type point,Type vector,SourceLocation at){
    if(module.routines.size()>=256 || module.locals.size()+2>4096)
        throw Error("E_LIMIT",at,"GraphWPF point helper limit exceeded",
            "Превышен лимит помощников для точек GraphWPF");
    NativeClassBuilder b{module,at,point,Type::invalid,Type::invalid,0,0};b.prefix="graphwpf";
    auto routine=b.routine("point.add_assign",Type::unit,{{point,"p"},{vector,"v"}},false);
    routine.signature.parameters[0].by_reference=true;
    for(std::size_t axis=0;axis<2;++axis){
        const auto field=[&](std::size_t parameter){auto value=b.node(hir::ExprKind::field,Type::real);
            value->left=b.read(routine.signature.parameters[parameter].local);value->local=axis;return value;};
        routine.body.statements.push_back(b.assign(field(0),b.binary("+",field(0),field(1),Type::real)));
    }
    return b.add(std::move(routine));
}

std::array<std::size_t,2> add_graph_vector_mutators(hir::Module& module,Type vector,SourceLocation at){
    if(module.routines.size()+2>256 || module.locals.size()+4>4096)
        throw Error("E_LIMIT",at,"GraphWPF vector helper limit exceeded",
            "Превышен лимит помощников для векторов GraphWPF");
    NativeClassBuilder b{module,at,vector,Type::invalid,Type::invalid,0,0};b.prefix="graphwpf.vector";
    std::array<std::size_t,2> methods;
    for(std::size_t operation=0;operation<methods.size();++operation){
        auto routine=b.routine(operation ? "normalize" : "negate",Type::unit,{});
        routine.signature.parameters[0].by_reference=true;
        const auto self=routine.signature.parameters[0].local;
        const auto field=[&](std::size_t axis){auto value=b.node(hir::ExprKind::field,Type::real);
            value->left=b.read(self);value->local=axis;return value;};
        const auto args=[](NativeExpr value){std::vector<NativeExpr> values;values.push_back(std::move(value));return values;};
        if(!operation){
            for(std::size_t axis=0;axis<2;++axis){auto value=b.node(hir::ExprKind::unary,Type::real);
                value->operation="-";value->left=field(axis);
                routine.body.statements.push_back(b.assign(field(axis),std::move(value)));}
        }else{
            const auto maximum=b.local(routine,Type::real),reciprocal=b.local(routine,Type::real);
            routine.body.statements.push_back(b.assign(b.read(maximum),b.builtin("abs",args(field(0)))));
            hir::Stmt choose;choose.kind=hir::StmtKind::conditional;choose.location=at;
            choose.expression=b.binary(">",b.builtin("abs",args(field(1))),b.read(maximum),Type::boolean);
            choose.body=std::make_unique<hir::Stmt>(b.assign(b.read(maximum),b.builtin("abs",args(field(1)))));
            routine.body.statements.push_back(std::move(choose));
            routine.body.statements.push_back(b.assign(b.read(reciprocal),b.binary("/",b.literal(Type::real,1.0),b.read(maximum),Type::real)));
            for(std::size_t axis=0;axis<2;++axis)
                routine.body.statements.push_back(b.assign(field(axis),b.binary("*",field(axis),b.read(reciprocal),Type::real)));
            auto squared=b.binary("+",b.binary("*",field(0),field(0),Type::real),b.binary("*",field(1),field(1),Type::real),Type::real);
            routine.body.statements.push_back(b.assign(b.read(reciprocal),b.binary("/",b.literal(Type::real,1.0),b.builtin("sqrt",args(std::move(squared))),Type::real)));
            for(std::size_t axis=0;axis<2;++axis)
                routine.body.statements.push_back(b.assign(field(axis),b.binary("*",field(axis),b.read(reciprocal),Type::real)));
        }
        methods[operation]=b.add(std::move(routine));
    }
    return methods;
}

std::size_t add_graph_spatial_factory(hir::Module& module, Type type, SourceLocation at) {
    const auto& shape=module.types[static_cast<std::size_t>(type)-64];
    return add_graph_record_factory(module,type,at,shape.name,
        {{Type::real,"x"},{Type::real,"y"},{Type::real,"z"}},"graph3d",
        shape.name=="$graph3d_size" ? "$graph3d_dimension" : "");
}

std::size_t add_graph_material_factory(hir::Module& module, Type type, SourceLocation at) {
    return add_graph_record_factory(module,type,at,"diffuse_material",{{Type::int64,"argb"}},"graph3d");
}

std::size_t add_graph_solid_constructor(hir::Module& module, Type type, SourceLocation at) {
    const auto& name=module.types[static_cast<std::size_t>(type)-64].name;
    const bool ellipsoid=name=="$graph3d_sphere" || name=="$graph3d_ellipsoid";
    const bool cone=name=="$graph3d_cylinder" || name=="$graph3d_truncated_cone";
    const bool triangle=name=="$graph3d_triangle";
    if(module.routines.size()>=256 || module.locals.size()+(triangle ? 11 : cone ? 9 : 8)>4096)
        throw Error("E_LIMIT",at,"Graph3D solid constructor limit exceeded");
    NativeClassBuilder builder{module,at,type,Type::int64,Type::invalid,0,0};
    builder.prefix="graph3d";
    std::vector<std::pair<Type,std::string>> parameters{
        {Type::real,"x"},{Type::real,"y"},{Type::real,"z"},{Type::real,"length"},
        {Type::real,"width"},{Type::real,"height"}};
    if(triangle){
        parameters.clear();
        for(const auto name:{"x1","y1","z1","x2","y2","z2","x3","y3","z3"})
            parameters.emplace_back(Type::real,name);
    }
    if(cone)parameters.emplace_back(Type::boolean,"topcap");
    parameters.emplace_back(Type::int64,"argb");
    auto constructor=builder.routine(name,Type::unit,std::move(parameters));
    constructor.signature.constructor=true;
    std::vector<NativeExpr> args;
    for(std::size_t n=1;n<constructor.signature.parameters.size();++n)
        args.push_back(builder.read(constructor.signature.parameters[n].local));
    const auto builtin=triangle ? "$graph3d_add_triangle" : cone ? "$graph3d_add_cone" :
        ellipsoid ? "$graph3d_add_ellipsoid" : "$graph3d_add_box";
    constructor.body.statements.push_back(builder.assign(builder.data(constructor.signature.parameters[0].local),builder.builtin(
        builtin,std::move(args))));
    return builder.add(std::move(constructor));
}

GraphObjectBinding make_graph_triangle_binding(hir::Module& module,Type owner,Type point,SourceLocation at){
    if(module.routines.size()+7>256 || module.locals.size()+16>4096)
        throw Error("E_LIMIT",at,"Graph3D triangle member limit exceeded");
    GraphObjectBinding binding;
    NativeClassBuilder builder{module,at,owner,Type::int64,Type::invalid,0,0};
    builder.prefix="graph3d.triangle";
    const auto field=[&](std::size_t slot,std::size_t axis){
        auto value=builder.node(hir::ExprKind::field,Type::real);
        value->left=builder.read(slot);
        value->local=axis;
        return value;
    };
    const auto append_point=[&](std::vector<NativeExpr>& args,std::size_t slot){
        for(std::size_t axis=0;axis<3;++axis)args.push_back(field(slot,axis));
    };
    for(std::int32_t vertex=0;vertex<3;++vertex){
        const auto suffix=std::to_string(vertex+1);
        const auto name="p"+suffix;
        auto getter=builder.routine(name+".get",point,{});
        for(std::int32_t axis=0;axis<3;++axis){
            std::vector<NativeExpr> args;
            args.push_back(builder.data(getter.signature.parameters[0].local));
            args.push_back(builder.integer(vertex));
            args.push_back(builder.integer(axis));
            getter.body.statements.push_back(builder.assign(field(getter.signature.result_local,axis),
                builder.builtin("$graph3d_triangle_component",std::move(args))));
        }
        getter.body.statements.push_back(builder.returned(builder.read(getter.signature.result_local)));
        const auto read=builder.add(std::move(getter));
        auto setter=builder.routine(name+".set",Type::unit,{{point,"value"}});
        std::vector<NativeExpr> args;
        args.push_back(builder.data(setter.signature.parameters[0].local));
        args.push_back(builder.integer(vertex));
        append_point(args,setter.signature.parameters[1].local);
        setter.body.statements.push_back(builder.call(builder.builtin("$graph3d_set_triangle_point",std::move(args))));
        const auto write=builder.add(std::move(setter));
        binding.properties.push_back({owner,name,point,read,write,{},MemberAccess::public_member,false,"P"+suffix});
    }
    auto setter=builder.routine("setpoints",Type::unit,{{point,"p1"},{point,"p2"},{point,"p3"}});
    std::vector<NativeExpr> args;
    args.push_back(builder.data(setter.signature.parameters[0].local));
    for(std::size_t n=1;n<4;++n)append_point(args,setter.signature.parameters[n].local);
    setter.body.statements.push_back(builder.call(builder.builtin("$graph3d_set_triangle_points",std::move(args))));
    binding.methods.emplace_back("setpoints",builder.add(std::move(setter)));
    return binding;
}

GraphObjectBinding make_graph_object_binding(hir::Module& module,Type owner,Type point,Type vector,SourceLocation at){
    if(module.routines.size()+25>256 || module.locals.size()+71>4096)
        throw Error("E_LIMIT",at,"Graph3D object member limit exceeded");
    GraphObjectBinding binding;
    NativeClassBuilder builder{module,at,owner,Type::int64,Type::invalid,0,0};
    builder.prefix="graph3d.object";
    const auto field=[&](std::size_t object,std::size_t axis){
        auto value=builder.node(hir::ExprKind::field,Type::real);
        value->left=builder.read(object);
        value->local=axis;
        return value;
    };
    auto get_position=builder.routine("position.get",point,{});
    const auto self=get_position.signature.parameters[0].local;
    const auto result=get_position.signature.result_local;
    for(std::size_t axis=0;axis<3;++axis){
        std::vector<NativeExpr> args;
        args.push_back(builder.data(self));
        args.push_back(builder.integer(static_cast<std::int32_t>(axis)));
        get_position.body.statements.push_back(builder.assign(field(result,axis),
            builder.builtin("$graph3d_solid_position",std::move(args))));
    }
    get_position.body.statements.push_back(builder.returned(builder.read(result)));
    const auto getter=builder.add(std::move(get_position));

    const auto move=[&](std::string name,bool relative,Type position_type,Type result_type,bool local=false){
        const auto coordinates=position_type==Type::real;
        const auto displacement=local && relative;
        auto parameters=coordinates
            ? std::vector<std::pair<Type,std::string>>{{Type::real,displacement ? "dx" : "x"},
                {Type::real,displacement ? "dy" : "y"},{Type::real,displacement ? "dz" : "z"}}
            : std::vector<std::pair<Type,std::string>>{{position_type,local ? (relative ? "v" : "p") : "position"}};
        auto routine=builder.routine(std::move(name),result_type,std::move(parameters));
        const auto receiver=routine.signature.parameters[0].local;
        std::vector<NativeExpr> args;
        args.push_back(builder.data(receiver));
        for(std::size_t axis=0;axis<3;++axis)
            args.push_back(coordinates ? builder.read(routine.signature.parameters[axis+1].local)
                : field(routine.signature.parameters[1].local,axis));
        if(!local)args.push_back(builder.literal(Type::boolean,relative));
        routine.body.statements.push_back(builder.call(builder.builtin(
            local ? "$graph3d_move_local" : "$graph3d_move_solid",std::move(args))));
        if(result_type!=Type::unit)routine.body.statements.push_back(builder.returned(builder.read(receiver)));
        return builder.add(std::move(routine));
    };
    const auto setter=move("position.set",false,point,Type::unit);
    binding.properties.push_back({owner,"position",point,getter,setter,{},MemberAccess::public_member,false,"Position"});
    for(const auto signature:{Type::real,point})
        binding.methods.emplace_back("moveto",move("moveto",false,signature,owner));
    for(const auto signature:{Type::real,vector}){
        const auto id=move("moveby",true,signature,owner);
        binding.methods.emplace_back("moveby",id);
        binding.methods.emplace_back("moveon",id);
    }
    for(const auto signature:{Type::real,point})
        binding.methods.emplace_back("movetolocal",move("movetolocal",false,signature,Type::unit,true));
    for(const auto signature:{Type::real,vector})
        binding.methods.emplace_back("movebylocal",move("movebylocal",true,signature,Type::unit,true));
    constexpr std::string_view coordinates[]{"x","y","z"};
    constexpr std::string_view coordinate_labels[]{"X","Y","Z"};
    for(std::int32_t axis=0;axis<3;++axis){
        const std::string name(coordinates[axis]);
        auto read=builder.routine(name+".get",Type::real,{});
        std::vector<NativeExpr> get_args;
        get_args.push_back(builder.data(read.signature.parameters[0].local));
        get_args.push_back(builder.integer(axis));
        read.body.statements.push_back(builder.returned(builder.builtin("$graph3d_solid_position",std::move(get_args))));
        const auto read_id=builder.add(std::move(read));
        auto write=builder.routine(name+".set",Type::unit,{{Type::real,"value"}});
        std::vector<NativeExpr> set_args;
        set_args.push_back(builder.data(write.signature.parameters[0].local));
        set_args.push_back(builder.integer(axis));
        set_args.push_back(builder.read(write.signature.parameters[1].local));
        write.body.statements.push_back(builder.call(builder.builtin("$graph3d_set_component",std::move(set_args))));
        const auto write_id=builder.add(std::move(write));
        binding.properties.push_back({owner,name,Type::real,read_id,write_id,{},
            MemberAccess::public_member,false,std::string(coordinate_labels[axis])});
        auto method=builder.routine("moveby"+name,owner,{{Type::real,"d"+name}});
        const auto receiver=method.signature.parameters[0].local;
        std::vector<NativeExpr> move_args;
        move_args.push_back(builder.data(receiver));
        for(std::int32_t component=0;component<3;++component)
            move_args.push_back(component==axis ? builder.read(method.signature.parameters[1].local)
                : builder.literal(Type::real,0.0));
        move_args.push_back(builder.literal(Type::boolean,true));
        method.body.statements.push_back(builder.call(builder.builtin("$graph3d_move_solid",std::move(move_args))));
        method.body.statements.push_back(builder.returned(builder.read(receiver)));
        const auto id=builder.add(std::move(method));
        binding.methods.emplace_back("moveby"+name,id);
        binding.methods.emplace_back("moveon"+name,id);
    }
    for(bool around_point:{false,true}){
        const auto name=around_point ? "rotateat" : "rotate";
        std::vector<std::pair<Type,std::string>> parameters{{vector,"axis"},{Type::real,"angle"}};
        if(around_point)parameters.emplace_back(point,"center");
        auto routine=builder.routine(name,owner,std::move(parameters));
        const auto& inputs=routine.signature.parameters;
        std::vector<NativeExpr> args;
        args.push_back(builder.data(inputs[0].local));
        for(std::size_t component=0;component<3;++component)
            args.push_back(field(inputs[1].local,component));
        args.push_back(builder.read(inputs[2].local));
        if(around_point){
            for(std::size_t component=0;component<3;++component)
                args.push_back(field(inputs[3].local,component));
        }
        routine.body.statements.push_back(builder.call(builder.builtin(
            around_point ? "$graph3d_rotate_at" : "$graph3d_rotate_solid",std::move(args))));
        routine.body.statements.push_back(builder.returned(builder.read(inputs[0].local)));
        binding.methods.emplace_back(name,builder.add(std::move(routine)));
    }
    auto scale=builder.routine("scale",owner,{{Type::real,"f"}});
    const auto& scale_inputs=scale.signature.parameters;
    std::vector<NativeExpr> scale_args;
    scale_args.push_back(builder.data(scale_inputs[0].local));
    scale_args.push_back(builder.read(scale_inputs[1].local));
    scale.body.statements.push_back(builder.call(builder.builtin("$graph3d_scale_solid",std::move(scale_args))));
    scale.body.statements.push_back(builder.returned(builder.read(scale_inputs[0].local)));
    binding.methods.emplace_back("scale",builder.add(std::move(scale)));
    constexpr std::string_view axis_names[]{"localaxisx","localaxisy","localaxisz"};
    constexpr std::string_view axis_display[]{"LocalAxisX","LocalAxisY","LocalAxisZ"};
    for(std::size_t axis=0;axis<3;++axis){
        auto getter=builder.routine(std::string(axis_names[axis])+".get",vector,{});
        for(std::size_t component=0;component<3;++component){
            std::vector<NativeExpr> args;
            args.push_back(builder.data(getter.signature.parameters[0].local));
            args.push_back(builder.integer(static_cast<std::int32_t>(axis)));
            args.push_back(builder.integer(static_cast<std::int32_t>(component)));
            getter.body.statements.push_back(builder.assign(field(getter.signature.result_local,component),
                builder.builtin("$graph3d_local_axis",std::move(args))));
        }
        getter.body.statements.push_back(builder.returned(builder.read(getter.signature.result_local)));
        const auto read=builder.add(std::move(getter));
        binding.properties.push_back({owner,std::string(axis_names[axis]),vector,read,{},{},
            MemberAccess::public_member,false,std::string(axis_display[axis])});
    }
    return binding;
}

PropertyMetadata add_graph_visibility(hir::Module& module,Type owner,SourceLocation at){
    if(module.routines.size()+2>256 || module.locals.size()+4>4096)
        throw Error("E_LIMIT",at,"Graph3D visibility member limit exceeded");
    NativeClassBuilder builder{module,at,owner,Type::int64,Type::invalid,0,0};
    builder.prefix="graph3d.material_object";
    auto read=builder.routine("visible.get",Type::boolean,{});
    std::vector<NativeExpr> get_args;
    get_args.push_back(builder.data(read.signature.parameters[0].local));
    read.body.statements.push_back(builder.returned(builder.builtin("$graph3d_solid_visible",std::move(get_args))));
    const auto getter=builder.add(std::move(read));
    auto write=builder.routine("visible.set",Type::unit,{{Type::boolean,"value"}});
    std::vector<NativeExpr> set_args;
    set_args.push_back(builder.data(write.signature.parameters[0].local));
    set_args.push_back(builder.read(write.signature.parameters[1].local));
    write.body.statements.push_back(builder.call(builder.builtin("$graph3d_show_solid",std::move(set_args))));
    const auto setter=builder.add(std::move(write));
    return {owner,"visible",Type::boolean,getter,setter,{},MemberAccess::public_member,false,"Visible"};
}

std::vector<PropertyMetadata> make_graph_cone_properties(hir::Module& module,Type owner,bool cylinder,SourceLocation at){
    const auto count=cylinder ? 1U : 4U;
    if(module.routines.size()+2*count>256 || module.locals.size()+4*count>4096)
        throw Error("E_LIMIT",at,"Graph3D conical member limit exceeded");
    NativeClassBuilder builder{module,at,owner,Type::int64,Type::invalid,0,0};
    builder.prefix=cylinder ? "graph3d.cylinder" : "graph3d.truncated_cone";
    std::vector<PropertyMetadata> properties;
    const auto property=[&](std::string name,std::string display,std::optional<GraphConeMeasure> measure={}){
        const auto type=measure ? Type::real : Type::boolean;
        const auto arguments=[&](const hir::RoutineBody& routine){
            std::vector<NativeExpr> args;
            args.push_back(builder.data(routine.signature.parameters[0].local));
            if(measure)args.push_back(builder.integer(static_cast<std::int32_t>(*measure)));
            return args;
        };
        auto getter=builder.routine(name+".get",type,{});
        getter.body.statements.push_back(builder.returned(builder.builtin(
            measure ? "$graph3d_cone_measure" : "$graph3d_top_cap",arguments(getter))));
        const auto read=builder.add(std::move(getter));
        auto setter=builder.routine(name+".set",Type::unit,{{type,"value"}});
        auto update=arguments(setter);
        update.push_back(builder.read(setter.signature.parameters[1].local));
        setter.body.statements.push_back(builder.call(builder.builtin(
            measure ? "$graph3d_set_cone_measure" : "$graph3d_set_top_cap",std::move(update))));
        const auto write=builder.add(std::move(setter));
        properties.push_back({owner,std::move(name),type,read,write,{},MemberAccess::public_member,false,std::move(display)});
    };
    if(cylinder)property("radius","Radius",GraphConeMeasure::radius);
    else{
        property("height","Height",GraphConeMeasure::height);
        property("baseradius","BaseRadius",GraphConeMeasure::base_radius);
        property("topradius","TopRadius",GraphConeMeasure::top_radius);
        property("topcap","Topcap");
    }
    return properties;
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
