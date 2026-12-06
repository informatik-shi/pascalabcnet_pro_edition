uses LinearAlgebraML;
procedure Report(f:()->Matrix);begin try f();except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;end;
begin
 var missing:Matrix;Report(()->missing.RowSlice(-1,0));Report(()->missing.RowSlice(0,-1));Report(()->missing.RowSlice(0,0));
 var value:=new Matrix(2,3);Report(()->value.RowSlice(-1,0));Report(()->value.RowSlice(0,-1));Report(()->value.RowSlice(1,2));Report(()->value.RowSlice(MaxInt,1));
end.
