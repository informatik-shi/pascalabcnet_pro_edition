#include "string_replace.hpp"
#include "runtime_values.hpp"

namespace abc {
Value replace_framework_string(std::span<const Value> args,SourceLocation at,const ExecutionOptions& options){
    if(args.size()!=1 && args.size()!=3)throw runtime_error(RuntimeError::invalid_bytecode,at);
    if(std::holds_alternative<NilString>(args[0])){
        if(args.size()==1)throw Error("E_ARGUMENT",at,"Cannot bind String.Replace to a nil target",
            "Нельзя сохранить String.Replace для получателя nil");
        throw runtime_error(RuntimeError::nil_reference,at);
    }
    if(args.size()==1)return args[0];
    const auto& text=string_text(args[0]);
    std::uint64_t used=0;
    const auto work=[&](std::size_t count=1){
        if(count>options.instruction_limit-used)throw runtime_error(RuntimeError::instruction_limit,at);
        const auto before=used;used+=count;
        if((before==0 || before/256!=used/256) && options.cancelled && options.cancelled())
            throw runtime_error(RuntimeError::cancelled,at);
    };
    work();
    if(const auto old=std::get_if<char16_t>(&args[1])){
        const auto replacement=std::get<char16_t>(args[2]);auto result=text;
        for(auto& character:result){work();if(character==*old)character=replacement;}
        return result;
    }
    if(std::holds_alternative<NilString>(args[1]))throw Error("E_ARGUMENT",at,
        "Old value cannot be nil (parameter: oldValue)","Искомая строка не может быть nil (параметр oldValue)");
    const auto& needle=string_text(args[1]);
    if(needle.empty())throw Error("E_ARGUMENT",at,"Old value cannot be empty (parameter: oldValue)",
        "Искомая строка не может быть пустой (параметр oldValue)");
    const auto replacement=std::holds_alternative<NilString>(args[2]) ? std::u16string_view{} : std::u16string_view(string_text(args[2]));
    std::vector<std::size_t> prefix(needle.size());
    for(std::size_t i=1,matched=0;i<needle.size();++i){
        work();
        while(matched && needle[i]!=needle[matched]){work();matched=prefix[matched-1];}
        if(needle[i]==needle[matched])++matched;
        prefix[i]=matched;
    }
    std::u16string result;result.reserve(text.size());
    const auto append=[&](std::u16string_view part){
        if(part.size()>1048576-result.size())throw runtime_error(RuntimeError::string_limit,at);
        work(part.size());result.append(part);
    };
    std::size_t start=0,matched=0;
    for(std::size_t i=0;i<text.size();++i){
        work();
        while(matched && text[i]!=needle[matched]){work();matched=prefix[matched-1];}
        if(text[i]==needle[matched])++matched;
        if(matched==needle.size()){
            append(std::u16string_view(text).substr(start,i+1-matched-start));append(replacement);
            start=i+1;matched=0;
        }
    }
    append(std::u16string_view(text).substr(start));return result;
}
}
