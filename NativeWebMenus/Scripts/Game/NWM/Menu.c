modded enum ChimeraMenuPreset : ScriptMenuPresetEnum
{
 NWM_Menu
}

class NWM_View : ScriptedWidgetEventHandler
{
 NWM_Menu menu;
 NWM_Node node;
 CanvasWidget canvas;
 Widget frame;
 ref NWM_Image foreground;
 ref NWM_Image backdrop;

 bool SetImage(string path, bool background)
 {
  if (background)
  {
   if (!backdrop) backdrop = new NWM_Image();
   return backdrop.Load(frame,node,path,true);
  }
  if (node.tag != "img") return false;
  if (!foreground) foreground = new NWM_Image();
  bool loaded = foreground.Load(frame,node,path,false);
  if (node.label) node.label.SetVisible(!foreground.picture && node.alt != "");
  return loaded;
 }
 ref array<ref CanvasWidgetCommand> commands = {};
 bool pressed;

 // Canvas tints and text colors are linear, CSS coordinates use sRGB.
 static int Linear(int color)
 {
  int result = color & 0xFF000000;
  for (int shift = 0; shift <= 16; shift += 8)
  {
   int unit = 1 << shift;
   int component = (color & (255 << shift)) / unit;
   float channel = component / 255.0;
   if (channel <= 0.04045) channel = channel/12.92;
   else channel = Math.Pow((channel+0.055)/1.055,2.4);
   int v = Math.Round(channel*255);
   result = result | (v << shift);
  }
  return result;
 }

 void Polygon(int color, array<float> points)
 {
  float scale = GetGame().GetWorkspace().DPIScale(100.0)/100.0;
  for (int i = 0; i < points.Count(); i++) points[i] = points[i]*scale;
  PolygonDrawCommand shape = new PolygonDrawCommand();
  shape.m_iColor = Linear(color);
  shape.m_Vertices = points;
  commands.Insert(shape);
 }

 void Paint(int tint)
 {
  if (!canvas) return;
  if (node.selected) tint = node.ColorValue("--active",tint);
  float w = node.width;
  float h = node.height;
  float r = Math.Clamp(node.Pixels("border-radius",0),0,Math.Min(w,h)*0.5);
  commands.Clear();
  if (tint != 0)
  {
   array<float> contour = {};
   array<float> xs = {w-r,w-r,r,r};
   array<float> ys = {r,h-r,h-r,r};
   if (r == 0) contour = {0,0,w,0,w,h,0,h};
   else
   {
    for (int i = 0; i < 4; i++)
    {
     for (int j = 0; j <= 6; j++)
     {
      float angle = (i*6+j-6)*0.26179939;
      contour.Insert(xs[i]+r*Math.Cos(angle));
      contour.Insert(ys[i]+r*Math.Sin(angle));
     }
    }
   }
   Polygon(tint,contour);
  }
  NWM_Art.Draw(this,node.style.Get("--art"));
  canvas.SetDrawCommands(commands);
 }

 override bool OnMouseEnter(Widget w, int x, int y)
 {
  Paint(node.hover);
  return true;
 }

 override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
 {
  pressed = false;
  Paint(node.fill);
  return true;
 }

 override bool OnMouseButtonDown(Widget w, int x, int y, int button)
 {
  if (button != 0) return false;
  pressed = true;
  return true;
 }

 override bool OnMouseButtonUp(Widget w, int x, int y, int button)
 {
  if (button != 0 || !pressed || !menu || !node) return false;
  pressed = false;
  if (!menu.actions.Run(menu.document,node.click))
   Print("[NWM] Click failed: "+menu.actions.lastError,LogLevel.WARNING);
  return true;
 }
}

class NWM_Menu : ChimeraMenuBase
{
 ref NWM_Document document;
 ref NWM_Actions actions = new NWM_Actions();
 protected ref array<ref NWM_View> views = {};

 static NWM_Menu Open(string markup, string css, string script = "")
 {
  NWM_Document doc = new NWM_Document();
  if (!doc.Parse(markup,css))
  {
   Print("[NWM] Invalid menu source",LogLevel.ERROR);
   return null;
  }
  MenuManager manager = GetGame().GetMenuManager();
  if (!manager) return null;
  NWM_Menu menu = NWM_Menu.Cast(manager.OpenMenu(ChimeraMenuPreset.NWM_Menu));
  if (!menu) return null;
  menu.document = doc;
  menu.actions.onClose.Insert(menu.Dismiss);
  menu.Mount(doc.root,menu.GetRootWidget());
  GetGame().GetCallqueue().CallLater(menu.AlignLabels,50,false);
  if (script != "" && !menu.actions.Run(doc,script))
  {
   Print("[NWM] Script failed: "+menu.actions.lastError,LogLevel.ERROR);
   menu.Dismiss();
   return null;
  }
  return menu;
 }

 void AlignLabels()
 {
  foreach (NWM_View view : views)
  {
   NWM_Node item = view.node;
   if (item && item.label && item.style.Get("text-align") == "center") item.Caption(item.caption);
  }
 }

 override void OnMenuClose()
 {
  GetGame().GetCallqueue().Remove(AlignLabels);
  actions.Stop();
  super.OnMenuClose();
 }

 void Dismiss()
 {
  Close();
 }

 protected void Mount(NWM_Node node, Widget parent)
 {
  WorkspaceWidget ws = GetGame().GetWorkspace();
  int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR;
  Widget frame = ws.CreateWidget(WidgetType.FrameWidgetTypeID,WidgetFlags.VISIBLE,Color.White,3,parent);
  FrameSlot.SetSize(frame,node.width,node.height);
  if (node == document.root)
  {
   FrameSlot.SetAnchor(frame,0.5,0.5);
   FrameSlot.SetAlignment(frame,0.5,0.5);
  }
  else FrameSlot.SetPos(frame,node.x,node.y);

  NWM_View view = new NWM_View();
  view.menu = this;
  view.node = node;
  view.frame = frame;
  node.view = view;
  views.Insert(view);
  if (node.fill != 0 || node.hover != 0 || node.style.Contains("--art"))
  {
   view.canvas = CanvasWidget.Cast(ws.CreateWidget(WidgetType.CanvasWidgetTypeID,flags,Color.White,0,frame));
   FrameSlot.SetSize(view.canvas,node.width,node.height);
   FrameSlot.SetPos(view.canvas,0,0);
   view.Paint(node.fill);
  }
  if (node.children.IsEmpty())
  {
   int inset = node.Pixels("padding",0);
   node.label = TextWidget.Cast(ws.CreateWidget(WidgetType.TextWidgetTypeID,flags,Color.FromInt(NWM_View.Linear(node.ink)),2,frame));
   FrameSlot.SetSize(node.label,node.width-2*inset,node.font+10);
   FrameSlot.SetPos(node.label,inset,(node.height-node.font-10)/2);
   if (node.style.Get("font-weight") == "700")
    node.label.SetFont("{CD2634D279AB011A}UI/Fonts/Roboto/Roboto_Bold.fnt");
   else node.label.SetFont("{E2CBA6F76AAA42AF}UI/Fonts/Roboto/Roboto_Regular.fnt");
   node.label.SetDesiredFontSize(node.font);
   node.label.SetMinFontSize(10);
   node.Caption(node.caption);
  }
  string backdrop = NWM_Image.Unwrap(node.style.Get("background-image"));
  if (backdrop != "" && !view.SetImage(backdrop,true)) Print("[NWM] Background image unavailable on "+node.id,LogLevel.WARNING);
  if (node.tag == "img" && !view.SetImage(node.src,false)) Print("[NWM] Image unavailable on "+node.id,LogLevel.WARNING);
  if (node.click != "")
  {
   frame.ClearFlags(WidgetFlags.IGNORE_CURSOR);
   frame.ClearFlags(WidgetFlags.NOFOCUS);
   frame.AddHandler(view);
  }
  foreach (NWM_Node child : node.children) Mount(child,frame);
 }
}
