program ReflectionIdentityMethods;
uses System,System.Reflection,System.Collections.Generic;
type BaseProbe=class public
 property Value:integer read 1;
 function ReadItem(n:integer):integer:=n;
 property Item[n:integer]:integer read ReadItem;
end;
DerivedProbe=class(BaseProbe)end;
begin
 var first:=typeof(BaseProbe).GetProperty('Value');var same:=typeof(BaseProbe).GetProperty('Value');var inheritedValue:=typeof(DerivedProbe).GetProperty('Value');
 Writeln(first=same,'|',first=inheritedValue,'|',first.Equals(same),'|',first.Equals(inheritedValue),'|',first.Equals(nil),'|',first.Equals(1));
 var member:MemberInfo:=first;Writeln(member.Equals(same),'|',member.GetHashCode=same.GetHashCode);
 var equalValue:Object->boolean:=first.Equals;var hashValue:()->integer:=first.GetHashCode;first:=nil;
 Writeln(equalValue(same),'|',equalValue(inheritedValue),'|',hashValue()=same.GetHashCode);
 var item:=typeof(BaseProbe).GetProperty('Item');var parameters:=item.GetIndexParameters;var otherParameters:=item.GetIndexParameters;
 var parameter:=parameters[0];var sameParameter:=otherParameters[0];var inheritedParameters:=typeof(DerivedProbe).GetProperty('Item').GetIndexParameters;
 Writeln(parameter=sameParameter,'|',parameter.Equals(sameParameter),'|',parameter.Equals(inheritedParameters[0]),'|',parameter.Equals(nil),'|',parameter.Equals(same));
 var parameterEquals:Object->boolean:=parameter.Equals;var parameterHash:()->integer:=parameter.GetHashCode;parameter:=nil;
 Writeln(parameterEquals(sameParameter),'|',parameterHash()=sameParameter.GetHashCode,'|',sameParameter.Member.Equals(item));
 Writeln(EqualityComparer&<PropertyInfo>.Default.GetHashCode(same)=same.GetHashCode);
 var members:=new HashSet<MemberInfo>;Writeln(members.Add(member),'|',members.Add(same),'|',members.Count);
 var memberCopy:=member;var memberEquals:Object->boolean:=memberCopy.Equals;var memberHash:()->integer:=memberCopy.GetHashCode;memberCopy:=nil;Writeln(memberEquals(same),'|',memberHash()=same.GetHashCode);
 var all:=typeof(BaseProbe).GetProperties;Writeln(all[0].Equals(same),'|',all[1].Equals(item));
end.