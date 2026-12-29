class NWM_Node
{
 string tag, id, classes, caption, click, src, alt;
 ref array<ref NWM_Node> children = {};
 ref map<string,string> style = new map<string,string>();
 TextWidget label;
 NWM_View view;
 bool selected;
 float scale = 1;

 void Caption(string text)
 {
  caption = text;
  if (!label) return;
  label.SetText(text);
  if (style.Get("text-align") != "center") return;
  float sx, sy;
  label.GetTextSize(sx,sy);
  sx = sx/scale;
  if (sx < 1 || sx >= width) sx = caption.Length()*font*0.5;
  float offset = Math.Max(0,(width-sx)/2);
  FrameSlot.SetPos(label,offset*scale,(height-font-10)*scale/2);
  FrameSlot.SetSize(label,(width-offset)*scale,(font+10)*scale);
 }
 int x, y, width, height, font, ink, fill, hover;
 bool row;

 int Pixels(string key, int fallback)
 {
  if (!style.Contains(key)) return fallback;
  return style.Get(key).ToInt();
 }

 int ColorValue(string key, int fallback)
 {
  string value = style.Get(key);
  value.ToLower();
  if (value.Length() != 7 || value.IndexOf("#") != 0) return fallback;
  int result = 0xFF000000;
  string digits = "0123456789abcdef";
  for (int i = 1; i <= 6; i++)
  {
   int digit = digits.IndexOf(value.Substring(i,1));
   if (digit < 0) return fallback;
   result = result | (digit << ((6-i)*4));
  }
  return result;
 }

 void Measure(int available, int inheritedFont, int inheritedInk)
 {
  width = Pixels("width",available);
  font = Pixels("font-size",inheritedFont);
  ink = ColorValue("color",inheritedInk);
  fill = ColorValue("background-color",0);
  hover = ColorValue("--hover",fill);
  int pad = Pixels("padding",0);
  int gap = Pixels("gap",0);
  row = style.Get("flex-direction") == "row";
  int cursor = pad;
  int bottom = pad;
  foreach (NWM_Node child : children)
  {
   child.Measure(width-2*pad,font,ink);
   child.x = pad;
   child.y = pad;
   if (row)
   {
    child.x = cursor;
    cursor += child.width+gap;
   }
   else
   {
    child.y = cursor;
    cursor += child.height+gap;
   }
   bottom = Math.Max(bottom,child.y+child.height);
  }
  if (children.IsEmpty()) bottom += font+10;
  height = Pixels("height",bottom+pad);
 }
}

class NWM_Rule
{
 string selector;
 ref map<string,string> props = new map<string,string>();

 bool Matches(NWM_Node node, int priority)
 {
  if (priority == 0) return selector == node.tag;
  if (priority == 2) return node.id != "" && selector == "#"+node.id;
  if (selector.IndexOf(".") != 0) return false;
  string names = " "+node.classes+" ";
  return names.IndexOf(" "+selector.Substring(1,selector.Length()-1)+" ") >= 0;
 }
}

class NWM_Document
{
 ref NWM_Node root;
 ref map<string,NWM_Node> ids = new map<string,NWM_Node>();
 protected ref array<ref NWM_Rule> rules = {};

 protected bool Styles(string css)
 {
  // A native ResourceName includes braces which would otherwise split a rule.
  int scan = 0;
  string prepared;
  while (scan < css.Length())
  {
   string rest = css.Substring(scan,css.Length()-scan);
   int pos = rest.IndexOf("url(");
   if (pos < 0) { prepared += rest; break; }
   int begin = scan+pos+4;
   string suffix = css.Substring(begin,css.Length()-begin);
   int end = suffix.IndexOf(")");
   if (end < 0) return false;
   string url = suffix.Substring(0,end);
   url.Replace("{","[");
   url.Replace("}","]");
   prepared += rest.Substring(0,pos+4)+url+")";
   scan = begin+end+1;
  }
  css = prepared;
  array<string> blocks = {};
  css.Split("}",blocks,true);
  foreach (string block : blocks)
  {
   if (block.Trim() == "") continue;
   array<string> pair = {};
   block.Split("{",pair,false);
   if (pair.Count() != 2) return false;
   NWM_Rule rule = new NWM_Rule();
   rule.selector = pair[0].Trim();
   if (rule.selector == "") return false;
   array<string> fields = {};
   pair[1].Split(";",fields,true);
   foreach (string field : fields)
   {
    if (field.Trim() == "") continue;
    int sep = field.IndexOf(":");
    if (sep <= 0 || sep == field.Length()-1) return false;
    rule.props.Set(field.Substring(0,sep).Trim(),field.Substring(sep+1,field.Length()-sep-1).Trim());
   }
   rules.Insert(rule);
  }
  return true;
 }

 protected bool Attributes(NWM_Node node, string header)
 {
  array<string> tokens = {};
  header.Split("\"",tokens,false);
  if (tokens.IsEmpty() || tokens.Count()%2 == 0) return false;
  string first = tokens[0].Trim();
  int space = first.IndexOf(" ");
  node.tag = first;
  if (space >= 0) node.tag = first.Substring(0,space);
  if (node.tag == "" || node.tag == "script") return false;
  tokens[0] = first.Substring(node.tag.Length(),first.Length()-node.tag.Length());
  for (int i = 0; i+1 < tokens.Count(); i += 2)
  {
   string attr = tokens[i].Trim();
   string value = tokens[i+1];
   if (attr == "id=") node.id = value;
   else if (attr == "class=") node.classes = value;
   else if (node.tag == "img" && attr == "src=") node.src = value;
   else if (node.tag == "img" && attr == "alt=") node.alt = value;
   else if (attr == "onclick=") node.click = value;
   else return false;
  }
  if (tokens[tokens.Count()-1].Trim() != "") return false;
  if (node.id != "")
  {
   if (ids.Contains(node.id)) return false;
   ids.Set(node.id,node);
  }
  for (int priority = 0; priority <= 2; priority++)
  {
   foreach (NWM_Rule rule : rules)
   {
    if (!rule.Matches(node,priority)) continue;
    foreach (string key, string prop : rule.props) node.style.Set(key,prop);
   }
  }
  return true;
 }

 bool Parse(string html, string css)
 {
  root = null;
  ids.Clear();
  rules.Clear();
  if (!Styles(css)) return false;
  html.Replace("\n"," ");
  html.Replace("\r"," ");
  html.Replace("\t"," ");
  html = html.Trim();
  if (html.IndexOf("<") != 0) return false;
  array<string> chunks = {};
  html.Split("<",chunks,true);
  if (chunks.Count() > 512) return false;
  array<NWM_Node> stack = {};
  foreach (string chunk : chunks)
  {
   int end = chunk.IndexOf(">");
   if (end < 1) return false;
   string header = chunk.Substring(0,end).Trim();
   string tail = chunk.Substring(end+1,chunk.Length()-end-1).Trim();
   NWM_Node parent;
   if (!stack.IsEmpty()) parent = stack[stack.Count()-1];
   if (header.IndexOf("/") == 0)
   {
    if (!parent || header != "/"+parent.tag || tail != "") return false;
    stack.Remove(stack.Count()-1);
    continue;
   }
   if (header.IndexOf("img ") == 0 && header.Substring(header.Length()-1,1) == "/")
    header = header.Substring(0,header.Length()-1).Trim();
   if (stack.Count() >= 24) return false;
   NWM_Node node = new NWM_Node();
   if (!Attributes(node,header)) return false;
   node.caption = tail;
   if (parent)
   {
    if (parent.caption != "" || parent.click != "") return false;
    parent.children.Insert(node);
   }
   else if (root) return false;
   else root = node;
   if (node.tag == "img")
   {
    if (tail != "") return false;
    node.caption = node.alt;
   }
   else stack.Insert(node);
  }
  if (!root || !stack.IsEmpty()) return false;
  root.Measure(560,18,0xFFFFFFFF);
  return true;
 }
}
