// Owned by one menu. Use document coordinates so navigation is independent of DPI.
class NWM_Navigation
{
 NWM_Menu owner;
 ref array<NWM_View> targets = {};
 NWM_View current;
 bool showing;
 string backScript;
 protected int heldX, heldY;
 protected float remaining;
 protected bool ready;
 protected EInputDeviceType device;
 protected TextWidget hints;

 static float Fit(float width, float height, float screenW, float screenH)
 {
  if (width <= 0 || height <= 0 || screenW <= 0 || screenH <= 0) return 1;
  return Math.Min(1,Math.Min(screenW*0.9/Math.Max(700,width),screenH*0.9/(height+88)));
 }

 // Poll only from a local caller. Supply separate action names for each add-on.
 static bool Shortcut(string context, string button, string modifier = "")
 {
  InputManager input = GetGame().GetInputManager();
  if (!input) return false;
  input.ActivateContext(context);
  if (modifier != "" && input.GetActionValue(modifier) < 0.5) return false;
  return input.GetActionTriggered(button);
 }

 void Start(NWM_Menu menu)
 {
  owner = menu;
  hints = TextWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.TextWidgetTypeID,WidgetFlags.IGNORE_CURSOR,Color.White,10,menu.GetRootWidget()));
  FrameSlot.SetAnchor(hints,0.5,0.5);
  FrameSlot.SetAlignment(hints,0.5,0);
  hints.SetOutline(2,0xFF10212D);
  hints.SetVisible(false);
  hints.SetFont("{CD2634D279AB011A}UI/Fonts/Roboto/Roboto_Bold.fnt");
  device = GetGame().GetInputManager().GetLastUsedInputDevice();
  if (device == EInputDeviceType.GAMEPAD) Focus(First());
 }

 void Resize(float scale)
 {
  FrameSlot.SetSize(hints,700*scale,36*scale);
  hints.SetDesiredFontSize(Math.Max(1,Math.Round(20*scale)));
  float textW, textH;
  hints.GetTextSize(textW,textH);
  FrameSlot.SetPos(hints,Math.Max(0,(700*scale-textW)*0.5),(owner.document.root.height/2.0+6)*scale);
 }

 bool Available(NWM_View item)
 {
  return item && item.frame && item.frame.IsVisibleInHierarchy() && item.frame.IsEnabledInHierarchy() && item.node.width > 0 && item.node.height > 0;
 }

 NWM_View First()
 {
  foreach (NWM_View item : targets) if (Available(item)) return item;
  return null;
 }

 void Pointer(NWM_View hovered = null)
 {
  if (showing && current) current.Highlight(false);
  showing = false;
  if (hints) hints.SetVisible(false);
  if (hovered) current = hovered;
 }

 void Focus(NWM_View item)
 {
  if (!Available(item)) { Pointer(); return; }
  if (current && current != item) current.Highlight(false);
  current = item;
  showing = true;
  current.Highlight(true);
  if (device == EInputDeviceType.GAMEPAD)
   hints.SetText("D-pad / Left stick   Move       A / Cross   Select       B / Circle   Back");
  else hints.SetText("Arrow keys   Move       Enter   Select       Esc   Back");
  hints.SetVisible(true);
  Resize(owner.document.root.scale);
 }

 void Move(int dx, int dy)
 {
  if (!Available(current)) { Focus(First()); return; }
  NWM_View best = current;
  float score = 1e20;
  foreach (NWM_View item : targets)
  {
   if (item == current || !Available(item)) continue;
   float x = item.cx-current.cx;
   float y = item.cy-current.cy;
   float along = x*dx+y*dy;
   if (along <= 0) continue;
   float across = Math.AbsFloat(x*dy-y*dx);
   float cost = along+across*2+across*across/along;
   if (cost >= score) continue;
   best = item;
   score = cost;
  }
  Focus(best);
 }

 void Select()
 {
  if (!Available(current)) { Focus(First()); return; }
  Focus(current);
  owner.Execute(current.node.click);
 }

 void Back()
 {
  if (backScript == "") owner.Dismiss();
  else owner.Execute(backScript);
 }

 void Direction(float x, float y, float dt)
 {
  int dx, dy;
  if (Math.Max(Math.AbsFloat(x),Math.AbsFloat(y)) >= 0.55)
  {
   if (Math.AbsFloat(x) > Math.AbsFloat(y)) { dx = 1; if (x < 0) dx = -1; }
   else { dy = 1; if (y < 0) dy = -1; }
  }
  remaining -= dt;
  bool changed = dx != heldX || dy != heldY;
  heldX = dx;
  heldY = dy;
  if (dx == 0 && dy == 0) return;
  if (!changed && remaining > 0) return;
  remaining = 0.15;
  if (changed) remaining = 0.38;
  Move(dx,dy);
 }

 void Update(float dt)
 {
  InputManager input = GetGame().GetInputManager();
  input.ActivateContext("NWM_Navigation");
  EInputDeviceType now = input.GetLastUsedInputDevice();
  if (device != now)
  {
   device = now;
   if (device == EInputDeviceType.GAMEPAD)
   {
    if (!Available(current)) current = First();
    Focus(current);
   }
   else if (device == EInputDeviceType.KEYBOARD && showing) Focus(current);
   else Pointer();
  }
  if (showing && !Available(current)) Focus(First());
  float x = input.GetActionValue("NWM_Right")-input.GetActionValue("NWM_Left");
  float y = input.GetActionValue("NWM_Down")-input.GetActionValue("NWM_Up");
  // A keyboard tap can be released before this frame samples the held value.
  if (device == EInputDeviceType.KEYBOARD)
  {
   if (input.GetActionTriggered("NWM_Left")) x = -1;
   if (input.GetActionTriggered("NWM_Right")) x = 1;
   if (input.GetActionTriggered("NWM_Up")) y = -1;
   if (input.GetActionTriggered("NWM_Down")) y = 1;
  }
  // Do not move on the D-pad press that opened the menu.
  if (!ready)
  {
   ready = input.IsActionActive("NWM_Right") && Math.AbsFloat(x)<0.4 && Math.AbsFloat(y)<0.4;
   return;
  }
  if (input.GetActionTriggered("NWM_Back")) { Back(); return; }
  Direction(x,y,dt);
  if (input.GetActionTriggered("NWM_Accept")) Select();
 }
}
