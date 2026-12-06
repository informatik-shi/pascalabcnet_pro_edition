#include "confusion_format_binding.hpp"
#include "native_class_builder.hpp"

namespace abc {
void append_confusion_format_binding(hir::Module& module,ClassLibraryBinding& binding,ConfusionLibraryTypes types,std::size_t display_id,SourceLocation at){
    const auto owner=binding.owner;NativeClassBuilder b{module,at,owner,types.matrix,types.builder,0,0};b.prefix="confusionmatrix";
    using Expr=NativeExpr;using Statements=std::vector<hir::Stmt>;
    const auto args=[](auto... items){std::vector<Expr> out;(out.push_back(std::move(items)),...);return out;};
    const auto list=[](auto... items){Statements out;(out.push_back(std::move(items)),...);return out;};
    const auto block=[&](Statements statements){hir::Stmt out;out.location=at;out.statements=std::move(statements);return out;};
    const auto when=[&](Expr condition,Statements body){hir::Stmt out;out.kind=hir::StmtKind::conditional;out.location=at;out.expression=std::move(condition);out.body=std::make_unique<hir::Stmt>(block(std::move(body)));return out;};
    const auto iterate=[&](std::size_t index,Expr start,Expr end,Statements body){body.push_back(b.assign(b.read(index),b.binary("+",b.read(index),b.integer(1),Type::integer)));return block(list(b.assign(b.read(index),std::move(start)),b.loop(index,std::move(end),std::move(body))));};
    const auto loop=[&](std::size_t index,Expr end,Statements body){return iterate(index,b.integer(0),std::move(end),std::move(body));};
    const auto call=[&](std::size_t id,Type type,auto... values){auto out=b.node(hir::ExprKind::user_call,type);out->local=id;out->arguments=args(std::move(values)...);return out;};
    const auto field=[&](std::size_t self,std::size_t slot,Type type){auto out=b.node(hir::ExprKind::field,type);out->left=b.read(self);out->local=slot;return out;};
    const auto allocate=[&](Type type,auto... counts){auto out=b.node(hir::ExprKind::array_new,type);out->arguments=args(std::move(counts)...);return out;};
    const auto item=[&](std::size_t values,Expr position,Type type){auto out=b.index(b.read(values),std::move(position));out->type=type;return out;};
    const auto cell=[&](std::size_t matrix,Expr row,Expr column){auto out=item(matrix,std::move(row),Type::real);out->arguments=args(std::move(column));return out;};
    const auto real=[&](Expr value){auto out=b.node(hir::ExprKind::convert,Type::real);out->left=std::move(value);return out;};
    const auto number=[&](double value){return b.literal(Type::real,value);};
    const auto mode=[&](int value){return b.literal(types.normalization,EnumValue{types.normalization,value});};
    const auto scalar=[&](Expr value,Expr format){auto out=b.node(hir::ExprKind::encoding_call,Type::string);out->operation_type=types.builder;out->local=static_cast<unsigned>(StringBuilderMethod::scalar_text)|(static_cast<std::size_t>(value->type)<<8U);out->arguments=args(std::move(value),std::move(format));return out;};
    const auto spaces=[&](Expr width){return b.builtin("stringofchar",args(b.literal(Type::character,u' '),std::move(width)));};
    const auto append_line=[&](std::size_t builder){return b.call(b.resource(StringBuilderMethod::append_line,args(b.read(builder))));};

    auto center=b.routine("center",Type::string,{{Type::string,"s"},{Type::integer,"w"}},false);
    const auto text=center.signature.parameters[0].local,width=center.signature.parameters[1].local,left=b.local(center,Type::integer),right=b.local(center,Type::integer);
    center.body.statements.push_back(when(b.binary(">=",b.builtin("length",args(b.read(text))),b.read(width),Type::boolean),list(b.returned(b.read(text)))));
    center.body.statements.push_back(b.assign(b.read(left),b.binary("div",b.binary("-",b.read(width),b.builtin("length",args(b.read(text))),Type::integer),b.integer(2),Type::integer)));
    center.body.statements.push_back(b.assign(b.read(right),b.binary("-",b.binary("-",b.read(width),b.builtin("length",args(b.read(text))),Type::integer),b.read(left),Type::integer)));
    center.body.statements.push_back(b.returned(b.binary("+",b.binary("+",spaces(b.read(left)),b.read(text),Type::string),spaces(b.read(right)),Type::string)));const auto center_id=b.add(std::move(center));
    auto value_text=b.routine("value.text",Type::string,{{Type::real,"v"},{types.normalization,"normalize"}},false);
    const auto value=value_text.signature.parameters[0].local,normalization=value_text.signature.parameters[1].local;
    value_text.body.statements.push_back(when(b.binary("=",b.read(normalization),mode(0),Type::boolean),list(b.returned(scalar(b.builtin("round",args(b.read(value))),b.literal(Type::string,NilString{}))))));
    value_text.body.statements.push_back(b.returned(b.binary("+",scalar(b.binary("*",b.read(value),number(100),Type::real),b.text(u"F1")),b.text(u"%"),Type::string)));const auto value_id=b.add(std::move(value_text));

    auto format=b.routine("tostring.options",Type::string,{{types.normalization,"normalize"},{Type::boolean,"sortClassNames"}});
    format.signature.parameters[1].reflected_default=std::make_shared<const Value>(EnumValue{types.normalization,0});format.signature.parameters[2].reflected_default=std::make_shared<const Value>(false);
    const auto self=format.signature.parameters[0].local,normalize=format.signature.parameters[1].local,sorted=format.signature.parameters[2].local;
    const auto count=b.local(format,Type::integer),matrix=b.local(format,types.real_matrix),names=b.local(format,types.strings),name_width=b.local(format,Type::integer),cell_width=b.local(format,Type::integer);
    const auto i=b.local(format,Type::integer),j=b.local(format,Type::integer),sum=b.local(format,Type::real),indices=b.local(format,types.indices),temporary=b.local(format,Type::integer);
    const auto ordered_names=b.local(format,types.strings),ordered_matrix=b.local(format,types.real_matrix),buffer=b.local(format,types.builder),final_text=b.local(format,Type::string),cell_text=b.local(format,Type::string);
    const auto named=[&](Expr index){return item(names,std::move(index),Type::string);};const auto order=[&](Expr index){return item(indices,std::move(index),Type::integer);};
    format.body.statements.push_back(b.assign(b.read(count),field(self,1,Type::integer)));
    format.body.statements.push_back(b.assign(b.read(matrix),allocate(types.real_matrix,b.read(count),b.read(count))));format.body.statements.push_back(b.assign(b.read(names),allocate(types.strings,b.read(count))));
    format.body.statements.push_back(b.assign(b.read(name_width),b.builtin("length",args(b.text(u"Реально ↓")))));
    auto source=b.index(b.data(self),b.read(i));source->type=Type::integer;source->arguments=args(b.read(j));
    format.body.statements.push_back(loop(i,b.read(count),list(loop(j,b.read(count),list(b.assign(cell(matrix,b.read(i),b.read(j)),real(std::move(source))))),b.assign(named(b.read(i)),call(display_id,Type::string,b.read(self),b.read(i))),when(b.binary(">",b.builtin("length",args(named(b.read(i)))),b.read(name_width),Type::boolean),list(b.assign(b.read(name_width),b.builtin("length",args(named(b.read(i))))))))));
    format.body.statements.push_back(when(b.binary("=",b.read(normalize),mode(1),Type::boolean),list(loop(i,b.read(count),list(
        b.assign(b.read(sum),number(0)),loop(j,b.read(count),list(b.assign(b.read(sum),b.binary("+",b.read(sum),cell(matrix,b.read(i),b.read(j)),Type::real)))),
        when(b.binary("<>",b.read(sum),number(0),Type::boolean),list(loop(j,b.read(count),list(b.assign(cell(matrix,b.read(i),b.read(j)),b.binary("/",cell(matrix,b.read(i),b.read(j)),b.read(sum),Type::real)))))))))));
    format.body.statements.push_back(when(b.binary("=",b.read(normalize),mode(2),Type::boolean),list(b.assign(b.read(sum),number(0)),loop(i,b.read(count),list(loop(j,b.read(count),list(b.assign(b.read(sum),b.binary("+",b.read(sum),cell(matrix,b.read(i),b.read(j)),Type::real)))))),when(b.binary("<>",b.read(sum),number(0),Type::boolean),list(loop(i,b.read(count),list(loop(j,b.read(count),list(b.assign(cell(matrix,b.read(i),b.read(j)),b.binary("/",cell(matrix,b.read(i),b.read(j)),b.read(sum),Type::real)))))))))));
    auto compare=b.node(hir::ExprKind::comparable_call,Type::integer);compare->operation_type=Type::string;compare->local=static_cast<unsigned>(ComparableMethod::compare_to);compare->arguments=args(named(order(b.read(i))),named(order(b.read(j))));
    format.body.statements.push_back(when(b.read(sorted),list(
        b.assign(b.read(indices),allocate(types.indices,b.read(count))),loop(i,b.read(count),list(b.assign(order(b.read(i)),b.read(i)))),
        iterate(i,b.integer(0),b.binary("-",b.read(count),b.integer(1),Type::integer),list(iterate(j,b.binary("+",b.read(i),b.integer(1),Type::integer),b.read(count),list(when(b.binary(">",std::move(compare),b.integer(0),Type::boolean),list(b.assign(b.read(temporary),order(b.read(i))),b.assign(order(b.read(i)),order(b.read(j))),b.assign(order(b.read(j)),b.read(temporary)))))))),
        b.assign(b.read(ordered_names),allocate(types.strings,b.read(count))),b.assign(b.read(ordered_matrix),allocate(types.real_matrix,b.read(count),b.read(count))),
        loop(i,b.read(count),list(b.assign(item(ordered_names,b.read(i),Type::string),named(order(b.read(i)))),loop(j,b.read(count),list(b.assign(cell(ordered_matrix,b.read(i),b.read(j)),cell(matrix,order(b.read(i)),order(b.read(j)))))))),b.assign(b.read(names),b.read(ordered_names)),b.assign(b.read(matrix),b.read(ordered_matrix)))));
    format.body.statements.push_back(b.assign(b.read(cell_width),b.integer(1)));
    format.body.statements.push_back(loop(i,b.read(count),list(loop(j,b.read(count),list(b.assign(b.read(cell_text),call(value_id,Type::string,cell(matrix,b.read(i),b.read(j)),b.read(normalize))),when(b.binary(">",b.builtin("length",args(b.read(cell_text))),b.read(cell_width),Type::boolean),list(b.assign(b.read(cell_width),b.builtin("length",args(b.read(cell_text)))))))))));
    format.body.statements.push_back(loop(i,b.read(count),list(when(b.binary(">",b.builtin("length",args(named(b.read(i)))),b.read(cell_width),Type::boolean),list(b.assign(b.read(cell_width),b.builtin("length",args(named(b.read(i))))))))));
    format.body.statements.push_back(b.assign(b.read(buffer),b.resource(StringBuilderMethod::create_empty)));
    format.body.statements.push_back(b.append(buffer,spaces(b.binary("+",b.read(name_width),b.integer(3),Type::integer))));format.body.statements.push_back(b.call(b.resource(StringBuilderMethod::append_line_text,args(b.read(buffer),b.text(u"Предсказано →")))));
    format.body.statements.push_back(b.append(buffer,b.builtin("$string_padright",args(b.text(u"Реально ↓"),b.read(name_width)))));format.body.statements.push_back(b.append(buffer,b.text(u"   ")));
    format.body.statements.push_back(loop(j,b.read(count),list(when(b.binary(">",b.read(j),b.integer(0),Type::boolean),list(b.append(buffer,b.text(u"  ")))),b.append(buffer,call(center_id,Type::string,named(b.read(j)),b.read(cell_width))))));format.body.statements.push_back(append_line(buffer));
    format.body.statements.push_back(loop(i,b.read(count),list(b.append(buffer,b.builtin("$string_padright",args(named(b.read(i)),b.read(name_width)))),b.append(buffer,b.text(u"   ")),loop(j,b.read(count),list(when(b.binary(">",b.read(j),b.integer(0),Type::boolean),list(b.append(buffer,b.text(u"  ")))),b.append(buffer,call(center_id,Type::string,call(value_id,Type::string,cell(matrix,b.read(i),b.read(j)),b.read(normalize)),b.read(cell_width))))),append_line(buffer))));
    format.body.statements.push_back(b.assign(b.read(final_text),b.resource(StringBuilderMethod::text,args(b.read(buffer)))));
    // The last cell ends in a digit or '%'. Source TrimEnd removes its ASCII
    // centering padding and the final platform-specific StringBuilder newline.
#ifdef _WIN32
    constexpr int newline_size=2;
#else
    constexpr int newline_size=1;
#endif
    format.body.statements.push_back(b.returned(b.builtin("trimright",args(b.builtin("$string_substring",args(b.read(final_text),b.integer(0),b.binary("-",b.builtin("length",args(b.read(final_text))),b.integer(newline_size),Type::integer)))))));
    const auto format_id=b.add(std::move(format));binding.additional_overloads["tostring"].push_back(format_id);
    auto default_format=b.routine("tostring",Type::string,{});default_format.signature.name=std::string(confusion_class_name)+".tostring";default_format.signature.object_to_string_override=true;default_format.signature.virtual_root=module.routines.size();
    default_format.body.statements.push_back(b.returned(call(format_id,Type::string,b.read(default_format.signature.parameters[0].local),mode(0),b.literal(Type::boolean,false))));binding.methods["tostring"]=b.add(std::move(default_format));
    auto println=b.routine("println",Type::unit,{{types.normalization,"normalize"},{Type::boolean,"sortClassNames"}});println.signature.parameters[1].reflected_default=std::make_shared<const Value>(EnumValue{types.normalization,0});println.signature.parameters[2].reflected_default=std::make_shared<const Value>(false);
    hir::Stmt printed;printed.kind=hir::StmtKind::print;printed.location=at;printed.newline=true;printed.arguments=args(call(format_id,Type::string,b.read(println.signature.parameters[0].local),b.read(println.signature.parameters[1].local),b.read(println.signature.parameters[2].local)));println.body.statements.push_back(std::move(printed));binding.methods["println"]=b.add(std::move(println));
}
}
