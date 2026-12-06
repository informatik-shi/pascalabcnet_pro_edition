begin
 var doubles:=Arr(real.NegativeInfinity,-1.0,-0.0,0.0,1.0,real.PositiveInfinity,real.NaN,2.0);
 var singles:=Arr&<single>(single.NegativeInfinity,-1.0,-0.0,0.0,1.0,single.PositiveInfinity,single.NaN,2.0);
 var index:=0;
 foreach var x in doubles do foreach var y in doubles do begin Writeln('R|',index,'|',x<y,'|',x>y,'|',x<=y,'|',x>=y,'|',x=y,'|',x<>y);Inc(index);end;
 index:=0;
 foreach var x in singles do foreach var y in singles do begin Writeln('S|',index,'|',x<y,'|',x>y,'|',x<=y,'|',x>=y,'|',x=y,'|',x<>y);Inc(index);end;
 index:=0;
 foreach var x in singles do foreach var y in doubles do begin Writeln('SR|',index,'|',x<y,'|',x>y,'|',x<=y,'|',x>=y,'|',x=y,'|',x<>y);Inc(index);end;
 index:=0;
 foreach var x in doubles do foreach var y in singles do begin Writeln('RS|',index,'|',x<y,'|',x>y,'|',x<=y,'|',x>=y,'|',x=y,'|',x<>y);Inc(index);end;
end.
