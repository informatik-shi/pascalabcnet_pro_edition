#include "drawing_point.hpp"
#include "native_class_builder.hpp"
#include "composite_format.hpp"
#include "number_format.hpp"
#include "diagnostics.hpp"
namespace abc {
std::uint32_t drawing_point_hash(const Aggregate& value){
    return static_cast<std::uint32_t>(std::get<std::int32_t>(value.items[0]->value))
        ^static_cast<std::uint32_t>(std::get<std::int32_t>(value.items[1]->value));
}
std::u16string drawing_point_text(const Aggregate& value,const NumberFormatSettings& format,SourceLocation at){
    auto x=format_number(value.items[0]->value,Type::integer,{},format,at);
    auto y=format_number(value.items[1]->value,Type::integer,{},format,at);
    if(x.size()+y.size()+7>1048576)throw runtime_error(RuntimeError::string_limit,at);
    return u"{X="+x+u",Y="+y+u"}";
}
DrawingPointBinding make_drawing_point_binding(hir::Module& module,Type owner,SourceLocation at){
    if(module.routines.size()+9>256 || module.locals.size()+32>4096)
        throw Error("E_LIMIT",at,"Drawing.Point helper limit exceeded","Превышен лимит помощников Drawing.Point");
    NativeClassBuilder b{module,at,owner,Type::invalid,Type::invalid,0,0};b.prefix="graphabc.point";
    DrawingPointBinding result{};
    const auto cast=[&](NativeExpr input,Type target){
        const auto catalog=stdlib::signatures();const auto found=std::find_if(catalog.begin(),catalog.end(),[&](const auto& entry){
            return entry.function==stdlib::Function::subrange_integer_cast && entry.result==target && entry.parameters==std::vector<Type>{input->type};});
        if(found==catalog.end())throw Error("E_HIR",at,"Missing Drawing.Point integer cast","Отсутствует целочисленное преобразование Drawing.Point");
        auto value=b.node(hir::ExprKind::call,target);value->local=static_cast<std::size_t>(found-catalog.begin());value->arguments.push_back(std::move(input));return value;
    };
    const auto field=[&](std::size_t self,unsigned axis){auto value=b.node(hir::ExprKind::field,Type::integer);value->left=b.read(self);value->local=axis;return value;};
    for(unsigned packed=0;packed<2;++packed){
        auto routine=b.routine(packed ? "packed" : "pnt",owner,packed ? std::vector<std::pair<Type,std::string>>{{Type::integer,"dw"}}
            : std::vector<std::pair<Type,std::string>>{{Type::integer,"x"},{Type::integer,"y"}},false);
        const auto local=b.local(routine,owner);
        for(unsigned axis=0;axis<2;++axis){auto value=b.read(routine.signature.parameters[packed ? 0 : axis].local);
            if(packed){if(axis)value=b.binary("shr",std::move(value),b.integer(16),Type::integer);
                auto widened=b.node(hir::ExprKind::convert,Type::integer);widened->left=cast(std::move(value),Type::smallint);value=std::move(widened);}
            routine.body.statements.push_back(b.assign(field(local,axis),std::move(value)));
        }
        routine.body.statements.push_back(b.returned(b.read(local)));
        const auto id=b.add(std::move(routine));if(packed)result.packed_factory=id;else result.factory=id;
    }
    for(unsigned axis=0;axis<2;++axis){
        const auto name=axis ? "y" : "x";
        auto get=b.routine(std::string(name)+".get",Type::integer,{});get.signature.parameters[0].by_reference=true;
        get.body.statements.push_back(b.returned(field(get.signature.parameters[0].local,axis)));const auto getter=b.add(std::move(get));
        auto set=b.routine(std::string(name)+".set",Type::unit,{{Type::integer,"value"}});set.signature.parameters[0].by_reference=true;
        set.body.statements.push_back(b.assign(field(set.signature.parameters[0].local,axis),b.read(set.signature.parameters[1].local)));
        result.properties.push_back({owner,name,Type::integer,getter,b.add(std::move(set)),{},MemberAccess::public_member,false,axis ? "Y" : "X"});
        result.properties.back().declaration_order=axis+1;
    }
    auto empty=b.routine("isempty",Type::boolean,{});empty.signature.parameters[0].by_reference=true;
    const auto self=empty.signature.parameters[0].local;
    empty.body.statements.push_back(b.returned(b.binary("and",b.binary("=",field(self,0),b.integer(0),Type::boolean),
        b.binary("=",field(self,1),b.integer(0),Type::boolean),Type::boolean)));
    result.properties.push_back({owner,"isempty",Type::boolean,b.add(std::move(empty)),{},{},MemberAccess::public_member,false,"IsEmpty"});
    result.properties.back().declaration_order=0;
    for(unsigned point=0;point<2;++point){
        auto offset=b.routine("offset",Type::unit,point ? std::vector<std::pair<Type,std::string>>{{owner,"p"}}
            : std::vector<std::pair<Type,std::string>>{{Type::integer,"dx"},{Type::integer,"dy"}});
        offset.signature.parameters[0].by_reference=true;const auto self=offset.signature.parameters[0].local;
        for(unsigned axis=0;axis<2;++axis){auto amount=point ? field(offset.signature.parameters[1].local,axis) : b.read(offset.signature.parameters[1+axis].local);
            auto left=b.node(hir::ExprKind::convert,Type::int64);left->left=field(self,axis);
            auto right=b.node(hir::ExprKind::convert,Type::int64);right->left=std::move(amount);
            offset.body.statements.push_back(b.assign(field(self,axis),cast(b.binary("+",std::move(left),std::move(right),Type::int64),Type::integer)));}
        result.methods.push_back({"offset",b.add(std::move(offset))});
    }
    return result;
}
}
