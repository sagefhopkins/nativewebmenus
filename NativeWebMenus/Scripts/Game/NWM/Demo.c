modded class SCR_BaseGameMode
{
 override void OnGameStart()
 {
  super.OnGameStart();
  if (!System.IsConsoleApp())
   GetGame().GetCallqueue().CallLater(NWM_Poll,0,true);
 }

 protected void NWM_Poll()
 {
  InputManager input = GetGame().GetInputManager();
  if (!input || !GetGame().GetPlayerController()) return;
  input.ActivateContext("NWM_Context");
  if (!input.GetActionTriggered("NWM_Open")) return;
  NWM_Menu active = NWM_Menu.Cast(GetGame().GetMenuManager().GetTopMenu());
  if (active)
  {
   active.Dismiss();
   return;
  }
  if (GetGame().GetMenuManager().GetTopMenu()) return;
  NWM_Menu menu = NWM_Menu.Open(NWM_Example.html(),NWM_Example.css(),NWM_Example.js());
  if (menu) menu.actions.onNative.Insert(NWM_Preview);
 }

 protected void NWM_Preview(NWM_NativeCall request, NWM_Document doc)
 {
  if (request.name == "delivery" && request.args.Count() == 1)
   request.Reply("ok");
  if (request.name == "preview" && request.args.Count() == 1)
   request.Reply("Preview confirmed for "+request.args[0]+".");
 }
}
