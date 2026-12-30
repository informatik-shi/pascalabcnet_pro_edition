#include "graphabc_binding.hpp"
#include "graphabc_path.hpp"
#include "graphabc_window.hpp"
#include "native_class_builder.hpp"

namespace abc {
std::size_t add_graphabc_path(hir::Module& module,Type array,std::size_t path,bool variadic,SourceLocation at){
    if(module.routines.size()>=256 || module.locals.size()>=4096)
        throw Error("E_LIMIT",at,"GraphABC helper limit exceeded","Превышен лимит помощников GraphABC");
    NativeClassBuilder b{module,at,Type::invalid,Type::invalid,Type::invalid,0,0};
    b.prefix="graphabc";
    auto routine=b.routine(std::string(graphabc_paths[path].name),Type::unit,{{array,"points"}},false);
    auto& parameter=routine.signature.parameters.front();
    parameter.variadic=variadic;
    auto call=b.node(hir::ExprKind::array_operation,Type::unit);
    call->operation_type=array;
    call->local=static_cast<std::size_t>(ArrayOperation::graphabc_path);
    call->arguments.push_back(b.read(parameter.local));
    call->arguments.push_back(b.integer(static_cast<std::int32_t>(path)));
    routine.body.statements.push_back(b.call(std::move(call)));
    return b.add(std::move(routine));
}

std::size_t add_graphabc_routine(hir::Module& module,Type color,Type point,std::string name,bool color_argument,bool point_arguments,
    std::size_t pack_color,std::size_t unpack_color,SourceLocation at){
    std::vector<std::pair<Type,std::string>> parameters;Type result=Type::unit;
    if(name=="setpixel" || name=="putpixel" || name=="getpixel" || name=="$wpf_setpixel"){
        const auto coordinate=name=="$wpf_setpixel" ? Type::real : Type::integer;
        parameters={{coordinate,"x"},{coordinate,"y"}};
        if(name=="getpixel")result=color;else parameters.push_back({color,"c"});
    }else if(name=="clearwindow"){if(color_argument)parameters.push_back({color,"c"});}
    else if(name=="savewindow" || name=="loadwindow" || name=="fillwindow")parameters.push_back({Type::string,"fname"});
    else if(name=="setwindowsize")parameters={{Type::integer,"w"},{Type::integer,"h"}};
    else if(name=="setwindowwidth" || name=="setwindowheight")parameters.push_back({Type::integer,name=="setwindowwidth" ? "w" : "h"});
    else if(name=="windowcenter")result=point;
    else if(name=="graphboxwidth" || name=="graphboxheight" || name=="graphboxleft" || name=="graphboxtop")result=Type::integer;
    else if(name=="setwindowtitle" || name=="setwindowcaption")parameters.push_back({Type::string,"s"});
    else if(name=="windowcaption" || name=="windowtitle")result=Type::string;
    else if(name=="windowwidth" || name=="windowheight" || name=="screenwidth" || name=="screenheight")result=Type::integer;
    else if(name=="pencolor")result=color;
    else if(name=="setpencolor")parameters.push_back({color,"c"});
    else if(name=="brushcolor")result=color;
    else if(name=="setbrushcolor")parameters.push_back({color,"c"});
    else if(name=="floodfill")parameters={{Type::integer,"x"},{Type::integer,"y"},{color,"c"}};
    else if(name=="penwidth" || name=="penx" || name=="peny")result=Type::integer;
    else if(name=="setpenwidth")parameters.push_back({Type::integer,"width"});
    else if(name=="moveto" || name=="moverel")parameters={{Type::integer,"x"},{Type::integer,"y"}};
    else if(name=="lineto" || name=="linerel"){
        parameters={{Type::integer,"x"},{Type::integer,"y"}};
        if(color_argument)parameters.push_back({color,"c"});
    }
    else if(name=="line"){
        parameters=point_arguments ? std::vector<std::pair<Type,std::string>>{{point,"p1"},{point,"p2"}}
            : std::vector<std::pair<Type,std::string>>{{Type::integer,"x1"},{Type::integer,"y1"},{Type::integer,"x2"},{Type::integer,"y2"}};
        if(color_argument)parameters.push_back({color,"c"});
    }
    else if(name=="drawrectangle" || name=="drawellipse" || name=="rectangle" || name=="ellipse")
        parameters={{Type::integer,"x1"},{Type::integer,"y1"},{Type::integer,"x2"},{Type::integer,"y2"}};
    else if(name=="drawcircle" || name=="circle")parameters={{Type::integer,"x"},{Type::integer,"y"},{Type::integer,"r"}};
    else if(name=="fillrectangle" || name=="fillrect" || name=="fillellipse")
        parameters={{Type::integer,"x1"},{Type::integer,"y1"},{Type::integer,"x2"},{Type::integer,"y2"}};
    else if(name=="fillcircle")parameters={{Type::integer,"x"},{Type::integer,"y"},{Type::integer,"r"}};
    else if(name=="arc" || name=="fillpie" || name=="drawpie" || name=="pie")
        parameters={{Type::integer,"x"},{Type::integer,"y"},{Type::integer,"r"},{Type::integer,"a1"},{Type::integer,"a2"}};
    else if(name=="drawroundrect" || name=="fillroundrect" || name=="roundrect")
        parameters={{Type::integer,"x1"},{Type::integer,"y1"},{Type::integer,"x2"},{Type::integer,"y2"},
            {Type::integer,"w"},{Type::integer,"h"}};
    else if(name=="smoothingison")result=Type::boolean;
    else if(name=="setsmoothing")parameters.push_back({Type::boolean,"value"});
    else if(name=="setsmoothingon" || name=="setsmoothingoff"){}
    else if(name=="$wpf_moveto" || name=="$wpf_moverel")parameters={{Type::real,"x"},{Type::real,"y"}};
    else if(name!="closewindow" && !graphabc_window_action(name))throw Error("E_HIR",at,"Unknown native GraphABC routine","Неизвестная нативная процедура GraphABC");
    if(module.routines.size()>=256 || module.locals.size()+parameters.size()+1>4096)
        throw Error("E_LIMIT",at,"GraphABC helper limit exceeded","Превышен лимит помощников GraphABC");
    NativeClassBuilder b{module,at,color,Type::invalid,Type::invalid,0,0};b.prefix="graphabc";
    auto routine=b.routine(name,result,parameters,false);
    const auto packed=[&](NativeExpr color_value){auto call=b.node(hir::ExprKind::user_call,Type::integer);call->local=pack_color;
        call->arguments.push_back(std::move(color_value));return call;};
    std::vector<NativeExpr> args;NativeExpr call;
    if(name=="setpixel" || name=="putpixel" || name=="floodfill" || name=="$wpf_setpixel"){
        args.push_back(b.read(routine.signature.parameters[0].local));args.push_back(b.read(routine.signature.parameters[1].local));
        if(name=="$wpf_setpixel"){
            auto value=b.node(hir::ExprKind::user_call,Type::int64);value->local=pack_color;
            value->arguments.push_back(b.read(routine.signature.parameters[2].local));args.push_back(std::move(value));
        }else args.push_back(packed(b.read(routine.signature.parameters[2].local)));
        call=b.builtin(name=="$wpf_setpixel" ? "$graph_pixel"
            : name=="floodfill" ? "$graphabc_flood_fill" : "$graphabc_set_pixel",std::move(args));
    }else if(name=="getpixel"){
        for(const auto& parameter:routine.signature.parameters)args.push_back(b.read(parameter.local));
        call=b.node(hir::ExprKind::user_call,color);call->local=unpack_color;call->arguments.push_back(b.builtin("$graphabc_get_pixel",std::move(args)));
    }else if(name=="clearwindow"){
        args.push_back(color_argument ? packed(b.read(routine.signature.parameters[0].local)) : b.integer(-1));
        call=b.builtin("$graphabc_clear",std::move(args));
    }else if(name=="savewindow" || name=="loadwindow" || name=="fillwindow"){
        args.push_back(b.read(routine.signature.parameters[0].local));
        call=b.builtin(name=="savewindow" ? "$graphabc_save" : name=="loadwindow" ? "$graphabc_load" : "$graphabc_tile",std::move(args));
    }else if(name=="setwindowsize" || name=="setwindowwidth" || name=="setwindowheight"){
        args.push_back(name=="setwindowheight" ? b.builtin("$graphabc_width") : b.read(routine.signature.parameters.front().local));
        args.push_back(name=="setwindowwidth" ? b.builtin("$graphabc_height") : b.read(routine.signature.parameters.back().local));
        call=b.builtin("$graphabc_resize",std::move(args));
    }else if(const auto* action=graphabc_window_action(name)){
        call=b.builtin(action->builtin);
    }else if(name=="windowcenter"){
        const auto output=routine.signature.result_local;
        for(unsigned axis=0;axis<2;++axis){
            auto field=b.node(hir::ExprKind::field,Type::integer);
            field->left=b.read(output);field->local=axis;
            routine.body.statements.push_back(b.assign(std::move(field),b.builtin(axis==0 ? "$graphabc_center_x" : "$graphabc_center_y")));
        }
        call=b.read(output);
    }else if(name=="graphboxleft" || name=="graphboxtop"){
        call=b.integer(0);
    }else if(name=="setwindowtitle" || name=="setwindowcaption"){
        args.push_back(b.read(routine.signature.parameters[0].local));call=b.builtin("$graphabc_set_caption",std::move(args));
    }else if(name=="pencolor" || name=="brushcolor"){
        const auto output=routine.signature.result_local;
        const auto brush=name=="brushcolor";
        auto value=b.node(hir::ExprKind::user_call,color);value->local=unpack_color;
        value->arguments.push_back(b.builtin(brush ? "$graphabc_brush_argb" : "$graphabc_pen_argb"));
        routine.body.statements.push_back(b.assign(b.read(output),std::move(value)));
        for(unsigned field=4;field<6;++field){auto target=b.node(hir::ExprKind::field,field==4 ? Type::integer : Type::string);target->left=b.read(output);target->local=field;
            routine.body.statements.push_back(b.assign(std::move(target),b.builtin(field==4
                ? (brush ? "$graphabc_brush_flags" : "$graphabc_pen_flags")
                : (brush ? "$graphabc_brush_name" : "$graphabc_pen_name"))));}
        call=b.read(output);
    }else if(name=="setpencolor" || name=="setbrushcolor"){
        const auto self=routine.signature.parameters[0].local;args.push_back(packed(b.read(self)));
        for(unsigned field=4;field<6;++field){auto value=b.node(hir::ExprKind::field,field==4 ? Type::integer : Type::string);value->left=b.read(self);value->local=field;args.push_back(std::move(value));}
        call=b.builtin(name=="setbrushcolor" ? "$graphabc_set_brush_color" : "$graphabc_set_pen_color",std::move(args));
    }else if(name=="penwidth"){
        args.push_back(b.builtin("$graphabc_pen_width"));call=b.builtin("round",std::move(args));
    }else if(name=="penx" || name=="peny" || name=="smoothingison"){
        call=b.builtin(name=="penx" ? "$graphabc_pen_x" : name=="peny" ? "$graphabc_pen_y" : "$graphabc_smoothing");
    }else if(name=="setsmoothing" || name=="setsmoothingon" || name=="setsmoothingoff"){
        args.push_back(name=="setsmoothing" ? b.read(routine.signature.parameters[0].local) : b.literal(Type::boolean,name=="setsmoothingon"));
        call=b.builtin("$graphabc_set_smoothing",std::move(args));
    }else if(name=="setpenwidth" || name=="moveto" || name=="moverel"){
        for(const auto& parameter:routine.signature.parameters)args.push_back(b.read(parameter.local));
        call=b.builtin(name=="setpenwidth" ? "$graphabc_set_pen_width" : name=="moveto" ? "$graphabc_move_to" : "$graphabc_move_rel",std::move(args));
    }else if(name=="lineto" || name=="linerel"){
        args.push_back(b.read(routine.signature.parameters[0].local));
        args.push_back(b.read(routine.signature.parameters[1].local));
        if(color_argument)args.push_back(packed(b.read(routine.signature.parameters[2].local)));
        call=b.builtin(name=="lineto" ? (color_argument ? "$graphabc_line_to_color" : "$graphabc_line_to_pen")
            : (color_argument ? "$graphabc_line_rel_color" : "$graphabc_line_rel_pen"),std::move(args));
    }else if(name=="line"){
        if(point_arguments){
            for(unsigned parameter=0;parameter<2;++parameter)for(unsigned axis=0;axis<2;++axis){
                auto field=b.node(hir::ExprKind::field,Type::integer);
                field->left=b.read(routine.signature.parameters[parameter].local);field->local=axis;args.push_back(std::move(field));
            }
        }else for(unsigned parameter=0;parameter<4;++parameter)args.push_back(b.read(routine.signature.parameters[parameter].local));
        if(color_argument)args.push_back(packed(b.read(routine.signature.parameters[point_arguments ? 2 : 4].local)));
        call=b.builtin(color_argument ? "$graphabc_line_color" : "$graphabc_line_pen",std::move(args));
    }else if(name=="drawrectangle" || name=="drawellipse" || name=="drawcircle"
        || name=="rectangle" || name=="ellipse" || name=="circle"){
        for(const auto& parameter:routine.signature.parameters)args.push_back(b.read(parameter.local));
        call=b.builtin(name=="drawrectangle" ? "$graphabc_draw_rectangle"
            : name=="drawellipse" ? "$graphabc_draw_ellipse" : name=="drawcircle" ? "$graphabc_draw_circle"
            : name=="rectangle" ? "$graphabc_rectangle" : name=="ellipse" ? "$graphabc_ellipse" : "$graphabc_circle",std::move(args));
    }else if(name=="fillrectangle" || name=="fillrect" || name=="fillellipse" || name=="fillcircle"){
        for(const auto& parameter:routine.signature.parameters)args.push_back(b.read(parameter.local));
        call=b.builtin(name=="fillcircle" ? "$graphabc_fill_circle"
            : name=="fillellipse" ? "$graphabc_fill_ellipse" : "$graphabc_fill_rectangle",std::move(args));
    }else if(name=="arc" || name=="fillpie" || name=="drawpie" || name=="pie"){
        for(const auto& parameter:routine.signature.parameters)args.push_back(b.read(parameter.local));
        call=b.builtin(name=="arc" ? "$graphabc_arc" : name=="fillpie" ? "$graphabc_fill_pie"
            : name=="drawpie" ? "$graphabc_draw_pie" : "$graphabc_pie",std::move(args));
    }else if(name=="drawroundrect" || name=="fillroundrect" || name=="roundrect"){
        for(const auto& parameter:routine.signature.parameters)args.push_back(b.read(parameter.local));
        call=b.builtin(name=="drawroundrect" ? "$graphabc_draw_round_rect"
            : name=="fillroundrect" ? "$graphabc_fill_round_rect" : "$graphabc_round_rect",std::move(args));
    }else if(name=="$wpf_moveto" || name=="$wpf_moverel"){
        for(const auto& parameter:routine.signature.parameters)args.push_back(b.read(parameter.local));args.push_back(b.integer(name=="$wpf_moverel" ? 1 : 0));
        call=b.builtin("$graph_pen_motion",std::move(args));
    }else{
        const auto builtin=(name=="windowwidth" || name=="graphboxwidth") ? "$graphabc_width"
            : (name=="windowheight" || name=="graphboxheight") ? "$graphabc_height"
            : (name=="windowcaption" || name=="windowtitle") ? "$graphabc_caption" : name=="screenwidth" ? "$graphabc_screen_width"
            : name=="screenheight" ? "$graphabc_screen_height" : "$graphabc_close";
        call=b.builtin(builtin);
    }
    routine.body.statements.push_back(result==Type::unit ? b.call(std::move(call)) : b.returned(std::move(call)));
    return b.add(std::move(routine));
}
}
