// Generated from the first-menu tutorial by Build-Docs.ps1.
class NWM_FirstMenu
{
 static NWM_Menu Open()
 {
  string html = "";
  html += "<main>\n";
  html += "  <h2 id=\"count\">Parcels 0</h2>\n";
  html += "  <button onclick=\"add()\">Add parcel</button>\n";
  html += "  <button id=\"exit\" onclick=\"ui.close()\">Close</button>\n";
  html += "</main>\n";
  string css = "";
  css += "main { width: 360px; padding: 24px; gap: 12px; background-color: #f4f7f7; color: #123d3b; border-radius: 18px; }\n";
  css += "h2 { font-size: 24px; font-weight: 700; }\n";
  css += "button { height: 46px; font-weight: 700; text-align: center; border-radius: 10px; background-color: #10675c; color: #ffffff; --hover: #094e47; }\n";
  css += "#exit { background-color: #deeeea; color: #123d3b; --hover: #c8e8df; }\n";
  string js = "";
  js += "let parcels = 0;\n";
  js += "function add() {\n";
  js += "  parcels = parcels + 1;\n";
  js += "  ui.setText(\"count\", \"Parcels \" + parcels);\n";
  js += "}\n";
  return NWM_Menu.Open(html,css,js);
 }
}
