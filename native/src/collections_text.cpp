#include "collections_text.hpp"
#include "formatting.hpp"
#include "runtime_values.hpp"
namespace abc {
namespace {
class CollectionText {
    Values& values;
    const ExecutionOptions& options;
    SourceLocation location;
    void step(){
        values.location=location;
        if(values.charge_native){values.charge_native();return;}
        if(values.collection_text_work++>=options.instruction_limit)
            throw runtime_error(RuntimeError::instruction_limit,location);
        if(options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,location);
    }
    void append(std::u16string& text,const Value& value,bool concatenate=false,const std::shared_ptr<Cell>& cell={}){
        step();const auto type=value_type(value);
        bool missing=std::holds_alternative<NilString>(value);
        if(const auto* descriptor=std::get_if<ReflectedType>(&value))missing=descriptor->target==Type::invalid;
        if(const auto* object=std::get_if<std::shared_ptr<Aggregate>>(&value))missing=!*object || (*object)->nil;
        if(missing && !concatenate)throw runtime_error(RuntimeError::nil_reference,location);
        std::u16string part;
        if(!missing){
            if(compound(type) && type_info(values.program,type).kind==CompoundKind::boxed_object)
                part=string_text(object_method_to_string(values,value,options));
            else if(cell && cell->type==type && compound(type) && type_info(values.program,type).kind==CompoundKind::record
                && type_info(values.program,type).native_record==NativeRecord::none)
                part=string_text(record_cell_to_string(values,cell,options));
            else part=framework_object_text(values,value,type,options);
        }
        values.location=location;
        if(part.size()>=1'048'576 || text.size()>1'048'576-part.size()-1)
            throw runtime_error(RuntimeError::string_limit,location);
        text+=part;text+=u' ';
    }
public:
    CollectionText(Values& state,const ExecutionOptions& limits):values(state),options(limits),location(state.location){}
    ~CollectionText(){values.location=location;}
    std::u16string render(const Value& value,Type type){
        if(!compound(type) || !valid_value_type(values.program,type) || !collection_text_kind(type_info(values.program,type).kind))
            throw runtime_error(RuntimeError::invalid_bytecode,location);
        const auto* reference=std::get_if<std::shared_ptr<Aggregate>>(&value);
        if(!reference)throw runtime_error(RuntimeError::invalid_bytecode,location);
        const auto target=*reference;
        if(!target || target->nil)throw runtime_error(RuntimeError::nil_reference,location);
        if(target->type!=type)throw runtime_error(RuntimeError::invalid_bytecode,location);
        const auto& shape=type_info(values.program,type);
        if(!collection_element_text_supported(values.program.types,shape.element)
            || (shape.kind==CompoundKind::association && !collection_element_text_supported(values.program.types,shape.key)))
            throw Error("E_UNSUPPORTED",location,"Formatting these collection element types is not supported",
                "Форматирование коллекции с этими типами элементов ещё не перенесено");
        step();std::u16string text;const auto kind=type_info(values.program,type).kind;
        if(endpoint_collection(kind)){
            if(!target->ends)throw runtime_error(RuntimeError::invalid_bytecode,location);
            for(auto node=target->ends->head;node;node=node->next)
                append(text,node->value,kind==CompoundKind::queue);
        }else if(buffer_collection(kind)){
            const auto size=target->count;
            for(std::size_t i=0;i<size;++i){
                if(i>=target->items.size())throw runtime_error(RuntimeError::index_bounds,location);
                const auto item=target->items[i];append(text,item->value,false,item);
            }
        }else if(kind==CompoundKind::association){
            const auto size=target->items.size();
            if(size%2)throw runtime_error(RuntimeError::invalid_bytecode,location);
            for(std::size_t i=0;i<size;i+=2){
                append(text,target->items[i]->value);append(text,target->items[i+1]->value);
                text.back()=u'\r';
                if(text.size()==1'048'576)throw runtime_error(RuntimeError::string_limit,location);
                text+=u'\n';
            }
        }else{
            if(!target->links)throw runtime_error(RuntimeError::invalid_bytecode,location);
            for(auto node=target->links->prev.lock();node;node=node->links->next.lock()){
                // The original LinkedList replaces its result at each node.
                text.clear();append(text,node->items[0]->value);
            }
        }
        return text;
    }
};
}
std::u16string collections_text(Values& values,const Value& value,Type type,const ExecutionOptions& options){
    if(values.collection_text_depth>=32)throw runtime_error(RuntimeError::instruction_limit,values.location);
    if(!values.collection_text_depth)values.collection_text_work=0;
    struct Depth {std::size_t& value;Depth(std::size_t& n):value(n){++value;}~Depth(){--value;}} depth(values.collection_text_depth);
    return CollectionText(values,options).render(value,type);
}
}
