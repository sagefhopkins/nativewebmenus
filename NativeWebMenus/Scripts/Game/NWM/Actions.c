class NWM_Actions
{
 ref ScriptInvoker onEvent = new ScriptInvoker();
 ref ScriptInvoker onClose = new ScriptInvoker();

 bool SetText(NWM_Document doc, string id, string value)
 {
  NWM_Node node = doc.ids.Get(id);
  if (!node || !node.children.IsEmpty()) return false;
  node.Caption(value);
  return true;
 }

 ref ScriptInvoker onNative = new ScriptInvoker();
 protected ref NWM_Runtime runtime;
 protected ref map<string,ref NWM_Syntax> cache = new map<string,ref NWM_Syntax>();
 string lastError;

 void Stop()
 {
  if (runtime) runtime.Stop();
 }

 bool Run(NWM_Document doc, string source)
 {
  if (!runtime || runtime.page != doc)
  {
   Stop();
   runtime = new NWM_Runtime();
   runtime.host = this;
   runtime.page = doc;
   cache.Clear();
  }
  lastError = "";
  NWM_Syntax program = cache.Get(source);
  if (!program)
  {
   NWM_Parser parser = new NWM_Parser();
   program = parser.Parse(source);
   if (!program)
   {
    lastError = parser.error;
    return false;
   }
   if (cache.Count() < 256) cache.Set(source,program);
  }
  if (runtime.Run(program)) return true;
  lastError = runtime.error;
  return false;
 }
}
