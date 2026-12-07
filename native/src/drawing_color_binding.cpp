#include "drawing_color_binding.hpp"
#include "native_class_builder.hpp"

namespace abc {
std::size_t add_drawing_color_factory(hir::Module& module,Type color,std::size_t argb_constructor,unsigned arity,SourceLocation at){
    if(arity<1 || arity>4)throw Error("E_HIR",at,"Invalid Color factory signature","Неверная сигнатура фабрики Color");
    std::vector<std::pair<Type,std::string>> parameters;
    if(arity==1)parameters.push_back({Type::integer,"argb"});
    else if(arity==2)parameters={{Type::integer,"alpha"},{color,"baseColor"}};
    else{
        if(arity==4)parameters.push_back({Type::integer,"alpha"});
        for(const auto name:{"red","green","blue"})parameters.push_back({Type::integer,name});
    }
    if(module.routines.size()>=256 || module.locals.size()+parameters.size()+1>4096)
        throw Error("E_LIMIT",at,"Color factory helper limit exceeded","Превышен лимит помощников фабрики Color");
    NativeClassBuilder b{module,at,color,Type::invalid,Type::invalid,0,0};b.prefix="graphabc.color";
    auto routine=b.routine("fromargb",color,parameters,false);
    auto call=b.node(hir::ExprKind::user_call,color);call->local=argb_constructor;
    const auto checked=[&](NativeExpr value,unsigned channel){
        std::vector<NativeExpr> args;args.push_back(std::move(value));args.push_back(b.integer(channel));
        return b.builtin("$drawing_color_channel",std::move(args));
    };
    for(unsigned channel=0;channel<4;++channel){
        NativeExpr value;
        if(arity==1){
            value=b.binary("shr",b.read(routine.signature.parameters[0].local),b.integer(24-channel*8),Type::integer);
            value=checked(b.binary("and",std::move(value),b.integer(255),Type::integer),channel);
        }else if(arity==2 && channel){
            value=b.node(hir::ExprKind::field,Type::byte);value->local=channel;value->left=b.read(routine.signature.parameters[1].local);
        }else if(arity==3 && !channel)value=b.literal(Type::byte,std::uint8_t{255});
        else value=checked(b.read(routine.signature.parameters[arity==3 ? channel-1 : channel].local),channel);
        call->arguments.push_back(std::move(value));
    }
    routine.body.statements.push_back(b.returned(std::move(call)));
    return b.add(std::move(routine));
}
}
