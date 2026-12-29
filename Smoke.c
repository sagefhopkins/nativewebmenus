modded class SCR_BaseGameMode
{
 bool nwmReceived;
 ref NWM_Document nwmPage, nwmClosedPage;
 ref NWM_Actions nwmActions, nwmClosed;

 void NWM_Deferred(NWM_NativeCall request, NWM_Document doc)
 {
  if (request.name == "later" && request.Defer())
   GetGame().GetCallqueue().CallLater(NWM_Reply,1,false,request);
 }

 void NWM_Reply(NWM_NativeCall request)
 {
  request.Reply("ready");
  request.Reply("duplicate");
 }

 void NWM_VerifyAsync()
 {
  if (nwmPage.ids.Get("role").caption == "Transport:42" && nwmPage.ids.Get("task").caption == "caught bad" && nwmPage.ids.Get("confirm").caption == "Transport confirmed")
   Print("[NWM] promises PASS");
  else Print("[NWM] promises FAILED "+nwmPage.ids.Get("role").caption+" "+nwmPage.ids.Get("task").caption+" "+nwmPage.ids.Get("confirm").caption);
  if (nwmPage.ids.Get("initial").caption == "ready!") Print("[NWM] async native PASS");
  else Print("[NWM] async native FAILED");
  if (nwmBoardPage.ids.Get("metric0").caption == "$9360" && nwmBoardPage.ids.Get("name0").caption == "Relief packages")
   Print("[NWM] settlement PASS");
  else Print("[NWM] settlement FAILED "+nwmBoardPage.ids.Get("note").caption);
  if (nwmPage.ids.Get("language").caption == "7/x/11" && nwmPage.ids.Get("failure").caption == "blocked") Print("[NWM] language PASS");
  else Print("[NWM] language FAILED "+nwmPage.ids.Get("language").caption+" "+nwmPage.ids.Get("failure").caption);
  if (nwmClosedPage.ids.Get("role").caption == "Medical") Print("[NWM] cancellation PASS");
  else Print("[NWM] cancellation FAILED");
  nwmActions.Stop();
  nwmActions = null;
  nwmPage = null;
  nwmClosed = null;
  nwmClosedPage = null;
 }

 void NWM_TestExtensions()
 {
  nwmPage = new NWM_Document();
  nwmPage.Parse(NWM_Fixture.html(),NWM_Fixture.css());
  nwmActions = new NWM_Actions();
  nwmActions.onNative.Insert(NWM_Preview);
  nwmActions.onNative.Insert(NWM_Deferred);
  nwmPage.ids.Set("initial",nwmPage.root.children[0]);
  nwmActions.Run(nwmPage,NWM_Fixture.js());
  string data = "const rows = [{name:'A', n:1}]; rows.push({name:'B', n:2}); rows[0].n = 3; rows[1]['name'] = 'C'; const copy = rows.filter(r => r.n > 1).map((r,i) => r.name + i); copy[0] = 'X';";
  if (nwmActions.Run(nwmPage,data) && nwmActions.Run(nwmPage,"if (copy.length === 2 && copy.join('/') === 'X/C1') { ui.setText('task',copy.pop()); }") && nwmPage.ids.Get("task").caption == "C1")
   Print("[NWM] collections PASS");
  else Print("[NWM] collections FAILED "+nwmActions.lastError);
  if (nwmActions.Run(nwmPage,"const maker = n => x => n + x; const add = maker(40); let j = 0; while(j < 70) { const temp = [j]; j = j + 1; }") && nwmActions.Run(nwmPage,"ui.setText('role',add(2))") && nwmPage.ids.Get("role").caption == "42")
   Print("[NWM] closures PASS");
  else Print("[NWM] closures FAILED "+nwmActions.lastError);
  string chain = "selectPosting(1); confirmRole(); let finish = undefined; const pending = new Promise((resolve,reject) => { finish = resolve; }); pending.then(x => Promise.resolve(add(x))).then(x => ui.setText('role',currentRole() + ':' + x)); Promise.reject('bad').catch(e => ui.setText('task','caught ' + e));";
  if (!nwmActions.Run(nwmPage,chain) || !nwmActions.Run(nwmPage,"finish(2); finish(5);") || nwmPage.ids.Get("role").caption != "Transport")
   Print("[NWM] promise setup FAILED "+nwmActions.lastError);
  if (!nwmActions.Run(nwmPage,"game.callAsync('later').then(x => game.callAsync('missing').catch(e => x + '!')).then(x => ui.setText('initial',x));"))
   Print("[NWM] async setup FAILED "+nwmActions.lastError);
  nwmPage.ids.Set("language",nwmPage.root.children[1]);
  nwmPage.ids.Set("failure",nwmPage.root.children[2]);
  string unit = "module './sample.js' { const hidden = 2; export class Counter { constructor(n) { this.n = n; } async read() { const a = await Promise.resolve(this.n); const b = await Promise.resolve(hidden); return a + b; } } }";
  string feature = "import { Counter as Count } from './sample.js'; const a = new Count(5); const b = new Count(9); const start = async () => { const all = await Promise.all([a.read(), 'x', b.read()]); ui.setText('language',all.join('/')); }; start();";
  string rejection = "async function failTest() { const value = await Promise.all([Promise.resolve(1),Promise.reject('blocked')]); ui.setText('failure','wrong'); } failTest().catch(reason => ui.setText('failure',reason));";
  if (!nwmActions.Run(nwmPage,unit+feature) || !nwmActions.Run(nwmPage,rejection) || nwmActions.Run(nwmPage,"hidden;") || nwmActions.Run(nwmPage,"import { nope } from './sample.js';"))
   Print("[NWM] language setup FAILED "+nwmActions.lastError);
  nwmClosedPage = new NWM_Document();
  nwmClosedPage.Parse(NWM_Fixture.html(),NWM_Fixture.css());
  nwmClosed = new NWM_Actions();
  if (!nwmClosed.Run(nwmClosedPage,"Promise.resolve('late').then(x => ui.setText('role',x)); ui.close();")) Print("[NWM] cancellation FAILED");
  GetGame().GetCallqueue().CallLater(NWM_VerifyAsync,350,false);
 }
 ref NWM_Actions nwmBoard;
 ref NWM_Document nwmBoardPage;
 void NWM_CheckBoard()
 {
  nwmBoard = new NWM_Actions();
  nwmBoardPage = new NWM_Document();
  nwmBoard.onNative.Insert(NWM_Preview);
  if (!nwmBoardPage.Parse(NWM_Example.html(),NWM_Example.css()) || !nwmBoard.Run(nwmBoardPage,NWM_Example.js()))
  {
   Print("[NWM] dashboard init FAILED "+nwmBoard.lastError);
   return;
  }
  if (!nwmBoard.Run(nwmBoardPage,"go(2)") || !nwmBoard.Run(nwmBoardPage,"pick(1)") || !nwmBoard.Run(nwmBoardPage,"act()") || nwmBoardPage.ids.Get("metric3").caption != "Flatbed")
  {
   Print("[NWM] garage FAILED "+nwmBoard.lastError);
   return;
  }
  if (!nwmBoard.Run(nwmBoardPage,"go(1)") || !nwmBoard.Run(nwmBoardPage,"toggleFilter()") || !nwmBoard.Run(nwmBoardPage,"pick(2)") || !nwmBoard.Run(nwmBoardPage,"act()") || !nwmBoard.Run(nwmBoardPage,"act();"))
   Print("[NWM] delivery FAILED "+nwmBoard.lastError);
  else Print("[NWM] dashboard PASS");
 }

 void NWM_CheckWidgets()
 {
  NWM_Menu menu = NWM_Menu.Open(NWM_Fixture.html(),NWM_Fixture.css(),NWM_Fixture.js());
  if (!menu)
  {
   Print("[NWM] client open unavailable");
   return;
  }
  NWM_Document page = menu.document;
  menu.actions.onNative.Insert(NWM_Preview);
  menu.actions.Run(page,page.root.children[3].children[2].click);
  if (page.ids.Get("role").label.GetText() == "Rescue")
   Print("[NWM] native widgets PASS");
  if (menu.actions.Run(page,"confirmRole()") && page.ids.Get("task").label.GetText().IndexOf("Preview confirmed for Rescue.") >= 0)
   Print("[NWM] native return PASS");
  menu.actions.Run(page,"close()");
  NWM_Menu board = NWM_Menu.Open(NWM_Example.html(),NWM_Example.css(),NWM_Example.js());
  if (!board || board.document.ids.Get("name0").label.GetText() != "Medical supplies") Print("[NWM] dashboard mount FAILED");
  else board.Dismiss();
  NWM_Menu first = NWM_FirstMenu.Open();
  if (!first) { Print("[NWM] tutorial FAILED to open"); return; }
  NWM_Document counter = first.document;
  string addParcel = counter.root.children[1].click;
  if (first.actions.Run(counter,addParcel) && first.actions.Run(counter,addParcel) && counter.ids.Get("count").label.GetText() == "Parcels 2")
   Print("[NWM] tutorial PASS");
  else Print("[NWM] tutorial FAILED "+first.actions.lastError);
  first.Dismiss();
 }

 void NWM_Observe(string name, NWM_Document doc)
 {
  nwmReceived = name == "preview" && doc.ids.Get("role").caption == "Transport";
 }

 override void OnGameStart()
 {
  super.OnGameStart();
  if (!System.IsConsoleApp()) NWM_CheckWidgets();
  NWM_TestExtensions();
  NWM_CheckBoard();
  NWM_Document doc = new NWM_Document();
  if (!doc.Parse(NWM_Fixture.html(),NWM_Fixture.css()))
  {
   Print("[NWM] parse FAILED");
   return;
  }
  PrintFormat("[NWM] width %1 height %2",doc.root.width,doc.root.height);
  if (doc.ids.Get("role") && doc.ids.Get("role").caption == "Medical" && doc.ids.Get("confirm").width == 354 && doc.root.children[3].children[2].x == 364 && doc.ids.Get("role").ink == 0xFFF4F8FA)
   Print("[NWM] layout PASS");
  NWM_Actions actions = new NWM_Actions();
  if (!actions.Run(doc,NWM_Fixture.js()))
  {
   Print("[NWM] initialization FAILED "+actions.lastError);
   return;
  }
  actions.onNative.Insert(NWM_Preview);
  actions.onEvent.Insert(NWM_Observe);
  if (actions.Run(doc,doc.root.children[3].children[1].click) && actions.Run(doc,doc.ids.Get("confirm").click) && nwmReceived && !actions.Run(doc,"unknown()"))
   Print("[NWM] actions PASS");
  if (actions.Run(doc,"let i = 0; while (i < 3) { i = i + 1; }") && actions.Run(doc,"if (selections === 1 && i * 2 + 1 === 7) { ui.setText('task', currentRole() + '!'); }") && doc.ids.Get("task").caption == "Transport!")
   Print("[NWM] state PASS");
  if (!actions.Run(doc,"game.call('unregistered')") && !actions.Run(doc,"initialRole = 'x'") && !actions.Run(doc,"function broken(") && !actions.Run(doc,"while (true) {}") && actions.lastError == "Script execution limit" && actions.Run(doc,"false && unknown()"))
   Print("[NWM] limits PASS");
  if (!doc.Parse("<main><p></main>","") && !doc.Parse("<main><p id=\"a\"></p><p id=\"a\"></p></main>",""))
   Print("[NWM] validation PASS");
 }
}
