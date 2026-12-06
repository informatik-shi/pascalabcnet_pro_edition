#include "matrix_binding.hpp"
#include "native_class_builder.hpp"
namespace abc {
ClassLibraryBinding make_matrix_binding(hir::Module& module,Type owner,Type matrix,Type reals,Type vector,Type vectors,SourceLocation at){
    if(module.routines.size()+12>256 || module.locals.size()+55>4096)throw Error("E_LIMIT",at,"Matrix binding resource limit exceeded","Превышен лимит ресурсов типа Matrix");
    NativeClassBuilder b{module,at,owner,matrix,Type::invalid,0,0};b.prefix="matrix";ClassLibraryBinding result;result.owner=owner;
    using Expr=NativeExpr;
    const auto dimension=[&](Expr value,unsigned axis){auto count=b.node(hir::ExprKind::array_query,Type::integer);count->left=std::move(value);count->right=b.integer(static_cast<std::int32_t>(axis));count->local=static_cast<unsigned>(ArrayQuery::length);return count;};
    const auto cell=[&](Expr value,Expr row,Expr column){auto item=b.index(std::move(value),std::move(row));item->arguments.push_back(std::move(column));return item;};
    const auto row_vector=[&](std::size_t values,std::size_t index){auto item=b.node(hir::ExprKind::index,vector);item->left=b.read(values);item->right=b.read(index);return item;};
    const auto vector_data=[&](Expr value){auto data=b.node(hir::ExprKind::field,reals);data->left=std::move(value);data->local=0;return data;};
    const auto guard=[&](Expr condition,Expr failure){hir::Stmt statement;statement.kind=hir::StmtKind::conditional;statement.location=at;statement.expression=std::move(condition);statement.body=std::make_unique<hir::Stmt>(b.call(std::move(failure)));return statement;};
    auto sized=b.routine("construct.size",Type::unit,{{Type::integer,"r"},{Type::integer,"c"}});sized.signature.constructor=true;
    const auto sized_self=sized.signature.parameters[0].local,r=sized.signature.parameters[1].local,c=sized.signature.parameters[2].local;
    std::vector<Expr> sizes;sizes.push_back(b.read(r));sizes.push_back(b.read(c));sized.body.statements.push_back(b.call(b.builtin("$matrix_size",std::move(sizes))));
    auto allocated=b.node(hir::ExprKind::array_new,matrix);allocated->arguments.push_back(b.read(r));allocated->arguments.push_back(b.read(c));sized.body.statements.push_back(b.assign(b.data(sized_self),std::move(allocated)));result.constructors.push_back(b.add(std::move(sized)));
    auto copied=b.routine("construct.array",Type::unit,{{matrix,"values"}});copied.signature.constructor=true;const auto copied_self=copied.signature.parameters[0].local,copied_input=copied.signature.parameters[1].local;
    b.require_values(copied,copied_input);copied.body.statements.push_back(b.assign(b.data(copied_self),b.copied(b.read(copied_input))));result.constructors.push_back(b.add(std::move(copied)));
    auto rows=b.routine("construct.vectors",Type::unit,{{vectors,"values"}});rows.signature.constructor=true;
    const auto self=rows.signature.parameters[0].local,values=rows.signature.parameters[1].local,columns=b.local(rows,Type::integer),i=b.local(rows,Type::integer),j=b.local(rows,Type::integer);
    b.require_values(rows,values);rows.body.statements.push_back(guard(b.binary("=",b.length(b.read(values)),b.integer(0),Type::boolean),b.builtin("$matrix_rows_empty")));
    rows.body.statements.push_back(b.assign(b.read(i),b.integer(0)));
    rows.body.statements.push_back(guard(b.binary("=",row_vector(values,i),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$matrix_vector_nil")));
    rows.body.statements.push_back(b.assign(b.read(columns),b.length(vector_data(row_vector(values,i)))));
    std::vector<Expr> nonempty;nonempty.push_back(b.read(columns));rows.body.statements.push_back(b.call(b.builtin("$vector_nonempty",std::move(nonempty))));rows.body.statements.push_back(b.assign(b.read(i),b.integer(1)));
    std::vector<hir::Stmt> validation;validation.push_back(guard(b.binary("=",row_vector(values,i),b.node(hir::ExprKind::default_value,vector),Type::boolean),b.builtin("$matrix_vector_nil")));
    std::vector<Expr> matching;matching.push_back(b.length(vector_data(row_vector(values,i))));matching.push_back(b.read(columns));validation.push_back(b.call(b.builtin("$matrix_rows_match",std::move(matching))));validation.push_back(b.assign(b.read(i),b.binary("+",b.read(i),b.integer(1),Type::integer)));rows.body.statements.push_back(b.loop(i,b.length(b.read(values)),std::move(validation)));
    auto data=b.node(hir::ExprKind::array_new,matrix);data->arguments.push_back(b.length(b.read(values)));data->arguments.push_back(b.read(columns));rows.body.statements.push_back(b.assign(b.data(self),std::move(data)));rows.body.statements.push_back(b.assign(b.read(i),b.integer(0)));
    std::vector<hir::Stmt> inner;inner.push_back(b.assign(cell(b.data(self),b.read(i),b.read(j)),b.index(vector_data(row_vector(values,i)),b.read(j))));inner.push_back(b.assign(b.read(j),b.binary("+",b.read(j),b.integer(1),Type::integer)));
    std::vector<hir::Stmt> outer;outer.push_back(b.assign(b.read(j),b.integer(0)));outer.push_back(b.loop(j,b.read(columns),std::move(inner)));outer.push_back(b.assign(b.read(i),b.binary("+",b.read(i),b.integer(1),Type::integer)));rows.body.statements.push_back(b.loop(i,b.length(b.read(values)),std::move(outer)));result.constructors.push_back(b.add(std::move(rows)));
    const auto accessor=[&](std::string name,Type type,std::vector<std::pair<Type,std::string>> parameters,auto expression){auto routine=b.routine(std::move(name),type,std::move(parameters));routine.body.statements.push_back(b.returned(expression(routine)));return b.add(std::move(routine));};
    const auto get_data=accessor("data",matrix,{},[&](auto& routine){return b.data(routine.signature.parameters[0].local);});
    const auto get_rows=accessor("rowcount",Type::integer,{},[&](auto& routine){return dimension(b.data(routine.signature.parameters[0].local),0);});
    const auto get_columns=accessor("colcount",Type::integer,{},[&](auto& routine){return dimension(b.data(routine.signature.parameters[0].local),1);});
    const auto get_item=accessor("item.get",Type::real,{{Type::integer,"i"},{Type::integer,"j"}},[&](auto& routine){return cell(b.data(routine.signature.parameters[0].local),b.read(routine.signature.parameters[1].local),b.read(routine.signature.parameters[2].local));});
    auto setter=b.routine("item.set",Type::unit,{{Type::integer,"i"},{Type::integer,"j"},{Type::real,"value"}});setter.body.statements.push_back(b.assign(cell(b.data(setter.signature.parameters[0].local),b.read(setter.signature.parameters[1].local),b.read(setter.signature.parameters[2].local)),b.read(setter.signature.parameters[3].local)));const auto set_item=b.add(std::move(setter));
    result.properties.push_back({owner,"item",Type::real,get_item,set_item,{Type::integer,Type::integer},MemberAccess::public_member,true,"Item"});
    result.properties.push_back({owner,"rowcount",Type::integer,get_rows,{},{},MemberAccess::public_member,false,"RowCount"});result.properties.push_back({owner,"colcount",Type::integer,get_columns,{},{},MemberAccess::public_member,false,"ColCount"});result.properties.push_back({owner,"data",matrix,get_data,{},{},MemberAccess::public_member,false,"Data"});
    for(std::size_t n=0;n<result.properties.size();++n)result.properties[n].declaration_order=n;
    result.methods["toarray2d"]=accessor("toarray2d",matrix,{},[&](auto& routine){return b.copied(b.data(routine.signature.parameters[0].local));});
    result.methods["clone"]=accessor("clone",owner,{},[&](auto& routine){auto copy=b.node(hir::ExprKind::class_construct,owner);copy->local=result.constructors[1];copy->arguments.push_back(b.data(routine.signature.parameters[0].local));return copy;});
    auto tostring=b.routine("tostring",Type::string,{});tostring.signature.name=std::string(matrix_class_name)+".tostring";tostring.signature.object_to_string_override=true;tostring.signature.virtual_root=module.routines.size();
    auto text=b.node(hir::ExprKind::object_text,Type::string);text->left=b.data(tostring.signature.parameters[0].local);tostring.body.statements.push_back(b.returned(std::move(text)));result.methods["tostring"]=b.add(std::move(tostring));return result;
}
}
