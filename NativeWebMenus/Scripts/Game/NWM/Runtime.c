// Values carry a one-character type tag. The empty value represents undefined.
class NWM_Scope
{
 ref NWM_Scope parent;
 ref map<string,string> values = new map<string,string>();
 ref set<string> constants = new set<string>();

 NWM_Scope Find(string name)
 {
  if (values.Contains(name)) return this;
  if (parent) return parent.Find(name);
  return null;
 }
}

class NWM_Runtime
{
 NWM_Actions host;
 NWM_Document page;
 ref NWM_Scope globals = new NWM_Scope();
 string error;
 protected int remaining, depth;
 protected bool returning, closed;

 protected string Fail(string reason)
 {
  if (error == "") error = reason;
  return "";
 }

 protected string Text(string value)
 {
  if (value == "") return "undefined";
  return value.Substring(1,value.Length()-1);
 }

 protected string Bool(bool value)
 {
  if (value) return "btrue";
  return "bfalse";
 }

 protected bool Truth(string value)
 {
  return value != "" && value != "bfalse" && value != "n0" && value != "s";
 }

 protected string Binary(string op, string a, string b)
 {
  if (op == "===") return Bool(a == b);
  if (op == "!==") return Bool(a != b);
  if (op == "&&" || op == "||") return b;
  if (op == "+" && (a.IndexOf("s") == 0 || b.IndexOf("s") == 0))
   return "s"+Text(a)+Text(b);
  if (a.IndexOf("n") != 0 || b.IndexOf("n") != 0) return Fail("Expected numbers for "+op);
  float x = Text(a).ToFloat();
  float y = Text(b).ToFloat();
  if (op == "<") return Bool(x < y);
  if (op == ">") return Bool(x > y);
  if (op == "<=") return Bool(x <= y);
  if (op == ">=") return Bool(x >= y);
  if (op == "+") return "n"+(x+y).ToString();
  if (op == "-") return "n"+(x-y).ToString();
  if (op == "*") return "n"+(x*y).ToString();
  if (y == 0) return Fail("Division by zero");
  return "n"+(x/y).ToString();
 }

 protected string NativeCall(string name, array<string> args)
 {
  if ((name == "ui.setText" || name == "setText") && args.Count() == 2)
  {
   if (!host.SetText(page,Text(args[0]),Text(args[1]))) return Fail("Unknown text element");
   return "btrue";
  }
  if ((name == "ui.setImage" || name == "ui.setBackgroundImage") && args.Count() == 2)
  {
   NWM_Node target = page.ids.Get(Text(args[0]));
   if (!target) return Fail("Unknown image element");
   if (!target.view) return "bfalse";
   return Bool(target.view.SetImage(Text(args[1]),name == "ui.setBackgroundImage"));
  }
  if (name == "ui.active" && args.Count() == 2)
  {
   NWM_Node targetNode = page.ids.Get(Text(args[0]));
   if (!targetNode) return Fail("Unknown button");
   targetNode.selected = Truth(args[1]);
   if (targetNode.view) targetNode.view.Paint(targetNode.fill);
   return "";
  }
  if (name == "ui.getText" && args.Count() == 1)
  {
   NWM_Node node = page.ids.Get(Text(args[0]));
   if (!node) return Fail("Unknown element");
   return "s"+node.caption;
  }
  if ((name == "game.emit" || name == "emit") && args.Count() == 1)
  {
   host.onEvent.Invoke(Text(args[0]),page);
   return "";
  }
  if (name == "game.getPlayerId" && args.IsEmpty())
  {
   PlayerController pc = GetGame().GetPlayerController();
   if (!pc) return "n-1";
   return "n"+pc.GetPlayerId().ToString();
  }
  if ((name == "ui.close" || name == "close") && args.IsEmpty())
  {
   Stop();
   host.onClose.Invoke();
   return "";
  }
  if ((name == "game.call" || name == "game.callAsync") && !args.IsEmpty())
  {
   NWM_NativeCall request = new NWM_NativeCall();
   request.name = Text(args[0]);
   for (int i = 1; i < args.Count(); i++) request.args.Insert(Text(args[i]));
   if (name == "game.callAsync")
   {
    if (pending.Count() >= 64) return Fail("Native request limit");
    string id = Alloc("promise");
    if (id == "") return "";
    request.runtime = this;
    request.promiseId = id;
    pending.Set(id,request);
    host.onNative.Invoke(request,page);
    if (!request.handled) request.Reject("Unregistered native call "+request.name);
    return id;
   }
   host.onNative.Invoke(request,page);
   if (request.rejected) return Fail(request.result);
   if (!request.handled) return Fail("Unregistered native call "+request.name);
   return "s"+request.result;
  }
  return Fail("Unknown function or wrong argument count: "+name);
 }

 protected ref map<string,ref NWM_Cell> heap = new map<string,ref NWM_Cell>();
 protected int serial;

 protected string Alloc(string kind)
 {
  if (heap.Count() >= 1024) return Fail("Menu heap limit");
  serial++;
  string id = "h"+serial.ToString();
  NWM_Cell cell = new NWM_Cell();
  cell.kind = kind;
  heap.Set(id,cell);
  return id;
 }

 protected string Closure(NWM_Syntax fn, NWM_Scope scope)
 {
  string id = Alloc("fn");
  if (id == "") return "";
  heap.Get(id).fn = fn;
  heap.Get(id).scope = scope;
  return id;
 }

 protected string Invoke(string id, array<string> args)
 {
  NWM_Cell cell = heap.Get(id);
  if (!cell) return Fail("Not callable");
  if (cell.kind == "resolve" || cell.kind == "reject")
  {
   string payload;
   if (!args.IsEmpty()) payload = args[0];
   Settle(cell.target,payload,cell.kind == "reject");
   return "";
  }
  if (cell.kind == "class") return Fail("Missing new");
  if (!cell.fn) return Fail("Not a function");
  NWM_Scope local = new NWM_Scope();
  local.parent = cell.scope;
  int count = cell.fn.parts.Count()-1;
  for (int i = 0; i < count; i++)
  {
   string param = "";
   if (i < args.Count()) param = args[i];
   local.values.Set(cell.fn.parts[i].value,param);
  }
  NWM_Syntax body = cell.fn.parts[count];
  if (body.kind == "await") body = body.parts[0];
  string result = Eval(body,local);
  returning = false;
  if (cell.fn.asynchronous && !closed)
  {
   bool failed = error != "";
   if (failed) result = "s"+error;
   error = "";
   string output = Alloc("promise");
   Settle(output,result,failed);
   return output;
  }
  return result;
 }

 protected string Member(string id, string key, bool write = false, string value = "")
 {
  NWM_Cell cell = heap.Get(id);
  if (!cell) return Fail("Missing receiver for "+key);
  if (cell.kind == "object")
  {
   if (write)
   {
    if (cell.fields.Count() >= 256 && !cell.fields.Contains(key)) return Fail("Object limit");
    cell.fields.Set(key,value);
   }
   return cell.fields.Get(key);
  }
  if (cell.kind != "list") return Fail("Invalid property "+key);
  int size = cell.items.Count();
  if (key == "length" && !write) return "n"+size.ToString();
  int index = key.ToInt();
  if (index < 0 || index.ToString() != key) return Fail("Invalid index "+key);
  if (!write && index >= size) return "";
  if (write)
  {
   if (index > size || index >= 256) return Fail("Invalid array write");
   if (index == size) cell.items.Insert(value);
   else cell.items[index] = value;
  }
  return cell.items[index];
 }

 protected string Collection(NWM_Syntax expr, NWM_Scope scope)
 {
  string id = Alloc(expr.kind);
  if (id == "") return "";
  NWM_Cell cell = heap.Get(id);
  if (expr.parts.Count() > 256) return Fail("Collection limit");
  foreach (NWM_Syntax part : expr.parts)
  {
   if (part.kind == "field") cell.fields.Set(part.value,Eval(part.parts[0],scope));
   else cell.items.Insert(Eval(part,scope));
   if (closed || error != "") return "";
  }
  return id;
 }

 protected string ArrayMethod(string id, string name, array<string> args)
 {
  NWM_Cell list = heap.Get(id);
  int size = list.items.Count();
  if (name == "push")
  {
   if (size+args.Count() > 256) return Fail("Array limit");
   foreach (string entry : args) list.items.Insert(entry);
   return "n"+list.items.Count().ToString();
  }
  if (name == "pop")
  {
   if (!size) return "";
   string last = list.items[size-1];
   list.items.Remove(size-1);
   return last;
  }
  if (name == "join")
  {
   string sep = ",";
   if (!args.IsEmpty()) sep = Text(args[0]);
   string joined = "s";
   foreach (int pos, string item : list.items)
   {
    if (pos > 0) joined += sep;
    joined += Text(item);
    if (joined.Length() > 4096) return Fail("String too long");
   }
   return joined;
  }
  if ((name != "map" && name != "filter" && name != "forEach") || args.Count() != 1) return Fail("Unsupported array method "+name);
  string output;
  if (name != "forEach") output = Alloc("list");
  if (error != "") return "";
  for (int i = 0; i < size && i < list.items.Count(); i++)
  {
   string current = list.items[i];
   array<string> params = {current,"n"+i.ToString(),id};
   string mapped = Invoke(args[0],params);
   if (error != "" || closed) return "";
   if (name == "map") heap.Get(output).items.Insert(mapped);
   if (name == "filter" && Truth(mapped)) heap.Get(output).items.Insert(current);
  }
  return output;
 }

 protected string Call(NWM_Syntax expr, NWM_Scope scope)
 {
  NWM_Syntax callee = expr.parts[0];
  string name, receiver, callable;
  if (callee.kind == "member")
  {
   NWM_Syntax baseNode = callee.parts[0];
   if (baseNode.kind == "read" && (baseNode.value == "ui" || baseNode.value == "game" || baseNode.value == "Promise"))
    name = baseNode.value+"."+Text(Eval(callee.parts[1],scope));
   else
   {
    receiver = Eval(baseNode,scope);
    name = Text(Eval(callee.parts[1],scope));
    if (!heap.Contains(receiver)) return Fail("Missing method receiver");
   }
  }
  else if (callee.kind == "read" && !scope.Find(callee.value)) name = callee.value;
  else callable = Eval(callee,scope);
  array<string> args = {};
  for (int i = 1; i < expr.parts.Count(); i++)
  {
   args.Insert(Eval(expr.parts[i],scope));
   if (error != "" || closed) return "";
  }
  if (error != "" || closed) return "";
  if (receiver != "")
  {
   NWM_Cell cell = heap.Get(receiver);
   if (cell.kind == "list") return ArrayMethod(receiver,name,args);
   if (cell.kind == "promise") return Chain(receiver,name,args);
   return Invoke(Member(receiver,name),args);
  }
  if (name == "Promise.all" && args.Count() == 1) return All(args[0]);
  if (name.IndexOf("new ") == 0 && name != "new Promise") return Construct(name.Substring(4,name.Length()-4),scope,args);
  if (name == "new Promise" || name == "Promise.resolve" || name == "Promise.reject") return PromiseCall(name,args);
  if (name != "") return NativeCall(name,args);
  return Invoke(callable,args);
 }

 protected ref array<ref NWM_Reaction> jobs = {};
 protected bool scheduled, pumping;
 protected ref map<string,ref NWM_NativeCall> pending = new map<string,ref NWM_NativeCall>();

 void Complete(NWM_NativeCall request)
 {
  string id = request.promiseId;
  if (closed || pending.Get(id) != request) return;
  pending.Remove(id);
  Settle(id,"s"+request.result,request.rejected);
 }

 void Stop()
 {
  closed = true;
  pending.Clear();
  if (scheduled) GetGame().GetCallqueue().Remove(Pump);
  scheduled = false;
  jobs.Clear();
 }

 protected void Enqueue(NWM_Reaction job)
 {
  if (closed) return;
  if (jobs.Count() >= 256)
  {
   Fail("Promise queue limit");
   return;
  }
  jobs.Insert(job);
  if (!pumping && !scheduled)
  {
   scheduled = true;
   GetGame().GetCallqueue().CallLater(Pump,0,false);
  }
 }

 protected void Listen(string id, NWM_Reaction job)
 {
  NWM_Cell source = heap.Get(id);
  job.source = id;
  if (source.state != 0) Enqueue(job);
  else if (source.listeners.Count() < 256) source.listeners.Insert(job);
  else Fail("Promise listener limit");
 }

 protected void Settle(string id, string value, bool rejected)
 {
  NWM_Cell target = heap.Get(id);
  if (closed || !target || target.state != 0 || target.target != "") return;
  NWM_Cell other = heap.Get(value);
  if (!rejected && other && other.kind == "promise")
  {
   if (id != value)
   {
    target.target = value;
    NWM_Reaction forward = new NWM_Reaction();
    forward.dest = id;
    Listen(value,forward);
    return;
   }
   rejected = true;
   value = "sPromise cycle";
  }
  target.state = 1;
  if (rejected) target.state = 2;
  target.outcome = value;
  foreach (NWM_Reaction job : target.listeners) Enqueue(job);
  target.listeners.Clear();
 }

 protected string PromiseCall(string name, array<string> args)
 {
  string first;
  if (!args.IsEmpty()) first = args[0];
  if (name == "Promise.resolve" && heap.Contains(first) && heap.Get(first).kind == "promise") return first;
  string id = Alloc("promise");
  if (id == "") return "";
  if (name == "new Promise")
  {
   string ok = Alloc("resolve");
   string bad = Alloc("reject");
   if (error != "") return "";
   heap.Get(ok).target = id;
   heap.Get(bad).target = id;
   array<string> callbacks = {ok,bad};
   Invoke(first,callbacks);
   if (error != "")
   {
    string reason = error;
    error = "";
    Settle(id,"s"+reason,true);
   }
  }
  else Settle(id,first,name == "Promise.reject");
  return id;
 }

 protected string All(string value)
 {
  NWM_Cell list = heap.Get(value);
  if (!list || list.kind != "list") return Fail("Promise.all expects an array");
  string id = Alloc("promise");
  string output = Alloc("list");
  if (error != "") return "";
  NWM_Cell group = heap.Get(id);
  group.outcome = output;
  group.outstanding = list.items.Count();
  if (!group.outstanding) Settle(id,output,false);
  foreach (int index, string element : list.items)
  {
   heap.Get(output).items.Insert("");
   NWM_Reaction link = new NWM_Reaction();
   link.slot = index;
   link.dest = id;
   array<string> single = {element};
   string source = PromiseCall("Promise.resolve",single);
   if (error != "") return "";
   Listen(source,link);
  }
  return id;
 }

 protected string Chain(string id, string name, array<string> args)
 {
  if (name != "then" && name != "catch") return Fail("Unsupported promise method "+name);
  NWM_Reaction job = new NWM_Reaction();
  job.dest = Alloc("promise");
  if (error != "") return "";
  if (name == "then")
  {
   if (!args.IsEmpty()) job.ok = args[0];
   if (args.Count() > 1) job.bad = args[1];
  }
  else if (!args.IsEmpty()) job.bad = args[0];
  Listen(id,job);
  return job.dest;
 }

 // Drain a bounded batch after the current Enforce event returns.
 void Pump()
 {
  scheduled = false;
  if (closed || !host || !page) return;
  pumping = true;
  remaining = 2048;
  int count;
  while (!jobs.IsEmpty() && !closed && count < 256 && remaining > 0)
  {
   count++;
   NWM_Reaction job = jobs[0];
   jobs.RemoveOrdered(0);
   NWM_Cell source = heap.Get(job.source);
   NWM_Cell dest = heap.Get(job.dest);
   if (job.slot >= 0)
   {
    if (dest.state != 0) continue;
    if (source.state == 2) Settle(job.dest,source.outcome,true);
    else
    {
     heap.Get(dest.outcome).items[job.slot] = source.outcome;
     dest.outstanding--;
     if (dest.outstanding == 0) Settle(job.dest,dest.outcome,false);
    }
    continue;
   }
   dest.target = "";
   string callback = job.ok;
   if (source.state == 2) callback = job.bad;
   if (callback == "")
   {
    Settle(job.dest,source.outcome,source.state == 2);
    continue;
   }
   error = "";
   returning = false;
   array<string> args = {source.outcome};
   string result = Invoke(callback,args);
   if (error != "") Settle(job.dest,"s"+error,true);
   else Settle(job.dest,result,false);
  }
  if (!jobs.IsEmpty())
  {
   jobs.Clear();
   Print("[NWM] Promise execution limit",LogLevel.WARNING);
  }
  pumping = false;
  Collect();
 }

 // IDs keep cyclic JS values out of Enforce reference counting.
 protected void Collect()
 {
  if (heap.Count() < 64 || !jobs.IsEmpty() || pumping || depth != 0) return;
  array<string> todo = {};
  foreach (string unitName, string exportsId : modules) todo.Insert(exportsId);
  foreach (string requestId, NWM_NativeCall request : pending) todo.Insert(requestId);
  foreach (string key, string root : globals.values) todo.Insert(root);
  set<string> live = new set<string>();
  for (int i = 0; i < todo.Count(); i++)
  {
   string id = todo[i];
   if (live.Contains(id) || !heap.Contains(id)) continue;
   live.Insert(id);
   NWM_Cell cell = heap.Get(id);
   todo.Insert(cell.target);
   todo.Insert(cell.outcome);
   foreach (string entry : cell.items) todo.Insert(entry);
   foreach (string field, string val : cell.fields) todo.Insert(val);
   NWM_Scope scope = cell.scope;
   while (scope && scope != globals)
   {
    foreach (string param, string captured : scope.values) todo.Insert(captured);
    scope = scope.parent;
   }
   foreach (NWM_Reaction job : cell.listeners)
   {
    todo.Insert(job.ok);
    todo.Insert(job.bad);
    todo.Insert(job.dest);
   }
  }
  for (int j = heap.Count()-1; j >= 0; j--)
  {
   string handle = heap.GetKey(j);
   if (!live.Contains(handle)) heap.Remove(handle);
  }
 }

 protected string Eval(NWM_Syntax expr, NWM_Scope scope)
 {
  if (error != "" || closed) return "";
  if (!expr) return Fail("Missing syntax node");
  if (depth >= 48 || remaining <= 0) return Fail("Script execution limit");
  depth++;
  remaining--;
  string value = Step(expr,scope);
  depth--;
  if (value.Length() > 4096) return Fail("String too long");
  return value;
 }

 protected string Step(NWM_Syntax expr, NWM_Scope scope)
 {
  string kind = expr.kind;
  string name = expr.value;
  if (kind == "block")
  {
   foreach (NWM_Syntax stmt : expr.parts)
   {
    string result = Eval(stmt,scope);
    if (returning || error != "" || closed) return result;
   }
   return "";
  }
  if (kind == "function" || kind == "module" || kind == "import") return "";
  if (kind == "class")
  {
   string typeId = Closure(expr,scope);
   if (typeId == "") return "";
   heap.Get(typeId).kind = "class";
   scope.values.Set(name,typeId);
   scope.constants.Insert(name);
   return "";
  }
  if (kind == "await") return Fail("Use await in a direct async statement");
  if (kind == "resume")
  {
   string input = Eval(expr.parts[0],scope);
   if (error != "" || closed) return "";
   array<string> inputs = {input};
   string resolved = PromiseCall("Promise.resolve",inputs);
   if (error != "") return "";
   array<string> handlers = {Closure(expr.parts[1],scope)};
   return Chain(resolved,"then",handlers);
  }
  if (kind == "literal")
  {
   if (name.IndexOf("'") == 0) return "s"+Text(name);
   if (name == "true" || name == "false") return "b"+name;
   return "n"+name;
  }
  if (kind == "list" || kind == "object") return Collection(expr,scope);
  if (kind == "arrow") return Closure(expr,scope);
  if (kind == "member" || kind == "write")
  {
   NWM_Syntax access = expr;
   if (kind == "write") access = expr.parts[0];
   string receiver = Eval(access.parts[0],scope);
   string key = Text(Eval(access.parts[1],scope));
   string assigned;
   if (kind == "write") assigned = Eval(expr.parts[1],scope);
   if (closed || error != "") return "";
   return Member(receiver,key,kind == "write",assigned);
  }
  if (kind == "call") return Call(expr,scope);
  if (kind == "return")
  {
   string returned;
   if (!expr.parts.IsEmpty()) returned = Eval(expr.parts[0],scope);
   returning = true;
   return returned;
  }
  NWM_Scope owner = scope.Find(name);
  if (kind == "read")
  {
   if (name == "undefined") return "";
   if (!owner) return Fail("Unknown variable "+name);
   return owner.values.Get(name);
  }
  string a = Eval(expr.parts[0],scope);
  if (error != "" || closed) return "";
  if (kind == "while")
  {
   while (Truth(a))
   {
    NWM_Scope iteration = new NWM_Scope();
    iteration.parent = scope;
    string last = Eval(expr.parts[1],iteration);
    if (returning || closed || error != "") return last;
    a = Eval(expr.parts[0],scope);
    if (closed || error != "") return "";
   }
   return "";
  }
  if (kind == "if")
  {
   NWM_Scope branch = new NWM_Scope();
   branch.parent = scope;
   if (Truth(a)) return Eval(expr.parts[1],branch);
   if (expr.parts.Count() == 3) return Eval(expr.parts[2],branch);
   return "";
  }
  if (kind == "unary")
  {
   if (name == "!") return Bool(!Truth(a));
   return Binary("-","n0",a);
  }
  if (kind == "binary")
  {
   if ((name == "&&" && !Truth(a)) || (name == "||" && Truth(a))) return a;
   string b = Eval(expr.parts[1],scope);
   return Binary(name,a,b);
  }
  if (kind == "assign")
  {
   if (!owner || owner.constants.Contains(name)) return Fail("Cannot assign "+name);
   owner.values.Set(name,a);
  }
  else
  {
   if (scope.values.Contains(name)) return Fail("Duplicate variable "+name);
   scope.values.Set(name,a);
   if (kind == "const") scope.constants.Insert(name);
  }
  return a;
 }

 protected string Construct(string name, NWM_Scope scope, array<string> args)
 {
  NWM_Scope owner = scope.Find(name);
  if (!owner) return Fail("Unknown class "+name);
  NWM_Cell blueprint = heap.Get(owner.values.Get(name));
  if (!blueprint || blueprint.kind != "class") return Fail("Expected class "+name);
  string id = Alloc("object");
  if (id == "") return "";
  NWM_Scope instance = new NWM_Scope();
  instance.parent = blueprint.scope;
  instance.values.Set("this",id);
  instance.constants.Insert("this");
  NWM_Cell objectCell = heap.Get(id);
  foreach (NWM_Syntax method : blueprint.fn.parts)
   objectCell.fields.Set(method.value,Closure(method,instance));
  if (objectCell.fields.Contains("constructor")) Invoke(objectCell.fields.Get("constructor"),args);
  return id;
 }

 protected ref map<string,ref NWM_Syntax> units = new map<string,ref NWM_Syntax>();
 protected ref map<string,string> modules = new map<string,string>();
 protected ref set<string> loading = new set<string>();

 protected void Initialize(NWM_Syntax program, NWM_Scope scope)
 {
  foreach (NWM_Syntax stmt : program.parts)
  {
   if (stmt.kind == "function") scope.values.Set(stmt.value,Closure(stmt,scope));
   if (stmt.kind != "import") continue;
   string path = stmt.value;
   if (!modules.Contains(path))
   {
    if (loading.Contains(path) || loading.Count() >= 16 || !units.Contains(path))
    {
     Fail("Missing or cyclic module "+path);
     return;
    }
    loading.Insert(path);
    NWM_Scope local = new NWM_Scope();
    NWM_Syntax unit = units.Get(path);
    Initialize(unit,local);
    loading.RemoveItem(path);
    if (error != "") return;
    string id = Alloc("object");
    if (id == "") return;
    foreach (NWM_Syntax decl : unit.parts)
     if (decl.exported) heap.Get(id).fields.Set(decl.value,local.values.Get(decl.value));
    modules.Set(path,id);
   }
   NWM_Cell exports = heap.Get(modules.Get(path));
   foreach (NWM_Syntax binding : stmt.parts)
   {
    if (!exports.fields.Contains(binding.kind) || scope.values.Contains(binding.value))
    {
     Fail("Missing or duplicate import "+binding.value);
     return;
    }
    scope.values.Set(binding.value,exports.fields.Get(binding.kind));
    scope.constants.Insert(binding.value);
   }
  }
  foreach (NWM_Syntax stepNode : program.parts)
  {
   Eval(stepNode,scope);
   if (error != "" || closed || returning) return;
  }
 }

 bool Run(NWM_Syntax program)
 {
  if (depth != 0 || closed || !program) return false;
  error = "";
  remaining = 2048;
  returning = false;
  foreach (NWM_Syntax stmt : program.parts)
  {
   if (stmt.kind == "module") units.Set(stmt.value,stmt);
  }
  Initialize(program,globals);
  Collect();
  return error == "";
 }
}

// Native handlers must explicitly answer a named request.
class NWM_NativeCall
{
 string name, result;
 ref array<string> args = {};
 bool handled, rejected, finished;
 NWM_Runtime runtime;
 string promiseId;

 bool Defer()
 {
  if (!runtime || handled) return false;
  handled = true;
  return true;
 }

 void Reply(string value)
 {
  if (finished) return;
  result = value;
  handled = true;
  finished = true;
  if (runtime) runtime.Complete(this);
 }

 void Reject(string reason)
 {
  if (finished) return;
  rejected = true;
  Reply(reason);
 }
}
