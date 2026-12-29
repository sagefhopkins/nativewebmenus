const byId = id => document.getElementById(id);
const assets = @@IMAGES@@;
const sprites = new Map();
const imageMethods = {
  setBackgroundImage(id,path) {
    if (path && !Object.hasOwn(assets,path)) return false;
    byId(id).style.backgroundImage = path ? 'url("'+assets[path]+'")' : 'none';
    return true;
  },
  setImage(id,path) {
    const node=byId(id);
    node.dataset.image=path;
    if (!path) {node.removeAttribute('src');node.style.visibility='hidden';return true}
    const [key,fragment]=path.split('#');
    if (!Object.hasOwn(assets,key)) return false;
    const show=src=>{if(node.dataset.image===path){node.src=src;node.style.visibility='visible'}};
    if (!fragment) show(assets[key]);
    else if (sprites.has(path)) show(sprites.get(path));
    else {
      const [x,y,w,h]=fragment.split(',').map(Number);
      if (![x,y,w,h].every(Number.isSafeInteger)||x<0||y<0||w<=0||h<=0) return false;
      const img=new Image();
      img.onload=()=>{
        if (x<0||y<0||w<=0||h<=0||x+w>img.width||y+h>img.height) return;
        const c=document.createElement('canvas'); c.width=w;c.height=h;
        c.getContext('2d').drawImage(img,x,y,w,h,0,0,w,h);
        const src=c.toDataURL();sprites.set(path,src);show(src);
      };
      img.src=assets[key];
    }
    return true;
  },
};
