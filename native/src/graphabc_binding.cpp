#include "graphabc_binding.hpp"
#include "native_class_builder.hpp"

namespace abc {
std::size_t add_graphabc_routine(hir::Module& module,Type color,std::string name,bool clear_color,
    std::size_t pack_color,std::size_t unpack_color,SourceLocation at){
    std::vector<std::pair<Type,std::string>> parameters;Type result=Type::unit;
    if(name=="setpixel" || name=="putpixel" || name=="getpixel" || name=="$wpf_setpixel"){
        const auto coordinate=name=="$wpf_setpixel" ? Type::real : Type::integer;
        parameters={{coordinate,"x"},{coordinate,"y"}};
        if(name=="getpixel")result=color;else parameters.push_back({color,"c"});
    }else if(name=="clearwindow"){if(clear_color)parameters.push_back({color,"c"});}
    else if(name=="savewindow")parameters.push_back({Type::string,"fname"});
    else if(name=="setwindowtitle" || name=="setwindowcaption")parameters.push_back({Type::string,"s"});
    else if(name=="windowcaption" || name=="windowtitle")result=Type::string;
    else if(name=="windowwidth" || name=="windowheight" || name=="screenwidth" || name=="screenheight")result=Type::integer;
    else if(name!="closewindow")throw Error("E_HIR",at,"Unknown native GraphABC routine","Неизвестная нативная процедура GraphABC");
    if(module.routines.size()>=256 || module.locals.size()+parameters.size()+1>4096)
        throw Error("E_LIMIT",at,"GraphABC helper limit exceeded","Превышен лимит помощников GraphABC");
    NativeClassBuilder b{module,at,color,Type::invalid,Type::invalid,0,0};b.prefix="graphabc";
    auto routine=b.routine(name,result,parameters,false);
    const auto packed=[&](NativeExpr color_value){auto call=b.node(hir::ExprKind::user_call,Type::integer);call->local=pack_color;
        call->arguments.push_back(std::move(color_value));return call;};
    std::vector<NativeExpr> args;NativeExpr call;
    if(name=="setpixel" || name=="putpixel" || name=="$wpf_setpixel"){
        args.push_back(b.read(routine.signature.parameters[0].local));args.push_back(b.read(routine.signature.parameters[1].local));
        if(name=="$wpf_setpixel"){
            auto value=b.node(hir::ExprKind::user_call,Type::int64);value->local=pack_color;
            value->arguments.push_back(b.read(routine.signature.parameters[2].local));args.push_back(std::move(value));
        }else args.push_back(packed(b.read(routine.signature.parameters[2].local)));
        call=b.builtin(name=="$wpf_setpixel" ? "$graph_pixel" : "$graphabc_set_pixel",std::move(args));
    }else if(name=="getpixel"){
        for(const auto& parameter:routine.signature.parameters)args.push_back(b.read(parameter.local));
        call=b.node(hir::ExprKind::user_call,color);call->local=unpack_color;call->arguments.push_back(b.builtin("$graphabc_get_pixel",std::move(args)));
    }else if(name=="clearwindow"){
        args.push_back(clear_color ? packed(b.read(routine.signature.parameters[0].local)) : b.integer(-1));
        call=b.builtin("$graphabc_clear",std::move(args));
    }else if(name=="savewindow"){
        args.push_back(b.read(routine.signature.parameters[0].local));call=b.builtin("$graphabc_save",std::move(args));
    }else if(name=="setwindowtitle" || name=="setwindowcaption"){
        args.push_back(b.read(routine.signature.parameters[0].local));call=b.builtin("$graphabc_set_caption",std::move(args));
    }else{
        const auto builtin=name=="windowwidth" ? "$graphabc_width" : name=="windowheight" ? "$graphabc_height"
            : (name=="windowcaption" || name=="windowtitle") ? "$graphabc_caption" : name=="screenwidth" ? "$graphabc_screen_width"
            : name=="screenheight" ? "$graphabc_screen_height" : "$graphabc_close";
        call=b.builtin(builtin);
    }
    routine.body.statements.push_back(result==Type::unit ? b.call(std::move(call)) : b.returned(std::move(call)));
    return b.add(std::move(routine));
}
}
