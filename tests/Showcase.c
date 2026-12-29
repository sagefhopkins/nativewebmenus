modded class SCR_BaseGameMode
{
 override void OnGameStart()
 {
  super.OnGameStart();
  GetGame().GetCallqueue().CallLater(NWM_Showcase,1700,false);
 }

 protected void NWM_Showcase()
 {
  if (NWM_Menu.Cast(GetGame().GetMenuManager().GetTopMenu())) return;
  NWM_Menu menu = NWM_Menu.Open(NWM_Example.html(),NWM_Example.css(),NWM_Example.js());
  if (!menu) return;
  menu.harbor = true;
  menu.navigation.backScript = "harborBack()";
  menu.actions.onNative.Insert(NWM_Preview);
  Print("[NWM] Harbor dashboard open");
 }
}
