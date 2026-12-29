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
 float cx, cy;
 protected ref NWM_View outline;

 void Highlight(bool visible)
 {
  if (visible && !outline)
  {
   outline = new NWM_View();
   outline.node = node;
   outline.canvas = CanvasWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.CanvasWidgetTypeID,WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR,Color.White,20,frame));
  }
  if (!outline) return;
  outline.canvas.SetVisible(visible);
  if (!visible) return;
  FrameSlot.SetSize(outline.canvas,node.width*node.scale,node.height*node.scale);
  outline.commands.Clear();
  outline.Border(0,5,0xFF122637);
  outline.Border(1,3,node.ColorValue("--focus",0xFFFFB340));
  outline.canvas.SetDrawCommands(outline.commands);
 }

 void Border(float a, float thickness, int color)
 {
  float b = a+thickness;
  float w = node.width;
  float h = node.height;
  Polygon(color,{a,a,w-a,a,w-a,b,a,b});
  Polygon(color,{a,h-b,w-a,h-b,w-a,h-a,a,h-a});
  Polygon(color,{a,b,b,b,b,h-b,a,h-b});
  Polygon(color,{w-b,b,w-a,b,w-a,h-b,w-b,h-b});
 }

 void Layout(float scale)
 {
  node.scale = scale;
  FrameSlot.SetSize(frame,node.width*scale,node.height*scale);
  if (node != menu.document.root) FrameSlot.SetPos(frame,node.x*scale,node.y*scale);
  if (canvas)
  {
   FrameSlot.SetSize(canvas,node.width*scale,node.height*scale);
   Paint(node.fill);
  }
  if (node.label)
  {
   float inset = node.Pixels("padding",0);
   FrameSlot.SetSize(node.label,(node.width-2*inset)*scale,(node.font+10)*scale);
   FrameSlot.SetPos(node.label,inset*scale,(node.height-node.font-10)*scale/2);
   node.label.SetDesiredFontSize(Math.Max(1,Math.Round(node.font*scale)));
   node.label.SetMinFontSize(Math.Max(1,Math.Round(10*scale)));
   node.Caption(node.caption);
  }
  if (foreground) foreground.Resize(node);
  if (backdrop) backdrop.Resize(node);
  if (outline && outline.canvas.IsVisible()) Highlight(true);
 }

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
  float scale = GetGame().GetWorkspace().DPIScale(100.0)/100.0*node.scale;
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
  if (menu && GetGame().GetInputManager().GetLastUsedInputDevice() != EInputDeviceType.GAMEPAD) menu.navigation.Pointer(this);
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
  menu.navigation.Pointer(this);
  pressed = true;
  return true;
 }

 override bool OnMouseButtonUp(Widget w, int x, int y, int button)
 {
  if (button != 0 || !pressed || !menu || !node) return false;
  pressed = false;
  menu.Execute(node.click);
  return true;
 }
}

class NWM_Menu : ChimeraMenuBase
{
 ref NWM_Document document;
 ref NWM_Navigation navigation = new NWM_Navigation();
 bool harbor;
 protected float lastW, lastH;

 void Execute(string script)
 {
  if (!actions.Run(document,script))
   Print("[NWM] Click failed: "+actions.lastError,LogLevel.WARNING);
 }

 void FitScreen()
 {
  float w, h;
  GetRootWidget().GetScreenSize(w,h);
  WorkspaceWidget ws = GetGame().GetWorkspace();
  w = ws.DPIUnscale(w);
  h = ws.DPIUnscale(h);
  if (w == lastW && h == lastH && w > 0) return;
  lastW = w;
  lastH = h;
  float scale = NWM_Navigation.Fit(document.root.width,document.root.height,w,h);
  foreach (NWM_View item : views) item.Layout(scale);
  navigation.Resize(scale);
 }

 override void OnMenuUpdate(float tDelta)
 {
  super.OnMenuUpdate(tDelta);
  if (!document || GetGame().GetMenuManager().GetTopMenu() != this) return;
  FitScreen();
  navigation.Update(tDelta);
 }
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
  menu.navigation.Start(menu);
  menu.FitScreen();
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

 protected void Mount(NWM_Node node, Widget parent, float left = 0, float top = 0)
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
   view.cx = left+node.width*0.5;
   view.cy = top+node.height*0.5;
   navigation.targets.Insert(view);
   frame.AddHandler(view);
  }
  foreach (NWM_Node child : node.children) Mount(child,frame,left+child.x,top+child.y);
 }
}
