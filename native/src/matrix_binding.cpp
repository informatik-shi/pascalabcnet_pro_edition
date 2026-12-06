#include "matrix_binding.hpp"
#include "native_class_builder.hpp"
namespace abc {
ClassLibraryBinding make_matrix_binding(hir::Module& module,Type owner,MatrixLibraryTypes types,SourceLocation at){
    const auto [matrix,reals,vector,vectors,jagged_reals,jagged_integers,vector_constructor]=types;
    if(module.routines.size()+35>256 || module.locals.size()+230>4096)throw Error("E_LIMIT",at,"Matrix binding resource limit exceeded","Превышен лимит ресурсов типа Matrix");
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
    auto text=b.node(hir::ExprKind::object_text,Type::string);text->left=b.data(tostring.signature.parameters[0].local);tostring.body.statements.push_back(b.returned(std::move(text)));result.methods["tostring"]=b.add(std::move(tostring));
    for(unsigned mode=0;mode<3;++mode){
        const auto name=mode==0 ? "rowtoarray" : mode==1 ? "row" : "col";auto routine=b.routine(name,reals,{{Type::integer,mode==0 ? "r" : mode==2 ? "j" : "i"}});
        auto value=b.node(hir::ExprKind::matrix_operation,reals);value->left=b.data(routine.signature.parameters[0].local);value->operation_type=reals;value->local=static_cast<unsigned>(mode==2 ? MatrixMethod::column : MatrixMethod::row);value->arguments.push_back(b.read(routine.signature.parameters[1].local));routine.body.statements.push_back(b.returned(std::move(value)));result.methods[name]=b.add(std::move(routine));
    }
    for(bool column:{false,true}){
        auto routine=b.routine(column ? "getcol" : "getrow",vector,{{Type::integer,column ? "j" : "i"}});
        const auto self=routine.signature.parameters[0].local,index=routine.signature.parameters[1].local,destination=b.local(routine,vector),position=b.local(routine,Type::integer);
        std::vector<Expr> bounds;bounds.push_back(b.read(index));bounds.push_back(dimension(b.data(self),column ? 1 : 0));bounds.push_back(b.literal(Type::boolean,column));routine.body.statements.push_back(b.call(b.builtin("$matrix_axis_index",std::move(bounds))));
        auto created=b.node(hir::ExprKind::class_construct,vector);created->local=vector_constructor;created->arguments.push_back(dimension(b.data(self),column ? 0 : 1));routine.body.statements.push_back(b.assign(b.read(destination),std::move(created)));routine.body.statements.push_back(b.assign(b.read(position),b.integer(0)));
        std::vector<hir::Stmt> steps;steps.push_back(b.assign(b.index(vector_data(b.read(destination)),b.read(position)),cell(b.data(self),b.read(column ? position : index),b.read(column ? index : position))));steps.push_back(b.assign(b.read(position),b.binary("+",b.read(position),b.integer(1),Type::integer)));routine.body.statements.push_back(b.loop(position,dimension(b.data(self),column ? 0 : 1),std::move(steps)));routine.body.statements.push_back(b.returned(b.read(destination)));result.methods[column ? "getcol" : "getrow"]=b.add(std::move(routine));
    }
    auto slice=b.routine("rowslice",owner,{{Type::integer,"startIndex"},{Type::integer,"count"}});const auto slice_self=slice.signature.parameters[0].local,start=slice.signature.parameters[1].local,count=slice.signature.parameters[2].local,destination=b.local(slice,owner),row_index=b.local(slice,Type::integer),column_index=b.local(slice,Type::integer);
    std::vector<Expr> range;range.push_back(b.read(start));range.push_back(b.read(count));range.push_back(dimension(b.data(slice_self),0));slice.body.statements.push_back(b.call(b.builtin("$matrix_row_slice_range",std::move(range))));
    auto created=b.node(hir::ExprKind::class_construct,owner);created->local=result.constructors[0];created->arguments.push_back(b.read(count));created->arguments.push_back(dimension(b.data(slice_self),1));slice.body.statements.push_back(b.assign(b.read(destination),std::move(created)));slice.body.statements.push_back(b.assign(b.read(row_index),b.integer(0)));
    std::vector<hir::Stmt> cells;cells.push_back(b.assign(cell(b.data(destination),b.read(row_index),b.read(column_index)),cell(b.data(slice_self),b.binary("+",b.read(start),b.read(row_index),Type::integer),b.read(column_index))));cells.push_back(b.assign(b.read(column_index),b.binary("+",b.read(column_index),b.integer(1),Type::integer)));
    std::vector<hir::Stmt> slice_rows;slice_rows.push_back(b.assign(b.read(column_index),b.integer(0)));slice_rows.push_back(b.loop(column_index,dimension(b.data(slice_self),1),std::move(cells)));slice_rows.push_back(b.assign(b.read(row_index),b.binary("+",b.read(row_index),b.integer(1),Type::integer)));slice.body.statements.push_back(b.loop(row_index,b.read(count),std::move(slice_rows)));slice.body.statements.push_back(b.returned(b.read(destination)));result.methods["rowslice"]=b.add(std::move(slice));
    auto head=b.routine("head",owner,{{Type::integer,"n"}});auto selected=b.node(hir::ExprKind::user_call,owner);selected->local=result.methods.at("rowslice");selected->arguments.push_back(b.read(head.signature.parameters[0].local));selected->arguments.push_back(b.integer(0));selected->arguments.push_back(b.read(head.signature.parameters[1].local));head.body.statements.push_back(b.returned(std::move(selected)));result.methods["head"]=b.add(std::move(head));
    auto transpose=b.routine("transpose",owner,{});const auto transpose_self=transpose.signature.parameters[0].local,transposed=b.local(transpose,owner),transpose_i=b.local(transpose,Type::integer),transpose_j=b.local(transpose,Type::integer);
    auto transposed_value=b.node(hir::ExprKind::class_construct,owner);transposed_value->local=result.constructors[0];transposed_value->arguments.push_back(dimension(b.data(transpose_self),1));transposed_value->arguments.push_back(dimension(b.data(transpose_self),0));transpose.body.statements.push_back(b.assign(b.read(transposed),std::move(transposed_value)));transpose.body.statements.push_back(b.assign(b.read(transpose_i),b.integer(0)));
    std::vector<hir::Stmt> transpose_cells;transpose_cells.push_back(b.assign(cell(b.data(transposed),b.read(transpose_j),b.read(transpose_i)),cell(b.data(transpose_self),b.read(transpose_i),b.read(transpose_j))));transpose_cells.push_back(b.assign(b.read(transpose_j),b.binary("+",b.read(transpose_j),b.integer(1),Type::integer)));
    std::vector<hir::Stmt> transpose_rows;transpose_rows.push_back(b.assign(b.read(transpose_j),b.integer(0)));transpose_rows.push_back(b.loop(transpose_j,dimension(b.data(transpose_self),1),std::move(transpose_cells)));transpose_rows.push_back(b.assign(b.read(transpose_i),b.binary("+",b.read(transpose_i),b.integer(1),Type::integer)));transpose.body.statements.push_back(b.loop(transpose_i,dimension(b.data(transpose_self),0),std::move(transpose_rows)));transpose.body.statements.push_back(b.returned(b.read(transposed)));result.methods["transpose"]=b.add(std::move(transpose));
    for(unsigned mode=0;mode<11;++mode){
        const bool scalar_left=mode==6 || mode==7,scalar_integer=mode==4 || mode==6,mutating=mode>=8,pair=mode<2 || mode==3 || mode==8 || mode==9;
        const auto first_type=scalar_left ? (scalar_integer ? Type::integer : Type::real) : owner,second_type=pair ? owner : mode==2 ? vector : scalar_integer ? Type::integer : Type::real;
        const std::string op=mode==0 ? "+" : mode==1 ? "-" : mode==8 ? "+=" : mode==9 ? "-=" : mode==10 ? "*=" : "*";
        auto routine=b.routine("operator."+std::to_string(mode),mode==2 ? vector : owner,{{first_type,"a"},{scalar_left ? owner : second_type,"b"}},false);
        const auto first=routine.signature.parameters[0].local,second=routine.signature.parameters[1].local,a=scalar_left ? second : first,alpha=scalar_left ? first : second;
        const auto destination=b.local(routine,mode==2 ? vector : owner),row=b.local(routine,Type::integer),column=b.local(routine,Type::integer);
        if(pair || mode==2){std::vector<Expr> sizes;sizes.push_back(dimension(b.data(a),0));sizes.push_back(dimension(b.data(a),1));if(mode==2)sizes.push_back(b.length(vector_data(b.read(second))));else{sizes.push_back(dimension(b.data(second),0));sizes.push_back(dimension(b.data(second),1));}routine.body.statements.push_back(b.call(b.builtin(mode==2 ? "$matrix_vector_size" : mode==3 ? "$matrix_product_size" : "$matrix_same_size",std::move(sizes))));}
        std::optional<std::size_t> bt;
        if(mode==3){bt=b.local(routine,owner);auto call=b.node(hir::ExprKind::user_call,owner);call->local=result.methods.at("transpose");call->arguments.push_back(b.read(second));routine.body.statements.push_back(b.assign(b.read(*bt),std::move(call)));}
        if(mutating)routine.body.statements.push_back(b.assign(b.read(destination),b.read(a)));
        else{auto value=b.node(hir::ExprKind::class_construct,mode==2 ? vector : owner);value->local=mode==2 ? vector_constructor : result.constructors[0];value->arguments.push_back(dimension(b.data(a),0));if(mode!=2)value->arguments.push_back(dimension(b.data(mode==3 ? second : a),1));routine.body.statements.push_back(b.assign(b.read(destination),std::move(value)));}
        routine.body.statements.push_back(b.assign(b.read(row),b.integer(0)));
        std::vector<hir::Stmt> row_steps;
        if(mode==2){
            const auto total=b.local(routine,Type::real);row_steps.push_back(b.assign(b.read(total),b.literal(Type::real,0.0)));row_steps.push_back(b.assign(b.read(column),b.integer(0)));
            std::vector<hir::Stmt> terms;terms.push_back(b.assign(b.read(total),b.binary("+",b.read(total),b.binary("*",cell(b.data(a),b.read(row),b.read(column)),b.index(vector_data(b.read(second)),b.read(column)),Type::real),Type::real)));terms.push_back(b.assign(b.read(column),b.binary("+",b.read(column),b.integer(1),Type::integer)));row_steps.push_back(b.loop(column,dimension(b.data(a),1),std::move(terms)));row_steps.push_back(b.assign(b.index(vector_data(b.read(destination)),b.read(row)),b.read(total)));
        }else{
            row_steps.push_back(b.assign(b.read(column),b.integer(0)));std::vector<hir::Stmt> cells;Expr value;
            if(mode==3){const auto total=b.local(routine,Type::real),k=b.local(routine,Type::integer);cells.push_back(b.assign(b.read(total),b.literal(Type::real,0.0)));cells.push_back(b.assign(b.read(k),b.integer(0)));std::vector<hir::Stmt> terms;terms.push_back(b.assign(b.read(total),b.binary("+",b.read(total),b.binary("*",cell(b.data(a),b.read(row),b.read(k)),cell(b.data(*bt),b.read(column),b.read(k)),Type::real),Type::real)));terms.push_back(b.assign(b.read(k),b.binary("+",b.read(k),b.integer(1),Type::integer)));cells.push_back(b.loop(k,dimension(b.data(a),1),std::move(terms)));value=b.read(total);}
            else if(pair)value=b.binary(mode==1 || mode==9 ? "-" : "+",cell(b.data(a),b.read(row),b.read(column)),cell(b.data(second),b.read(row),b.read(column)),Type::real);
            else{auto factor=b.read(alpha);if(scalar_integer){auto real=b.node(hir::ExprKind::convert,Type::real);real->left=std::move(factor);factor=std::move(real);}auto element=cell(b.data(a),b.read(row),b.read(column));value=mode==10 ? b.binary("*",std::move(element),std::move(factor),Type::real) : b.binary("*",std::move(factor),std::move(element),Type::real);}
            cells.push_back(b.assign(cell(b.data(destination),b.read(row),b.read(column)),std::move(value)));cells.push_back(b.assign(b.read(column),b.binary("+",b.read(column),b.integer(1),Type::integer)));row_steps.push_back(b.loop(column,dimension(b.data(destination),1),std::move(cells)));
        }
        row_steps.push_back(b.assign(b.read(row),b.binary("+",b.read(row),b.integer(1),Type::integer)));routine.body.statements.push_back(b.loop(row,dimension(b.data(a),0),std::move(row_steps)));routine.body.statements.push_back(b.returned(b.read(destination)));result.operators[op].push_back(b.add(std::move(routine)));
    }
    for(unsigned mode=0;mode<4;++mode){
        const auto input=mode==0 ? matrix : mode==1 ? vectors : mode==2 ? jagged_reals : jagged_integers;
        auto routine=b.routine("implicit."+std::to_string(mode),owner,{{input,"a"}},false);const auto source=routine.signature.parameters[0].local;
        const auto require_array=[&](Expr value,std::u16string name){const auto type=value->type;std::vector<Expr> args;args.push_back(b.text(std::move(name)));return guard(b.binary("=",std::move(value),b.node(hir::ExprKind::default_value,type),Type::boolean),b.builtin("$ml_vector_nil",std::move(args)));};
        Expr argument=b.read(source);
        if(mode>=2){
            routine.body.statements.push_back(require_array(b.read(source),mode==2 ? u"source" : u"array"));
            if(mode==3){
                const auto integers=module.types[static_cast<unsigned>(input)-64].element;
                const auto converted=b.local(routine,jagged_reals),row=b.local(routine,reals),row_index=b.local(routine,Type::integer),column_index=b.local(routine,Type::integer);
                const auto integer_row=[&](){auto value=b.node(hir::ExprKind::index,integers);value->left=b.read(source);value->right=b.read(row_index);return value;};
                auto outer=b.node(hir::ExprKind::array_new,jagged_reals);outer->arguments.push_back(b.length(b.read(source)));routine.body.statements.push_back(b.assign(b.read(converted),std::move(outer)));routine.body.statements.push_back(b.assign(b.read(row_index),b.integer(0)));
                std::vector<hir::Stmt> row_steps;row_steps.push_back(require_array(integer_row(),u"array"));auto allocated_row=b.node(hir::ExprKind::array_new,reals);allocated_row->arguments.push_back(b.length(integer_row()));row_steps.push_back(b.assign(b.read(row),std::move(allocated_row)));row_steps.push_back(b.assign(b.read(column_index),b.integer(0)));
                auto value=b.node(hir::ExprKind::index,Type::integer);value->left=integer_row();value->right=b.read(column_index);auto real=b.node(hir::ExprKind::convert,Type::real);real->left=std::move(value);
                std::vector<hir::Stmt> cells;cells.push_back(b.assign(b.index(b.read(row),b.read(column_index)),std::move(real)));cells.push_back(b.assign(b.read(column_index),b.binary("+",b.read(column_index),b.integer(1),Type::integer)));row_steps.push_back(b.loop(column_index,b.length(integer_row()),std::move(cells)));
                auto target=b.node(hir::ExprKind::index,reals);target->left=b.read(converted);target->right=b.read(row_index);row_steps.push_back(b.assign(std::move(target),b.read(row)));row_steps.push_back(b.assign(b.read(row_index),b.binary("+",b.read(row_index),b.integer(1),Type::integer)));routine.body.statements.push_back(b.loop(row_index,b.length(b.read(source)),std::move(row_steps)));argument=b.read(converted);
            }
            auto built=b.node(hir::ExprKind::matrix_build,matrix);built->operation_type=jagged_reals;built->local=static_cast<unsigned>(MatrixBuild::jagged_values);built->arguments.push_back(std::move(argument));argument=std::move(built);
        }
        auto created=b.node(hir::ExprKind::class_construct,owner);created->local=result.constructors[mode==1 ? 2 : 1];created->arguments.push_back(std::move(argument));routine.body.statements.push_back(b.returned(std::move(created)));result.conversions[input]=b.add(std::move(routine));
    }
    return result;
}
}
