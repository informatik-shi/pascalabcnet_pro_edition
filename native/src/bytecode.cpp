#include "object_payload.hpp"
#include "hir.hpp"
#include "stdlib.hpp"
#include "encoding.hpp"
#include "native_resource.hpp"
#include "calendar.hpp"
#include "guid.hpp"
#include "sql_scalar.hpp"
#include "sql_decimal.hpp"
#include "sql_money.hpp"
#include "sql_date_time.hpp"
#include "sql_guid.hpp"
#include "sql_binary.hpp"
#include "countries.hpp"
#include "reflection.hpp"
#include "optional_attribute.hpp"
#include "decimal.hpp"
#include "binary_file.hpp"
#include "scalar_serialization.hpp"
#include "fixed_array.hpp"
#include "type_names.hpp"
#include "single.hpp"
#include "enumeration.hpp"
#include "comparable.hpp"
#include "sorting.hpp"
#include "ini_file.hpp"
#include "compound.hpp"
#include "hash_set.hpp"
#include "sorted_set.hpp"
#include "dictionary.hpp"
#include "enumerator.hpp"
#include "sequence_set.hpp"
#include "grouping.hpp"
#include "equality.hpp"
#include "interfaces.hpp"
#include "record_initialization.hpp"
#include "ordinal_range.hpp"
#include "real_interval.hpp"
#include "new_set.hpp"
#include "print.hpp"
#include "runtime_values.hpp"
#include "formatting.hpp"
#include "school_ip.hpp"
#include "generators.hpp"
#include "random_sequence.hpp"
#include "directory_sequence.hpp"
#include "array_views.hpp"
#include "matrix_operations.hpp"
#include "array_operations.hpp"
#include "collection_operations.hpp"
#include "matrix_construction.hpp"
#include "list_operations.hpp"

#include <deque>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#if defined(_MSC_VER)
#define ABC_BYTECODE_NOINLINE __declspec(noinline)
#else
#define ABC_BYTECODE_NOINLINE __attribute__((noinline))
#endif

namespace abc {
namespace {

// Keep the operator table initialization out of every recursive emission frame.
ABC_BYTECODE_NOINLINE Op binary_operation(const std::string& name) {
    static const std::map<std::string, Op> operations{
                {"+", Op::add}, {"-", Op::subtract}, {"*", Op::multiply}, {"/", Op::divide_real},
                {"div", Op::divide_int}, {"mod", Op::modulo}, {"=", Op::equal}, {"<>", Op::not_equal},
                {"<", Op::less}, {"<=", Op::less_equal}, {">", Op::greater}, {">=", Op::greater_equal},
                {"and",Op::bit_and}, {"or",Op::bit_or}, {"xor",Op::bit_xor}, {"shl",Op::shift_left}, {"shr",Op::shift_right}};
    return operations.at(name);
}

class Generator {
public:
    Program generate(hir::Module module) {
        program_.locals = std::move(module.locals); program_.types = std::move(module.types);
        program_.fixed_arrays=std::move(module.fixed_arrays);
        program_.static_classes=std::move(module.static_classes);
        program_.static_methods=std::move(module.static_methods);
        program_.static_properties=std::move(module.static_properties);
        program_.instance_properties=std::move(module.instance_properties);
        program_.source_namespace=std::move(module.source_namespace);
        program_.print_delimiter=module.print_delimiter;program_.print_matrix_format=module.print_matrix_format;program_.default_encoding=module.default_encoding;
        program_.client_server=module.client_server;
        for (auto& routine : module.routines) {
            for (auto local:routine.signature.captures) captured_.insert(local);
            program_.routines.push_back(std::move(routine.signature));
        }
        code_ = &program_.code; statement(module.body); emit(Op::halt,Type::invalid,0,module.body.location);
        for (std::size_t i = 0; i < module.routines.size(); ++i) {
            if(program_.routines[i].abstract_method)continue;
            routine_ = i; code_ = &program_.routines[i].code;
            if((compound(program_.routines[i].result)&&type_info(program_,program_.routines[i].result).kind==CompoundKind::fixed_array)||(!program_.routines[i].name.starts_with('$')&&record_initializer_operand(program_,program_.routines[i].result))){
                emit(Op::make_default,program_.routines[i].result,record_initializer_operand(program_,program_.routines[i].result)<<2U,{});local(Op::store,program_.routines[i].result_local,{});
            }
            statement(module.routines[i].body); emit(Op::return_user,program_.routines[i].result,0,{});
        }
        return std::move(program_);
    }

private:
    std::size_t emit(Op op, Type type, std::size_t operand, SourceLocation location) {
        code_->push_back({op, type, operand, location});
        return code_->size() - 1;
    }
    void constant(Value value, SourceLocation location) {
        auto type = value_type(value);
        program_.constants.push_back(std::move(value));
        emit(Op::push, type, program_.constants.size() - 1, location);
    }
    void local(Op op, std::size_t index, SourceLocation location) {
        if (routine_ && program_.locals[index].global
            && std::find(program_.routines[*routine_].captures.begin(),program_.routines[*routine_].captures.end(),index)==program_.routines[*routine_].captures.end()) {
            if (op == Op::load) op = Op::load_global;
            if (op == Op::store) op = Op::store_global;
            if (op == Op::ref_local) op = Op::ref_global;
        }
        emit(op,program_.locals[index].type,index,location);
    }
    void reference(const hir::Expr& node) {
        if(node.kind==hir::ExprKind::cache_value && compound(node.type) && type_info(program_,node.type).kind==CompoundKind::record){
            expression(*node.left);local(Op::store,node.local,node.location);local(Op::ref_local,node.local,node.location);
        }
        else if (node.kind == hir::ExprKind::local) {if(node.left)expression(*node.left);local(Op::ref_local,node.local,node.location);}
        else if (node.kind == hir::ExprKind::index) {
            expression(*node.left); expression(*node.right);
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::ref_index,node.left->type,0,node.location);
        } else if (node.kind == hir::ExprKind::field) {
            if (type_info(program_,node.left->type).kind==CompoundKind::object_class) expression(*node.left);else reference(*node.left);
            emit(Op::ref_field,node.left->type,node.local,node.location);
        } else if(node.kind==hir::ExprKind::new_set_hash){reference(*node.left);emit(Op::new_set_call,node.left->type,static_cast<std::size_t>(NewSetMethod::raw_reference)|128U,node.location);}
        else if (node.kind==hir::ExprKind::pointer_call && node.local==static_cast<std::size_t>(PointerMethod::load)) {
            expression(*node.left);
            emit(Op::pointer_call,node.operation_type,static_cast<std::size_t>(PointerMethod::reference),node.location);
        }
        else throw Error("E_HIR",node.location,"Expression is not assignable");
    }
    ABC_BYTECODE_NOINLINE void interface_expression(const hir::Expr& node) {
        expression(*node.left);const auto method=interface_contract(program_.types,node.operation_type).at(node.local);
        for(std::size_t i=0;i<node.arguments.size();++i)if(method.parameters[i].by_reference)reference(*node.arguments[i]);else expression(*node.arguments[i]);
        emit(Op::interface_call,node.operation_type,node.local,node.location);
    }
    ABC_BYTECODE_NOINLINE void expression(const hir::Expr& node) {
        if (node.type == Type::invalid) throw Error("E_HIR", node.location, "Unresolved expression type");
        switch(node.kind) {
        case hir::ExprKind::conditional:
        case hir::ExprKind::generator:
        case hir::ExprKind::sequence_wrap:
        case hir::ExprKind::sequence_snapshot:
        case hir::ExprKind::sequence_repeat:
        case hir::ExprKind::sequence_range:
        case hir::ExprKind::directory_sequence:
        case hir::ExprKind::random_sequence:
        case hir::ExprKind::sequence_partition:
        case hir::ExprKind::sequence_call:
        case hir::ExprKind::sequence_aggregate:
        case hir::ExprKind::sequence_partial: expression_part_0(node);break;
        case hir::ExprKind::sequence_join:
        case hir::ExprKind::list_copy:
        case hir::ExprKind::list_capacity:
        case hir::ExprKind::list_bulk:
        case hir::ExprKind::list_operation:
        case hir::ExprKind::matrix_build:
        case hir::ExprKind::collection_operation:
        case hir::ExprKind::array_operation:
        case hir::ExprKind::matrix_operation:
        case hir::ExprKind::array_view:
        case hir::ExprKind::next_permutation:
        case hir::ExprKind::combinatorics: expression_part_1(node);break;
        case hir::ExprKind::cartesian_power:
        case hir::ExprKind::sequence_zip:
        case hir::ExprKind::sequence_predicate:
        case hir::ExprKind::sequence_transform:
        case hir::ExprKind::sequence_concat:
        case hir::ExprKind::sequence_equal:
        case hir::ExprKind::sequence_set:
        case hir::ExprKind::sequence_default:
        case hir::ExprKind::sequence_slice:
        case hir::ExprKind::sequence_query:
        case hir::ExprKind::encoding_call:
        case hir::ExprKind::school_ip:
        case hir::ExprKind::school_minmax:
        case hir::ExprKind::school_table_print:
        case hir::ExprKind::school_table: expression_part_2(node);break;
        case hir::ExprKind::client_server_run: case hir::ExprKind::utils_benchmark:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(node.kind==hir::ExprKind::client_server_run ? Op::client_server_run : Op::utils_benchmark,
                node.arguments.front()->type,0,node.location);break;
        case hir::ExprKind::utils_eval_object:
            expression(*node.arguments.front());
            emit(Op::utils_eval_object,node.type,node.local,node.location);break;
        case hir::ExprKind::utils_record_bytes:
            expression(*node.arguments.front());
            emit(Op::utils_record_bytes,node.type,node.local,node.location);break;
        case hir::ExprKind::guid_call: {
            const auto method=static_cast<GuidMethod>(node.local);
            const bool output=method==GuidMethod::try_parse || method==GuidMethod::try_parse_exact;
            for(std::size_t i=0;i<node.arguments.size();++i){
                if(output && i+1==node.arguments.size())reference(*node.arguments[i]);
                else expression(*node.arguments[i]);
            }
            emit(Op::guid_call,node.operation_type,node.local,node.location);break;
        }
        case hir::ExprKind::date_offset_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::date_offset_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::sql_scalar_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::sql_scalar_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::sql_decimal_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::sql_decimal_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::sql_money_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::sql_money_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::sql_date_time_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::sql_date_time_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::sql_guid_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::sql_guid_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::sql_binary_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::sql_binary_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::countries_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::countries_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::reflection_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::reflection_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::database_null:
            emit(Op::database_null,node.type,0,node.location);break;
        case hir::ExprKind::tuple_literal:
        case hir::ExprKind::tuple_construct:
        case hir::ExprKind::school_pair:
        case hir::ExprKind::school_fold:
        case hir::ExprKind::replace_last:
        case hir::ExprKind::swap_substrings:
        case hir::ExprKind::replace_many:
        case hir::ExprKind::school_list:
        case hir::ExprKind::string_array:
        case hir::ExprKind::string_read:
        case hir::ExprKind::number_conversion:
        case hir::ExprKind::try_read:
        case hir::ExprKind::type_operation:
        case hir::ExprKind::object_text:
        case hir::ExprKind::write_matrix: expression_part_3(node);break;
        case hir::ExprKind::array_query:
        case hir::ExprKind::read_array:
        case hir::ExprKind::write_array:
        case hir::ExprKind::swap_values:
        case hir::ExprKind::sequence_mutate:
        case hir::ExprKind::literal:
        case hir::ExprKind::local:
        case hir::ExprKind::file_output:
        case hir::ExprKind::linked_call:
        case hir::ExprKind::association_call:
        case hir::ExprKind::buffer_call:
        case hir::ExprKind::endpoint_call: expression_part_4(node);break;
        case hir::ExprKind::sequence_group:
        case hir::ExprKind::grouped_values:
        case hir::ExprKind::require_target:
        case hir::ExprKind::cache_value:
        case hir::ExprKind::evaluate_then:
        case hir::ExprKind::new_set_hash:
        case hir::ExprKind::print_call:
        case hir::ExprKind::empty_call:
        case hir::ExprKind::new_set_call:
        case hir::ExprKind::interface_cast:
        case hir::ExprKind::interface_call:
        case hir::ExprKind::enumerator_call:
        case hir::ExprKind::dictionary_call:
        case hir::ExprKind::hash_set_call:
        case hir::ExprKind::sorted_set_call:
        case hir::ExprKind::ordinal_range_call: expression_part_5(node);break;
        case hir::ExprKind::real_interval_call:
        case hir::ExprKind::compound_call:
        case hir::ExprKind::ini_call:
        case hir::ExprKind::comparer_create:
        case hir::ExprKind::comparable_call:
        case hir::ExprKind::enum_call:
        case hir::ExprKind::text_lines:
        case hir::ExprKind::read_lines:
        case hir::ExprKind::write_lines:
        case hir::ExprKind::sort_call:
        case hir::ExprKind::array_copy:
        case hir::ExprKind::array_high:
        case hir::ExprKind::sequence_sort:
        case hir::ExprKind::sequence_fill:
        case hir::ExprKind::null_literal: expression_part_6(node);break;
        case hir::ExprKind::random_array:
        case hir::ExprKind::fill_random_array:
        case hir::ExprKind::default_value:
        case hir::ExprKind::index:
        case hir::ExprKind::field:
        case hir::ExprKind::length:
        case hir::ExprKind::array_new:
        case hir::ExprKind::array_initialized:
        case hir::ExprKind::array_literal:
        case hir::ExprKind::routine_value:
        case hir::ExprKind::value_call:
        case hir::ExprKind::class_construct:
        case hir::ExprKind::property_access: expression_part_7(node);break;
        case hir::ExprKind::user_call:
        case hir::ExprKind::base_constructor_call:
        case hir::ExprKind::initialize_base_fields:
        case hir::ExprKind::list_add:
        case hir::ExprKind::list_remove:
        case hir::ExprKind::list_clear:
        case hir::ExprKind::list_contains:
        case hir::ExprKind::convert:
        case hir::ExprKind::call:
        case hir::ExprKind::unary:
        case hir::ExprKind::pointer_call:
        case hir::ExprKind::object_cast:
        case hir::ExprKind::binary: expression_part_8(node);break;
        }
    }
    ABC_BYTECODE_NOINLINE void expression_part_0(const hir::Expr& node) {
        switch(node.kind) {
        case hir::ExprKind::conditional: {
            expression(*node.left);const auto otherwise=emit(Op::jump_false,Type::invalid,0,node.location);
            expression(*node.right);const auto finish=emit(Op::jump,Type::invalid,0,node.location);
            (*code_)[otherwise].operand=code_->size();expression(*node.arguments[0]);
            (*code_)[finish].operand=code_->size();break;
        }
        case hir::ExprKind::generator:
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::generator,node.type,(static_cast<std::size_t>(node.operation_type)<<8)|node.local,node.location); break;
        case hir::ExprKind::sequence_wrap:
            expression(*node.left); emit(Op::sequence_wrap,node.left->type,static_cast<std::size_t>(node.type),node.location); break;
        case hir::ExprKind::sequence_snapshot:
            expression(*node.left); emit(Op::sequence_snapshot,node.left->type,static_cast<std::size_t>(node.type),node.location); break;
        case hir::ExprKind::sequence_repeat:
            expression(*node.left); expression(*node.right); emit(Op::sequence_repeat,node.type,0,node.location); break;
        case hir::ExprKind::sequence_range:
            expression(*node.left); expression(*node.right);
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::sequence_range,node.type,node.arguments.size(),node.location); break;
        case hir::ExprKind::directory_sequence:
            for(const auto& argument:node.arguments)expression(*argument);emit(Op::directory_sequence,node.type,node.local,node.location);break;
        case hir::ExprKind::random_sequence:
            for(const auto& argument:node.arguments)expression(*argument);emit(Op::random_sequence,node.type,node.local,node.location);break;
        case hir::ExprKind::sequence_partition:
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::sequence_partition,node.type,node.local,node.location); break;
        case hir::ExprKind::sequence_call:
            expression(*node.left); emit(node.local==2 ? Op::sequence_list : node.local ? Op::sequence_array : Op::sequence_count,node.left->type,node.local ? static_cast<std::size_t>(node.type) : 0,node.location); break;
        case hir::ExprKind::sequence_aggregate:
            expression(*node.left); emit(Op::sequence_aggregate,node.left->type,node.local,node.location); break;
        case hir::ExprKind::sequence_partial:
            expression(*node.left); emit(Op::sequence_partial,node.left->type,0,node.location); break;

        default: throw Error("E_HIR",node.location,"Invalid expression dispatch");
        }
    }
    ABC_BYTECODE_NOINLINE void expression_part_1(const hir::Expr& node) {
        switch(node.kind) {
        case hir::ExprKind::sequence_join:
            expression(*node.left);expression(*node.right);emit(Op::sequence_join,node.left->type,0,node.location);break;
        case hir::ExprKind::list_copy:
            expression(*node.left);for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::list_copy,node.left->type,(static_cast<std::size_t>(node.operation_type)<<2)|node.local,node.location);break;
        case hir::ExprKind::list_capacity:
            if (node.left) expression(*node.left);for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::list_capacity,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::list_bulk:
            expression(*node.left);for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::list_bulk,node.left->type,(static_cast<std::size_t>(node.operation_type)<<1)|node.local,node.location);break;
        case hir::ExprKind::list_operation:
            expression(*node.left);for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::list_operation,node.left->type,(static_cast<std::size_t>(node.type)<<4)|node.local,node.location);break;
        case hir::ExprKind::matrix_build:
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::matrix_build,node.type,(static_cast<std::size_t>(node.operation_type)<<4)|node.local,node.location); break;
        case hir::ExprKind::collection_operation:
            expression(*node.left); expression(*node.right);
            emit(Op::collection_operation,node.left->type,(static_cast<std::size_t>(node.type)<<16)|((node.operation_type==Type::invalid ? 0U : static_cast<std::size_t>(node.operation_type))<<3)|node.local,node.location); break;
        case hir::ExprKind::array_operation:
            for(std::size_t n=0;n<node.arguments.size();++n){if(ml_label_reference(static_cast<ArrayOperation>(node.local),n))reference(*node.arguments[n]);else expression(*node.arguments[n]);}
            emit(Op::array_operation,node.operation_type,(static_cast<std::size_t>(node.type)<<8)|node.local,node.location); break;
        case hir::ExprKind::matrix_operation:
            expression(*node.left); for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::matrix_operation,node.left->type,(static_cast<std::size_t>(node.type)<<16)|(static_cast<std::size_t>(node.operation_type)<<4)|node.local,node.location); break;
        case hir::ExprKind::array_view:
            expression(*node.left); if (node.right) expression(*node.right);
            emit(Op::array_view,node.left->type,(static_cast<std::size_t>(node.type)<<16)|((node.right ? static_cast<std::size_t>(node.right->type) : 0U)<<3)|node.local,node.location); break;
        case hir::ExprKind::next_permutation:
            expression(*node.left); emit(Op::next_permutation,node.left->type,0,node.location); break;
        case hir::ExprKind::combinatorics: {
            expression(*node.left); expression(*node.right);
            const auto method=static_cast<CombinatorMethod>(node.local);
            emit(method==CombinatorMethod::combinations ? Op::combinations : method==CombinatorMethod::permutations ? Op::permutations : Op::partial_permutations,node.left->type,(static_cast<std::size_t>(node.type)<<16)|static_cast<std::size_t>(node.operation_type),node.location); break;
        }

        default: throw Error("E_HIR",node.location,"Invalid expression dispatch");
        }
    }
    ABC_BYTECODE_NOINLINE void expression_part_2(const hir::Expr& node) {
        switch(node.kind) {
        case hir::ExprKind::cartesian_power:
            expression(*node.left); expression(*node.right);
            emit(Op::cartesian_power,node.left->type,(static_cast<std::size_t>(node.type)<<16)|static_cast<std::size_t>(node.operation_type),node.location); break;
        case hir::ExprKind::sequence_zip: {
            const bool cartesian=node.operation=="cartesian";
            for (const auto& argument:node.arguments) expression(*argument);
            if (node.right) { expression(*node.right); emit(cartesian ? Op::sequence_cartesian_value : Op::sequence_zip_value,node.type,((node.local>>9)<<16)|static_cast<std::size_t>(node.right->type),node.location); }
            else emit(cartesian ? Op::sequence_cartesian : Op::sequence_zip,node.type,node.local,node.location);
            break;
        }
        case hir::ExprKind::sequence_predicate:
            expression(*node.left);
            if (node.right) { expression(*node.right); emit(Op::sequence_predicate_value,node.left->type,((node.local>>8)<<16)|static_cast<std::size_t>(node.right->type),node.location); }
            else emit(Op::sequence_predicate,node.left->type,node.local,node.location);
            break;
        case hir::ExprKind::sequence_transform: {
            expression(*node.left);
            if (node.right) {
                expression(*node.right);
                const auto op=node.operation=="where" ? Op::sequence_where_value : node.operation=="takewhile" ? Op::sequence_takewhile_value : node.operation=="skipwhile" ? Op::sequence_skipwhile_value
                    : node.operation=="selectmany" ? Op::sequence_flatmap_value : Op::sequence_select_value;
                emit(op,node.left->type,(static_cast<std::size_t>(node.type)<<16)|static_cast<std::size_t>(node.right->type),node.location);
            } else emit(node.operation=="where" ? Op::sequence_where : node.operation=="takewhile" ? Op::sequence_takewhile : node.operation=="skipwhile" ? Op::sequence_skipwhile : node.operation=="selectmany" ? Op::sequence_flatmap : Op::sequence_select,node.left->type,(static_cast<std::size_t>(node.type)<<8)|node.local,node.location);
            break;
        }
        case hir::ExprKind::sequence_set:
            for(const auto& argument:node.arguments)expression(*argument);emit(Op::sequence_set,node.type,node.local,node.location);break;
        case hir::ExprKind::sequence_concat: case hir::ExprKind::sequence_equal: case hir::ExprKind::sequence_default:
            expression(*node.left); expression(*node.right);for(const auto& argument:node.arguments)expression(*argument);
            emit(node.kind==hir::ExprKind::sequence_equal ? Op::sequence_equal : node.kind==hir::ExprKind::sequence_default ? Op::sequence_default : Op::sequence_concat,node.left->type,node.kind==hir::ExprKind::sequence_equal ? node.local : 0,node.location); break;
        case hir::ExprKind::sequence_slice:
            expression(*node.left); expression(*node.right); emit(Op::sequence_slice,node.left->type,node.local,node.location); break;
        case hir::ExprKind::sequence_query:
            expression(*node.left); if (node.right) expression(*node.right);for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::sequence_query,node.left->type,node.local,node.location); break;
        case hir::ExprKind::encoding_call: {
            const auto parameters=native_resource_parameters(program_,node.operation_type,node.local);
            if (parameters.size()!=node.arguments.size())
                throw Error("E_BYTECODE",node.location,"Invalid native resource arguments");
            for (std::size_t i=0;i<parameters.size();++i) {
                const auto& argument=*node.arguments[i];
                if (parameters[i]==reference_type(argument.type)) reference(argument);
                else expression(argument);
            }
            emit(Op::encoding_call,node.operation_type,node.local,node.location);break;
        }
        case hir::ExprKind::school_ip:
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::school_ip,node.operation_type,node.local,node.location); break;
        case hir::ExprKind::school_minmax:
            expression(*node.left); emit(Op::school_minmax,node.left->type,static_cast<std::size_t>(node.type),node.location); break;
        case hir::ExprKind::school_table_print:
            expression(*node.left); for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::school_table_print,node.left->type,0,node.location); break;
        case hir::ExprKind::school_table: {
            const auto matrix=node.temporaries[0],row=node.temporaries[1],count=node.temporaries[2];
            const auto load=[&](std::size_t index) { local(Op::load,index,node.location); };
            const auto store=[&](std::size_t index) { local(Op::store,index,node.location); };
            const auto number=[&](std::int32_t n) { constant(n,node.location); };
            const auto operation=[&](Op op,Type type=Type::integer) { emit(op,type,0,node.location); };
            const auto increment=[&](std::size_t index) { load(index); number(1); operation(Op::add); store(index); };
            expression(*node.left); store(count);
            if (node.right) { expression(*node.right); store(node.temporaries.back()); }
            load(count); operation(Op::school_table_new,node.type); store(matrix);
            number(0); store(row);
            const auto start=code_->size();
            load(row); load(matrix); number(0); emit(Op::array_query,node.type,static_cast<std::size_t>(ArrayQuery::length),node.location);
            operation(Op::less); const auto finish=emit(Op::jump_false,Type::invalid,0,node.location);
            if (node.operation_type!=Type::invalid) {
                const auto values=node.temporaries[3],column=node.temporaries[4];
                load(count); operation(Op::array_new,node.operation_type); store(values); number(0); store(column);
                const auto begin_column=code_->size(); load(column); load(count); operation(Op::less);
                const auto end_column=emit(Op::jump_false,Type::invalid,0,node.location);
                load(values); load(column); operation(Op::ref_index,node.operation_type);
                load(row); load(count); load(column); operation(Op::subtract); number(1); operation(Op::subtract);
                operation(Op::shift_right); number(1); operation(Op::bit_and); number(0); operation(Op::not_equal); operation(Op::store_ref,Type::boolean);
                load(matrix); load(row); load(column); operation(Op::ref_index,node.type);
                load(values); load(column); operation(Op::get_index,node.operation_type); operation(Op::store_ref,Type::boolean);
                increment(column); emit(Op::jump,Type::invalid,begin_column,node.location); (*code_)[end_column].operand=code_->size();
                load(matrix); load(row); load(count); operation(Op::ref_index,node.type);
                if (node.right) load(node.temporaries.back());
                load(values);
            } else {
                const auto arity=node.right ? type_info(program_,node.right->type).parameters.size() : program_.routines[node.local].parameters.size();
                for (std::size_t column=0;column<arity;++column) {
                    load(matrix); load(row); number(static_cast<std::int32_t>(column)); operation(Op::ref_index,node.type);
                    load(row); number(static_cast<std::int32_t>(arity-column-1)); operation(Op::shift_right);
                    number(1); operation(Op::bit_and); number(0); operation(Op::not_equal); operation(Op::store_ref,Type::boolean);
                }
                load(matrix); load(row); load(count); operation(Op::ref_index,node.type);
                if (node.right) load(node.temporaries.back());
                for (std::size_t column=0;column<arity;++column) {
                    load(matrix); load(row); number(static_cast<std::int32_t>(column)); operation(Op::get_index,node.type);
                }
            }
            if (node.right) emit(Op::call_value,node.right->type,0,node.location);
            else emit(Op::call_user,Type::boolean,node.local,node.location);
            operation(Op::store_ref,Type::boolean);
            increment(row); emit(Op::jump,Type::invalid,start,node.location); (*code_)[finish].operand=code_->size(); load(matrix); break;
        }

        default: throw Error("E_HIR",node.location,"Invalid expression dispatch");
        }
    }
    ABC_BYTECODE_NOINLINE void expression_part_3(const hir::Expr& node) {
        switch(node.kind) {
        case hir::ExprKind::tuple_literal: case hir::ExprKind::tuple_construct: case hir::ExprKind::school_pair:
            for (const auto& argument:node.arguments) expression(*argument);
            emit(node.kind==hir::ExprKind::school_pair ? Op::school_pair : Op::tuple_literal,node.type,0,node.location); break;
        case hir::ExprKind::school_fold:
            expression(*node.left); emit(Op::school_fold,node.left->type,node.local,node.location); break;
        case hir::ExprKind::replace_last: case hir::ExprKind::swap_substrings:
            reference(*node.arguments[0]); expression(*node.arguments[1]); expression(*node.arguments[2]);
            emit(node.kind==hir::ExprKind::replace_last ? Op::replace_last : Op::swap_substrings,Type::string,0,node.location); break;
        case hir::ExprKind::replace_many:
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::replace_many,node.arguments[1]->type,static_cast<std::size_t>(node.arguments[2]->type),node.location); break;
        case hir::ExprKind::school_list:
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::school_list,node.operation_type,node.local,node.location); break;
        case hir::ExprKind::string_array:
            expression(*node.left); if (node.right) expression(*node.right);
            emit(Op::string_array,node.type,node.local,node.location); break;
        case hir::ExprKind::string_read:
            expression(*node.left); reference(*node.right);
            for (const auto& argument:node.arguments) reference(*argument);
            emit(Op::string_read,node.type,node.local,node.location); break;
        case hir::ExprKind::number_conversion:
            expression(*node.left); reference(*node.right);
            for (const auto& argument:node.arguments) reference(*argument);
            emit(node.local==0 ? Op::convert_string : node.local==2 ? Op::val : Op::try_parse,node.local==0 ? node.left->type : node.right->type,node.local==3 ? 1U : 0U,node.location); break;
        case hir::ExprKind::try_read:
            reference(*node.left); expression(*node.right); emit(Op::try_read,node.left->type,0,node.location); break;
        case hir::ExprKind::type_operation:
            expression(*node.left);emit(Op::type_operation,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::object_text:
            expression(*node.left); if (node.right) expression(*node.right);
            emit(Op::object_text,node.left->type,node.local,node.location); break;
        case hir::ExprKind::write_matrix:
            expression(*node.left); for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::write_matrix,node.left->type,node.local,node.location); break;

        default: throw Error("E_HIR",node.location,"Invalid expression dispatch");
        }
    }
    ABC_BYTECODE_NOINLINE void expression_part_4(const hir::Expr& node) {
        switch(node.kind) {
        case hir::ExprKind::array_query:
            expression(*node.left); if (node.right) expression(*node.right);
            emit(Op::array_query,node.left->type,node.local,node.location); break;
        case hir::ExprKind::read_array:
            expression(*node.left); emit(Op::read_array,node.left->type,0,node.location); break;
        case hir::ExprKind::write_array:
            expression(*node.left); expression(*node.right); emit(Op::write_array,node.left->type,node.local,node.location); break;
        case hir::ExprKind::swap_values:
            reference(*node.arguments[0]); reference(*node.arguments[1]);
            emit(Op::swap_values,node.arguments[0]->type,0,node.location); break;
        case hir::ExprKind::sequence_mutate:
            if (node.left->type==Type::string) reference(*node.left); else expression(*node.left);
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::sequence_mutate,node.left->type,node.local,node.location); break;
        case hir::ExprKind::literal: constant(node.value, node.location); break;
        case hir::ExprKind::local: if(node.left)expression(*node.left);local(Op::load,node.local,node.location); break;
        case hir::ExprKind::file_output:
            if (node.left) expression(*node.left);
            for (const auto& argument:node.arguments) expression(*argument);
            if (!node.left && node.local<=static_cast<std::size_t>(TextOutput::writeln))
                emit(Op::console_output,Type::unit,node.arguments.size()*2+node.local,node.location);
            else
                emit(node.left?Op::file_output:Op::print_output,node.left?Type::text_file:Type::unit,
                    node.arguments.size()*4+node.local,node.location);
            break;
        case hir::ExprKind::linked_call:
            if (node.left) expression(*node.left);
            for (const auto& argument : node.arguments) expression(*argument);
            emit(Op::linked_call,node.left ? node.left->type : node.type,node.local,node.location); break;
        case hir::ExprKind::association_call:
            expression(*node.left);
            for (const auto& argument : node.arguments) expression(*argument);
            emit(Op::association_call,node.left->type,node.local,node.location); break;
        case hir::ExprKind::buffer_call:
            if (node.left) expression(*node.left);
            for (const auto& argument : node.arguments) expression(*argument);
            emit(Op::buffer_call,node.left ? node.left->type : node.type,node.local,node.location); break;
        case hir::ExprKind::endpoint_call:
            expression(*node.left);
            for (const auto& argument : node.arguments) expression(*argument);
            emit(Op::endpoint_call,node.left->type,node.local,node.location); break;

        default: throw Error("E_HIR",node.location,"Invalid expression dispatch");
        }
    }
    ABC_BYTECODE_NOINLINE void expression_part_5(const hir::Expr& node) {
        switch(node.kind) {
        case hir::ExprKind::sequence_group:
            expression(*node.left);expression(*node.right);for(const auto& argument:node.arguments)expression(*argument);emit(Op::sequence_group,node.type,node.local|(static_cast<std::size_t>(node.right->type)<<16U),node.location);break;
        case hir::ExprKind::grouped_values:
            expression(*node.left);emit(Op::grouped_values,node.type,static_cast<std::size_t>(node.left->type)|(node.operation_type==Type::invalid ? 0U : static_cast<std::size_t>(node.operation_type)<<16U),node.location);break;
        case hir::ExprKind::require_target:
            expression(*node.left);emit(Op::require_method_target,node.type,node.local,node.location);break;
        case hir::ExprKind::cache_value:
            expression(*node.left);local(Op::store,node.local,node.location);local(Op::load,node.local,node.location);break;
        case hir::ExprKind::evaluate_then:
            expression(*node.left);if(node.left->type!=Type::unit)emit(Op::drop,node.left->type,0,node.location);expression(*node.right);break;
        case hir::ExprKind::new_set_hash:
            expression(*node.left);emit(Op::new_set_call,node.left->type,static_cast<std::size_t>(NewSetMethod::raw_hash),node.location);break;
        case hir::ExprKind::print_call:
            for(const auto& argument:node.arguments)expression(*argument);emit(Op::print_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::empty_call:
            for(const auto& argument:node.arguments)expression(*argument);emit(Op::empty_call,node.type,node.local,node.location);break;
        case hir::ExprKind::new_set_call: {
            const bool ref=(node.local&128U)!=0;
            for(std::size_t i=0;i<node.arguments.size();++i)if(i==0 && ref)reference(*node.arguments[i]);else expression(*node.arguments[i]);
            emit(Op::new_set_call,node.operation_type,node.local,node.location);break;
        }
        case hir::ExprKind::interface_cast:
            expression(*node.left);emit(Op::interface_cast,node.left->type,(static_cast<std::size_t>(node.type)<<1U)|node.local,node.location);break;
        case hir::ExprKind::interface_call: interface_expression(node);break;
        case hir::ExprKind::enumerator_call:
            if(enumerator_parameter(node.operation_type,static_cast<EnumeratorMethod>(node.local&255U))==reference_type(node.operation_type))reference(*node.left);else expression(*node.left);emit(Op::enumerator_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::dictionary_call: {
            const auto method=static_cast<DictionaryMethod>(node.local&255U);
            for(std::size_t i=0;i<node.arguments.size();++i)if((method==DictionaryMethod::try_get_value && i==2) || method==DictionaryMethod::enumerator_move || method==DictionaryMethod::enumerator_reset)reference(*node.arguments[i]);else expression(*node.arguments[i]);
            emit(Op::dictionary_call,node.operation_type,node.local,node.location);break;
        }
        case hir::ExprKind::hash_set_call: {
            const auto method=static_cast<HashSetMethod>(node.local&255U);
            for(std::size_t i=0;i<node.arguments.size();++i)if((i==0 && hash_set_reference(method)) || (i==2 && method==HashSetMethod::try_get_value))reference(*node.arguments[i]);else expression(*node.arguments[i]);
            emit(Op::hash_set_call,node.operation_type,node.local,node.location);break;
        }
        case hir::ExprKind::ordinal_range_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::ordinal_range_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::sorted_set_call:
            for(std::size_t i=0;i<node.arguments.size();++i){
                const auto method=static_cast<SortedSetMethod>(node.local);
                if((i==0 && sorted_set_reference(method)) || (i==2 && method==SortedSetMethod::try_get_value))
                    reference(*node.arguments[i]);
                else expression(*node.arguments[i]);
            }
            emit(Op::sorted_set_call,node.operation_type,node.local,node.location);break;

        default: throw Error("E_HIR",node.location,"Invalid expression dispatch");
        }
    }
    ABC_BYTECODE_NOINLINE void expression_part_6(const hir::Expr& node) {
        switch(node.kind) {
        case hir::ExprKind::real_interval_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::real_interval_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::compound_call:
            if(compound_reference(static_cast<CompoundMethod>(node.local)))reference(*node.left);else expression(*node.left);
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::compound_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::ini_call:
            for(const auto& argument:node.arguments)expression(*argument);
            if(node.local==static_cast<unsigned>(IniMethod::construct))
                for(const auto& type:program_.static_classes)
                    if(type.owner==node.operation_type)emit(Op::call_user,Type::unit,type.initializer,node.location);
            emit(Op::ini_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::comparer_create:
            for(const auto& argument:node.arguments)expression(*argument);emit(Op::comparer_create,node.type,node.local,node.location);break;
        case hir::ExprKind::comparable_call:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::comparable_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::enum_call: {
            for(const auto& argument:node.arguments)expression(*argument);
            const auto extra=node.local==static_cast<std::size_t>(EnumMethod::has_flag) ? static_cast<std::size_t>(node.arguments[1]->type)<<8U : 0U;
            emit(Op::enum_call,node.operation_type,node.local|extra,node.location);break;
        }
        case hir::ExprKind::text_lines:
            expression(*node.left);emit(Op::text_lines,node.type,0,node.location);break;
        case hir::ExprKind::read_lines:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::read_lines,node.type,node.arguments.size()==2 ? static_cast<std::size_t>(node.arguments.back()->type) : 0,node.location);break;
        case hir::ExprKind::write_lines:
            for(const auto& argument:node.arguments)expression(*argument);
            emit(Op::write_lines,node.arguments[1]->type,node.arguments.size()==3 ? static_cast<std::size_t>(node.arguments.back()->type) : 0,node.location);break;
        case hir::ExprKind::sort_call:
            if(sort_reference(program_,node.operation_type,node.local))reference(*node.left);else expression(*node.left);
            for(const auto& argument:node.arguments)expression(*argument);if(node.right)expression(*node.right);emit(Op::sort_call,node.operation_type,node.local,node.location);break;
        case hir::ExprKind::array_copy: case hir::ExprKind::array_high: case hir::ExprKind::sequence_sort: case hir::ExprKind::sequence_fill:
            expression(*node.left);
            if (node.right) expression(*node.right);
            emit(node.kind==hir::ExprKind::array_copy ? Op::array_copy : node.kind==hir::ExprKind::array_high ? Op::array_high
                : node.kind==hir::ExprKind::sequence_sort ? Op::sequence_sort : Op::sequence_fill,node.left->type,node.local,node.location); break;
        case hir::ExprKind::null_literal: throw Error("E_HIR",node.location,"Unresolved nil type");

        default: throw Error("E_HIR",node.location,"Invalid expression dispatch");
        }
    }
    ABC_BYTECODE_NOINLINE void expression_part_7(const hir::Expr& node) {
        switch(node.kind) {
        case hir::ExprKind::random_array: case hir::ExprKind::fill_random_array:
            if (node.left) expression(*node.left);
            for (const auto& argument:node.arguments) expression(*argument);
            emit(node.kind==hir::ExprKind::random_array ? Op::random_array : Op::fill_random_array,
                node.left ? node.left->type : node.type,node.local,node.location); break;
        case hir::ExprKind::default_value:
            if (node.operation=="new" && compound(node.type) && type_info(program_,node.type).kind==CompoundKind::object_class)
                for (const auto& type:program_.static_classes)
                    if (type.owner==node.type)emit(Op::call_user,Type::unit,type.initializer,node.location);
            emit(Op::make_default,node.type,(node.operation=="default"?0:record_initializer_operand(program_,node.type)<<2U)|(node.operation=="new"?1U:node.operation=="default"?2U:0U),node.location);
            break;
        case hir::ExprKind::index:
            expression(*node.left); expression(*node.right);
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::get_index,node.left->type,0,node.location); break;
        case hir::ExprKind::field:
            expression(*node.left); emit(Op::get_field,node.left->type,node.local,node.location); break;
        case hir::ExprKind::length:
            expression(*node.left); emit(Op::length,node.left->type,node.local,node.location); break;
        case hir::ExprKind::array_new:
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::array_new,node.type,node.operation=="raw_literal"?raw_array_initializer:record_initializer_operand(program_,type_info(program_,node.type).element),node.location); break;
        case hir::ExprKind::array_initialized: {
            expression(*node.left); local(Op::store,node.local,node.location);
            if(node.right){reference(*node.right);local(Op::load,node.local,node.location);emit(Op::store_ref,node.type,0,node.location);}
            const auto rank=type_info(program_,node.type).rank;
            const auto storage=type_info(program_,node.type).kind==CompoundKind::fixed_array?type_info(program_,node.type).key:node.type;
            const auto columns=rank==2 ? static_cast<std::size_t>(std::get<std::int32_t>(node.value)) : 0;
            for (std::size_t i=0;i<node.arguments.size();++i) {
                local(Op::load,node.local,node.location);
                if(storage!=node.type)emit(Op::encoding_call,node.type,static_cast<unsigned>(FixedMethod::view),node.location);
                constant(static_cast<std::int32_t>(rank==2 ? i/columns : i),node.location);
                if (rank==2) constant(static_cast<std::int32_t>(i%columns),node.location);
                emit(Op::ref_index,storage,0,node.location); expression(*node.arguments[i]);
                emit(Op::store_ref,type_info(program_,node.type).element,0,node.arguments[i]->location);
            }
            local(Op::load,node.local,node.location); break;
        }
        case hir::ExprKind::array_literal:
            for (const auto& argument : node.arguments) expression(*argument);
            emit(Op::array_literal,node.type,node.arguments.size(),node.location); break;
        case hir::ExprKind::routine_value:
            if(node.left){
                expression(*node.left);
                if(node.operation!="$capture_value" && ((!scalar(node.left->type) && !enumeration(program_,node.left->type)) || node.left->type==Type::string)
                    && !(compound(node.left->type) && type_info(program_,node.left->type).kind==CompoundKind::new_set))
                    emit(Op::require_method_target,node.left->type,node.operation=="$object_nonvirtual" ? 2U : node.operation=="virtual" ? 1U : 0U,node.location);
                emit(Op::fresh_local,node.left->type,node.temporaries.at(0),node.location);
            }
            emit(Op::routine_value,node.type,node.local,node.location); break;
        case hir::ExprKind::value_call: {
            expression(*node.left);
            const auto& signature=type_info(program_,node.left->type);
            for (std::size_t n=0;n<node.arguments.size();++n) {
                if (signature.parameters[n].by_reference) reference(*node.arguments[n]); else expression(*node.arguments[n]);
            }
            emit(Op::call_value,node.left->type,0,node.location); break;
        }
        case hir::ExprKind::class_construct: {
            const auto& signature=program_.routines[node.local];
            for (std::size_t i=0;i<node.arguments.size();++i) {
                if (signature.parameters[i+1].by_reference) reference(*node.arguments[i]);else expression(*node.arguments[i]);
            }
            if (type_info(program_,node.type).kind==CompoundKind::object_class)
                for (const auto& type:program_.static_classes)
                    if (type.owner==node.type)emit(Op::call_user,Type::unit,type.initializer,node.location);
            emit(Op::construct_user,node.type,node.local,node.location);break;
        }
        case hir::ExprKind::property_access: {
            if (!node.getter) throw Error("E_TYPE",node.location,"Property is write-only");
            if(node.operation=="static"){const auto& signature=program_.routines.at(*node.getter);if(node.arguments.size()!=signature.parameters.size())throw Error("E_TYPE",node.location,"Indexed property requires indices","Для индексируемого свойства нужны индексы");for(const auto& index:node.arguments)expression(*index);emit(Op::call_user,node.type,*node.getter,node.location);break;}
            if(node.arguments.size()!=(node.operation=="interface"?interface_contract(program_.types,node.operation_type).at(*node.getter).parameters.size():program_.routines.at(*node.getter).parameters.size()-1))throw Error("E_TYPE",node.location,"Indexed property requires indices","Для индексируемого свойства нужны индексы");
            const bool interface=node.operation=="interface";
            if(!interface && program_.routines.at(*node.getter).parameters.at(0).by_reference)reference(*node.left);
            else expression(*node.left);
            for(const auto& index:node.arguments)expression(*index);
            const auto op=interface ? Op::interface_call
                : program_.routines.at(*node.getter).virtual_root && node.operation!="$inherited" ? Op::call_virtual : Op::call_user;
            if(op==Op::call_user && program_.routines.at(*node.getter).abstract_method)
                throw Error("E_TYPE",node.location,"Cannot call an abstract base member","Нельзя вызвать абстрактный метод базового класса");
            emit(op,interface ? node.operation_type : node.type,*node.getter,node.location);
            break;
        }

        default: throw Error("E_HIR",node.location,"Invalid expression dispatch");
        }
    }
    ABC_BYTECODE_NOINLINE void expression_part_8(const hir::Expr& node) {
        switch(node.kind) {
        case hir::ExprKind::initialize_base_fields:
            expression(*node.left);
            emit(Op::initialize_base_fields,node.operation_type,0,node.location);
            break;
        case hir::ExprKind::user_call:
        case hir::ExprKind::base_constructor_call: {
            if(node.operation=="$static_init"){emit(Op::call_user,Type::unit,program_.static_classes.at(node.local).initializer,node.location);break;}
            const auto& signature = program_.routines[node.local];
            for (std::size_t n = 0; n < node.arguments.size(); ++n) {
                if (signature.parameters[n].by_reference) reference(*node.arguments[n]); else expression(*node.arguments[n]);
            }
            const auto op=node.kind==hir::ExprKind::base_constructor_call ? Op::call_base_constructor
                : signature.virtual_root && node.operation!="$inherited" ? Op::call_virtual : Op::call_user;
            emit(op,
                node.type,node.local,node.location); break;
        }
        case hir::ExprKind::list_add: case hir::ExprKind::list_remove: case hir::ExprKind::list_clear: case hir::ExprKind::list_contains:
            expression(*node.left);
            for (const auto& argument : node.arguments) expression(*argument);
            emit(node.kind == hir::ExprKind::list_add ? Op::list_add : node.kind == hir::ExprKind::list_remove ? Op::list_remove
                : node.kind == hir::ExprKind::list_clear ? Op::list_clear : Op::list_contains,node.left->type,0,node.location); break;
        case hir::ExprKind::convert:
            expression(*node.left);
            emit(Op::convert, node.type, 0, node.location);
            break;
        case hir::ExprKind::call: {
            const auto& signature=stdlib::signatures()[node.local];
            for(std::size_t n=0;n<node.arguments.size();++n){
                if(signature.reference_index==n)reference(*node.arguments[n]);
                else expression(*node.arguments[n]);
            }
            emit(Op::call_builtin, node.type, node.local, node.location);
            break;
        }
        case hir::ExprKind::unary:
            expression(*node.left);
            if (node.operation != "+") emit(node.operation == "not" ? node.type==Type::boolean ? Op::logical_not : Op::bit_not : Op::negate,
                node.type, 0, node.location);
            break;
        case hir::ExprKind::pointer_call:
            if (node.local==static_cast<std::size_t>(PointerMethod::load)) expression(*node.left);
            else reference(*node.left);
            emit(Op::pointer_call,node.operation_type,node.local,node.location);
            break;
        case hir::ExprKind::object_cast: {
            const bool unbox=node.left->type==node.operation_type;
            const auto payload=unbox ? node.type : node.left->type;
            expression(*node.left);
            emit(Op::object_cast,node.operation_type,(static_cast<std::size_t>(payload)<<1U)|static_cast<std::size_t>(unbox),node.location);
            break;
        }
        case hir::ExprKind::binary: {
            expression(*node.left);
            if ((node.operation == "and" || node.operation == "or") && node.type==Type::boolean) {
                const auto branch = emit(Op::jump_false, Type::invalid, 0, node.location);
                if (node.operation == "and") expression(*node.right);
                else constant(true, node.location);
                const auto finish = emit(Op::jump, Type::invalid, 0, node.location);
                (*code_)[branch].operand = code_->size();
                if (node.operation == "and") constant(false, node.location);
                else expression(*node.right);
                (*code_)[finish].operand = code_->size();
                break;
            }
            expression(*node.right);
            emit(binary_operation(node.operation), node.left->type, 0, node.location);
            break;
        }
        default: throw Error("E_HIR",node.location,"Invalid expression dispatch");
        }
    }
    ABC_BYTECODE_NOINLINE void case_selection(const hir::Stmt& node) {
        if (node.expression) {
            expression(*node.expression);
            if (node.statements.empty()) emit(Op::drop,node.expression->type,0,node.location);
            else local(Op::store,node.local,node.location);
        }
        std::vector<std::size_t> exits;
        for (const auto& arm:node.statements) {
            std::vector<std::size_t> matches;
            for (const auto& test:arm.arguments) {
                expression(*test);
                const auto mismatch=emit(Op::jump_false,Type::invalid,0,test->location);
                matches.push_back(emit(Op::jump,Type::invalid,0,test->location));
                (*code_)[mismatch].operand=code_->size();
            }
            const auto next_arm=emit(Op::jump,Type::invalid,0,arm.location);
            for (const auto match:matches) (*code_)[match].operand=code_->size();
            statement(*arm.body);
            exits.push_back(emit(Op::jump,Type::invalid,0,arm.location));
            (*code_)[next_arm].operand=code_->size();
        }
        if (node.alternative) statement(*node.alternative);
        for (const auto exit:exits) (*code_)[exit].operand=code_->size();
    }
    void statement(const hir::Stmt& node) {
        switch (node.kind) {
        case hir::StmtKind::case_selection: case_selection(node); break;
        case hir::StmtKind::block:
            for (const auto& child : node.statements) statement(child);
            break;
        case hir::StmtKind::break_stmt: case hir::StmtKind::continue_stmt: {
            if (loops_.empty()) throw Error("E_HIR",node.location,"Loop jump has no enclosing loop");
            auto& jumps=node.kind==hir::StmtKind::break_stmt ? loops_.back().breaks : loops_.back().continues;
            jumps.push_back(emit(Op::jump,Type::invalid,0,node.location)); break;
        }
        case hir::StmtKind::assign:
            if(node.deferred_write&&node.target&&node.target->kind==hir::ExprKind::local&&node.target->left){expression(*node.expression);expression(*node.target->left);local(Op::store,node.target->local,node.location);break;}
            if(node.deferred_write && node.target && node.target->kind==hir::ExprKind::index && !string_type(node.target->left->type)) {
                expression(*node.target->left);expression(*node.target->right);
                for(const auto& argument:node.target->arguments)expression(*argument);
                expression(*node.expression);emit(Op::store_index,node.target->left->type,0,node.location);
            } else if(node.deferred_write && node.target && node.target->kind==hir::ExprKind::field && type_info(program_,node.target->left->type).kind==CompoundKind::object_class) {
                expression(*node.target->left);expression(*node.expression);emit(Op::store_field,node.target->left->type,node.target->local,node.location);
            } else if (node.target && node.target->kind==hir::ExprKind::index && string_type(node.target->left->type)) {
                reference(*node.target->left); expression(*node.target->right); expression(*node.expression);
                emit(Op::set_character,node.target->left->type,0,node.location);
            }
            else if (node.target) { reference(*node.target); expression(*node.expression); emit(Op::store_ref,node.target->type,0,node.location); }
            else {
                if(node.declaration&&captured_.contains(node.local)&&node.expression->kind==hir::ExprKind::array_initialized&&node.expression->right&&node.expression->right->kind==hir::ExprKind::local&&node.expression->right->local==node.local){emit(Op::make_default,program_.locals[node.local].type,2,node.location);emit(Op::fresh_local,program_.locals[node.local].type,node.local,node.location);expression(*node.expression);local(Op::store,node.local,node.location);break;}
                expression(*node.expression);
                if (node.declaration && captured_.contains(node.local)) emit(Op::fresh_local,program_.locals[node.local].type,node.local,node.location);
                else local(Op::store,node.local,node.location);
            }
            break;
        case hir::StmtKind::string_mutation: {
            const auto& signature=stdlib::signatures()[node.local];
            const auto ref=stdlib::string_mutation_reference(signature.function).value();
            for (std::size_t i=0;i<node.arguments.size();++i) {
                if (i==ref) reference(*node.arguments[i]); else expression(*node.arguments[i]);
            }
            emit(Op::mutate_string,node.arguments[ref]->type,node.local,node.location); break;
        }
        case hir::StmtKind::resize_array:
            reference(*node.target);
            if (type_info(program_,node.target->type).rank==2) expression(*node.target);
            expression(*node.expression);
            for (const auto& argument:node.arguments) expression(*argument);
            emit(Op::resize_array,node.target->type,record_initializer_operand(program_,type_info(program_,node.target->type).element),node.location); break;
        case hir::StmtKind::call:
            expression(*node.expression);
            if (node.expression->type != Type::unit) emit(Op::drop,node.expression->type,0,node.location);
            break;
        case hir::StmtKind::return_stmt:
            if (routine_) {
                const auto& routine = program_.routines[*routine_];
                if (node.expression) { expression(*node.expression); local(Op::store,routine.result_local,node.location); }
                emit(Op::return_user,routine.result,0,node.location);
            } else emit(Op::halt,Type::invalid,0,node.location);
            break;
        case hir::StmtKind::print:
            if (node.target) expression(*node.target);
            for (const auto& argument : node.arguments) expression(*argument);
            if (node.target) emit(Op::file_output,Type::text_file,node.arguments.size()*4+static_cast<std::size_t>(node.newline ? TextOutput::writeln : TextOutput::write),node.location);
            else emit(Op::console_output,Type::unit,node.arguments.size()*2+(node.newline ? 1U : 0U),node.location);
            break;
        case hir::StmtKind::read:
            if (node.target && node.target->type==Type::text_file) {
                expression(*node.target);
                for (const auto& target:node.arguments) {
                    reference(*target); emit(Op::file_read,target->type,0,target->location);
                }
                if (node.newline) emit(Op::file_skip_line,Type::text_file,0,node.location);
                emit(Op::drop,Type::text_file,0,node.location); break;
            }
            // The original converter lowers Read(a,b) into separate calls.
            for (const auto& target:node.arguments) { reference(*target); emit(Op::read_console,Type::unit,2,target->location); }
            if (node.newline || node.arguments.empty()) emit(Op::read_console,Type::unit,node.newline ? 1U : 0U,node.location);
            break;
        case hir::StmtKind::for_step_check:
            expression(*node.expression);emit(Op::for_step_check,Type::integer,0,node.location);break;
        case hir::StmtKind::increment:
            reference(*node.target); if (node.expression) expression(*node.expression);
            emit(Op::increment,node.target->type,node.newline ? 1 : 0,node.location); break;
        case hir::StmtKind::conditional: {
            expression(*node.expression);
            const auto branch = emit(Op::jump_false, Type::invalid, 0, node.location);
            statement(*node.body);
            const auto finish = emit(Op::jump, Type::invalid, 0, node.location);
            (*code_)[branch].operand = code_->size();
            if (node.alternative) statement(*node.alternative);
            (*code_)[finish].operand = code_->size();
            break;
        }
        case hir::StmtKind::loop: {
            const auto start = code_->size();
            expression(*node.expression);
            const auto branch = emit(Op::jump_false, Type::invalid, 0, node.location);
            loops_.emplace_back();
            statement(*node.body);
            emit(Op::jump, Type::invalid, start, node.location);
            (*code_)[branch].operand = code_->size();
            finish_loop(start);
            break;
        }
        case hir::StmtKind::repeat_loop: {
            const auto start=code_->size(); loops_.emplace_back();
            for (const auto& child:node.statements) statement(child);
            const auto condition=code_->size();
            expression(*node.expression); emit(Op::jump_false,Type::invalid,start,node.location);
            finish_loop(condition);
            break;
        }
        case hir::StmtKind::foreach_loop: {
            const auto sequence=node.expression->type;
            const bool lazy=compound(sequence) && type_info(program_,sequence).kind==CompoundKind::sequence;
            const auto index_type=lazy ? Type::int64 : Type::integer;
            const auto element=sequence==Type::string ? Type::character : type_info(program_,sequence).element;
            expression(*node.expression); if (lazy) emit(Op::sequence_begin,sequence,0,node.location);
            local(Op::store,node.sequence_local,node.location);
            local(Op::load,node.sequence_local,node.location); emit(Op::iteration_version,sequence,0,node.location);
            local(Op::store,node.version_local,node.location);
            constant(lazy ? Value{std::int64_t{0}} : Value{std::int32_t{0}},node.location); local(Op::store,node.index_local,node.location);
            const auto start=code_->size();
            local(Op::load,node.sequence_local,node.location);
            if (lazy) {
                local(Op::load,node.index_local,node.location); emit(Op::sequence_resume,sequence,0,node.location);
            } else {
                local(Op::load,node.version_local,node.location); emit(Op::iteration_check,sequence,0,node.location);
                local(Op::load,node.index_local,node.location); local(Op::load,node.sequence_local,node.location);
                emit(Op::length,sequence,0,node.location); emit(Op::less,index_type,0,node.location);
            }
            const auto done=emit(Op::jump_false,Type::invalid,0,node.location);
            local(Op::load,node.sequence_local,node.location); local(Op::load,node.index_local,node.location);
            emit(Op::get_index,sequence,sequence==Type::string || type_info(program_,sequence).rank==2 ? 1 : 0,node.location);
            if (element!=node.target->type) {
                if(node.local){
                    const auto intrinsic=node.local-1;
                    const auto converted=stdlib::signatures()[intrinsic].result;
                    emit(Op::call_builtin,converted,intrinsic,node.location);
                    if(converted!=node.target->type)emit(Op::convert,node.target->type,0,node.location);
                }
                else if(interface_compatible(program_.types,element,node.target->type))emit(Op::interface_cast,element,static_cast<std::size_t>(node.target->type)<<1U,node.location);
                else if (compound(node.target->type) && type_info(program_,node.target->type).kind==CompoundKind::sequence)
                    emit(Op::sequence_wrap,element,static_cast<std::size_t>(node.target->type),node.location);
                else emit(Op::convert,node.target->type,0,node.location);
            }
            local(Op::store,node.target->local,node.location);
            loops_.emplace_back(); statement(*node.body);
            const auto advance=code_->size();
            local(Op::load,node.index_local,node.location); constant(lazy ? Value{std::int64_t{1}} : Value{std::int32_t{1}},node.location);
            emit(Op::add,index_type,0,node.location); local(Op::store,node.index_local,node.location);
            emit(Op::jump,Type::invalid,start,node.location);
            (*code_)[done].operand=code_->size(); finish_loop(advance);
            if(lazy){local(Op::load,node.sequence_local,node.location);emit(Op::sequence_dispose,sequence,0,node.location);}
            break;
        }
        case hir::StmtKind::for_loop: {
            for (const auto& child:node.statements) statement(child);
            const auto type=node.target->type;
            const auto control=node.target->local;
            const auto compare=[&](Op op) {
                local(Op::load,control,node.location); local(Op::load,node.local,node.location);
                emit(op,type,0,node.location);
            };
            compare(node.newline ? Op::greater_equal : Op::less_equal);
            const auto empty=emit(Op::jump_false,Type::invalid,0,node.location);
            const auto start=code_->size(); loops_.emplace_back();
            statement(*node.body);
            const auto advance=code_->size();
            // Stop at the bound before incrementing, including MaxInt/MinInt64.
            compare(node.newline ? Op::greater : Op::less);
            const auto done=emit(Op::jump_false,Type::invalid,0,node.location);
            if (type==Type::character || type==Type::boolean || small_integer(type) || wide_unsigned(type) || enumeration(program_,type)) {
                reference(*node.target);
                if (type!=Type::boolean) constant(increment_step_type(type)==Type::int64 ? Value{std::int64_t{1}} : Value{std::int32_t{1}},node.location);
                emit(Op::increment,type,node.newline ? 1 : 0,node.location);
            } else {
                local(Op::load,control,node.location);
                constant(type==Type::integer ? Value{std::int32_t{1}} : Value{std::int64_t{1}},node.location);
                emit(node.newline ? Op::subtract : Op::add,type,0,node.location); local(Op::store,control,node.location);
            }
            emit(Op::jump,Type::invalid,start,node.location);
            (*code_)[empty].operand=(*code_)[done].operand=code_->size();
            finish_loop(advance);
            break;
        }
        }
    }
    void finish_loop(std::size_t continuation) {
        for (auto jump:loops_.back().breaks) (*code_)[jump].operand=code_->size();
        for (auto jump:loops_.back().continues) (*code_)[jump].operand=continuation;
        loops_.pop_back();
    }
    struct LoopJumps { std::vector<std::size_t> breaks,continues; };
    std::vector<LoopJumps> loops_;
    std::set<std::size_t> captured_;
    Program program_;
    std::vector<Instruction>* code_ = nullptr;
    std::optional<std::size_t> routine_;
};

[[noreturn]] void invalid(const Instruction& instruction, std::string message) {
    throw Error("E_BYTECODE", instruction.location, std::move(message));
}

bool valid_type(Type type) { return scalar(type); }
bool valid_utils_eval_types(const Program& program) {
    return std::any_of(program.types.begin(),program.types.end(),decimal_type)
        && std::any_of(program.types.begin(),program.types.end(),[](const auto& type){
            return type.kind==CompoundKind::record && type.native_record==NativeRecord::date_time;
        })
        && std::any_of(program.types.begin(),program.types.end(),guid_record_type)
        && std::any_of(program.types.begin(),program.types.end(),date_offset_record)
        && std::ranges::any_of(program.types,[&](const auto& type){return sql_decimal_shape(program.types,type);})
        && std::ranges::any_of(program.types,[&](const auto& type){return sql_money_shape(program.types,type);})
        && std::ranges::any_of(program.types,[&](const auto& type){return sql_date_time_shape(program.types,type);})
        && std::ranges::any_of(program.types,[&](const auto& type){return sql_guid_shape(program.types,type);})
        && std::ranges::any_of(program.types,[&](const auto& type){return sql_binary_shape(program.types,type);})
        && std::ranges::all_of(sql_scalar_types(),[&](const auto& sql){
            return std::ranges::any_of(program.types,[&](const auto& shape){
                return shape.name==sql.name && sql_scalar_shape(shape);
            });
        });
}
bool text_scalar(const Program& program,Type type){return scalar(type) || enumeration(program,type);}
bool has_parameterless_constructor(const Program& program,Type owner){
    for(std::size_t i=0;i<program.routines.size();++i){
        const auto& routine=program.routines[i];
        if(!routine.constructor || routine.owner!=owner)continue;
        bool required=false;
        for(std::size_t j=1;j<routine.parameters.size() && !required;++j){
            const auto& parameter=routine.parameters[j];
            if(parameter.variadic)continue;
            const auto name="$default_"+std::to_string(i)+"_"+std::to_string(j);
            required=std::none_of(program.routines.begin(),program.routines.end(),[&](const auto& helper){
                return helper.name==name && helper.parameters.empty() && helper.result==parameter.type;
            });
        }
        if(!required)return true;
    }
    return false;
}
bool value_transform(Op op) {
    return op==Op::sequence_select_value || op==Op::sequence_where_value || op==Op::sequence_flatmap_value
        || op==Op::sequence_takewhile_value || op==Op::sequence_skipwhile_value;
}
Routine value_signature(const Program& program,Type type,const Instruction& instruction) {
    if (!compound(type) || type_info(program,type).kind!=CompoundKind::callable) invalid(instruction,"Invalid library callable type");
    const auto& signature=type_info(program,type); Routine routine; routine.result=signature.element;
    for (const auto& parameter:signature.parameters) routine.parameters.push_back({0,parameter.type,parameter.by_reference,parameter.variadic});
    return routine;
}

} // namespace

Program hir::generate(Module module) { return Generator().generate(std::move(module)); }

static void verify_body(const Program& program, const std::vector<Instruction>& code, const Routine* routine) {
    if (code.empty() || code.size() > 1'000'000)
        throw Error("E_BYTECODE", {}, "Invalid instruction count");
    for (const auto& local : program.locals)
        if (!valid_value_type(program,local.type) || local.access!=MemberAccess::public_member) throw Error("E_BYTECODE", {}, "Invalid local type");

    auto allowed_local = [&](std::size_t index) {
        if (!routine) return program.locals[index].global;
        return std::find(routine->locals.begin(),routine->locals.end(),index) != routine->locals.end()
            || std::find(routine->captures.begin(),routine->captures.end(),index)!=routine->captures.end();
    };
    // Validate operands even in unreachable code before propagating stack types.
    for (const auto& instruction : code) {
        const auto type = instruction.type;
        if((instruction.op==Op::get_field || instruction.op==Op::ref_field || instruction.op==Op::store_field)
            && compound(type) && (type_info(program,type).name==property_info_class_name || type_info(program,type).name==parameter_info_class_name))
            invalid(instruction,"Reflection fields are private runtime metadata");
        switch (instruction.op) {
        case Op::combinations: case Op::permutations: case Op::partial_permutations: case Op::cartesian_power: {
            const auto result=instruction.operand>>16,array=instruction.operand&65535U;
            if (result<64 || result>=64+program.types.size() || array<64 || array>=64+program.types.size())
                invalid(instruction,"Invalid CartesianPower type metadata");
            const auto& output=type_info(program,static_cast<Type>(result));
            const auto& buffer=type_info(program,static_cast<Type>(array));
            if (output.kind!=CompoundKind::sequence || buffer.kind!=CompoundKind::array || buffer.rank!=1
                || output.element!=(type==Type::string ? Type::string : static_cast<Type>(array)))
                invalid(instruction,"Invalid CartesianPower output type");
            if (type==Type::string) {
                if (buffer.element!=Type::character) invalid(instruction,"Invalid CartesianPower character buffer");
            } else {
                if (!compound(type)) invalid(instruction,"Invalid CartesianPower source");
                const auto& input=type_info(program,type);
                if ((input.kind!=CompoundKind::array && input.kind!=CompoundKind::sequence) || input.rank!=1 || input.element!=buffer.element)
                    invalid(instruction,"Invalid CartesianPower source element");
            }
            break;
        }
        case Op::sequence_join:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || type_info(program,type).rank!=1
                || instruction.operand) invalid(instruction,"Invalid sequence join signature");
            break;
        case Op::list_copy: {
            const auto array=instruction.operand>>2;
            if (array<64 || array>=64+program.types.size() || !list_copy_signature_valid(program,type,static_cast<Type>(array),static_cast<ListCopy>(instruction.operand&3U)))
                invalid(instruction,"Invalid List copy signature");
            break;
        }
        case Op::list_capacity:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::list || type_info(program,type).rank!=1
                || instruction.operand>static_cast<std::size_t>(ListCapacity::construct)) invalid(instruction,"Invalid List capacity signature");
            break;
        case Op::list_bulk: {
            const auto input=instruction.operand>>1;
            if (input<64 || input>=64+program.types.size() || !list_bulk_signature_valid(program,type,static_cast<Type>(input)))
                invalid(instruction,"Invalid List range source signature");
            break;
        }
        case Op::list_operation: {
            const auto output=instruction.operand>>4,method=instruction.operand&15U;
            if (output>static_cast<std::size_t>(Type::first_compound)+program.types.size()
                || !list_operation_signature_valid(program,type,static_cast<Type>(output),static_cast<ListOperation>(method)))
                invalid(instruction,"Invalid List operation signature");
            break;
        }
        case Op::matrix_build: {
            const auto input=instruction.operand>>4,method=instruction.operand&15U;
            if (input<64 || input>=64+program.types.size() || method>static_cast<std::size_t>(MatrixBuild::columns_flat)
                || !matrix_build_signature_valid(program,type,static_cast<Type>(input),static_cast<MatrixBuild>(method)))
                invalid(instruction,"Invalid matrix construction signature");
            break;
        }
        case Op::collection_operation: {
            const auto output=instruction.operand>>16,callback=(instruction.operand&65535U)>>3,method=instruction.operand&7U;
            if ((output!=static_cast<std::size_t>(Type::unit) && (output<64 || output>=64+program.types.size()))
                || (callback && (callback<64 || callback>=64+program.types.size())) || method>static_cast<std::size_t>(CollectionOperation::replace)
                || !collection_signature_valid(program,type,static_cast<Type>(output),callback ? static_cast<Type>(callback) : Type::invalid,static_cast<CollectionOperation>(method)))
                invalid(instruction,"Invalid collection operation signature");
            break;
        }
        case Op::array_operation: {
            const auto output=instruction.operand>>8,method=instruction.operand&255U;
            if ((output!=static_cast<std::size_t>(Type::unit) && output!=static_cast<std::size_t>(Type::boolean)
                && output!=static_cast<std::size_t>(Type::integer) && output!=static_cast<std::size_t>(Type::int64)
                && (output<64 || output>=64+program.types.size()))
                || method>static_cast<std::size_t>(ArrayOperation::graphabc_path)
                || !array_operation_signature_valid(program,type,static_cast<Type>(output),static_cast<ArrayOperation>(method)))
                invalid(instruction,"Invalid array operation signature");
            break;
        }
        case Op::matrix_operation: {
            const auto output=instruction.operand>>16,array=(instruction.operand&65535U)>>4,method=instruction.operand&15U;
            if ((output!=static_cast<std::size_t>(Type::unit) && (output<64 || output>=64+program.types.size()))
                || array<64 || array>=64+program.types.size() || method>static_cast<std::size_t>(MatrixMethod::slice_range)
                || !matrix_signature_valid(program,type,static_cast<Type>(output),static_cast<Type>(array),static_cast<MatrixMethod>(method)))
                invalid(instruction,"Invalid matrix operation signature");
            break;
        }
        case Op::array_view: {
            const auto output=instruction.operand>>16,callback=(instruction.operand&65535U)>>3,method=instruction.operand&7U;
            if (output<64 || output>=64+program.types.size() || (callback && (callback<64 || callback>=64+program.types.size()))
                || method>static_cast<std::size_t>(ArrayViewMethod::by_column)
                || !array_view_signature_valid(program,type,static_cast<Type>(output),callback ? static_cast<Type>(callback) : Type::invalid,static_cast<ArrayViewMethod>(method)))
                invalid(instruction,"Invalid array view signature");
            break;
        }
        case Op::next_permutation:
            if (instruction.operand || !compound(type) || type_info(program,type).kind!=CompoundKind::array
                || type_info(program,type).rank!=1 || type_info(program,type).element!=Type::integer)
                invalid(instruction,"Invalid NextPermutation array metadata");
            break;
        case Op::generator: {
            const auto method=instruction.operand&255U,callback=instruction.operand>>8;
            if (method>static_cast<std::size_t>(GeneratorMethod::while_two) || callback<64 || callback>=64+program.types.size()
                || !generator_signature_valid(program,type,static_cast<Type>(callback),static_cast<GeneratorMethod>(method)))
                invalid(instruction,"Invalid generator signature");
            break;
        }
        case Op::sequence_snapshot: case Op::sequence_wrap: {
            const bool text=type==Type::string && instruction.op==Op::sequence_wrap;
            if ((!text && (!compound(type) || !enumerable_collection(type_info(program,type)) || type_info(program,type).rank!=1))
                || instruction.operand<64 || instruction.operand>=64+program.types.size()) invalid(instruction,"Invalid sequence view source");
            const auto& target=type_info(program,static_cast<Type>(instruction.operand));
            if (target.kind!=CompoundKind::sequence || target.element!=(text ? Type::character : type_info(program,type).element)) invalid(instruction,"Invalid sequence view element type");
            if (instruction.op==Op::sequence_snapshot && type_info(program,type).kind!=CompoundKind::array) invalid(instruction,"Seq snapshot requires an array");
            break;
        }
        case Op::sequence_repeat:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || instruction.operand) invalid(instruction,"Invalid SeqFill metadata");
            break;
        case Op::directory_sequence:
            if(instruction.operand>static_cast<std::size_t>(DirectorySequenceMethod::all_directories) || !directory_sequence_signature(program,type,static_cast<DirectorySequenceMethod>(instruction.operand)))invalid(instruction,"Invalid directory enumeration metadata");break;
        case Op::random_sequence:
            if(instruction.operand>static_cast<std::size_t>(RandomSequenceMethod::real) || !random_sequence_signature(program,type,static_cast<RandomSequenceMethod>(instruction.operand)))invalid(instruction,"Invalid random sequence metadata");break;
        case Op::sequence_partition:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || type_info(program,type).element!=Type::real || instruction.operand>1) invalid(instruction,"Invalid partition generator metadata");
            break;
        case Op::sequence_range:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || instruction.operand>1
                || (type_info(program,type).element!=Type::integer && type_info(program,type).element!=Type::character && type_info(program,type).element!=Type::big_integer && type_info(program,type).element!=Type::real)
                || (type_info(program,type).element==Type::real && instruction.operand!=1)) invalid(instruction,"Invalid Range metadata");
            break;
        case Op::sequence_aggregate: case Op::sequence_partial:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || !numeric_sequence_element(type_info(program,type).element)) invalid(instruction,"Invalid numeric sequence metadata");
            if (instruction.op==Op::sequence_aggregate) {
                if (instruction.operand>static_cast<std::size_t>(SequenceAggregate::product) || (instruction.operand==static_cast<std::size_t>(SequenceAggregate::product) && type_info(program,type).element==Type::single)) invalid(instruction,"Invalid numeric aggregate operation");
            } else if (instruction.operand || !partial_sum_element(type_info(program,type).element)) invalid(instruction,"Invalid PartialSum element or flags");
            break;
        case Op::sequence_cartesian_value: case Op::sequence_zip_value: {
            const auto arity=instruction.operand>>16;
            const auto signature=value_signature(program,static_cast<Type>(instruction.operand&65535U),instruction);
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || arity>3
                || signature.parameters.size()!=arity+2 || signature.result!=type_info(program,type).element
                || std::any_of(signature.parameters.begin(),signature.parameters.end(),[](const Parameter& p){return p.by_reference;}))
                invalid(instruction,"Invalid Zip callable signature");
            break;
        }
        case Op::sequence_cartesian: case Op::sequence_zip: {
            const auto callback=instruction.operand&511U,arity=instruction.operand>>9;
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || arity>3 || callback>program.routines.size())
                invalid(instruction,"Invalid Zip metadata");
            const auto element=type_info(program,type).element; const auto count=arity+2;
            if (callback) {
                const auto& signature=program.routines[callback-1];
                if (signature.parameters.size()!=count || signature.result!=element
                    || std::any_of(signature.parameters.begin(),signature.parameters.end(),[](const Parameter& p){return p.by_reference;}))
                    invalid(instruction,"Invalid Zip function signature");
            } else if (!compound(element) || type_info(program,element).kind!=CompoundKind::tuple || type_info(program,element).fields.size()!=count)
                invalid(instruction,"Invalid Zip tuple result");
            break;
        }
        case Op::sequence_predicate: case Op::sequence_predicate_value: {
            const bool dynamic=instruction.op==Op::sequence_predicate_value;
            const auto callback=instruction.operand&(dynamic ? 65535U : 255U),method=instruction.operand>>(dynamic ? 16 : 8);
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || (!dynamic && callback>=program.routines.size())
                || method>static_cast<std::size_t>(PredicateQuery::single_default)) invalid(instruction,"Invalid predicate query metadata");
            const auto value=dynamic ? value_signature(program,static_cast<Type>(callback),instruction) : Routine{};
            const auto& signature=dynamic ? value : program.routines[callback];
            if (signature.parameters.size()!=1 || signature.parameters[0].by_reference || signature.parameters[0].type!=type_info(program,type).element
                || signature.result!=Type::boolean) invalid(instruction,"Invalid predicate query signature");
            break;
        }
        case Op::sequence_select: case Op::sequence_where: case Op::sequence_flatmap: case Op::sequence_takewhile: case Op::sequence_skipwhile:
        case Op::sequence_select_value: case Op::sequence_where_value: case Op::sequence_flatmap_value: case Op::sequence_takewhile_value: case Op::sequence_skipwhile_value: {
            const bool dynamic=value_transform(instruction.op);
            const auto callback=instruction.operand&(dynamic ? 65535U : 255U),result=instruction.operand>>(dynamic ? 16 : 8);
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || (!dynamic && callback>=program.routines.size())
                || result<64 || result>=64+program.types.size()) invalid(instruction,"Invalid sequence callback metadata");
            const auto value=dynamic ? value_signature(program,static_cast<Type>(callback),instruction) : Routine{};
            const auto& signature=dynamic ? value : program.routines[callback]; const auto& output=type_info(program,static_cast<Type>(result));
            const auto element=type_info(program,type).element; const bool predicate=instruction.op==Op::sequence_where || instruction.op==Op::sequence_takewhile || instruction.op==Op::sequence_skipwhile
                || instruction.op==Op::sequence_where_value || instruction.op==Op::sequence_takewhile_value || instruction.op==Op::sequence_skipwhile_value,flatten=instruction.op==Op::sequence_flatmap || instruction.op==Op::sequence_flatmap_value;
            auto returned=signature.result;
            if (flatten) {
                if (returned==Type::string) returned=Type::character;
                else {
                    if (!compound(returned)) invalid(instruction,"SelectMany callback must return an enumerable type");
                    const auto& collection=type_info(program,returned);
                    if ((collection.kind!=CompoundKind::sequence && !indexed_sequence(collection.kind)) || collection.rank!=1) invalid(instruction,"Invalid SelectMany callback result");
                    returned=collection.element;
                }
            }
            if ((signature.parameters.size()!=1 && signature.parameters.size()!=2) || signature.parameters[0].by_reference || signature.parameters[0].type!=element
                || (signature.parameters.size()==2 && (signature.parameters[1].by_reference || signature.parameters[1].type!=Type::integer))
                || signature.result==Type::unit || (predicate && signature.result!=Type::boolean) || output.kind!=CompoundKind::sequence
                || output.element!=(predicate ? element : returned)) invalid(instruction,"Invalid sequence callback signature");
            break;
        }
        case Op::sequence_set:
            if(!sequence_set_signature(program,type,instruction.operand))invalid(instruction,"Invalid sequence set metadata");break;
        case Op::sequence_group:
            if(!grouping_signature(program,type,instruction.operand))invalid(instruction,"Invalid grouping metadata");break;
        case Op::grouped_values:
            if((instruction.operand>>16U)>65535U || !grouped_values_signature(program,type,static_cast<Type>(instruction.operand&65535U),instruction.operand>>16U ? static_cast<Type>(instruction.operand>>16U) : Type::invalid))invalid(instruction,"Invalid grouping values metadata");break;
        case Op::sequence_equal:
            if(!sequence_equal_signature_valid(program,type,instruction.operand))invalid(instruction,"Invalid SequenceEqual metadata");break;
        case Op::sequence_concat: case Op::sequence_default:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || instruction.operand) invalid(instruction,"Invalid Concat metadata");
            break;
        case Op::sequence_slice:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || instruction.operand>static_cast<std::size_t>(SequenceSlice::order_descending_ordinal) || instruction.operand==static_cast<std::size_t>(SequenceSlice::default_if_empty)) invalid(instruction,"Invalid sequence slicing metadata");
            if(ordinal_order(static_cast<SequenceSlice>(instruction.operand)) && type_info(program,type).element!=Type::string)invalid(instruction,"Ordinal Order requires String elements");
            break;
        case Op::sequence_query:
            if (!sequence_query_signature_valid(program,type,instruction.operand)) invalid(instruction,"Invalid sequence query metadata");
            break;
        case Op::sequence_dispose: case Op::sequence_resume: case Op::sequence_begin: case Op::sequence_count: case Op::sequence_array: case Op::sequence_list:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::sequence) invalid(instruction,"Sequence instruction requires a statically typed sequence");
            if (instruction.op==Op::sequence_array || instruction.op==Op::sequence_list) {
                if (instruction.operand<64 || instruction.operand>=64+program.types.size()) invalid(instruction,"Invalid sequence array result");
                const auto& result=type_info(program,static_cast<Type>(instruction.operand));
                const auto kind=instruction.op==Op::sequence_list ? CompoundKind::list : CompoundKind::array;
                if (result.kind!=kind || result.rank!=1 || result.element!=type_info(program,type).element) invalid(instruction,"Sequence collection element type mismatch");
            } else if (instruction.operand) invalid(instruction,"Invalid sequence flags");
            break;
        case Op::school_ip: {
            const auto method=static_cast<SchoolIPMethod>(instruction.operand&255U);
            if (!compound(type) || !school_ip_allowed(type_info(program,type).kind,method)) invalid(instruction,"Invalid IPv4 method owner or operation");
            if (school_ip_generator(method)) {
                const auto result=instruction.operand>>8;
                if (result<64 || result>=64+program.types.size()) invalid(instruction,"Invalid IPv4 generator result type");
                const auto& array=type_info(program,static_cast<Type>(result));
                if (array.kind!=CompoundKind::sequence || array.rank!=1 || array.element!=(method==SchoolIPMethod::ip_generate ? type_info(program,type).fields[0].type : Type::string))
                    invalid(instruction,"Invalid IPv4 generator element type");
            } else if (instruction.operand>>8) invalid(instruction,"Invalid IPv4 method flags");
            break;
        }
        case Op::school_minmax: {
            if (!compound(type) || (!indexed_sequence(type_info(program,type).kind) && type_info(program,type).kind!=CompoundKind::sequence) || type_info(program,type).rank!=1
                || instruction.operand<64 || instruction.operand>=64+program.types.size()) invalid(instruction,"Invalid School MinMax input");
            const auto element=type_info(program,type).element; const auto& tuple=type_info(program,static_cast<Type>(instruction.operand));
            if ((element!=Type::integer && element!=Type::int64 && element!=Type::real && element!=Type::big_integer) || tuple.kind!=CompoundKind::tuple || tuple.fields.size()!=2
                || tuple.fields[0].type!=element || tuple.fields[1].type!=element) invalid(instruction,"Invalid School MinMax result");
            break;
        }
        case Op::client_server_run: {
            if(!program.client_server || instruction.operand || !compound(type))
                invalid(instruction,"Invalid ClientServer listener");
            const auto& callback=type_info(program,type);
            if(callback.kind!=CompoundKind::callable || (callback.element!=Type::string && callback.element!=Type::unit)
                || callback.parameters.size()!=1 || callback.parameters[0]!=CallableParameter{Type::string,false,false})
                invalid(instruction,"Invalid ClientServer callback signature");
            break;
        }
        case Op::utils_benchmark:
            if(instruction.operand || !compound(type) || type_info(program,type).kind!=CompoundKind::callable
                || type_info(program,type).element!=Type::unit || !type_info(program,type).parameters.empty())
                invalid(instruction,"Invalid Benchmark callback signature");
            break;
        case Op::database_null:
            if(instruction.operand || !compound(type) || !database_null_type(type_info(program,type)))
                invalid(instruction,"Invalid DBNull value");
            break;
        case Op::countries_call:
            if(instruction.operand>static_cast<std::size_t>(CountriesMethod::to_string)
                || !countries_method_valid(program.types,type,static_cast<CountriesMethod>(instruction.operand)))
                invalid(instruction,"Invalid Countries call metadata");
            break;
        case Op::reflection_call:
            if(instruction.operand>=static_cast<std::size_t>(ReflectionMethod::count)
                || !reflection_signature(program.types,type,static_cast<ReflectionMethod>(instruction.operand)))
                invalid(instruction,"Invalid property reflection call metadata");
            break;
        case Op::utils_eval_object: {
            const auto missing=static_cast<Type>(instruction.operand);
            if(!compound(type) || type_info(program,type).kind!=CompoundKind::boxed_object
                || static_cast<std::size_t>(missing)!=instruction.operand
                || !valid_value_type(program,missing) || !compound(missing)
                || !database_null_type(type_info(program,missing))
                || !valid_utils_eval_types(program))
                invalid(instruction,"Invalid Utils.Eval type metadata");
            break;
        }
        case Op::utils_record_bytes: {
            const auto argument=static_cast<Type>(instruction.operand);
            if(!compound(type) || type_info(program,type).kind!=CompoundKind::array
                || type_info(program,type).rank!=1 || type_info(program,type).element!=Type::byte
                || static_cast<std::size_t>(argument)!=instruction.operand || !valid_value_type(program,argument)
                || !compound(argument) || type_info(program,argument).kind!=CompoundKind::boxed_object)
                invalid(instruction,"Invalid RecordToByteArray type metadata");
            break;
        }
        case Op::guid_call:
            if(!compound(type) || !guid_record_type(type_info(program,type))
                || instruction.operand>static_cast<std::size_t>(GuidMethod::hash_code))
                invalid(instruction,"Invalid Guid call metadata");
            break;
        case Op::date_offset_call:
            if(!compound(type) || !date_offset_record(type_info(program,type))
                || instruction.operand>static_cast<std::size_t>(OffsetMethod::hash_code))
                invalid(instruction,"Invalid DateTimeOffset operation");
            break;
        case Op::sql_scalar_call:
            if(!compound(type) || !sql_scalar_shape(type_info(program,type))
                || instruction.operand>static_cast<std::size_t>(SqlScalarMethod::maximum)
                || !sql_scalar_method(type_info(program,type).element,static_cast<SqlScalarMethod>(instruction.operand)))
                invalid(instruction,"Invalid SQL value operation");
            break;
        case Op::sql_decimal_call:
            if(!compound(type) || !sql_decimal_shape(program.types,type_info(program,type))
                || instruction.operand>static_cast<std::size_t>(SqlDecimalMethod::negate))
                invalid(instruction,"Invalid SqlDecimal operation");
            break;
        case Op::sql_money_call:
            if(!compound(type) || !sql_money_shape(program.types,type_info(program,type))
                || instruction.operand>static_cast<std::size_t>(SqlMoneyMethod::negate))
                invalid(instruction,"Invalid SqlMoney operation");
            break;
        case Op::sql_date_time_call:
            if(!compound(type) || !sql_date_time_shape(program.types,type_info(program,type))
                || instruction.operand>static_cast<std::size_t>(SqlDateTimeMethod::subtract))
                invalid(instruction,"Invalid SqlDateTime operation");
            break;
        case Op::sql_guid_call:
            if(!compound(type) || !sql_guid_shape(program.types,type_info(program,type))
                || instruction.operand>static_cast<std::size_t>(SqlGuidMethod::hash))
                invalid(instruction,"Invalid SqlGuid operation");
            break;
        case Op::sql_binary_call:
            if(!compound(type) || !sql_binary_shape(program.types,type_info(program,type))
                || instruction.operand>static_cast<std::size_t>(SqlBinaryMethod::to_guid))
                invalid(instruction,"Invalid SqlBinary operation");
            break;
        case Op::school_table_print: case Op::school_table_new:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::array || type_info(program,type).rank!=2
                || type_info(program,type).element!=Type::boolean || instruction.operand) invalid(instruction,"Invalid School truth-table output");
            break;
        case Op::tuple_literal: case Op::school_pair: {
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::tuple || instruction.operand) invalid(instruction,"Invalid tuple construction");
            const auto& fields=type_info(program,type).fields;
            if (instruction.op==Op::school_pair && (fields.size()!=2 || fields[0].type!=Type::int64 || fields[1].type!=Type::int64)) invalid(instruction,"Invalid НОДНОК result type");
            break;
        }
        case Op::school_fold:
            if (instruction.operand>static_cast<std::size_t>(SchoolFold::lcm) || !compound(type) || type_info(program,type).kind!=CompoundKind::array
                || type_info(program,type).rank!=1 || (type_info(program,type).element!=Type::int64 && type_info(program,type).element!=Type::big_integer)) invalid(instruction,"Invalid School GCD/LCM fold");
            break;
        case Op::replace_last: case Op::swap_substrings:
            if (type!=Type::string || instruction.operand) invalid(instruction,"Invalid ReplaceLast");
            break;
        case Op::replace_many: {
            const auto valid=[&](Type container) {
                return compound(container) && (indexed_sequence(type_info(program,container).kind)||type_info(program,container).kind==CompoundKind::list_interface) && type_info(program,container).rank==1 && type_info(program,container).element==Type::string;
            };
            if (instruction.operand<64 || instruction.operand>=64+program.types.size() || !valid(type) || !valid(static_cast<Type>(instruction.operand))) invalid(instruction,"Invalid ReplaceMany string collections");
            break;
        }
        case Op::school_list:
            if (instruction.operand>static_cast<std::size_t>(SchoolList::divisors_count) || !compound(type)
                || type_info(program,type).kind!=CompoundKind::list || type_info(program,type).rank!=1
                || (type_info(program,type).element!=Type::integer && !(school_factor_method(static_cast<SchoolList>(instruction.operand)) && type_info(program,type).element==Type::int64)))
                invalid(instruction,"Invalid School list operation");
            break;
        case Op::string_array:
            if (instruction.operand>static_cast<std::size_t>(StringArray::integers64) || !compound(type)
                || type_info(program,type).kind!=CompoundKind::array || type_info(program,type).rank!=1
                || type_info(program,type).element!=string_array_element(static_cast<StringArray>(instruction.operand))) invalid(instruction,"Invalid string array conversion");
            break;
        case Op::string_read:
            if (instruction.operand>static_cast<std::size_t>(StringRead::member_word)
                || type!=string_read_result(static_cast<StringRead>(instruction.operand))) invalid(instruction,"Invalid string reading");
            break;
        case Op::convert_string:
            if ((!numeric(type) && type!=Type::string) || instruction.operand) invalid(instruction,"Invalid Str conversion");
            break;
        case Op::try_parse: case Op::val:
            if (!numeric(type) || instruction.operand>1 || (instruction.operand && (type!=Type::single || instruction.op!=Op::try_parse))) invalid(instruction,"Invalid number parsing");
            break;
        case Op::try_read:
            if ((!numeric(type) && type!=Type::boolean) || instruction.operand) invalid(instruction,"Invalid typed TryRead");
            break;
        case Op::print_output:
            if (type!=Type::unit || instruction.operand/4>16 || instruction.operand%4<2) invalid(instruction,"Invalid Print output");
            break;
        case Op::object_text:
            if(instruction.operand==static_cast<unsigned>(ObjectTextMode::virtual_to_string)){
                if(!compound(type) || !valid_value_type(program,type)
                    || (type_info(program,type).kind!=CompoundKind::boxed_object && !valid_class_ancestry(program.types,type)))
                    invalid(instruction,"Invalid native Object.ToString receiver");
            }else if(instruction.operand==static_cast<unsigned>(ObjectTextMode::framework)){
                if(!valid_value_type(program,type))invalid(instruction,"Invalid object formatting type");
            }else if (!object_text_supported(program,type) || type==Type::nil
                || instruction.operand>static_cast<unsigned>(ObjectTextMode::width))invalid(instruction,"Invalid object formatting");
            break;
        case Op::write_matrix:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::array || type_info(program,type).rank!=2
                || !object_text_supported(program,type_info(program,type).element) || instruction.operand>1
                || (instruction.operand==1 && type_info(program,type).element!=Type::real)) invalid(instruction,"Invalid matrix output");
            break;
        case Op::array_query:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::array || instruction.operand>static_cast<std::size_t>(ArrayQuery::length_or_zero))
                invalid(instruction,"Invalid array query");
            break;
        case Op::console_output:
            if (type!=Type::unit || instruction.operand/2>4096) invalid(instruction,"Invalid console output"); break;
        case Op::read_console:
            if (type!=Type::unit || instruction.operand/2>16) invalid(instruction,"Invalid console input"); break;
        case Op::read_array:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::array || type_info(program,type).rank!=1 || instruction.operand
                || (type_info(program,type).element!=Type::integer && type_info(program,type).element!=Type::real && type_info(program,type).element!=Type::string))
                invalid(instruction,"Invalid array input");
            break;
        case Op::write_array:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::array || (type_info(program,type).rank!=1 && !(instruction.operand&2U)) || !object_text_supported(program,type_info(program,type).element) || instruction.operand>3)
                invalid(instruction,"Invalid typed array output");
            break;
        case Op::swap_values:
            if (!valid_value_type(program,type) || instruction.operand) invalid(instruction,"Invalid typed swap"); break;
        case Op::sequence_mutate:
            if (instruction.operand>static_cast<std::size_t>(SequenceMutation::swap_indices)
                || (type==Type::string ? instruction.operand>static_cast<std::size_t>(SequenceMutation::reverse_range)
                    : !compound(type) || !indexed_sequence(type_info(program,type).kind) || type_info(program,type).rank!=1)
                || (instruction.operand==static_cast<std::size_t>(SequenceMutation::swap_indices) && type_info(program,type).kind!=CompoundKind::array))
                invalid(instruction,"Invalid sequence mutation");
            break;
        case Op::random_array: case Op::fill_random_array:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::array
                || instruction.operand>static_cast<std::size_t>(RandomArrayMethod::ranged_real)
                || type_info(program,type).element!=random_array_element(static_cast<RandomArrayMethod>(instruction.operand))
                || (instruction.op==Op::fill_random_array && instruction.operand==static_cast<std::size_t>(RandomArrayMethod::rounded_real)))
                invalid(instruction,"Invalid random array instruction");
            break;
        case Op::set_character:
            if (!string_type(type) || instruction.operand) invalid(instruction,"Invalid string character assignment"); break;
        case Op::iteration_version: case Op::iteration_check:
            if ((type!=Type::string && (!compound(type) || (!indexed_sequence(type_info(program,type).kind) && type_info(program,type).kind!=CompoundKind::sequence))) || instruction.operand)
                invalid(instruction,"Invalid foreach sequence instruction");
            break;
        case Op::linked_call:
            if (!compound(type) || instruction.operand > static_cast<std::size_t>(LinkedMethod::set_next)
                || !linked_method_allowed(type_info(program,type).kind,static_cast<LinkedMethod>(instruction.operand))) invalid(instruction,"Invalid linked instruction");
            if (linked_text_method(static_cast<LinkedMethod>(instruction.operand)) && !collection_element_text_supported(program.types,type_info(program,type).element)) invalid(instruction,"Unsupported linked text element type");
            break;
        case Op::association_call:
            if (!compound(type) || type_info(program,type).kind != CompoundKind::association
                || instruction.operand > static_cast<std::size_t>(AssociationMethod::println)) invalid(instruction,"Invalid AssocArray instruction");
            if (instruction.operand >= static_cast<std::size_t>(AssociationMethod::to_string)
                && (!collection_element_text_supported(program.types,type_info(program,type).key) || !collection_element_text_supported(program.types,type_info(program,type).element))) invalid(instruction,"Unsupported AssocArray text key/value types");
            break;
        case Op::buffer_call:
            if (!compound(type) || instruction.operand > static_cast<std::size_t>(BufferMethod::println)
                || !buffer_method_allowed(type_info(program,type).kind,static_cast<BufferMethod>(instruction.operand)))
                invalid(instruction,"Invalid buffer collection instruction");
            if (instruction.operand >= static_cast<std::size_t>(BufferMethod::to_string) && !collection_element_text_supported(program.types,type_info(program,type).element))
                invalid(instruction,"Unsupported collection text element type");
            break;
        case Op::endpoint_call: {
            if (!compound(type) || !endpoint_collection(type_info(program,type).kind)
                || instruction.operand > static_cast<std::size_t>(EndpointMethod::println)) invalid(instruction,"Invalid stack or queue instruction");
            const auto element=type_info(program,type).element;
            if (instruction.operand >= static_cast<std::size_t>(EndpointMethod::to_string) && !collection_element_text_supported(program.types,element))
                invalid(instruction,"Unsupported collection text element type");
            break;
        }
        case Op::read_value:
            if (!valid_type(type) || instruction.operand) invalid(instruction,"Invalid read type"); break;
        case Op::file_print: case Op::file_read:
            if (!scalar(type) || instruction.operand) invalid(instruction,"Invalid typed file IO"); break;
        case Op::file_newline: case Op::file_skip_line:
            if (type!=Type::text_file || instruction.operand) invalid(instruction,"Invalid text file instruction"); break;
        case Op::file_output:
            if (type!=Type::text_file || instruction.operand/4>4096) invalid(instruction,"Invalid Text output method"); break;
        case Op::increment:
            if ((!ordinal(type) && !enumeration(program,type)) || instruction.operand>1) invalid(instruction,"Invalid increment"); break;
        case Op::mutate_string:
            if (!string_type(type) || instruction.operand>=stdlib::signatures().size()) invalid(instruction,"Invalid string mutation");
            {
                const auto function=stdlib::signatures()[instruction.operand].function;
                if (!stdlib::string_mutation_reference(function))invalid(instruction,"Invalid mutation intrinsic");
                if (short_string(type) && (function==stdlib::Function::resize_string || function==stdlib::Function::insert_string
                    || function==stdlib::Function::read_short_string || function==stdlib::Function::read_short_string_from_file))
                    invalid(instruction,"Invalid short string mutation");
            }
            break;
        case Op::encoding_call:
            if(!native_resource_signature_valid(program,type,instruction.operand))invalid(instruction,"Invalid native resource call metadata");break;
        case Op::print_call: {
            const auto method=static_cast<PrintMethod>(instruction.operand&255U);const auto callback=method==PrintMethod::sequence_map_lines ? static_cast<Type>(instruction.operand>>8U) : Type::invalid;
            if((instruction.operand>>8U)>65535U || (method!=PrintMethod::sequence_map_lines && (instruction.operand>>8U)) || !print_signature(program,type,method,callback))invalid(instruction,"Invalid Print call metadata");break;
        }
        case Op::empty_call:
            if(instruction.operand>static_cast<std::size_t>(EmptyMethod::to_set) || !empty_signature(program,type,static_cast<EmptyMethod>(instruction.operand)))invalid(instruction,"Invalid EmptyCollection call metadata");break;
        case Op::new_set_call:
            if((instruction.operand>>8U) || !new_set_signature(program,type,static_cast<NewSetMethod>(instruction.operand&127U),(instruction.operand&128U)!=0))invalid(instruction,"Invalid NewSet call metadata");break;
        case Op::interface_cast:
            if((instruction.operand>>1U)>65535U || !interface_cast_valid(program,type,static_cast<Type>(instruction.operand>>1U),(instruction.operand&1U)!=0))invalid(instruction,"Invalid interface conversion metadata");break;
        case Op::interface_call: {
            if(!compound(type) || !interface_kind(type_info(program,type)) || instruction.operand>=interface_contract(program.types,type).size())invalid(instruction,"Invalid interface call metadata");break;
        }
        case Op::enumerator_call:
            if((instruction.operand>>8U)>65535U || !enumerator_signature(program,type,static_cast<Type>(instruction.operand>>8U),static_cast<EnumeratorMethod>(instruction.operand&255U)))invalid(instruction,"Invalid enumerator call metadata");break;
        case Op::dictionary_call:
            if((instruction.operand>>8U)>65535U || !dictionary_signature(program,type,static_cast<Type>(instruction.operand>>8U),static_cast<DictionaryMethod>(instruction.operand&255U)))invalid(instruction,"Invalid Dictionary call metadata");break;
        case Op::hash_set_call:
            if((instruction.operand>>8U)>65535U || !hash_set_signature(program,type,static_cast<Type>(instruction.operand>>8U),static_cast<HashSetMethod>(instruction.operand&255U)))invalid(instruction,"Invalid HashSet call metadata");break;
        case Op::sorted_set_call:
            if(instruction.operand>static_cast<std::size_t>(SortedSetMethod::view_between)
                || !sorted_set_signature(program,type,static_cast<SortedSetMethod>(instruction.operand)))
                invalid(instruction,"Invalid SortedSet call metadata");
            break;
        case Op::ordinal_range_call:
            if(instruction.operand>static_cast<std::size_t>(OrdinalRangeMethod::membership_uint64) || !ordinal_range_signature(program,type,static_cast<OrdinalRangeMethod>(instruction.operand)))invalid(instruction,"Invalid ordinal range call metadata");break;
        case Op::real_interval_call:
            if(instruction.operand>static_cast<std::size_t>(RealIntervalMethod::membership) || !real_interval_signature(program,type,static_cast<RealIntervalMethod>(instruction.operand)))invalid(instruction,"Invalid RealRange call metadata");break;
        case Op::compound_call:
            if(instruction.operand>static_cast<std::size_t>(CompoundMethod::array_concat_integer_uint64) || !compound_signature(program,type,static_cast<CompoundMethod>(instruction.operand)))invalid(instruction,"Invalid compound call metadata");break;
        case Op::pointer_call:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::typed_pointer
                || instruction.operand>static_cast<std::size_t>(PointerMethod::reference)) invalid(instruction,"Invalid typed pointer operation");
            break;
        case Op::object_cast: {
            const auto payload=instruction.operand>>1U;
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::boxed_object
                || payload>65535U) invalid(instruction,"Invalid object conversion metadata");
            const auto value=static_cast<Type>(payload);
            if (value!=Type::type_descriptor && (!scalar(value) || short_string(value)) && !nrbf_array_type(program.types,value)
                && !native_object_payload(program.types,value) && !valid_class_ancestry(program.types,value)
                && !(!(instruction.operand&1U) && object_user_interface_payload(program.types,value)))
                invalid(instruction,"Invalid object conversion metadata");
            break;
        }
        case Op::store_index:
            if(!compound(type) || !indexed_sequence(type_info(program,type).kind) || instruction.operand)invalid(instruction,"Invalid deferred index store");break;
        case Op::store_field:
            if(!compound(type) || type_info(program,type).kind!=CompoundKind::object_class || instruction.operand>=type_info(program,type).fields.size())invalid(instruction,"Invalid deferred field store");break;
        case Op::ini_call:
            if(instruction.operand>static_cast<std::size_t>(IniMethod::initialize) || !ini_signature(program,type,static_cast<IniMethod>(instruction.operand)))
                invalid(instruction,"Invalid TIniFile call metadata");
            if(instruction.operand==static_cast<std::size_t>(IniMethod::initialize)
                && (!routine || !routine->constructor || !class_reference_compatible(program.types,routine->owner,type)))
                invalid(instruction,"Invalid inherited TIniFile constructor");
            if(instruction.operand==static_cast<std::size_t>(IniMethod::construct) && type_info(program,type).abstract_class)
                invalid(instruction,"Cannot construct an abstract class");
            break;
        case Op::sort_call: if(!sort_signature(program,type,instruction.operand))invalid(instruction,"Invalid typed sort metadata");break;
        case Op::comparer_create:
            if(!compound(type) || (type_info(program,type).kind!=CompoundKind::comparer && type_info(program,type).kind!=CompoundKind::equality_comparer) || instruction.operand>(type_info(program,type).kind==CompoundKind::equality_comparer ? 0U : 1U))invalid(instruction,"Invalid Comparer factory metadata");break;
        case Op::comparable_call:
            if(instruction.operand>static_cast<std::size_t>(ComparableMethod::compare_to) || !comparable_signature(program,type,static_cast<ComparableMethod>(instruction.operand)))invalid(instruction,"Invalid comparable call metadata");break;
        case Op::enum_call: {
            const auto method=static_cast<EnumMethod>(instruction.operand&255U);const auto raw_other=instruction.operand>>8U;
            if(!enumeration(program,type) || method>EnumMethod::has_flag_nil)invalid(instruction,"Invalid enumeration call metadata");
            if(native_reflection_enum(type_info(program,type).name)
                && (method==EnumMethod::low || method==EnumMethod::high || method==EnumMethod::low_value || method==EnumMethod::high_value))
                invalid(instruction,"Invalid system enumeration bounds operation");
            if(method==EnumMethod::has_flag) {
                if(raw_other<64U || raw_other-64U>=program.types.size() || !enumeration(program,static_cast<Type>(raw_other)))
                    invalid(instruction,"Invalid enumeration flag type");
            } else if(raw_other)invalid(instruction,"Invalid enumeration call metadata");
            break;
        }
        case Op::for_step_check:
            if(type!=Type::integer || instruction.operand)invalid(instruction,"Invalid for step check");break;
        case Op::text_lines:
            if(!compound(type) || type_info(program,type).kind!=CompoundKind::sequence || type_info(program,type).element!=Type::string || instruction.operand)invalid(instruction,"File lines require string array or sequence");break;
        case Op::read_lines: case Op::write_lines: {
            if(!compound(type))invalid(instruction,"File lines require string array or sequence");
            const auto& source=type_info(program,type);
            if((source.kind!=CompoundKind::array && source.kind!=CompoundKind::sequence)
                || source.rank!=1 || source.element!=Type::string)invalid(instruction,"File lines require string array or sequence");
            if(instruction.operand && (instruction.operand<64 || instruction.operand-64>=program.types.size()
                || type_info(program,static_cast<Type>(instruction.operand)).kind!=CompoundKind::encoding))invalid(instruction,"Invalid file lines encoding type");
            break;
        }
        case Op::array_copy:
            if (!compound(type) || !indexed_sequence(type_info(program,type).kind) || instruction.operand) invalid(instruction,"Copy requires array or List"); break;
        case Op::array_high: case Op::sequence_sort: case Op::sequence_fill:
            if (!compound(type) || !indexed_sequence(type_info(program,type).kind)) invalid(instruction,"Indexed sequence required");
            if (instruction.op==Op::sequence_sort && (!text_scalar(program,type_info(program,type).element) || type_info(program,type).rank!=1 || instruction.operand>1)) invalid(instruction,"Invalid sort"); break;
        case Op::make_default: case Op::store_ref: case Op::drop:
            if(instruction.op==Op::make_default && (instruction.operand&3U)==1 && compound(type)
                && type_info(program,type).name==parameter_info_class_name)
                invalid(instruction,"ParameterInfo cannot be constructed by user code");
            if (!valid_value_type(program,type) || (instruction.op==Op::make_default && ((instruction.operand&3U)>2 || (instruction.operand>>2U)!=((instruction.operand&3U)==2?0:record_initializer_operand(program,type))))) invalid(instruction,"Invalid value type");
            if (instruction.op==Op::make_default && (instruction.operand&3U)==1 && compound(type) && type_info(program,type).kind==CompoundKind::object_class
                    && (type_info(program,type).abstract_class || has_parameterless_constructor(program,type)))
                invalid(instruction,"Class constructor cannot be bypassed");
            if(instruction.op==Op::make_default&&(instruction.operand&3U)==1&&compound(type)&&type_info(program,type).kind==CompoundKind::record
                &&std::any_of(program.routines.begin(),program.routines.end(),[type](const auto& r){return r.constructor&&r.owner==type&&r.parameters.size()==1;}))
                invalid(instruction,"Record constructor cannot be bypassed");
            if (instruction.op==Op::make_default && (instruction.operand&3U)==1 && compound(type)
                && type_info(program,type).kind==CompoundKind::string_builder)
                invalid(instruction,"StringBuilder constructor cannot be bypassed");
            if (instruction.op==Op::make_default && (instruction.operand&3U)==1 && compound(type)
                && type_info(program,type).kind==CompoundKind::number_format)
                invalid(instruction,"NumberFormatInfo constructor cannot be bypassed");
            if (instruction.op==Op::make_default && (instruction.operand&3U)==1 && compound(type) && (node_kind(type_info(program,type).kind) || type_info(program,type).kind==CompoundKind::tuple || type_info(program,type).kind==CompoundKind::sequence || type_info(program,type).kind==CompoundKind::enumerator || type_info(program,type).kind==CompoundKind::user_interface || type_info(program,type).kind==CompoundKind::collection_interface || type_info(program,type).kind==CompoundKind::list_interface || type_info(program,type).kind==CompoundKind::dictionary_interface || type_info(program,type).kind==CompoundKind::set_interface || type_info(program,type).kind==CompoundKind::equality_comparer || type_info(program,type).kind==CompoundKind::equatable_interface || type_info(program,type).kind==CompoundKind::equality_comparer_interface || type_info(program,type).kind==CompoundKind::comparer || type_info(program,type).kind==CompoundKind::comparable_interface || type_info(program,type).kind==CompoundKind::comparer_interface || type_info(program,type).kind==CompoundKind::callable || type_info(program,type).kind==CompoundKind::encoding || type_info(program,type).kind==CompoundKind::ini_file || type_info(program,type).kind==CompoundKind::hash_set || type_info(program,type).kind==CompoundKind::sorted_set || dictionary_kind(type_info(program,type).kind) || type_info(program,type).kind==CompoundKind::dictionary_keys || type_info(program,type).kind==CompoundKind::dictionary_values || school_ip_kind(type_info(program,type).kind)))
                invalid(instruction,"Nodes and tuples require the typed constructor");
            break;
        case Op::routine_value:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::callable || instruction.operand>=program.routines.size()
                || !callable_matches(type_info(program,type),program.routines[instruction.operand])) invalid(instruction,"Invalid callable target signature");
            for (auto capture:program.routines[instruction.operand].captures)
                if (!program.locals[capture].global && !allowed_local(capture)) invalid(instruction,"Unavailable closure capture");
            break;
        case Op::require_method_target:
            // The nonvirtual Object.GetType binding has its own nil policy.
            if(instruction.operand==2 && (type==Type::string || type==Type::type_descriptor || type==Type::text_file
                || (compound(type) && valid_value_type(program,type) && type_info(program,type).kind!=CompoundKind::new_set
                    && type_info(program,type).kind!=CompoundKind::enumeration && type_info(program,type).kind!=CompoundKind::typed_pointer)))break;
            if(type==Type::string && instruction.operand<=1)break;
            if(type==Type::type_descriptor && instruction.operand==1)break;
            if(instruction.operand>1 || !compound(type) || !valid_value_type(program,type)
                || !((type_info(program,type).kind==CompoundKind::object_class && valid_class_ancestry(program.types,type))
                    || (type_info(program,type).kind==CompoundKind::record
                        && type_info(program,type).native_record==NativeRecord::none && instruction.operand==0)
                    || (type_info(program,type).kind==CompoundKind::list && instruction.operand==0)
                    || (type_info(program,type).kind==CompoundKind::tuple && instruction.operand==1)
                    || (type_info(program,type).kind==CompoundKind::boxed_object && instruction.operand==1)
                    || ((type_info(program,type).kind==CompoundKind::equality_comparer_interface
                        || type_info(program,type).kind==CompoundKind::comparer_interface
                        || type_info(program,type).kind==CompoundKind::comparable_interface
                        || type_info(program,type).kind==CompoundKind::equatable_interface
                        || type_info(program,type).kind==CompoundKind::collection_interface
                        || type_info(program,type).kind==CompoundKind::list_interface
                        || type_info(program,type).kind==CompoundKind::set_interface
                        || type_info(program,type).kind==CompoundKind::dictionary_interface
                        || type_info(program,type).kind==CompoundKind::sequence
                        || type_info(program,type).kind==CompoundKind::enumerator
                        || type_info(program,type).kind==CompoundKind::user_interface) && instruction.operand==1)
                    || endpoint_collection(type_info(program,type).kind) || buffer_collection(type_info(program,type).kind)
                    || type_info(program,type).kind==CompoundKind::linked_list || type_info(program,type).kind==CompoundKind::association))
                invalid(instruction,"Invalid bound method receiver metadata");
            break;
        case Op::call_value:
            if (!compound(type) || type_info(program,type).kind!=CompoundKind::callable || instruction.operand) invalid(instruction,"Invalid callable invocation metadata");
            break;
        case Op::construct_user:
            if (instruction.operand>=program.routines.size() || !compound(type) || !valid_value_type(program,type)
                || (type_info(program,type).kind!=CompoundKind::object_class && !(type_info(program,type).kind==CompoundKind::record&&type_info(program,type).native_record==NativeRecord::none)) || !program.routines[instruction.operand].constructor
                || (program.routines[instruction.operand].owner!=type
                    && !class_reference_compatible(program.types,type,program.routines[instruction.operand].owner))
                || program.routines[instruction.operand].result!=Type::unit
                || type_info(program,type).abstract_class
                || program.routines[instruction.operand].parameters.empty() || !program.routines[instruction.operand].captures.empty())
                invalid(instruction,"Invalid class constructor target");
            break;
        case Op::call_user:
        case Op::call_virtual:
            if (instruction.operand >= program.routines.size() || program.routines[instruction.operand].constructor || type != program.routines[instruction.operand].result
                || !program.routines[instruction.operand].captures.empty()
                || (instruction.op==Op::call_user && program.routines[instruction.operand].abstract_method)
                || (instruction.op==Op::call_virtual && !program.routines[instruction.operand].virtual_root)) invalid(instruction,"Invalid user call");
            break;
        case Op::call_base_constructor:
            if(type!=Type::unit || !routine || !routine->constructor || instruction.operand>=program.routines.size()
                || !program.routines[instruction.operand].constructor || !program.routines[instruction.operand].captures.empty()
                || !class_reference_compatible(program.types,routine->owner,program.routines[instruction.operand].owner))
                invalid(instruction,"Invalid base class constructor call");
            break;
        case Op::initialize_base_fields:
            if(instruction.operand || !routine || !routine->constructor || routine->owner!=type
                || !compound(type) || type_info(program,type).kind!=CompoundKind::object_class)
                invalid(instruction,"Invalid base field initialization");
            break;
        case Op::return_user:
            if (!routine || type != routine->result) invalid(instruction,"Invalid return"); break;
        case Op::array_new: case Op::array_literal: case Op::resize_array:
            if (!compound(type) || type_info(program,type).kind != CompoundKind::array
                || (instruction.op==Op::array_literal ? instruction.operand>4096 || type_info(program,type).rank!=1 : instruction.operand!=record_initializer_operand(program,type_info(program,type).element)&&!(instruction.op==Op::array_new&&type_info(program,type).rank==1&&instruction.operand==raw_array_initializer))) invalid(instruction,"Invalid array instruction");
            break;
        case Op::get_index: case Op::ref_index: case Op::length:
            if (compound(type) && type_info(program,type).kind==CompoundKind::sequence) {
                if (instruction.op==Op::ref_index || instruction.operand) invalid(instruction,"Invalid or writable lazy sequence access");
                break;
            }
            if (string_type(type)) {
                if (instruction.op==Op::ref_index || instruction.operand>(type==Type::string && instruction.op==Op::get_index ? 1U : 0U)) invalid(instruction,"Invalid string sequence instruction");
                break;
            }
            if (!compound(type) || !indexed_sequence(type_info(program,type).kind)) invalid(instruction,"Invalid sequence instruction");
            if (instruction.operand && !(instruction.operand==1 && (instruction.op==Op::length || (instruction.op==Op::get_index && type_info(program,type).rank==2))))
                invalid(instruction,"Invalid sequence access mode");
            break;
        case Op::get_field: case Op::ref_field:
            if (!compound(type) || (type_info(program,type).kind!=CompoundKind::record && type_info(program,type).kind!=CompoundKind::object_class && !(instruction.op==Op::get_field && type_info(program,type).kind==CompoundKind::tuple))
                || collection_enumerator_type(type_info(program,type)) || dictionary_enumerator_type(type_info(program,type)) || ordinal_range_type(type_info(program,type)) || real_interval_type(type_info(program,type)) || complex_number_type(type_info(program,type)) || calendar_record(type_info(program,type)) || decimal_type(type_info(program,type)) || guid_record_type(type_info(program,type)) || date_offset_record(type_info(program,type)) || sql_scalar_record(type_info(program,type)) || sql_decimal_record(type_info(program,type)) || sql_money_record(type_info(program,type)) || sql_date_time_record(type_info(program,type)) || sql_guid_record(type_info(program,type)) || sql_binary_record(type_info(program,type)) || (instruction.op==Op::ref_field && key_value_pair_type(type_info(program,type))) || instruction.operand>=type_info(program,type).fields.size()) invalid(instruction,"Invalid or writable tuple/record access");
            break;
        case Op::list_add: case Op::list_remove: case Op::list_clear: case Op::list_contains:
            if (!compound(type) || type_info(program,type).kind != CompoundKind::list) invalid(instruction,"Invalid list instruction"); break;
        case Op::call_builtin:
            if (instruction.operand >= stdlib::signatures().size()
                || type != stdlib::signatures()[instruction.operand].result) invalid(instruction, "Invalid standard function");
            if(stdlib::signatures()[instruction.operand].unit=="clientserver" && !program.client_server)
                invalid(instruction,"Missing ClientServer globals");
            if(stdlib::typed_utils_eval(stdlib::signatures()[instruction.operand].function)
                && !valid_utils_eval_types(program))
                invalid(instruction,"Missing value types for Utils evaluation");
            if(stdlib::signatures()[instruction.operand].function>=stdlib::Function::resize_short_string
                && stdlib::string_mutation_reference(stdlib::signatures()[instruction.operand].function))
                invalid(instruction,"Short string procedure requires a reference");
            break;
        case Op::type_operation:
            if(!type_operation_valid(program,type,static_cast<TypeOperation>(instruction.operand)))invalid(instruction,"Invalid type operation");break;
        case Op::push:
            if ((!valid_type(type) && type!=Type::type_descriptor && !enumeration(program,type)) || instruction.operand >= program.constants.size()
                || type != value_type(program.constants[instruction.operand])) invalid(instruction, "Invalid constant");
            if(std::holds_alternative<EnumValue>(program.constants[instruction.operand]) && !enumeration(program,type))invalid(instruction,"Invalid enumeration constant");
            if(const auto* descriptor=std::get_if<ReflectedType>(&program.constants[instruction.operand]);descriptor && !reflected_type_valid(program,*descriptor))invalid(instruction,"Invalid type descriptor");
            // Single/Double expose NaN and infinities as typed language constants.
            // All IEEE payloads are valid here; parsing and arithmetic enforce their own range rules.
            break;
        case Op::fresh_local: case Op::load: case Op::store: case Op::read_line: case Op::ref_local: case Op::load_global: case Op::store_global: case Op::ref_global:
            if (instruction.operand >= program.locals.size()
                || type != program.locals[instruction.operand].type) invalid(instruction, "Invalid local access");
            if (instruction.op == Op::load_global || instruction.op == Op::store_global || instruction.op == Op::ref_global) {
                if (!program.locals[instruction.operand].global) invalid(instruction,"Invalid global access");
            } else if (!allowed_local(instruction.operand) && !(instruction.op == Op::read_line && program.locals[instruction.operand].global)) invalid(instruction,"Invalid routine local access");
            if (instruction.op==Op::fresh_local && routine && std::find(routine->locals.begin(),routine->locals.end(),instruction.operand)==routine->locals.end()) invalid(instruction,"Cannot rebind a captured cell");
            if (instruction.op == Op::read_line && !valid_type(type)) invalid(instruction,"Readln requires a scalar");
            break;
        case Op::jump: case Op::jump_false:
            if (instruction.operand >= code.size()) invalid(instruction, "Invalid branch target");
            break;
        case Op::convert:
            if (!numeric(type) && !string_type(type)) invalid(instruction,"Invalid conversion target");
            break;
        case Op::negate:
            if (!numeric(type) || small_integer(type) || type==Type::longword) invalid(instruction, "Invalid numeric type");
            break;
        case Op::logical_not:
            if (type != Type::boolean) invalid(instruction, "Invalid logical type");
            break;
        case Op::bit_not: case Op::bit_and: case Op::bit_or: case Op::bit_xor:
            if ((!integer_type(type) && type!=Type::big_integer && !(instruction.op==Op::bit_xor && type==Type::boolean)) || instruction.operand)
                invalid(instruction,"Invalid bitwise type");
            break;
        case Op::shift_left: case Op::shift_right:
            if ((type!=Type::integer && type!=Type::int64 && type!=Type::longword && type!=Type::uint64 && type!=Type::big_integer) || instruction.operand)
                invalid(instruction,"Invalid shift type");
            break;
        case Op::add:
            if ((!numeric(type) && type != Type::string) || small_integer(type) || type==Type::longword) invalid(instruction, "Invalid addition type");
            break;
        case Op::subtract: case Op::multiply:
            if (!numeric(type) || small_integer(type) || type==Type::longword) invalid(instruction, "Invalid arithmetic type");
            break;
        case Op::divide_real:
            if (type != Type::real && type!=Type::single) invalid(instruction, "Real division requires real");
            break;
        case Op::divide_int: case Op::modulo:
            if (type != Type::integer && type != Type::int64 && type!=Type::uint64 && type!=Type::big_integer) invalid(instruction, "Integer division requires integer");
            break;
        case Op::equal: case Op::not_equal:
            if (!valid_value_type(program,type)) invalid(instruction,"Invalid equality type"); break;
        case Op::print:
            if (!valid_type(type)) invalid(instruction, "Invalid value type"); break;
        case Op::less: case Op::less_equal: case Op::greater: case Op::greater_equal:
            if (!numeric(type) && type != Type::string && type!=Type::character && type!=Type::boolean && !enumeration(program,type)) invalid(instruction, "Invalid ordered comparison");
            break;
        case Op::newline: break;
        case Op::halt: if (routine) invalid(instruction,"Routine cannot halt module"); break;
        default: invalid(instruction, "Unknown instruction");
        }
    }

    using Stack = std::vector<Type>;
    std::vector<bool> entries(code.size()); entries[0]=true;
    for (const auto& instruction:code)
        if (instruction.op==Op::jump || instruction.op==Op::jump_false) entries[instruction.operand]=true;
    std::vector<std::optional<Stack>> states(code.size());
    std::deque<std::size_t> pending{0};
    states[0] = Stack{};
    std::optional<std::size_t> linear_pc;
    Stack linear_stack;
    std::size_t state_items = 0;
    auto merge = [&](std::size_t target, const Stack& stack, const Instruction& instruction) {
        if (target >= states.size()) invalid(instruction, "Execution falls off module");
        if (!states[target]) {
            state_items += stack.size();
            if (state_items > 8'000'000) invalid(instruction, "Verifier state limit exceeded");
            states[target] = stack; pending.push_back(target);
        }
        else if (*states[target] != stack) invalid(instruction, "Incompatible stack types at branch merge");
    };
    while (linear_pc || !pending.empty()) {
        std::size_t pc; Stack stack;
        if (linear_pc) { pc=*linear_pc; linear_pc.reset(); stack=std::move(linear_stack); }
        else { pc=pending.front(); pending.pop_front(); stack=*states[pc]; }
        const auto& instruction = code[pc];
        auto pop = [&]() {
            if (stack.empty()) invalid(instruction, "Operand stack underflow");
            const auto type = stack.back(); stack.pop_back(); return type;
        };
        auto require = [&](Type expected) {
            if (pop() != expected) invalid(instruction, "Operand type mismatch");
        };
        switch (instruction.op) {
        case Op::generator: {
            const auto method=static_cast<GeneratorMethod>(instruction.operand&255U);
            const auto element=type_info(program,instruction.type).element;
            if (generator_while(method)) {
                const auto predicate=value_signature(program,pop(),instruction);
                if (predicate.result!=Type::boolean || predicate.parameters.size()!=1
                    || predicate.parameters[0].by_reference || predicate.parameters[0].type!=element)
                    invalid(instruction,"Invalid generator predicate");
            }
            const auto parameters=generator_parameters(element,static_cast<Type>(instruction.operand>>8),method);
            for (auto n=parameters.size();n>0;--n) require(parameters[n-1]);
            stack.push_back(instruction.type); break;
        }
        case Op::sequence_join:
            require(Type::string);require(instruction.type);stack.push_back(Type::string);break;
        case Op::list_copy: {
            const auto parameters=list_copy_parameters(static_cast<Type>(instruction.operand>>2),static_cast<ListCopy>(instruction.operand&3U));
            for (auto i=parameters.size();i>0;--i) require(parameters[i-1]);require(instruction.type);break;
        }
        case Op::list_capacity: {
            const auto method=static_cast<ListCapacity>(instruction.operand);
            if (list_capacity_argument(method)) require(Type::integer);
            if (method!=ListCapacity::construct) require(instruction.type);
            const auto result=list_capacity_result(instruction.type,method);if (result!=Type::unit) stack.push_back(result);break;
        }
        case Op::list_bulk:
            require(static_cast<Type>(instruction.operand>>1));if (instruction.operand&1U) require(Type::integer);require(instruction.type);break;
        case Op::list_operation: {
            const auto parameters=list_operation_parameters(type_info(program,instruction.type).element,static_cast<ListOperation>(instruction.operand&15U));
            for (auto i=parameters.size();i>0;--i) require(parameters[i-1]);require(instruction.type);
            const auto output=static_cast<Type>(instruction.operand>>4);if (output!=Type::unit) stack.push_back(output);break;
        }
        case Op::matrix_build: {
            const auto parameters=matrix_build_parameters(static_cast<Type>(instruction.operand>>4),static_cast<MatrixBuild>(instruction.operand&15U));
            for (auto i=parameters.size();i>0;--i) require(parameters[i-1]);
            stack.push_back(instruction.type);break;
        }
        case Op::collection_operation: {
            const auto method=static_cast<CollectionOperation>(instruction.operand&7U);
            require(method==CollectionOperation::fill_value ? type_info(program,instruction.type).element : static_cast<Type>((instruction.operand&65535U)>>3));
            require(instruction.type);
            const auto output=static_cast<Type>(instruction.operand>>16); if (output!=Type::unit) stack.push_back(output);
            break;
        }
        case Op::array_operation: {
            const auto parameters=array_operation_parameters(program,instruction.type,static_cast<ArrayOperation>(instruction.operand&255U));
            for (auto i=parameters.size();i>0;--i) require(parameters[i-1]);
            const auto output=static_cast<Type>(instruction.operand>>8);
            if(output!=Type::unit)stack.push_back(output);
            break;
        }
        case Op::matrix_operation: {
            const auto parameters=matrix_parameters(static_cast<Type>((instruction.operand&65535U)>>4),static_cast<MatrixMethod>(instruction.operand&15U));
            for (auto i=parameters.size();i>0;--i) require(parameters[i-1]);
            require(instruction.type);
            const auto output=static_cast<Type>(instruction.operand>>16); if (output!=Type::unit) stack.push_back(output);
            break;
        }
        case Op::array_view:
            if (const auto callback=(instruction.operand&65535U)>>3) require(static_cast<Type>(callback));
            require(instruction.type); stack.push_back(static_cast<Type>(instruction.operand>>16)); break;
        case Op::next_permutation: require(instruction.type); stack.push_back(Type::boolean); break;
        case Op::combinations: case Op::permutations: case Op::partial_permutations: case Op::cartesian_power: require(Type::integer); require(instruction.type); stack.push_back(static_cast<Type>(instruction.operand>>16)); break;
        case Op::iteration_version: require(instruction.type); stack.push_back(Type::int64); break;
        case Op::sequence_dispose: require(instruction.type);break;
        case Op::sequence_begin: require(instruction.type); stack.push_back(instruction.type); break;
        case Op::sequence_snapshot: case Op::sequence_wrap: require(instruction.type); stack.push_back(static_cast<Type>(instruction.operand)); break;
        case Op::sequence_repeat: require(type_info(program,instruction.type).element); require(Type::integer); stack.push_back(instruction.type); break;
        case Op::sequence_partition: require(Type::integer); require(Type::real); require(Type::real); stack.push_back(instruction.type); break;
        case Op::sequence_range:
            if (instruction.operand) require(type_info(program,instruction.type).element==Type::character ? Type::integer : type_info(program,instruction.type).element);
            require(type_info(program,instruction.type).element); require(type_info(program,instruction.type).element); stack.push_back(instruction.type); break;
        case Op::sequence_resume: require(Type::int64); require(instruction.type); stack.push_back(Type::boolean); break;
        case Op::sequence_count: require(instruction.type); stack.push_back(Type::integer); break;
        case Op::sequence_aggregate:
            require(instruction.type); stack.push_back(sequence_aggregate_result(type_info(program,instruction.type).element,static_cast<SequenceAggregate>(instruction.operand))); break;
        case Op::sequence_partial: require(instruction.type); stack.push_back(instruction.type); break;
        case Op::sequence_concat: require(instruction.type); require(instruction.type); stack.push_back(instruction.type); break;
        case Op::sequence_cartesian_value: case Op::sequence_zip_value: {
            const auto callback=static_cast<Type>(instruction.operand&65535U);
            require(callback); const auto& parameters=type_info(program,callback).parameters;
            for (auto i=parameters.size();i>0;--i) {
                const auto source=pop();
                if (!compound(source) || type_info(program,source).kind!=CompoundKind::sequence || type_info(program,source).element!=parameters[i-1].type)
                    invalid(instruction,"Zip source element type mismatch");
            }
            stack.push_back(instruction.type); break;
        }
        case Op::sequence_cartesian: case Op::sequence_zip: {
            const auto callback=instruction.operand&511U,count=(instruction.operand>>9)+2;
            for (auto i=count;i>0;--i) {
                const auto expected=callback ? program.routines[callback-1].parameters[i-1].type
                    : type_info(program,type_info(program,instruction.type).element).fields[i-1].type;
                const auto source=pop();
                if (!compound(source) || type_info(program,source).kind!=CompoundKind::sequence || type_info(program,source).element!=expected)
                    invalid(instruction,"Zip source element type mismatch");
            }
            stack.push_back(instruction.type); break;
        }
        case Op::sequence_predicate_value:
            require(static_cast<Type>(instruction.operand&65535U)); require(instruction.type);
            stack.push_back(predicate_query_result(type_info(program,instruction.type).element,static_cast<PredicateQuery>(instruction.operand>>16))); break;
        case Op::sequence_predicate: require(instruction.type); stack.push_back(predicate_query_result(type_info(program,instruction.type).element,static_cast<PredicateQuery>(instruction.operand>>8))); break;
        case Op::sequence_select_value: case Op::sequence_where_value: case Op::sequence_flatmap_value: case Op::sequence_takewhile_value: case Op::sequence_skipwhile_value:
            require(static_cast<Type>(instruction.operand&65535U)); require(instruction.type); stack.push_back(static_cast<Type>(instruction.operand>>16)); break;
        case Op::sequence_select: case Op::sequence_where: case Op::sequence_flatmap: case Op::sequence_takewhile: case Op::sequence_skipwhile: require(instruction.type); stack.push_back(static_cast<Type>(instruction.operand>>8)); break;
        case Op::sequence_group:{const auto callback=grouping_callback(instruction.operand);if(instruction.operand&grouping_comparer_flag)require(equality_contract(program.types,type_info(program,callback).element));require(callback);const auto element=type_info(program,callback).parameters[0].type;const auto input=pop();if(!compound(input) || type_info(program,input).kind!=CompoundKind::sequence || type_info(program,input).element!=element)invalid(instruction,"Grouping input element mismatch");stack.push_back(instruction.type);break;}
        case Op::grouped_values:require(static_cast<Type>(instruction.operand&65535U));stack.push_back(instruction.type);break;
        case Op::sequence_set: if(instruction.operand>>8U)require(static_cast<Type>(instruction.operand>>8U));if(sequence_set_binary(static_cast<SequenceSetMethod>(instruction.operand&255U)))require(instruction.type);require(instruction.type);stack.push_back(instruction.type);break;
        case Op::sequence_equal: if(instruction.operand)require(static_cast<Type>(instruction.operand));require(instruction.type); require(instruction.type); stack.push_back(Type::boolean); break;
        case Op::sequence_default: require(type_info(program,instruction.type).element); require(instruction.type); stack.push_back(instruction.type); break;
        case Op::sequence_slice: require(Type::integer); require(instruction.type); stack.push_back(instruction.type); break;
        case Op::sequence_query: {
            const auto method=static_cast<SequenceQuery>(instruction.operand&255U); const auto element=type_info(program,instruction.type).element;
            if(method==SequenceQuery::contains_comparer)require(static_cast<Type>(instruction.operand>>8U));
            if (sequence_query_index(method)) require(Type::integer);
            else if (sequence_query_contains(method)) require(element);
            require(instruction.type); stack.push_back(sequence_query_result(element,method)); break;
        }
        case Op::sequence_array: case Op::sequence_list: require(instruction.type); stack.push_back(static_cast<Type>(instruction.operand)); break;
        case Op::iteration_check: require(Type::int64); require(instruction.type); break;
        case Op::linked_call: {
            const auto method = static_cast<LinkedMethod>(instruction.operand);
            const auto& info = type_info(program,instruction.type);
            const auto parameters = linked_parameters(instruction.type,info,method);
            for (auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter) require(*parameter);
            if (method != LinkedMethod::construct) require(instruction.type);
            const auto result = linked_result(instruction.type,info,method);
            if (result != Type::unit) stack.push_back(result);
            break;
        }
        case Op::association_call: {
            const auto method = static_cast<AssociationMethod>(instruction.operand);
            const auto& info = type_info(program,instruction.type);
            const auto parameters = association_parameters(info,method);
            for (auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter) require(*parameter);
            require(instruction.type);
            const auto result = association_result(info,method);
            if (result != Type::unit) stack.push_back(result);
            break;
        }
        case Op::buffer_call: {
            const auto method = static_cast<BufferMethod>(instruction.operand);
            const auto& info = type_info(program,instruction.type);
            const auto parameters = buffer_parameters(info.kind,info.element,method);
            for (auto parameter = parameters.rbegin(); parameter != parameters.rend(); ++parameter) require(*parameter);
            if (method != BufferMethod::construct) require(instruction.type);
            const auto result = buffer_result(instruction.type,info.element,method);
            if (result != Type::unit) stack.push_back(result);
            break;
        }
        case Op::endpoint_call: {
            const auto method = static_cast<EndpointMethod>(instruction.operand);
            const auto element = type_info(program,instruction.type).element;
            if (method == EndpointMethod::add) require(element);
            require(instruction.type);
            const auto result = endpoint_result(element,method);
            if (result != Type::unit) stack.push_back(result);
            break;
        }
        case Op::console_output:
            for (std::size_t i=0;i<instruction.operand/2;++i) if (!object_text_supported(program,pop())) invalid(instruction,"Unsupported console output type");
            break;
        case Op::read_console:
            for (std::size_t i=0;i<instruction.operand/2;++i) {
                const auto type=static_cast<unsigned>(pop());
                if (!(type&0x40000000U) || !scalar(static_cast<Type>(type&~0x40000000U))) invalid(instruction,"Console input requires scalar references");
            }
            break;
        case Op::school_ip: {
            const auto method=static_cast<SchoolIPMethod>(instruction.operand&255U);
            const auto parameters=school_ip_parameters(instruction.type,method);
            for (auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter) require(*parameter);
            const auto result=school_ip_result(instruction.type,type_info(program,instruction.type),method,static_cast<Type>(instruction.operand>>8));
            if (result!=Type::unit) stack.push_back(result);
            break;
        }
        case Op::school_minmax: require(instruction.type); stack.push_back(static_cast<Type>(instruction.operand)); break;
        case Op::school_table_print: require(Type::string); require(Type::integer); require(instruction.type); break;
        case Op::client_server_run: require(instruction.type); break;
        case Op::utils_benchmark: require(Type::integer); require(instruction.type); stack.push_back(Type::real); break;
        case Op::database_null: stack.push_back(instruction.type); break;
        case Op::countries_call: {
            const auto method=static_cast<CountriesMethod>(instruction.operand);
            const auto parameters=countries_parameters(program.types,instruction.type,type_info(program,instruction.type),method);
            for(auto i=parameters.rbegin();i!=parameters.rend();++i)require(*i);
            stack.push_back(countries_result(instruction.type,method));
            break;
        }
        case Op::reflection_call: {
            const auto signature=*reflection_signature(program.types,instruction.type,static_cast<ReflectionMethod>(instruction.operand));
            for(auto parameter=signature.parameters.rbegin();parameter!=signature.parameters.rend();++parameter)require(*parameter);
            if(signature.result!=Type::unit)stack.push_back(signature.result);
            break;
        }
        case Op::utils_record_bytes: require(static_cast<Type>(instruction.operand)); stack.push_back(instruction.type); break;
        case Op::guid_call: {
            const auto bytes=type_info(program,instruction.type).element;
            const auto operation=static_cast<GuidMethod>(instruction.operand);
            const auto parameters=guid_parameters(instruction.type,bytes,operation);
            for(auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter)require(*parameter);
            stack.push_back(guid_result(instruction.type,bytes,operation));
            break;
        }
        case Op::date_offset_call: {
            const auto method=static_cast<OffsetMethod>(instruction.operand);
            const auto parameters=offset_parameters(program.types,instruction.type,method);
            for(auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter)require(*parameter);
            stack.push_back(offset_result(program.types,instruction.type,method));
            break;
        }
        case Op::sql_scalar_call: {
            const auto method=static_cast<SqlScalarMethod>(instruction.operand);
            const auto underlying=type_info(program,instruction.type).element;
            const auto parameters=sql_scalar_parameters(instruction.type,underlying,method);
            for(auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter)require(*parameter);
            stack.push_back(sql_scalar_result(instruction.type,underlying,method));
            break;
        }
        case Op::sql_decimal_call: {
            const auto method=static_cast<SqlDecimalMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            const auto parameters=sql_decimal_parameters(instruction.type,shape,method);
            for(auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter)require(*parameter);
            stack.push_back(sql_decimal_result(instruction.type,shape,method));
            break;
        }
        case Op::sql_money_call: {
            const auto method=static_cast<SqlMoneyMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            const auto parameters=sql_money_parameters(instruction.type,shape,method);
            for(auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter)require(*parameter);
            stack.push_back(sql_money_result(instruction.type,shape,method));
            break;
        }
        case Op::sql_date_time_call: {
            const auto method=static_cast<SqlDateTimeMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            const auto parameters=sql_date_time_parameters(instruction.type,shape,method);
            for(auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter)require(*parameter);
            stack.push_back(sql_date_time_result(instruction.type,shape,method));
            break;
        }
        case Op::sql_guid_call: {
            const auto method=static_cast<SqlGuidMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            const auto parameters=sql_guid_parameters(instruction.type,shape,method);
            for(auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter)require(*parameter);
            stack.push_back(sql_guid_result(instruction.type,shape,method));
            break;
        }
        case Op::sql_binary_call: {
            const auto method=static_cast<SqlBinaryMethod>(instruction.operand);
            const auto& shape=type_info(program,instruction.type);
            const auto parameters=sql_binary_parameters(instruction.type,shape,method);
            for(auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter)require(*parameter);
            stack.push_back(sql_binary_result(instruction.type,shape,method));
            break;
        }
        case Op::utils_eval_object: require(Type::string); stack.push_back(instruction.type); break;
        case Op::school_table_new: require(Type::integer); stack.push_back(instruction.type); break;
        case Op::tuple_literal: case Op::school_pair:
            for (auto field=type_info(program,instruction.type).fields.rbegin();field!=type_info(program,instruction.type).fields.rend();++field) require(field->type);
            stack.push_back(instruction.type); break;
        case Op::school_fold: require(instruction.type); stack.push_back(type_info(program,instruction.type).element); break;
        case Op::replace_last: case Op::swap_substrings: require(Type::string); require(Type::string); require(reference_type(Type::string)); break;
        case Op::replace_many: require(static_cast<Type>(instruction.operand)); require(instruction.type); require(Type::string); stack.push_back(Type::string); break;
        case Op::school_list: {
            const auto method=static_cast<SchoolList>(instruction.operand);
            const auto parameters=school_list_parameters(method,instruction.type,type_info(program,instruction.type).element);
            for (auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter) require(*parameter);
            stack.push_back(school_list_result(method,instruction.type)); break;
        }
        case Op::string_array: {
            const auto method=static_cast<StringArray>(instruction.operand);
            if (method==StringArray::words_array) {
                const auto type=pop();
                if (!compound(type) || type_info(program,type).kind!=CompoundKind::array || type_info(program,type).rank!=1 || type_info(program,type).element!=Type::character)
                    invalid(instruction,"ToWords requires a statically typed char array");
            } else if (string_array_parameter(method)) require(method==StringArray::integers_count ? Type::integer : Type::string);
            require(Type::string); stack.push_back(instruction.type); break;
        }
        case Op::string_read: {
            const auto method=static_cast<StringRead>(instruction.operand);
            if (string_read_try(method)) require(reference_type(string_read_number(method)));
            require(reference_type(Type::integer)); require(Type::string); stack.push_back(instruction.type); break;
        }
        case Op::convert_string: require(reference_type(Type::string)); require(instruction.type); break;
        case Op::try_parse: case Op::val:
            if (instruction.op==Op::val) require(reference_type(Type::integer));
            require(reference_type(instruction.type)); require(Type::string);
            if (instruction.op==Op::try_parse) stack.push_back(Type::boolean);
            break;
        case Op::try_read: require(Type::string); require(reference_type(instruction.type)); stack.push_back(Type::boolean); break;
        case Op::read_array: require(instruction.type); break;
        case Op::read_value: stack.push_back(instruction.type); break;
        case Op::file_print: require(instruction.type); require(Type::text_file); stack.push_back(Type::text_file); break;
        case Op::file_read: require(reference_type(instruction.type)); require(Type::text_file); stack.push_back(Type::text_file); break;
        case Op::file_newline: case Op::file_skip_line: require(Type::text_file); stack.push_back(Type::text_file); break;
        case Op::print_output: case Op::file_output:
            for (std::size_t n=0;n<instruction.operand/4;++n)
                if (!object_text_supported(program,pop())) invalid(instruction,"Unsupported Text output type");
            if (instruction.op==Op::file_output) require(Type::text_file);
            break;
        case Op::set_character: require(Type::character); require(Type::integer); require(reference_type(instruction.type)); break;
        case Op::increment:
            if (instruction.type!=Type::boolean) require(increment_step_type(instruction.type));
            require(reference_type(instruction.type)); break;
        case Op::mutate_string: {
            const auto& signature=stdlib::signatures()[instruction.operand];
            const auto ref=stdlib::string_mutation_reference(signature.function).value();
            const bool implicit_capacity=short_string(instruction.type) && signature.function!=stdlib::Function::delete_string;
            for (std::size_t i=signature.parameters.size()-implicit_capacity;i>0;--i)
                require(i-1==ref ? reference_type(instruction.type) : signature.parameters[i-1]);
            break;
        }
        case Op::encoding_call: {
            const auto parameters=native_resource_parameters(program,instruction.type,instruction.operand);
            for(auto parameter=parameters.rbegin();parameter!=parameters.rend();++parameter)require(*parameter);
            const auto result=native_resource_result(program,instruction.type,instruction.operand);if(result!=Type::unit)stack.push_back(result);break;
        }
        case Op::enum_call: {
            const auto method=static_cast<EnumMethod>(instruction.operand&255U);const auto other=method==EnumMethod::has_flag ? static_cast<Type>(instruction.operand>>8U) : Type::invalid;
            const auto parameters=enum_parameters(instruction.type,method,other);
            for(auto p=parameters.rbegin();p!=parameters.rend();++p)require(*p);stack.push_back(enum_result(instruction.type,method));break;
        }
        case Op::sort_call: {const auto parameters=sort_parameters(program,instruction.type,instruction.operand);for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);break;}
        case Op::comparer_create: if(instruction.operand)require(type_info(program,instruction.type).key);stack.push_back(instruction.type);break;
        case Op::comparable_call: {
            const auto method=static_cast<ComparableMethod>(instruction.operand);const auto parameters=comparable_parameters(instruction.type,method);
            for(auto p=parameters.rbegin();p!=parameters.rend();++p)require(*p);stack.push_back(comparable_result(instruction.type,method));break;
        }
        case Op::ini_call: {
            const auto method=static_cast<IniMethod>(instruction.operand);const auto parameters=ini_parameters(instruction.type,method);
            for(auto p=parameters.rbegin();p!=parameters.rend();++p)require(*p);const auto result=ini_result(instruction.type,method);if(result!=Type::unit)stack.push_back(result);break;
        }
        case Op::print_call: {
            const auto method=static_cast<PrintMethod>(instruction.operand&255U);const auto callback=method==PrintMethod::sequence_map_lines ? static_cast<Type>(instruction.operand>>8U) : Type::invalid;const auto parameters=print_parameters(instruction.type,method,callback);for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);stack.push_back(print_result(instruction.type,method));break;
        }
        case Op::empty_call: {
            const auto parameters=empty_parameters(program.types,static_cast<EmptyMethod>(instruction.operand));for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);stack.push_back(instruction.type);break;
        }
        case Op::new_set_call: {
            const auto method=static_cast<NewSetMethod>(instruction.operand&127U);const auto parameters=new_set_parameters(program.types,instruction.type,method,(instruction.operand&128U)!=0);
            for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);const auto result=new_set_result(program.types,instruction.type,method);if(result!=Type::unit)stack.push_back(result);break;
        }
        case Op::interface_cast: require(instruction.type);stack.push_back(static_cast<Type>(instruction.operand>>1U));break;
        case Op::interface_call: {const auto member=interface_contract(program.types,instruction.type).at(instruction.operand);for(auto it=member.parameters.rbegin();it!=member.parameters.rend();++it)require(it->by_reference ? reference_type(it->type) : it->type);require(instruction.type);if(member.result!=Type::unit)stack.push_back(member.result);break;}
        case Op::enumerator_call:
            require(enumerator_parameter(instruction.type,static_cast<EnumeratorMethod>(instruction.operand&255U)));{const auto result=enumerator_result(program,instruction.type,static_cast<Type>(instruction.operand>>8U),static_cast<EnumeratorMethod>(instruction.operand&255U));if(result!=Type::unit)stack.push_back(result);}break;
        case Op::dictionary_call: {
            const auto method=static_cast<DictionaryMethod>(instruction.operand&255U);const auto payload=static_cast<Type>(instruction.operand>>8U);const auto parameters=dictionary_parameters(program.types,instruction.type,payload,method);
            for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);const auto result=dictionary_result(program.types,instruction.type,payload,method);if(result!=Type::unit)stack.push_back(result);break;
        }
        case Op::hash_set_call: {
            const auto method=static_cast<HashSetMethod>(instruction.operand&255U);const auto parameters=hash_set_parameters(program.types,instruction.type,static_cast<Type>(instruction.operand>>8U),method);
            for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);const auto result=hash_set_result(instruction.type,method,static_cast<Type>(instruction.operand>>8U));if(result!=Type::unit)stack.push_back(result);break;
        }
        case Op::ordinal_range_call: {
            const auto method=static_cast<OrdinalRangeMethod>(instruction.operand);const auto parameters=ordinal_range_parameters(program.types,instruction.type,method);
            for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);const auto result=ordinal_range_result(program.types,instruction.type,method);if(result!=Type::unit)stack.push_back(result);break;
        }
        case Op::sorted_set_call: {
            const auto method=static_cast<SortedSetMethod>(instruction.operand);
            const auto parameters=sorted_set_parameters(program.types,instruction.type,method);
            for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);
            const auto result=sorted_set_result(program.types,instruction.type,method);
            if(result!=Type::unit)stack.push_back(result);
            break;
        }
        case Op::directory_sequence:require(Type::string);require(Type::string);stack.push_back(instruction.type);break;
        case Op::random_sequence: {
            const auto parameters=random_sequence_parameters(static_cast<RandomSequenceMethod>(instruction.operand));for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);stack.push_back(instruction.type);break;
        }
        case Op::real_interval_call: {
            const auto method=static_cast<RealIntervalMethod>(instruction.operand);const auto parameters=real_interval_parameters(instruction.type,method);
            for(auto it=parameters.rbegin();it!=parameters.rend();++it)require(*it);stack.push_back(real_interval_result(instruction.type,method));break;
        }
        case Op::compound_call: {
            const auto method=static_cast<CompoundMethod>(instruction.operand);const auto parameters=compound_parameters(program,instruction.type,method);
            for(auto p=parameters.rbegin();p!=parameters.rend();++p)require(*p);const auto result=compound_result(instruction.type,method);if(result!=Type::unit)stack.push_back(result);break;
        }
        case Op::store_index:
            require(type_info(program,instruction.type).element);for(unsigned i=0;i<type_info(program,instruction.type).rank;++i)require(Type::integer);require(instruction.type);break;
        case Op::pointer_call: {
            const auto method=static_cast<PointerMethod>(instruction.operand);
            if (method==PointerMethod::allocate || method==PointerMethod::release) {
                require(reference_type(instruction.type));
            } else {
                require(instruction.type);
                const auto pointee=type_info(program,instruction.type).element;
                stack.push_back(method==PointerMethod::load ? pointee : reference_type(pointee));
            }
            break;
        }
        case Op::object_cast: {
            const auto payload=static_cast<Type>(instruction.operand>>1U);
            const bool unbox=(instruction.operand&1U)!=0;
            require(unbox ? instruction.type : payload);
            stack.push_back(unbox ? payload : instruction.type);
            break;
        }
        case Op::store_field:require(type_info(program,instruction.type).fields[instruction.operand].type);require(instruction.type);break;
        case Op::for_step_check: require(Type::integer);break;
        case Op::text_lines: require(Type::text_file);stack.push_back(instruction.type);break;
        case Op::read_lines: if(instruction.operand)require(static_cast<Type>(instruction.operand));require(Type::string); stack.push_back(instruction.type); break;
        case Op::write_lines: if(instruction.operand)require(static_cast<Type>(instruction.operand));require(instruction.type); require(Type::string); break;
        case Op::array_copy: require(instruction.type); stack.push_back(instruction.type); break;
        case Op::array_high: require(instruction.type); stack.push_back(Type::integer); break;
        case Op::swap_values: require(reference_type(instruction.type)); require(reference_type(instruction.type)); break;
        case Op::sequence_mutate: {
            const auto method=static_cast<SequenceMutation>(instruction.operand);
            if (mutation_indices(method)) { require(Type::integer); require(Type::integer); }
            require(instruction.type==Type::string ? reference_type(Type::string) : instruction.type);
            if (mutation_result(method)) stack.push_back(instruction.type);
            break;
        }
        case Op::type_operation:
            require(instruction.type);stack.push_back(instruction.operand==static_cast<unsigned>(TypeOperation::runtime_type) ? Type::type_descriptor : Type::string);break;
        case Op::object_text:
            if (instruction.operand==static_cast<unsigned>(ObjectTextMode::width)) require(Type::integer);
            require(instruction.type); stack.push_back(Type::string); break;
        case Op::write_matrix:
            if (instruction.operand) require(Type::integer);
            require(Type::integer); require(instruction.type); break;
        case Op::write_array: require(Type::string); require(instruction.type); break;
        case Op::sequence_sort: require(instruction.type); break;
        case Op::sequence_fill: require(type_info(program,instruction.type).element); require(instruction.type); break;
        case Op::make_default: stack.push_back(instruction.type); break;
        case Op::load_global: stack.push_back(instruction.type); break;
        case Op::ref_local: case Op::ref_global: stack.push_back(reference_type(instruction.type)); break;
        case Op::store_global: require(instruction.type); break;
        case Op::store_ref: require(instruction.type); require(reference_type(instruction.type)); break;
        case Op::drop: require(instruction.type); break;
        case Op::random_array: case Op::fill_random_array: {
            const auto parameters=random_array_parameters(static_cast<RandomArrayMethod>(instruction.operand));
            for (auto type=parameters.rbegin();type!=parameters.rend();++type) require(*type);
            if (instruction.op==Op::random_array) {
                for (unsigned i=0;i<type_info(program,instruction.type).rank;++i) require(Type::integer);
                stack.push_back(instruction.type);
            }
            else require(instruction.type);
            break;
        }
        case Op::array_query:
            if (instruction.operand!=static_cast<std::size_t>(ArrayQuery::rank)) require(Type::integer);
            require(instruction.type); stack.push_back(Type::integer); break;
        case Op::array_new:
            for (unsigned i=0;i<type_info(program,instruction.type).rank;++i) require(Type::integer);
            stack.push_back(instruction.type); break;
        case Op::array_literal:
            for (std::size_t n = 0; n < instruction.operand; ++n) require(type_info(program,instruction.type).element);
            stack.push_back(instruction.type); break;
        case Op::resize_array:
            for (unsigned i=0;i<type_info(program,instruction.type).rank;++i) require(Type::integer);
            if (type_info(program,instruction.type).rank==2) require(instruction.type);
            require(reference_type(instruction.type)); break;
        case Op::get_index: case Op::ref_index:
            require(compound(instruction.type) && type_info(program,instruction.type).kind==CompoundKind::sequence ? Type::int64 : Type::integer);
            if (!string_type(instruction.type) && type_info(program,instruction.type).rank==2 && !instruction.operand) require(Type::integer);
            require(instruction.type);
            if (string_type(instruction.type)) { stack.push_back(Type::character); break; }
            stack.push_back(instruction.op == Op::get_index ? type_info(program,instruction.type).element : reference_type(type_info(program,instruction.type).element)); break;
        case Op::get_field: case Op::ref_field:
            require(instruction.op == Op::get_field || type_info(program,instruction.type).kind==CompoundKind::object_class ? instruction.type : reference_type(instruction.type));
            stack.push_back(instruction.op == Op::get_field ? type_info(program,instruction.type).fields[instruction.operand].type : reference_type(type_info(program,instruction.type).fields[instruction.operand].type)); break;
        case Op::length: require(instruction.type); stack.push_back(compound(instruction.type) && type_info(program,instruction.type).kind==CompoundKind::sequence ? Type::int64 : Type::integer); break;
        case Op::routine_value: stack.push_back(instruction.type); break;
        case Op::require_method_target: require(instruction.type);stack.push_back(instruction.type);break;
        case Op::call_value: {
            const auto& signature=type_info(program,instruction.type);
            for (auto parameter=signature.parameters.rbegin();parameter!=signature.parameters.rend();++parameter)
                require(parameter->by_reference ? reference_type(parameter->type) : parameter->type);
            require(instruction.type);
            if (signature.element!=Type::unit) stack.push_back(signature.element);
            break;
        }
        case Op::construct_user: {
            const auto& parameters=program.routines[instruction.operand].parameters;
            for (auto i=parameters.size();i>1;--i) require(parameters[i-1].by_reference ? reference_type(parameters[i-1].type) : parameters[i-1].type);
            stack.push_back(instruction.type);break;
        }
        case Op::call_user:
        case Op::call_virtual:
        case Op::call_base_constructor:
            for (auto parameter = program.routines[instruction.operand].parameters.rbegin(); parameter != program.routines[instruction.operand].parameters.rend(); ++parameter)
                require(parameter->by_reference ? reference_type(parameter->type) : parameter->type);
            if (instruction.type != Type::unit) stack.push_back(instruction.type);
            break;
        case Op::initialize_base_fields:require(instruction.type);break;
        case Op::return_user:
            if (!stack.empty()) invalid(instruction,"Nonempty stack at return");
            continue;
        case Op::list_add: case Op::list_contains:
            require(type_info(program,instruction.type).element); require(instruction.type);
            if (instruction.op == Op::list_contains) stack.push_back(Type::boolean); break;
        case Op::list_remove: require(Type::integer); require(instruction.type); break;
        case Op::list_clear: require(instruction.type); break;
        case Op::call_builtin: {
            const auto& signature = stdlib::signatures()[instruction.operand];
            for(std::size_t n=signature.parameters.size();n>0;){
                --n;
                const auto type=signature.parameters[n];
                require(signature.reference_index==n ? reference_type(type) : type);
            }
            if (signature.result != Type::unit) stack.push_back(signature.result);
            break;
        }
        case Op::push: case Op::load: stack.push_back(instruction.type); break;
        case Op::fresh_local: case Op::store: case Op::print: require(instruction.type); break;
        case Op::convert: {
            const auto source=pop();if (!can_widen(source, instruction.type) && !(source==Type::real && instruction.type==Type::single)) invalid(instruction, "Invalid conversion");
            stack.push_back(instruction.type);
            break; }
        case Op::negate: case Op::logical_not: case Op::bit_not: require(instruction.type); stack.push_back(instruction.type); break;
        case Op::shift_left: case Op::shift_right:
            require(Type::integer); require(instruction.type); stack.push_back(instruction.type); break;
        case Op::bit_and: case Op::bit_or: case Op::bit_xor:
        case Op::add: case Op::subtract: case Op::multiply:
        case Op::divide_real: case Op::divide_int: case Op::modulo:
            require(instruction.type); require(instruction.type); stack.push_back(instruction.type); break;
        case Op::equal: case Op::not_equal: case Op::less: case Op::less_equal: case Op::greater: case Op::greater_equal:
            require(instruction.type); require(instruction.type); stack.push_back(Type::boolean); break;
        case Op::jump_false: require(Type::boolean); break;
        case Op::halt:
            if (!stack.empty()) invalid(instruction, "Nonempty stack at halt");
            continue;
        case Op::read_line: case Op::newline: case Op::jump: break;
        }
        if (stack.size() > 4096) invalid(instruction, "Operand stack limit exceeded");
        if (instruction.op == Op::jump || instruction.op == Op::jump_false)
            merge(instruction.operand, stack, instruction);
        if (instruction.op != Op::jump) {
            if (pc+1<code.size() && !entries[pc+1]) { linear_pc=pc+1; linear_stack=std::move(stack); }
            else merge(pc+1,stack,instruction);
        }
    }
}

void verify(const Program& program) {
    std::set<Type> static_owners;std::set<std::size_t> static_slots,static_initializers;
    for(const auto& type:program.static_classes){
        if(!compound(type.owner) || !valid_value_type(program,type.owner))
            throw Error("E_BYTECODE",{},"Invalid static storage owner");
        const auto& owner=type_info(program,type.owner);
        const bool supported_owner=owner.kind==CompoundKind::object_class
            || (owner.kind==CompoundKind::record && owner.native_record==NativeRecord::none);
        if(!supported_owner || !static_owners.insert(type.owner).second || type.fields.size()>256
            || type.state>=program.locals.size() || !program.locals[type.state].global
            || program.locals[type.state].type!=Type::boolean
            || program.locals[type.state].name!="$static_state_"+std::to_string(static_cast<unsigned>(type.owner))
            || !static_slots.insert(type.state).second || type.initializer>=program.routines.size()
            || !static_initializers.insert(type.initializer).second)
            throw Error("E_BYTECODE",{},"Invalid static type storage");
        const auto& init=program.routines[type.initializer];if(init.name!="$initialize_static_"+std::to_string(static_cast<unsigned>(type.owner))||init.owner!=Type::invalid||init.constructor||init.result!=Type::unit||!init.parameters.empty()||!init.captures.empty()||init.access!=MemberAccess::public_member)throw Error("E_BYTECODE",{},"Invalid static initializer signature");
        std::set<std::string> names;for(const auto& field:type.fields){if(field.name.empty()||!names.insert(field.name).second||!valid_member_access(field.access)||field.local>=program.locals.size()||!program.locals[field.local].global||!valid_value_type(program,program.locals[field.local].type)||program.locals[field.local].name!="$static_field_"+type_info(program,type.owner).name+"_"+field.name||!static_slots.insert(field.local).second)throw Error("E_BYTECODE",{},"Invalid static field metadata");}
    }
    for(std::size_t n=0;n<program.locals.size();++n)if((program.locals[n].name.starts_with("$static_field_")||program.locals[n].name.starts_with("$static_state_"))&&!static_slots.contains(n))throw Error("E_BYTECODE",{},"Missing static field storage metadata");
    for(std::size_t n=0;n<program.routines.size();++n)if(program.routines[n].name.starts_with("$initialize_static_")&&!static_initializers.contains(n))throw Error("E_BYTECODE",{},"Missing static initializer metadata");
    std::set<std::size_t> static_methods;
    for(const auto& method:program.static_methods){
        if(!valid_value_type(program,method.owner)||!compound(method.owner)||(type_info(program,method.owner).kind!=CompoundKind::object_class&&!(type_info(program,method.owner).kind==CompoundKind::record&&type_info(program,method.owner).native_record==NativeRecord::none))||method.name.empty()||!valid_member_access(method.access)||method.routine>=program.routines.size()||!static_methods.insert(method.routine).second)throw Error("E_BYTECODE",{},"Invalid static method metadata");
        const auto& routine=program.routines[method.routine];if(routine.name!=type_info(program,method.owner).name+".$static."+method.name||routine.owner!=Type::invalid||routine.constructor||!routine.captures.empty()||routine.access!=MemberAccess::public_member)throw Error("E_BYTECODE",{},"Invalid static method signature");
    }
    for(std::size_t n=0;n<program.routines.size();++n)if(program.routines[n].name.find(".$static.")!=std::string::npos&&!static_methods.contains(n))throw Error("E_BYTECODE",{},"Missing static method metadata");
    std::set<std::pair<Type,std::string>> static_properties;std::set<Type> static_defaults;std::set<std::size_t> static_property_accessors;
    for(const auto& property:program.static_properties){
        if(!valid_value_type(program,property.owner)||!compound(property.owner)||(type_info(program,property.owner).kind!=CompoundKind::object_class&&!(type_info(program,property.owner).kind==CompoundKind::record&&type_info(program,property.owner).native_record==NativeRecord::none))||property.name.empty()||!valid_value_type(program,property.type)||!valid_member_access(property.access)||(!property.getter&&!property.setter)||property.indices.size()>14||!static_properties.emplace(property.owner,property.name).second||(property.default_indexer&&(property.indices.empty()||!static_defaults.insert(property.owner).second)))throw Error("E_BYTECODE",{},"Invalid static property metadata");
        for(auto index:property.indices)if(!valid_value_type(program,index))throw Error("E_BYTECODE",{},"Invalid static property index type");
        const auto check=[&](std::size_t id,bool write){const auto member=std::find_if(program.static_methods.begin(),program.static_methods.end(),[&](const auto& method){return method.routine==id&&method.owner==property.owner;});if(id>=program.routines.size()||member==program.static_methods.end())throw Error("E_BYTECODE",{},"Invalid static property accessor");const auto& routine=program.routines[id];if(routine.result!=(write?Type::unit:property.type)||routine.parameters.size()!=property.indices.size()+(write?1U:0U))throw Error("E_BYTECODE",{},"Invalid static property accessor signature");for(std::size_t n=0;n<routine.parameters.size();++n)if(routine.parameters[n].type!=(n<property.indices.size()?property.indices[n]:property.type)||routine.parameters[n].by_reference||routine.parameters[n].variadic)throw Error("E_BYTECODE",{},"Invalid static property accessor parameter");static_property_accessors.insert(id);};
        if(property.getter)check(*property.getter,false);if(property.setter)check(*property.setter,true);
    }
    for(std::size_t n=0;n<program.routines.size();++n){
        const auto& name=program.routines[n].name;
        if((name.find(".$static.$property_expression_")!=std::string::npos
            || name.find(".$static.$property_get_")!=std::string::npos || name.find(".$static.$property_set_")!=std::string::npos)
            && !static_property_accessors.contains(n))throw Error("E_BYTECODE",{},"Missing static property metadata");
    }
    verify_property_metadata(program);
    if(!module_name_valid(program.module_name))throw Error("E_BYTECODE",{},"Invalid source module name","Недопустимое имя исходного модуля");
    if(!program.source_namespace.empty() && !module_name_valid(program.source_namespace))
        throw Error("E_BYTECODE",{},"Invalid source namespace","Недопустимое пространство имён исходного модуля");
    if (program.print_delimiter && (*program.print_delimiter>=program.locals.size() || !program.locals[*program.print_delimiter].global
        || program.locals[*program.print_delimiter].type!=Type::string)) throw Error("E_BYTECODE",{},"Invalid PrintDelimDefault global");
    if(program.print_matrix_format && (*program.print_matrix_format>=program.locals.size() || !program.locals[*program.print_matrix_format].global || program.locals[*program.print_matrix_format].type!=Type::boolean))throw Error("E_BYTECODE",{},"Invalid PrintMatrixWithFormat global");
    if(program.default_encoding) {
        const auto slot=*program.default_encoding;
        if(slot>=program.locals.size() || !program.locals[slot].global || !valid_value_type(program,program.locals[slot].type)
            || !compound(program.locals[slot].type) || type_info(program,program.locals[slot].type).kind!=CompoundKind::encoding)
            throw Error("E_BYTECODE",{},"Invalid DefaultEncoding global");
    }
    if(program.client_server){
        const auto global=[&](std::size_t slot,Type type){
            return slot<program.locals.size() && program.locals[slot].global && program.locals[slot].type==type;
        };
        if(!global(program.client_server->server_name,Type::string) || !global(program.client_server->port,Type::integer))
            throw Error("E_BYTECODE",{},"Invalid ClientServer globals","Недопустимые глобальные переменные ClientServer");
    }
    if (program.types.size() > 1024 || program.locals.size() > 4096 || program.routines.size() > 256)
        throw Error("E_BYTECODE",{},"Module metadata limit exceeded");
    std::vector<unsigned> depth(program.types.size());std::size_t enum_text_bytes=0;
    std::set<Type> fixed_owners;for(const auto& shape:program.fixed_arrays){if(!compound(shape.type)||static_cast<unsigned>(shape.type)-64U>=program.types.size()||type_info(program,shape.type).kind!=CompoundKind::fixed_array||!fixed_owners.insert(shape.type).second)throw Error("E_BYTECODE",{},"Invalid fixed array shape owner");if(!valid_value_type(program,shape.index)||!(ordinal(shape.index)||enumeration(program,shape.index))||(shape.index==Type::boolean&&(shape.lower<0||shape.upper>1))||(shape.index==Type::character&&(shape.lower<0||shape.upper>65535)))throw Error("E_BYTECODE",{},"Invalid fixed array index type");}
    if(fixed_owners.size()!=static_cast<std::size_t>(std::count_if(program.types.begin(),program.types.end(),[](const auto& t){return t.kind==CompoundKind::fixed_array;})))throw Error("E_BYTECODE",{},"Missing fixed array shape");
    for (std::size_t i = 0; i < program.types.size(); ++i) {
        const auto& type = program.types[i]; unsigned level = 1;
        if(native_reflection_enum(type.name) && (!reflection_enum_shape(type)
            || std::ranges::count(program.types,type.name,&TypeInfo::name)!=1))
            throw Error("E_BYTECODE",{},"Invalid reflection enumeration metadata","Недопустимое описание перечисления отражения");
        if(type.name==property_info_class_name && (!property_info_shape(program.types,type)
            || std::ranges::count(program.types,type.name,&TypeInfo::name)!=1))
            throw Error("E_BYTECODE",{},"Invalid PropertyInfo metadata","Недопустимое описание PropertyInfo");
        if(type.name==member_info_class_name && (!member_info_shape(type)
            || std::ranges::count(program.types,type.name,&TypeInfo::name)!=1))
            throw Error("E_BYTECODE",{},"Invalid MemberInfo metadata","Недопустимое описание MemberInfo");
        if(type.name==optional_attribute_name && (!optional_attribute_shape(program.types,type)
            || std::ranges::count(program.types,type.name,&TypeInfo::name)!=1))
            throw Error("E_BYTECODE",{},"Invalid OptionalAttribute metadata","Недопустимое описание OptionalAttribute");
        if(type.kind==CompoundKind::object_class && compound(type.key) && valid_value_type(program,type.key)){
            const auto& parent=type_info(program,type.key);
            if((parent.name==member_info_class_name || parent.name==property_info_class_name || parent.name==parameter_info_class_name || parent.name==optional_attribute_name)
                && !(type.name==property_info_class_name && parent.name==member_info_class_name))
                throw Error("E_BYTECODE",{},"Unsupported reflection metadata subclass","Неподдерживаемый наследник класса метаданных отражения");
        }
        if(type.name==parameter_info_class_name && (!parameter_info_shape(type)
            || std::ranges::count(program.types,type.name,&TypeInfo::name)!=1))
            throw Error("E_BYTECODE",{},"Invalid ParameterInfo metadata","Недопустимое описание ParameterInfo");
        if(type.name=="$system.dbnull" && (!database_null_type(type) || !type.abstract_class
            || type.key!=Type::invalid || !type.fields.empty()
            || std::count_if(program.types.begin(),program.types.end(),database_null_type)!=1))
            throw Error("E_BYTECODE",{},"Invalid DBNull type metadata","Недопустимое описание типа DBNull");
        if((type.name==country_class_name || type.name==country_attribute_name || type.name==system_attribute_name)
            && (!countries_class_shape(program.types,type)
                || std::ranges::count(program.types,type.name,&TypeInfo::name)!=1))
            throw Error("E_BYTECODE",{},"Invalid Countries class metadata","Недопустимое описание класса из модуля Countries");
        if(type.abstract_class && type.kind!=CompoundKind::object_class)
            throw Error("E_BYTECODE",{},"Abstract class flag on a non-class type");
        if(type.native_record!=NativeRecord::none && ((type.native_record!=NativeRecord::ordinal_range && type.native_record!=NativeRecord::real_interval && type.native_record!=NativeRecord::key_value_pair && type.native_record!=NativeRecord::dictionary_enumerator && type.native_record!=NativeRecord::collection_enumerator && !complex_number_type(type) && !calendar_record(type) && !decimal_type(type) && !guid_record_type(type) && !date_offset_record(type) && !sql_scalar_record(type) && !sql_decimal_record(type) && !sql_money_record(type) && !sql_date_time_record(type) && !sql_guid_record(type) && !sql_binary_record(type)) || type.kind!=CompoundKind::record))throw Error("E_BYTECODE",{},"Invalid native record metadata");
        for (const auto& field:type.fields) if (!valid_member_access(field.access)
            || (type.kind!=CompoundKind::object_class && !(type.kind==CompoundKind::record&&type.native_record==NativeRecord::none) && field.access!=MemberAccess::public_member))
            throw Error("E_BYTECODE",{},"Invalid class member visibility metadata");
        if (type.rank<1 || type.rank>2 || (type.kind!=CompoundKind::array && type.rank!=1)) throw Error("E_BYTECODE",{},"Invalid array rank");
        auto prior_reference = [&](Type t){if(!valid_value_type(program,t) || (compound(t) && static_cast<unsigned>(t)-64>=i))throw Error("E_BYTECODE",{},"Invalid or cyclic type dependency");};
        auto prior = [&](Type t) {
            if (!valid_value_type(program,t) || (compound(t) && static_cast<unsigned>(t)-64 >= i)) throw Error("E_BYTECODE",{},"Invalid or cyclic type dependency");
            if (compound(t)) level = std::max(level,depth[static_cast<unsigned>(t)-64]+1);
        };
        if(type.kind!=CompoundKind::enumeration && (!type.enum_members.empty() || type.enum_flags))
            throw Error("E_BYTECODE",{},"Enumeration metadata on a non-enumeration type");
        if (type.kind!=CompoundKind::callable && !type.parameters.empty()) throw Error("E_BYTECODE",{},"Parameters on a non-callable type");
        if (type.kind==CompoundKind::callable) {
            const bool named=type.name.starts_with("$delegate:") && type.name.size()>10;
            const auto predicate_arity=type.name=="predicate" ? 1U : type.name=="predicate2" ? 2U : type.name=="predicate3" ? 3U : 0U;
            if ((type.name!="callable"&&!predicate_arity&&!named) || type.key!=Type::invalid || !type.fields.empty() || type.parameters.size()>16) throw Error("E_BYTECODE",{},"Invalid callable type metadata");
            if(named){
                if(type.name.size()>4096 || type.display_name.empty() || type.display_name.size()>4096 || type.display_name.find('\0')!=type.display_name.npos)throw Error("E_BYTECODE",{},"Invalid named delegate metadata","Недопустимые метаданные именованного делегата");
                try{(void)from_utf8(type.name);(void)from_utf8(type.display_name);}catch(const std::invalid_argument&){throw Error("E_BYTECODE",{},"Invalid named delegate metadata","Недопустимые метаданные именованного делегата");}
            }
            if(predicate_arity && (type.element!=Type::boolean || type.parameters.size()!=predicate_arity || std::any_of(type.parameters.begin(),type.parameters.end(),[](const auto& parameter){return parameter.by_reference || parameter.variadic;})))throw Error("E_BYTECODE",{},"Invalid Predicate type metadata");
            if (type.element!=Type::unit) prior(type.element);
            for (std::size_t n=0;n<type.parameters.size();++n) {
                const auto& parameter=type.parameters[n]; prior(parameter.type);
                if (parameter.variadic && (n+1!=type.parameters.size() || parameter.by_reference || !compound(parameter.type)
                    || type_info(program,parameter.type).kind!=CompoundKind::array || type_info(program,parameter.type).rank!=1))
                    throw Error("E_BYTECODE",{},"Invalid callable params metadata");
            }
        } else if(type.kind==CompoundKind::enumeration) {
            if(type.name.empty() || type.element!=Type::integer || type.key!=Type::invalid || !type.fields.empty() || type.enum_members.empty() || type.enum_members.size()>4096)
                throw Error("E_BYTECODE",{},"Invalid enumeration type metadata");
            std::set<std::string> names;
            for(const auto& member:type.enum_members) {
                if(member.name.empty() || member.text.empty() || !names.insert(member.name).second
                    || member.name.size()>1'048'576-enum_text_bytes || member.text.size()>1'048'576-enum_text_bytes-member.name.size())
                    throw Error("E_BYTECODE",{},"Invalid enumeration member metadata");
                enum_text_bytes+=member.name.size()+member.text.size();
                try{(void)from_utf8(member.name);(void)from_utf8(member.text);}catch(const std::invalid_argument&){throw Error("E_BYTECODE",{},"Invalid enumeration member metadata");}
            }
        } else if(type.kind==CompoundKind::empty_collection) {
            if(type.name!="emptycollection" || type.element!=Type::invalid || type.key!=Type::invalid || !type.fields.empty() || static_cast<Type>(64+i)!=empty_collection_type(program.types))throw Error("E_BYTECODE",{},"Invalid EmptyCollection type metadata");
        } else if(type.kind==CompoundKind::new_set) {
            if(type.name!="newset" || type.fields.size()!=1 || type.fields[0].name!="_hs" || type.fields[0].type!=type.key || type.fields[0].global)throw Error("E_BYTECODE",{},"Invalid NewSet type metadata");prior(type.element);prior(type.key);
            if(!compound(type.key) || type_info(program,type.key).kind!=CompoundKind::hash_set || type_info(program,type.key).element!=type.element)throw Error("E_BYTECODE",{},"Invalid NewSet storage type");
        } else if(type.kind==CompoundKind::hash_set) {
            if(type.name!="hashset" || !type.fields.empty())throw Error("E_BYTECODE",{},"Invalid HashSet type metadata");prior(type.element);prior(type.key);
            if(!compound(type.key) || type_info(program,type.key).kind!=CompoundKind::sequence || type_info(program,type.key).element!=type.element)throw Error("E_BYTECODE",{},"Invalid HashSet sequence type");
        } else if(dictionary_kind(type.kind)) {
            const bool sorted=ordered_dictionary_kind(type.kind);
            const auto name=type.kind==CompoundKind::sorted_list ? "sortedlist" : sorted ? "sorteddictionary" : "dictionary";
            if(type.name!=name || !type.fields.empty() || (sorted && type.rank!=1))
                throw Error("E_BYTECODE",{},"Invalid Dictionary type metadata");
            prior(type.key);prior(type.element);
            const auto& pair=type_info(program,type.element);
            if(!key_value_pair_type(pair) || pair.fields.size()!=2 || pair.fields[0].type!=type.key)throw Error("E_BYTECODE",{},"Invalid Dictionary pair type");
            if(sorted && (find_element_type(program.types,type.key,CompoundKind::comparer)==Type::invalid
                || find_element_type(program.types,type.key,CompoundKind::comparer_interface)==Type::invalid))
                throw Error("E_BYTECODE",{},"Missing SortedDictionary comparer metadata");
        } else if(type.kind==CompoundKind::dictionary_keys || type.kind==CompoundKind::dictionary_values) {
            if(type.name!=(type.kind==CompoundKind::dictionary_keys ? "dictionarykeys" : "dictionaryvalues") || !type.fields.empty())throw Error("E_BYTECODE",{},"Invalid Dictionary view metadata");prior(type.key);prior(type.element);
            const auto& owner=type_info(program,type.key);
            if(!dictionary_kind(owner.kind) || (type.kind==CompoundKind::dictionary_keys ? owner.key : type_info(program,owner.element).fields.at(1).type)!=type.element)throw Error("E_BYTECODE",{},"Invalid Dictionary view owner");
        } else if(type.kind==CompoundKind::sorted_set) {
            if(type.name!="sortedset" || type.rank!=1 || !type.fields.empty() || !compound(type.key))
                throw Error("E_BYTECODE",{},"Invalid SortedSet type metadata");
            prior(type.element);prior(type.key);
            const auto& sequence=type_info(program,type.key);
            if(sequence.kind!=CompoundKind::sequence || sequence.element!=type.element
                || !sorted_set_signature(program,static_cast<Type>(64+i),SortedSetMethod::construct))
                throw Error("E_BYTECODE",{},"Invalid SortedSet element metadata");
        } else if(type.kind==CompoundKind::ini_file) {
            if(type.name!="tinifile" || type.element!=Type::invalid || type.key!=Type::invalid || !type.fields.empty())throw Error("E_BYTECODE",{},"Invalid TIniFile type metadata");
        } else if (type.kind==CompoundKind::string_builder) {
            if (type.name!="stringbuilder" || type.element!=Type::invalid || type.key!=Type::invalid || !type.fields.empty() || type.rank!=1)
                throw Error("E_BYTECODE",{},"Invalid StringBuilder type metadata");
        } else if (type.kind==CompoundKind::number_format) {
            if (type.name!="numberformatinfo" || type.element!=Type::invalid || !compound(type.key) || !type.fields.empty() || type.rank!=1)
                throw Error("E_BYTECODE",{},"Invalid NumberFormatInfo type metadata");
            prior(type.key);
            const auto& array=type_info(program,type.key);
            if (array.kind!=CompoundKind::array || array.rank!=1 || array.element!=Type::integer)
                throw Error("E_BYTECODE",{},"Invalid NumberFormatInfo group sizes type");
        } else if(type.kind==CompoundKind::fixed_array) {
            if(type.name!="fixed_array"||type.rank!=1||!type.fields.empty())throw Error("E_BYTECODE",{},"Invalid fixed array metadata");prior(type.element);prior(type.key);const auto& shape=fixed_array_shape(program,static_cast<Type>(64+i));prior(shape.index);
            if(shape.upper<shape.lower||static_cast<std::int64_t>(shape.upper)-shape.lower>=1'048'576)throw Error("E_BYTECODE",{},"Invalid fixed array bounds");const auto& view=type_info(program,type.key);if(view.kind!=CompoundKind::array||view.rank!=1||view.element!=type.element)throw Error("E_BYTECODE",{},"Invalid fixed array storage");
        } else if (type.kind==CompoundKind::typed_pointer) {
            if (type.name!="typed_pointer" || !type.fields.empty() || type.key!=Type::invalid || type.rank!=1)
                throw Error("E_BYTECODE",{},"Invalid typed pointer metadata");
            prior(type.element);
        } else if (type.kind==CompoundKind::boxed_object) {
            if (type.name!="object" || !type.fields.empty() || type.key!=Type::invalid || type.element!=Type::invalid || type.rank!=1)
                throw Error("E_BYTECODE",{},"Invalid object type metadata");
        } else if(type.kind==CompoundKind::binary_file) {
            if(type.name!="binaryfile"||!type.fields.empty()||type.rank!=1)throw Error("E_BYTECODE",{},"Invalid binary file metadata");
            prior(type.key);const auto& bytes=type_info(program,type.key);if(bytes.kind!=CompoundKind::array||bytes.rank!=1||bytes.element!=Type::byte)throw Error("E_BYTECODE",{},"Invalid binary file byte-array metadata");
            if(type.element!=Type::invalid){prior(type.element);if(!binary_value_supported(program.types,type.element,false))throw Error("E_BYTECODE",{},"Invalid typed file element metadata");}
        } else if(type.kind==CompoundKind::encoding) {
            if(type.name!="encoding" || !type.fields.empty() || !encoding_signature_valid(program,static_cast<Type>(64+i),EncodingMethod::utf8))throw Error("E_BYTECODE",{},"Invalid Encoding type metadata");
            prior(type.element);prior(type.key);
        } else if(type.kind==CompoundKind::collection_interface){
            if(type.name!="icollection"||!type.fields.empty()||type.interfaces.read().parents.size()!=1||!type.interfaces.read().members.empty())throw Error("E_BYTECODE",{},"Invalid collection interface metadata");
            prior(type.element);prior(type.key);const auto& array=type_info(program,type.key);const auto parent=type.interfaces.read().parents[0];prior(parent);const auto& sequence=type_info(program,parent);
            if(array.kind!=CompoundKind::array||array.rank!=1||array.element!=type.element||sequence.kind!=CompoundKind::sequence||sequence.element!=type.element)throw Error("E_BYTECODE",{},"Invalid collection interface metadata");
        } else if(type.kind==CompoundKind::set_interface){
            if(type.name!="iset"||!type.fields.empty()||type.interfaces.read().parents.size()!=1||!type.interfaces.read().members.empty())throw Error("E_BYTECODE",{},"Invalid set interface metadata");
            prior(type.element);prior(type.key);const auto parent=type.interfaces.read().parents[0];prior(parent);const auto& base=type_info(program,parent);if(base.kind!=CompoundKind::collection_interface||base.element!=type.element||base.key!=type.key)throw Error("E_BYTECODE",{},"Invalid set interface parent");
        } else if(type.kind==CompoundKind::list_interface){
            if(type.name!="ilist"||!type.fields.empty()||type.interfaces.read().parents.size()!=1||!type.interfaces.read().members.empty())throw Error("E_BYTECODE",{},"Invalid list interface metadata");prior(type.element);prior(type.key);const auto parent=type.interfaces.read().parents[0];prior(parent);const auto& base=type_info(program,parent);if(base.kind!=CompoundKind::collection_interface||base.element!=type.element||base.key!=type.key)throw Error("E_BYTECODE",{},"Invalid list interface parent");
        } else if(type.kind==CompoundKind::dictionary_interface){
            if(type.name!="idictionary"||!type.fields.empty()||type.interfaces.read().parents.size()!=1||!type.interfaces.read().members.empty())throw Error("E_BYTECODE",{},"Invalid dictionary interface metadata");prior(type.element);prior(type.key);const auto& pair=type_info(program,type.element);const auto parent=type.interfaces.read().parents[0];prior(parent);const auto& base=type_info(program,parent);
            if(!key_value_pair_type(pair)||pair.fields.size()!=2||pair.fields[0].type!=type.key||base.kind!=CompoundKind::collection_interface||base.element!=type.element)throw Error("E_BYTECODE",{},"Invalid dictionary interface parent");
            const auto has_collection=[&](Type element){for(std::size_t j=0;j<i;++j)if(program.types[j].kind==CompoundKind::collection_interface&&program.types[j].element==element)return true;return false;};if(!has_collection(type.key)||!has_collection(pair.fields[1].type))throw Error("E_BYTECODE",{},"Missing dictionary collection interface");
            bool native_views=false;for(std::size_t j=0;j<i;++j)if(program.types[j].kind==CompoundKind::dictionary&&program.types[j].key==type.key&&program.types[j].element==type.element){bool keys=false,values=false;for(std::size_t k=0;k<i;++k)if(program.types[k].key==static_cast<Type>(64+j)){keys|=program.types[k].kind==CompoundKind::dictionary_keys;values|=program.types[k].kind==CompoundKind::dictionary_values;}native_views|=keys&&values;}if(!native_views)throw Error("E_BYTECODE",{},"Missing dictionary interface view metadata");
        } else if(type.kind==CompoundKind::equatable_interface || type.kind==CompoundKind::equality_comparer_interface || type.kind==CompoundKind::equality_comparer){
            if(type.name!=(type.kind==CompoundKind::equatable_interface ? "iequatable" : type.kind==CompoundKind::equality_comparer_interface ? "iequalitycomparer" : "equalitycomparer") || type.key!=Type::invalid || !type.fields.empty())throw Error("E_BYTECODE",{},"Invalid equality type metadata");prior(type.element);
            if(type.kind==CompoundKind::equality_comparer && std::none_of(program.types.begin(),program.types.end(),[&](const auto& t){return t.kind==CompoundKind::equality_comparer_interface && t.element==type.element;}))throw Error("E_BYTECODE",{},"Missing IEqualityComparer type");
        } else if(type.kind==CompoundKind::comparable_interface || type.kind==CompoundKind::comparer_interface || type.kind==CompoundKind::comparer){
            if(type.name!=(type.kind==CompoundKind::comparer ? "comparer" : type.kind==CompoundKind::comparer_interface ? "icomparer" : "icomparable") || !type.fields.empty())throw Error("E_BYTECODE",{},"Invalid comparison type metadata");prior(type.element);
            if(type.kind==CompoundKind::comparer){prior(type.key);const auto& callback=type_info(program,type.key);if(callback.kind!=CompoundKind::callable || callback.element!=Type::integer || callback.parameters!=std::vector<CallableParameter>{{type.element,false,false},{type.element,false,false}})throw Error("E_BYTECODE",{},"Invalid Comparer callback metadata");
                if(std::none_of(program.types.begin(),program.types.end(),[&](const auto& t){return t.kind==CompoundKind::comparer_interface && t.element==type.element;}))throw Error("E_BYTECODE",{},"Missing IComparer type");
            }else if(type.key!=Type::invalid)throw Error("E_BYTECODE",{},"Invalid comparison interface metadata");
        } else if(type.kind==CompoundKind::user_interface){
            if(type.name.empty() || type.element!=Type::invalid || type.key!=Type::invalid || !type.fields.empty())throw Error("E_BYTECODE",{},"Invalid interface metadata");
        } else if(type.kind==CompoundKind::enumerator){
            if(type.name!="ienumerator" || type.key!=Type::invalid || !type.fields.empty())throw Error("E_BYTECODE",{},"Invalid IEnumerator type metadata");prior(type.element);
        } else if (type.kind==CompoundKind::sequence) {
            if (type.key!=Type::invalid || !type.fields.empty() || type.name!="sequence") throw Error("E_BYTECODE",{},"Invalid sequence type metadata");
            prior(type.element);
        } else if (school_ip_kind(type.kind)) {
            const bool address=type.kind==CompoundKind::school_address;
            const auto size=address ? school_address_fields.size() : school_ip_fields.size();
            if (type.fields.size()!=size || type.element!=Type::invalid || type.key!=Type::invalid || type.name!=(address ? "addr32" : "calcip"))
                throw Error("E_BYTECODE",{},"Invalid IPv4 class metadata");
            for (std::size_t field=0;field<size;++field) {
                const auto name=address ? school_address_fields[field] : school_ip_fields[field];
                const auto expected=address ? (field==2 ? Type::longword : Type::string) : field==2 ? Type::byte : field==3 ? Type::integer : type.fields[0].type;
                if (type.fields[field].global || type.fields[field].name!=name || type.fields[field].type!=expected) throw Error("E_BYTECODE",{},"Invalid private IPv4 field");
                prior(expected);
            }
            if (!address && (!compound(type.fields[0].type) || type_info(program,type.fields[0].type).kind!=CompoundKind::school_address))
                throw Error("E_BYTECODE",{},"CalcIP requires Addr32 fields");
        } else if (type.kind==CompoundKind::object_class) {
            if (type.name.empty() || type.element!=Type::invalid || type.fields.size()>256)
                throw Error("E_BYTECODE",{},"Invalid native class metadata");
            if(type.key!=Type::invalid){
                if(!valid_class_ancestry(program.types,static_cast<Type>(64+i)))
                    throw Error("E_BYTECODE",{},"Invalid base class metadata");
                if(database_null_type(type_info(program,type.key)))
                    throw Error("E_BYTECODE",{},"DBNull cannot be a base class","DBNull не может быть базовым классом");
                const auto& inherited=type_info(program,type.key).fields;
                if(inherited.size()>type.fields.size() || !std::equal(inherited.begin(),inherited.end(),type.fields.begin(),
                    [](const auto& a,const auto& b){return a.name==b.name && a.type==b.type && a.global==b.global && a.access==b.access;}))
                    throw Error("E_BYTECODE",{},"Invalid inherited field layout");
            }
            std::set<std::string> names;
            for (const auto& field:type.fields) {
                // References break value initialization cycles, including mutually recursive classes.
                if (field.global || field.name.empty() || !names.insert(field.name).second || !valid_value_type(program,field.type))
                    throw Error("E_BYTECODE",{},"Invalid native class field");
            }
        } else if (type.kind == CompoundKind::record || type.kind==CompoundKind::tuple) {
            if (decimal_type(type) && !decimal_record_shape(type))
                throw Error("E_BYTECODE",{},"Invalid Decimal record fields");
            if(guid_record_type(type)){
                if(!guid_record_shape(program.types,type))throw Error("E_BYTECODE",{},"Invalid Guid record fields");
                prior(type.element);
            }
            if(date_offset_record(type)){
                if(!date_offset_shape(program.types,type))throw Error("E_BYTECODE",{},"Invalid DateTimeOffset record fields");
                prior(type.element);
            }
            if(sql_scalar_record(type) && !sql_scalar_shape(type))
                throw Error("E_BYTECODE",{},"Invalid SQL value record fields");
            if(sql_decimal_record(type)){
                if(!sql_decimal_shape(program.types,type))throw Error("E_BYTECODE",{},"Invalid SqlDecimal record fields");
                prior(type.element);
                prior(type.key);
            }
            if(sql_money_record(type)){
                if(!sql_money_shape(program.types,type))throw Error("E_BYTECODE",{},"Invalid SqlMoney record fields");
                prior(type.element);
            }
            if(sql_date_time_record(type)){
                if(!sql_date_time_shape(program.types,type))throw Error("E_BYTECODE",{},"Invalid SqlDateTime record fields");
                prior(type.element);
                prior(type.key);
            }
            if(sql_guid_record(type)){
                if(!sql_guid_shape(program.types,type))throw Error("E_BYTECODE",{},"Invalid SqlGuid record fields");
                prior(type.element);
                prior(type.key);
            }
            if(sql_binary_record(type)){
                if(!sql_binary_shape(program.types,type))throw Error("E_BYTECODE",{},"Invalid SqlBinary record fields");
                prior(type.element);
                prior(type.key);
            }
            if (calendar_record(type)) {
                if (!calendar_record_shape(program.types,type)) throw Error("E_BYTECODE",{},"Invalid calendar record fields");
                if (type.native_record==NativeRecord::date_time) {prior(type.element);prior(type.key);}
            }
            if (complex_number_type(type) && (type.name!="complex" || type.element!=Type::invalid || type.key!=Type::invalid
                || type.fields.size()!=2 || type.fields[0].name!="_real" || type.fields[1].name!="_imaginary"
                || type.fields[0].type!=Type::real || type.fields[1].type!=Type::real
                || type.fields[0].global || type.fields[1].global))
                throw Error("E_BYTECODE",{},"Invalid Complex fields");
            if(real_interval_type(type)){
                if(type.name!="realrange" || type.element!=Type::real || type.key!=Type::invalid || type.fields.size()!=2
                    || type.fields[0].name!="_l" || type.fields[1].name!="_h" || type.fields[0].type!=Type::real || type.fields[1].type!=Type::real || type.fields[0].global || type.fields[1].global)
                    throw Error("E_BYTECODE",{},"Invalid RealRange fields");
            }
            if(ordinal_range_type(type)){
                if((type.element!=Type::integer && type.element!=Type::character) || type.name!=(type.element==Type::integer ? "intrange" : "charrange")
                    || type.fields.size()!=2 || type.fields[0].name!="_l" || type.fields[1].name!="_h"
                    || type.fields[0].type!=type.element || type.fields[1].type!=type.element || type.fields[0].global || type.fields[1].global)
                    throw Error("E_BYTECODE",{},"Invalid ordinal range fields");
                prior(type.element);prior(type.key);
                if(!compound(type.key) || type_info(program,type.key).kind!=CompoundKind::sequence || type_info(program,type.key).element!=type.element)throw Error("E_BYTECODE",{},"Invalid ordinal range sequence");
            }
            if(dictionary_enumerator_type(type)){
                prior_reference(type.key);prior(type.element);
                if(!dictionary_enumerator_metadata(program,static_cast<Type>(64+i)))throw Error("E_BYTECODE",{},"Invalid Dictionary enumerator metadata");
            }
            if(collection_enumerator_type(type)){
                prior_reference(type.key);prior(type.element);if(!collection_enumerator_metadata(program,static_cast<Type>(64+i)))throw Error("E_BYTECODE",{},"Invalid collection enumerator metadata");
            }
            if(key_value_pair_type(type) && (type.name!="keyvaluepair" || type.element!=Type::invalid || type.key!=Type::invalid || type.fields.size()!=2 || type.fields[0].name!="key" || type.fields[1].name!="value" || type.fields[0].global || type.fields[1].global))throw Error("E_BYTECODE",{},"Invalid KeyValuePair metadata");
            if (type.fields.size() > 256) throw Error("E_BYTECODE",{},"Too many record fields");
            if (type.kind==CompoundKind::tuple) {
                if (type.fields.empty() || type.fields.size()>7 || type.element!=Type::invalid || type.key!=Type::invalid)
                    throw Error("E_BYTECODE",{},"Invalid tuple shape");
                for (std::size_t n=0;n<type.fields.size();++n) if (type.fields[n].global || type.fields[n].name!="item"+std::to_string(n+1))
                    throw Error("E_BYTECODE",{},"Invalid tuple field metadata");
            }
            for (std::size_t n=0;n<type.fields.size();++n)if(n==0 && (dictionary_enumerator_type(type) || collection_enumerator_type(type)))prior_reference(type.fields[n].type);else prior(type.fields[n].type);
        } else if (type.kind == CompoundKind::association) { prior(type.key); prior(type.element); }
        else if (type.kind == CompoundKind::linked_list) {
            prior(type.element); prior(type.key);
            if (!compound(type.key) || type_info(program,type.key).kind != CompoundKind::linked_node || type_info(program,type.key).element != type.element)
                throw Error("E_BYTECODE",{},"Invalid linked list node type");
        }
        else if (indexed_sequence(type.kind) || endpoint_collection(type.kind) || buffer_collection(type.kind) || node_kind(type.kind)) prior(type.element);
        else throw Error("E_BYTECODE",{},"Invalid compound kind");
        if (level > 32) throw Error("E_BYTECODE",{},"Type nesting limit exceeded"); depth[i] = level;
    }
    verify_interfaces(program);
    verify_virtual_methods(program);
    std::vector<bool> owned_locals(program.locals.size());
    for (const auto& routine:program.routines) for (auto local:routine.locals) {
        if (local>=program.locals.size() || program.locals[local].global || owned_locals[local]) throw Error("E_BYTECODE",{},"Invalid or shared routine local ownership");
        owned_locals[local]=true;
    }
    for (const auto& routine:program.routines) {
        std::set<std::size_t> captures;
        for (auto local:routine.captures)
            if (local>=program.locals.size() || (!program.locals[local].global && !owned_locals[local]) || !captures.insert(local).second
                || std::find(routine.locals.begin(),routine.locals.end(),local)!=routine.locals.end()) throw Error("E_BYTECODE",{},"Invalid closure capture metadata");
    }
    std::size_t instructions=program.code.size();
    for (const auto& routine : program.routines) {
        instructions+=routine.code.size();
        if (instructions>1'000'000) throw Error("E_BYTECODE",{},"Module instruction limit exceeded");
        if (routine.parameters.size() > 16 || (routine.result != Type::unit && !valid_value_type(program,routine.result))) throw Error("E_BYTECODE",{},"Invalid routine signature");
        if ((!valid_member_access(routine.access)&&routine.access!=MemberAccess::explicit_interface_member) || (routine.owner==Type::invalid && routine.access!=MemberAccess::public_member))
            throw Error("E_BYTECODE",{},"Invalid class member visibility metadata");
        if (routine.constructor && (routine.owner==Type::invalid || routine.result!=Type::unit || !routine.captures.empty()||routine.access==MemberAccess::explicit_interface_member))
            throw Error("E_BYTECODE",{},"Invalid class constructor signature");
        if (routine.owner!=Type::invalid && (!compound(routine.owner) || !valid_value_type(program,routine.owner)
            || (type_info(program,routine.owner).kind!=CompoundKind::object_class && !(type_info(program,routine.owner).kind==CompoundKind::record&&type_info(program,routine.owner).native_record==NativeRecord::none)) || routine.parameters.empty()
            || routine.parameters.front().type!=routine.owner || routine.parameters.front().by_reference!=(type_info(program,routine.owner).kind==CompoundKind::record)
            || routine.parameters.front().variadic || routine.parameters.front().reflected_default))
            throw Error("E_BYTECODE",{},"Invalid class method receiver signature");
        std::set<std::size_t> owned;
        for (auto local : routine.locals) if (local >= program.locals.size() || program.locals[local].global || !owned.insert(local).second) throw Error("E_BYTECODE",{},"Invalid routine locals");
        if (routine.result != Type::unit && (!owned.contains(routine.result_local) || program.locals[routine.result_local].type != routine.result)) throw Error("E_BYTECODE",{},"Invalid Result local");
        for (std::size_t n=0;n<routine.parameters.size();++n) {
            const auto& parameter=routine.parameters[n];
            if(!parameter_default_valid(program,parameter))
                throw Error("E_BYTECODE",{},"Invalid parameter default metadata","Недопустимые метаданные значения параметра по умолчанию");
            if (parameter.variadic && (n+1!=routine.parameters.size() || parameter.by_reference || !compound(parameter.type)
                || type_info(program,parameter.type).kind!=CompoundKind::array || type_info(program,parameter.type).rank!=1))
                throw Error("E_BYTECODE",{},"Invalid params signature");
        }
        std::set<std::size_t> parameters;
        for (const auto& parameter : routine.parameters)
            if (!owned.contains(parameter.local) || program.locals[parameter.local].type != parameter.type
                || !parameters.insert(parameter.local).second || (routine.result!=Type::unit && parameter.local==routine.result_local))
                throw Error("E_BYTECODE",{},"Invalid parameter");
        if(!routine.abstract_method)verify_body(program,routine.code,&routine);
    }
    verify_body(program,program.code,nullptr);
    std::optional<Type> school_cache_type;
    const auto check_school_cache=[&](const std::vector<Instruction>& code) {
        for (const auto& instruction:code) if (instruction.op==Op::school_list) {
            const auto method=static_cast<SchoolList>(instruction.operand);
            if (type_info(program,instruction.type).element!=Type::integer
                || (method!=SchoolList::first_primes && method!=SchoolList::primes_range && !school_factor_method(method))) continue;
            if (school_cache_type && *school_cache_type!=instruction.type) invalid(instruction,"Conflicting types for the shared School prime cache");
            school_cache_type=instruction.type;
        }
    };
    check_school_cache(program.code);
    for (const auto& routine:program.routines) check_school_cache(routine.code);
}

} // namespace abc
