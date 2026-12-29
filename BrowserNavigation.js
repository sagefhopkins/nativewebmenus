// Harbor preview mirrors the native menu's geometry and standard gamepad layout.
(() => {
  const panel = document.querySelector('main');
  const hint = document.getElementById('controls');
  let padMode = false, connected = false;
  const buttons = () => [...document.querySelectorAll('button')].filter(b => b.offsetWidth && !b.disabled);
  let current, held = '', next = 0, accept = false, back = false, shortcut = false;
  function pointer() {
    current?.classList.remove('focused');
    hint.hidden = true;
  }
  function focus(node, pad) {
    pointer();
    current = node;
    padMode = pad;
    if (!node) return;
    node.focus({preventScroll:true});
    node.classList.add('focused');
    hint.textContent = pad ? 'D-pad / Left stick   Move     A / Cross   Select     B / Circle   Back' : 'Arrow keys   Move     Enter   Select     Esc   Back';
    hint.hidden = false;
  }
  function move(dx,dy,pad) {
    const list = buttons();
    if (!list.includes(current)) return focus(list[0],pad);
    const from = current.getBoundingClientRect();
    let best = current, score = Infinity;
    for (const button of list) {
      const r = button.getBoundingClientRect();
      const x = (r.left+r.right-from.left-from.right)/2;
      const y = (r.top+r.bottom-from.top-from.bottom)/2;
      const along = x*dx+y*dy, across = Math.abs(x*dy-y*dx);
      if (along <= 0) continue;
      const cost = along+2*across+across*across/along;
      if (cost < score) { score = cost; best = button; }
    }
    focus(best,pad);
  }
  function select(pad) {
    if (!buttons().includes(current)) return focus(buttons()[0],pad);
    focus(current,pad);
    current.click();
  }
  function toggle() {
    if (panel.hidden) location.reload();
    else ui.close();
  }
  const arrows = {ArrowUp:[0,-1],ArrowDown:[0,1],ArrowLeft:[-1,0],ArrowRight:[1,0]};
  addEventListener('keydown', e => {
    if (e.key === 'Escape' || e.key === 'F7') {
      padMode = false;
      if (current && !hint.hidden) focus(current,false);
    }
    if (e.repeat && ['Enter','Escape','F7'].includes(e.key)) { e.preventDefault(); return; }
    if (e.altKey || e.ctrlKey || e.metaKey) return;
    if (e.key === 'Tab') { pointer(); return; }
    if (e.key in arrows) move(...arrows[e.key],false);
    else if (e.key === 'Enter' && !e.repeat) select(false);
    else if (e.key === 'Escape' && !panel.hidden && !e.repeat) harborBack();
    else if (e.key === 'F7' && !e.repeat) toggle();
    else return;
    e.preventDefault();
  });
  addEventListener('focusin', e => { if (e.target.matches('button')) current = e.target; });
  addEventListener('pointermove', e => {
    if (!e.movementX && !e.movementY) return;
    pointer();
    if (e.target.closest('button')) current = e.target.closest('button');
  });
  addEventListener('pointerdown',() => { padMode = false; pointer(); });
  new MutationObserver(() => { if (panel.hidden) focus(byId('reopen'),padMode); })
    .observe(panel,{attributes:true,attributeFilter:['hidden']});
  function poll(time) {
    requestAnimationFrame(poll);
    if (!document.hasFocus()) return;
    const p = Array.from(navigator.getGamepads() || []).find(g => g?.mapping === 'standard');
    if (!p) { connected = false; held = ''; accept = back = shortcut = false; return; }
    const down = i => !!p.buttons[i]?.pressed;
    const chord = down(4) && down(15);
    if (!connected) {
      connected = true;
      shortcut = chord;
      if (chord) held = 'ArrowRight';
    }
    const x = Number(down(15))-Number(down(14)) || p.axes[0] || 0;
    const y = Number(down(13))-Number(down(12)) || p.axes[1] || 0;
    let dir = '';
    if (Math.max(Math.abs(x),Math.abs(y)) >= .55)
      dir = Math.abs(x)>Math.abs(y) ? (x<0?'ArrowLeft':'ArrowRight') : (y<0?'ArrowUp':'ArrowDown');
    if (chord || down(0) || down(1) || dir) {
      if (!padMode && current && !hint.hidden) focus(current,true);
      padMode = true;
    }
    if (chord && !shortcut) toggle();
    else if (down(1) && !back && !panel.hidden) harborBack();
    else if (down(0) && !accept) select(true);
    else if (!chord && dir && (held !== dir || time >= next)) {
      move(...arrows[dir],true);
      next = time + (dir === held ? 150 : 380);
    }
    held = dir; accept = down(0); back = down(1); shortcut = chord;
  }
  if (navigator.getGamepads && window.isSecureContext) requestAnimationFrame(poll);
})();
