#include "sequences.hpp"
#include "sequence_guard.hpp"
#include "comparison.hpp"
#include <bit>
#include <climits>
#include <vector>
#include <utility>

namespace abc {
namespace {
// Framework EnumerableSorter keeps original indices as its last tie breaker.
// Adapted from Microsoft Reference Source Enumerable.cs (MIT; see licenses).
void order_buffer(Values& values,SliceState& slice,Type element,SequenceSlice method,const ExecutionOptions& options){
    const auto count=slice.buffer.size();if(!count)return;
    if(count>static_cast<std::size_t>(INT32_MAX))throw runtime_error(RuntimeError::integer_overflow,values.location);
    if(count>values.remaining/2)throw runtime_error(RuntimeError::allocation_limit,values.location);values.remaining-=count*2;
    const auto step=[&]{if(slice.work>=options.instruction_limit)throw runtime_error(RuntimeError::instruction_limit,values.location);
        if((slice.work++&255U)==0 && options.cancelled && options.cancelled())throw runtime_error(RuntimeError::cancelled,values.location);};
    std::vector<std::int32_t> indices(count);for(std::size_t i=0;i<count;++i){step();indices[i]=static_cast<std::int32_t>(i);}
    const auto compare=[&](std::int32_t a,std::int32_t b){step();
        auto left=values.copy(slice.buffer[static_cast<std::size_t>(a)]->value),right=values.copy(slice.buffer[static_cast<std::size_t>(b)]->value);
        const auto result=static_cast<std::int32_t>(comparison_value(values,element,left,right,true,ordinal_order(method),options));
        if(!result)return a-b;
        return descending_order(method) ? std::bit_cast<std::int32_t>(std::uint32_t{0}-static_cast<std::uint32_t>(result)) : result;
    };
    const auto quicksort=[&](auto&& self,std::int32_t left,std::int32_t right)->void{
        do{
            step();auto i=left,j=right;const auto pivot=indices[static_cast<std::size_t>(i+(j-i)/2)];
            do{
                while(i<static_cast<std::int32_t>(count) && compare(pivot,indices[static_cast<std::size_t>(i)])>0)++i;
                while(j>=0 && compare(pivot,indices[static_cast<std::size_t>(j)])<0)--j;
                if(i>j)break;if(i<j)std::swap(indices[static_cast<std::size_t>(i)],indices[static_cast<std::size_t>(j)]);++i;--j;
            }while(i<=j);
            if(j-left<=right-i){if(left<j)self(self,left,j);left=i;}
            else{if(i<right)self(self,i,right);right=j;}
        }while(left<right);
    };
    quicksort(quicksort,0,static_cast<std::int32_t>(count)-1);
    std::deque<std::shared_ptr<Cell>> sorted;for(const auto index:indices){step();sorted.push_back(slice.buffer[static_cast<std::size_t>(index)]);}slice.buffer.swap(sorted);
}
}
std::shared_ptr<Aggregate> sequence_slice(Values& values,Type type,const std::shared_ptr<Aggregate>& source,SequenceSlice method,std::int32_t count,const ExecutionOptions& options) {
    // Enumerable.Take/Skip validate source at the call; the Pascal tail
    // iterators defer that access, and TakeLast(n<=0) never opens it.
    if ((method==SequenceSlice::take || method==SequenceSlice::skip || method==SequenceSlice::reverse) && (!source || source->nil)) throw runtime_error(RuntimeError::nil_reference,values.location);
    if(ordered_slice(method) && (!source || source->nil))throw Error("E_ARGUMENT",values.location,"Sequence source cannot be nil","Источник последовательности не может быть nil");
    auto result=sequence_composed(values,type,source,SequenceProvider::slice,options);
    result->sequence->slice_method=method; result->sequence->slice_count=count;
    return result;
}
std::shared_ptr<Aggregate> sequence_default(Values& values,Type type,const std::shared_ptr<Aggregate>& source,Value fallback,const ExecutionOptions& options) {
    if (!source || source->nil) throw Error("E_ARGUMENT",values.location,"Sequence source cannot be nil","Источник последовательности не может быть nil");
    auto result=sequence_composed(values,type,source,SequenceProvider::slice,options);
    result->sequence->slice_method=SequenceSlice::default_if_empty;
    result->sequence->seed=values.cell(type_info(values.program,type).element,values.copy(fallback)); return result;
}
bool sequence_slice_resume(Values& values,const std::shared_ptr<Aggregate>& sequence,std::uint64_t index,const ExecutionOptions& options) {
    SequenceDepthGuard guard(values,options);
    const auto& state=*sequence->sequence;
    if (!state.slice) throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    const auto retained=state.slice;auto& slice=*retained;
    if(slice.running)return false;
    struct Running{bool& flag;explicit Running(bool& value):flag(value){flag=true;}~Running(){flag=false;}} running(slice.running);
    if (slice.positioned && index==slice.index) return slice.available;
    if (!slice.positioned) {
        if (index) throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    } else if (!slice.available || index<=slice.index || index-slice.index!=1) throw runtime_error(RuntimeError::invalid_bytecode,values.location);
    const auto method=state.slice_method;
    const auto count=state.slice_count>0 ? static_cast<std::uint32_t>(state.slice_count) : 0U;
    const auto finish=[&](bool available) {
        slice.positioned=true; slice.index=index; slice.available=available; return available;
    };
    // Take stops before requesting the next source value, including its checked
    // post-yield arithmetic and version check. Empty TakeLast also avoids nil.
    if ((method==SequenceSlice::take && index>=count) || (method==SequenceSlice::take_last && !count)) return finish(false);
    const auto element=type_info(values.program,sequence->type).element;
    const auto pull=[&](Value& item,bool current=true) {
        if (slice.ended) return false;
        if (slice.work>=options.instruction_limit) throw runtime_error(RuntimeError::instruction_limit,values.location);
        if ((slice.work++&255U)==0 && options.cancelled && options.cancelled()) throw runtime_error(RuntimeError::cancelled,values.location);
        if (!slice.iterator) slice.iterator=sequence_begin(values,state.source,options);
        if (slice.source_index>static_cast<std::uint64_t>(INT64_MAX)) throw runtime_error(RuntimeError::integer_overflow,values.location);
        if (!sequence_resume(values,slice.iterator,slice.source_index,options)) { slice.ended=true;auto completed=std::move(slice.iterator);sequence_dispose(values,completed,options);return false; }
        if(current)item=sequence_at(values,slice.iterator,static_cast<std::int64_t>(slice.source_index),options);
        ++slice.source_index; return true;
    };
    const auto enqueue=[&](Value item) {
        auto cell=std::move(slice.spare);
        if (cell) values.write(cell,item);
        else cell=values.cell(element,std::move(item));
        slice.buffer.push_back(std::move(cell));
    };
    if (method==SequenceSlice::default_if_empty) {
        if (!state.seed) throw runtime_error(RuntimeError::invalid_bytecode,values.location);
        if (pull(slice.current)) return finish(true);
        if (!index) { slice.current=state.seed->value; return finish(true); }
        return finish(false);
    }
    if (method==SequenceSlice::take) return finish(pull(slice.current));
    if (method==SequenceSlice::skip) {
        if (!slice.positioned) {
            Value ignored;
            for (std::uint32_t skipped=0;skipped<count;++skipped) if (!pull(ignored,false)) return finish(false);
        }
        return finish(pull(slice.current));
    }
    if(ordered_slice(method)){
        if(!slice.buffered){Value item;while(pull(item))enqueue(std::move(item));order_buffer(values,slice,element,method,options);slice.buffered=true;}
        if(slice.buffer.empty())return finish(false);
        slice.current=slice.buffer.front()->value;slice.buffer.pop_front();return finish(true);
    }
    if (method==SequenceSlice::reverse) {
        if (!slice.buffered) { Value item; while (pull(item)) enqueue(std::move(item)); slice.buffered=true; }
        if (slice.buffer.empty()) return finish(false);
        slice.current=slice.buffer.back()->value; slice.buffer.pop_back(); return finish(true);
    }
    if (method==SequenceSlice::take_last) {
        if (!slice.buffered) {
            Value item;
            while (pull(item)) {
                if (slice.buffer.size()==count) { slice.spare=std::move(slice.buffer.front()); slice.buffer.pop_front(); }
                enqueue(std::move(item));
            }
            slice.buffered=true;
        }
        if (slice.buffer.empty()) return finish(false);
        slice.current=slice.buffer.front()->value; slice.buffer.pop_front();
        return finish(true);
    }
    if (method==SequenceSlice::skip_last) {
        if (!count) return finish(pull(slice.current));
        Value item;
        while (pull(item)) {
            enqueue(std::move(item));
            if (slice.buffer.size()>count) {
                slice.spare=std::move(slice.buffer.front()); slice.buffer.pop_front();
                slice.current=slice.spare->value; return finish(true);
            }
        }
        return finish(false);
    }
    throw runtime_error(RuntimeError::invalid_bytecode,values.location);
}
} // namespace abc
