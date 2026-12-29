// Only packaged resources can reach ImageWidget. Registry keys are author paths.
class NWM_Image
{
 Widget clip;
 ImageWidget picture;
 string source, regionName, sizing;

 void Resize(NWM_Node node)
 {
  if (picture) Fit(clip,picture,node.width*node.scale,node.height*node.scale,regionName,sizing);
 }
 int nativeWidth, nativeHeight;

 static string Unwrap(string token)
 {
  token = token.Trim();
  if (token.IndexOf("url(") == 0 && token.Length() >= 5 && token.Substring(token.Length()-1,1) == ")")
  {
   token = token.Substring(4,token.Length()-5).Trim();
   token.Replace("\"","");
   token.Replace("'","");
   token.Replace("[","{");
   token.Replace("]","}");
  }
  if (token == "none") return "";
  return token;
 }

 static string ResourcePath(string key)
 {
  string path = NWM_ImageCatalog.Resolve(key);
  if (path == "") path = key;
  if (path.Length() < 20 || path.IndexOf("{") != 0 || path.Substring(17,1) != "}") return "";
  if (path.Contains(":") || path.Contains("..") || path.Contains("$")) return "";
  return path;
 }

 bool Load(Widget parent, NWM_Node node, string path, bool background)
 {
  if (path == source) return true;
  if (path == "")
  {
   if (clip) clip.RemoveFromHierarchy();
   source = "";
   nativeWidth = 0;
   nativeHeight = 0;
   picture = null;
   clip = null;
   return true;
  }
  array<string> parts = {};
  path.Split("#",parts,false);
  if (parts.IsEmpty() || parts.Count() > 2) return false;
  string resource = ResourcePath(parts[0]);
  if (resource == "") return false;
  string fragment;
  if (parts.Count() == 2) fragment = parts[1];
  bool atlas = resource.EndsWith(".imageset");
  if (atlas && fragment == "") return false;
  if (!atlas && !resource.EndsWith(".edds")) return false;

  WorkspaceWidget ws = GetGame().GetWorkspace();
  int flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR;
  int z = 2;
  if (background) z = 1;
  Widget holder = ws.CreateWidget(WidgetType.FrameWidgetTypeID,flags | WidgetFlags.CLIPCHILDREN,Color.White,z,parent);
  ImageWidget image = ImageWidget.Cast(ws.CreateWidget(WidgetType.ImageWidgetTypeID,flags | WidgetFlags.INHERIT_CLIPPING | WidgetFlags.STRETCH | WidgetFlags.BLEND,Color.White,0,holder));
  bool ok;
  if (atlas) ok = image.LoadImageFromSet(0,resource,fragment);
  else ok = image.LoadImageTexture(0,resource);
  if (ok)
  {
   image.SetImage(0);
   string fit = node.style.Get("object-fit");
   if (background) fit = node.style.Get("background-size");
   if (atlas) fragment = "";
   ok = Fit(holder,image,node.width*node.scale,node.height*node.scale,fragment,fit);
   if (ok) { regionName = fragment; sizing = fit; }
  }
  if (!ok)
  {
   holder.RemoveFromHierarchy();
   return false;
  }
  if (clip) clip.RemoveFromHierarchy();
  clip = holder;
  picture = image;
  source = path;
  return true;
 }

 protected bool Fit(Widget holder, ImageWidget image, float width, float height, string region, string fit)
 {
  int tw, th;
  image.GetImageSize(0,tw,th);
  if (tw <= 0 || th <= 0 || width <= 0 || height <= 0) return false;
  int x, y;
  int w = tw;
  int h = th;
  if (region != "")
  {
   array<string> coords = {};
   region.Split(",",coords,false);
   if (coords.Count() != 4) return false;
   foreach (string coord : coords)
   {
    int n = coord.ToInt();
    if (n < 0 || n.ToString() != coord) return false;
   }
   x = coords[0].ToInt();
   y = coords[1].ToInt();
   w = coords[2].ToInt();
   h = coords[3].ToInt();
   if (w < 1 || h < 1 || x > tw-w || y > th-h) return false;
  }
  float sx = width/w;
  float sy = height/h;
  if (fit == "cover") { sx = Math.Max(sx,sy); sy = sx; }
  if (fit == "contain") { sx = Math.Min(sx,sy); sy = sx; }
  float visibleW = Math.Min(width,w*sx);
  float visibleH = Math.Min(height,h*sy);
  FrameSlot.SetSize(holder,visibleW,visibleH);
  FrameSlot.SetPos(holder,(width-visibleW)/2,(height-visibleH)/2);
  FrameSlot.SetSize(image,tw*sx,th*sy);
  FrameSlot.SetPos(image,(visibleW-w*sx)/2-x*sx,(visibleH-h*sy)/2-y*sy);
  nativeWidth = w;
  nativeHeight = h;
  return true;
 }
}
