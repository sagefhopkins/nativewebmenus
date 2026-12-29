class NWM_Syntax
{
 string kind, value;
 bool asynchronous, exported;
 ref array<ref NWM_Syntax> parts = {};

 void NWM_Syntax(string typeName, string text = "")
 {
  kind = typeName;
  value = text;
 }
}

// Parse a bounded JavaScript subset into reusable syntax trees.
class NWM_Parser
{
 protected ref array<string> tokens = {};
 protected int cursor, depth;
 string error;
 static const string LETTERS = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_$";
 static const string DIGITS = "0123456789";

 protected bool Tokenize(string source)
 {
  if (source.Length() > 32768) return false;
  string names = LETTERS + DIGITS;
  string symbols = "(){}[]:;,.+-*/!<>= ";
  int i = 0;
  while (i < source.Length())
  {
   if (tokens.Count() >= 4096) return false;
   int start = i;
   string ch = source.Substring(i,1);
   i++;
   if (ch.Trim() == "") continue;
   if (ch == "/" && i < source.Length() && source.Substring(i,1) == "/")
   {
    while (i < source.Length() && source.Substring(i,1) != "\n") i++;
    continue;
   }
   if (ch == "'" || ch == "\"")
   {
    string literal = "'";
    bool ended = false;
    while (i < source.Length())
    {
     string c = source.Substring(i,1);
     i++;
     if (c == ch)
     {
      ended = true;
      break;
     }
     if (c == "\\")
     {
      if (i >= source.Length()) return false;
      c = source.Substring(i,1);
      i++;
      if (c == "n") c = "\n";
      else if (c != "\\" && c != "'" && c != "\"") return false;
     }
     literal += c;
    }
    if (!ended) return false;
    tokens.Insert(literal);
    continue;
   }
   if (names.IndexOf(ch) >= 0)
   {
    string allowed = names;
    if (DIGITS.IndexOf(ch) >= 0) allowed = DIGITS;
    while (i < source.Length() && allowed.IndexOf(source.Substring(i,1)) >= 0) i++;
   }
   else if (i+1 < source.Length() && (source.Substring(start,3) == "===" || source.Substring(start,3) == "!==")) i += 2;
   else if (i < source.Length() && (source.Substring(start,2) == "=>" || source.Substring(start,2) == "&&" || source.Substring(start,2) == "||" || source.Substring(start,2) == "<=" || source.Substring(start,2) == ">=")) i++;
   else if (symbols.IndexOf(ch) < 0) return false;
   tokens.Insert(source.Substring(start,i-start));
  }
  return true;
 }

 protected string Peek()
 {
  if (cursor >= tokens.Count() || error != "") return "";
  return tokens[cursor];
 }

 protected bool Take(string token)
 {
  if (Peek() != token) return false;
  cursor++;
  return true;
 }

 protected void Need(string token)
 {
  if (!Take(token) && error == "") error = "Expected "+token;
 }

 protected string Name()
 {
  string name = Peek();
  if (name == "" || LETTERS.IndexOf(name.Substring(0,1)) < 0)
  {
   error = "Expected an identifier";
   return "";
  }
  cursor++;
  return name;
 }

 protected int Priority(string op)
 {
  if (op == "||") return 1;
  if (op == "&&") return 2;
  if (op == "===" || op == "!==") return 3;
  if (op == "<" || op == ">" || op == "<=" || op == ">=") return 4;
  if (op == "+" || op == "-") return 5;
  if (op == "*" || op == "/") return 6;
  return 0;
 }

 protected NWM_Syntax Atom()
 {
  string t = Peek();
  if (t == "") { error = "Missing expression"; return null; }
  if (Take("await"))
  {
   NWM_Syntax waitNode = new NWM_Syntax("await");
   waitNode.parts.Insert(Expression(7));
   return waitNode;
  }
  bool asyncArrow = Take("async");
  if (IsArrow())
  {
   NWM_Syntax arrow = new NWM_Syntax("arrow");
   arrow.asynchronous = asyncArrow;
   if (Take("("))
   {
    if (!Take(")"))
    {
     arrow.parts.Insert(new NWM_Syntax("param",Name()));
     while (Take(",")) arrow.parts.Insert(new NWM_Syntax("param",Name()));
     Need(")");
    }
   }
   else arrow.parts.Insert(new NWM_Syntax("param",Name()));
   Need("=>");
   if (Peek() == "{") arrow.parts.Insert(Block(false));
   else arrow.parts.Insert(Expression());
   if (asyncArrow) Lower(arrow.parts[arrow.parts.Count()-1]);
   return arrow;
  }
  if (asyncArrow) error = "Expected an arrow function";
  if (Take("["))
  {
   NWM_Syntax list = new NWM_Syntax("list");
   if (!Take("]"))
   {
    list.parts.Insert(Expression());
    while (Take(",")) list.parts.Insert(Expression());
    Need("]");
   }
   return list;
  }
  if (Take("{"))
  {
   NWM_Syntax obj = new NWM_Syntax("object");
   while (Peek() != "" && Peek() != "}")
   {
    string key = Peek();
    if (key.IndexOf("'") == 0)
    {
     cursor++;
     key = key.Substring(1,key.Length()-1);
    }
    else key = Name();
    Need(":");
    NWM_Syntax field = new NWM_Syntax("field",key);
    field.parts.Insert(Expression());
    obj.parts.Insert(field);
    if (!Take(",")) break;
   }
   Need("}");
   return obj;
  }
  if (Take("("))
  {
   NWM_Syntax inner = Expression();
   Need(")");
   return inner;
  }
  if (Take("!") || Take("-"))
  {
   NWM_Syntax unary = new NWM_Syntax("unary",t);
   unary.parts.Insert(Expression(7));
   return unary;
  }
  string first = t.Substring(0,1);
  if (first == "'" || DIGITS.IndexOf(first) >= 0 || t == "true" || t == "false")
  {
   cursor++;
   return new NWM_Syntax("literal",t);
  }
  if (Take("new"))
  {
   return new NWM_Syntax("read","new "+Name());
  }
  return new NWM_Syntax("read",Name());
 }

 protected bool IsArrow()
 {
  if (Peek() != "(") return cursor+1 < tokens.Count() && tokens[cursor+1] == "=>";
  int i = cursor+1;
  while (i < tokens.Count() && tokens[i] != ")")
  {
   if (tokens[i] == "(" || tokens[i] == "{") return false;
   i++;
  }
  return i+1 < tokens.Count() && tokens[i+1] == "=>";
 }

 protected NWM_Syntax Postfix(NWM_Syntax primary)
 {
  NWM_Syntax left = primary;
  while (Peek() == "." || Peek() == "[" || Peek() == "(")
  {
   if (Take("("))
   {
    NWM_Syntax call = new NWM_Syntax("call");
    call.parts.Insert(left);
    if (!Take(")"))
    {
     call.parts.Insert(Expression());
     while (Take(",")) call.parts.Insert(Expression());
     Need(")");
    }
    left = call;
   }
   else
   {
    NWM_Syntax prop = new NWM_Syntax("member");
    prop.parts.Insert(left);
    if (Take(".")) prop.parts.Insert(new NWM_Syntax("literal","'"+Name()));
    else
    {
     Need("[");
     prop.parts.Insert(Expression());
     Need("]");
    }
    left = prop;
   }
  }
  return left;
 }

 protected NWM_Syntax Expression(int minimum = 1)
 {
  depth++;
  if (depth > 32) { error = "Expression too deep"; return null; }
  NWM_Syntax primary = Atom();
  NWM_Syntax left = Postfix(primary);
  while (Priority(Peek()) >= minimum)
  {
   string op = Peek();
   cursor++;
   NWM_Syntax binary = new NWM_Syntax("binary",op);
   binary.parts.Insert(left);
   binary.parts.Insert(Expression(Priority(op)+1));
   left = binary;
  }
  depth--;
  return left;
 }

 protected string PathToken()
 {
  string path = Peek();
  if (path.IndexOf("'") != 0) { error = "Expected module path"; return ""; }
  cursor++;
  return path.Substring(1,path.Length()-1);
 }

 protected NWM_Syntax FunctionBody(bool deferred)
 {
  NWM_Syntax fn = new NWM_Syntax("function",Name());
  fn.asynchronous = deferred;
  Need("(");
  if (!Take(")"))
  {
   fn.parts.Insert(new NWM_Syntax("param",Name()));
   while (Take(",")) fn.parts.Insert(new NWM_Syntax("param",Name()));
   Need(")");
  }
  NWM_Syntax body = Block(false);
  if (deferred && !error.Length()) Lower(body);
  fn.parts.Insert(body);
  return fn;
 }

 // Split a linear async body at each await. Each continuation captures its locals.
 protected void Lower(NWM_Syntax body)
 {
  if (!body || body.kind != "block") return;
  int serial = 0;
  NWM_Syntax tail = body;
  array<ref NWM_Syntax> statements = {};
  foreach (NWM_Syntax item : body.parts) statements.Insert(item);
  body.parts.Clear();
  foreach (NWM_Syntax stmt : statements)
  {
   if (!stmt) return;
   NWM_Syntax waitNode = stmt;
   if ((stmt.kind == "let" || stmt.kind == "const" || stmt.kind == "assign" || stmt.kind == "return") && !stmt.parts.IsEmpty()) waitNode = stmt.parts[0];
   if (!waitNode || waitNode.kind != "await")
   {
    tail.parts.Insert(stmt);
    continue;
   }
   serial++;
   if (serial > 24) { error = "Too many awaits"; return; }
   string temp = "@await"+serial.ToString();
   NWM_Syntax follow = new NWM_Syntax("arrow");
   follow.parts.Insert(new NWM_Syntax("param",temp));
   NWM_Syntax nextBlock = new NWM_Syntax("block");
   follow.parts.Insert(nextBlock);
   NWM_Syntax resume = new NWM_Syntax("resume");
   resume.parts.Insert(waitNode.parts[0]);
   resume.parts.Insert(follow);
   NWM_Syntax exitNode = new NWM_Syntax("return");
   exitNode.parts.Insert(resume);
   tail.parts.Insert(exitNode);
   tail = nextBlock;
   if (stmt != waitNode)
   {
    stmt.parts[0] = new NWM_Syntax("read",temp);
    tail.parts.Insert(stmt);
   }
  }
 }

 protected NWM_Syntax Statement(bool top)
 {
  string token = Peek();
  if (top && Take("module"))
  {
   NWM_Syntax unit = new NWM_Syntax("module",PathToken());
   Need("{");
   while (Peek() != "" && Peek() != "}") unit.parts.Insert(Statement(true));
   Need("}");
   return unit;
  }
  if (top && Take("import"))
  {
   NWM_Syntax dependency = new NWM_Syntax("import");
   Need("{");
   while (Peek() != "" && Peek() != "}")
   {
    string original = Name();
    NWM_Syntax binding = new NWM_Syntax(original,original);
    if (Take("as")) binding.value = Name();
    dependency.parts.Insert(binding);
    if (!Take(",")) break;
   }
   Need("}");
   Need("from");
   dependency.value = PathToken();
   Need(";");
   return dependency;
  }
  if (top && Take("export"))
  {
   if (Peek() != "function" && Peek() != "async" && Peek() != "class" && Peek() != "const") { error = "Unsupported export"; return null; }
   NWM_Syntax declaration = Statement(true);
   if (declaration) declaration.exported = true;
   return declaration;
  }
  if (top && Take("class"))
  {
   NWM_Syntax blueprint = new NWM_Syntax("class",Name());
   Need("{");
   while (Peek() != "" && Peek() != "}")
   {
    bool deferred = Take("async");
    blueprint.parts.Insert(FunctionBody(deferred));
   }
   Need("}");
   return blueprint;
  }
  if (top && Peek() == "async" && cursor+1 < tokens.Count() && tokens[cursor+1] == "function")
  {
   cursor += 2;
   return FunctionBody(true);
  }
  if (top && Take("function")) return FunctionBody(false);
  if (Take("if") || Take("while"))
  {
   NWM_Syntax branch = new NWM_Syntax(token);
   Need("(");
   branch.parts.Insert(Expression());
   Need(")");
   branch.parts.Insert(Block(false));
   if (token == "if" && Take("else")) branch.parts.Insert(Block(false));
   return branch;
  }
  NWM_Syntax stmt;
  if (Take("let") || Take("const"))
  {
   stmt = new NWM_Syntax(token,Name());
   Need("=");
   stmt.parts.Insert(Expression());
  }
  else if (Take("return"))
  {
   stmt = new NWM_Syntax("return");
   if (Peek() != ";" && Peek() != "}") stmt.parts.Insert(Expression());
  }
  else if (cursor+1 < tokens.Count() && tokens[cursor+1] == "=")
  {
   stmt = new NWM_Syntax("assign",Name());
   Need("=");
   stmt.parts.Insert(Expression());
  }
  else
  {
   stmt = Expression();
   if (Take("="))
   {
    if (!stmt || stmt.kind != "member") error = "Invalid assignment";
    NWM_Syntax write = new NWM_Syntax("write");
    write.parts.Insert(stmt);
    write.parts.Insert(Expression());
    stmt = write;
   }
  }
  if (Peek() != "" && Peek() != "}") Need(";");
  return stmt;
 }

 protected NWM_Syntax Block(bool top)
 {
  depth++;
  if (depth > 32) { error = "Block too deep"; return null; }
  NWM_Syntax block = new NWM_Syntax("block");
  if (!top) Need("{");
  while (Peek() != "" && Peek() != "}") block.parts.Insert(Statement(top));
  if (!top) Need("}");
  depth--;
  return block;
 }

 NWM_Syntax Parse(string source)
 {
  if (!Tokenize(source)) error = "Invalid token or source limit";
  NWM_Syntax program = Block(true);
  if (Peek() != "") error = "Unexpected closing brace";
  if (error == "") return program;
  error += " near token "+cursor.ToString();
  return null;
 }
}
