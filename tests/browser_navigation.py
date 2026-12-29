"""Run with Python Playwright and Microsoft Edge. No physical gamepad required."""
from playwright.sync_api import sync_playwright
from pathlib import Path
base = Path(__file__).resolve().parents[1].as_uri() + '/'
with sync_playwright() as p:
    b = p.chromium.launch(channel='msedge')
    page = b.new_page(viewport={'width': 1280, 'height': 800})
    page.set_default_timeout(2500)
    errors = []
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.add_init_script("window.pad={mapping:'standard',buttons:Array.from({length:16},()=>({pressed:false})),axes:[0,0]};Object.defineProperty(navigator,'getGamepads',{value:()=>[window.pad]})")
    page.goto(base + 'Harbor.html')

    def button(i):
        for v in [True, False]:
            page.evaluate('([i,v])=>pad.buttons[i].pressed=v', [i, v])
            page.evaluate('new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve(true))))')

    def focus(id):
        val = page.evaluate('document.activeElement.id')
        assert val == id, (val, id, errors)
    button(15)
    focus('nav0')
    button(15)
    focus('nav1')
    page.evaluate('pad.axes[0]=0.9')
    page.wait_for_timeout(140)
    page.evaluate('pad.axes[0]=0')
    focus('nav2')
    button(0)
    assert page.locator('#listTitle').inner_text() == 'Your vehicles'
    for n in ['filter', 'pick0', 'pick1']:
        button(13)
        focus(n)
    button(0)
    button(15)
    focus('action')
    button(0)
    assert page.locator('#metric3').inner_text() == 'Flatbed'
    page.locator('#nav1').click()
    assert page.locator('#controls').is_hidden()
    page.keyboard.press('ArrowRight')
    focus('nav2')
    page.keyboard.press('Enter')
    assert page.locator('#listTitle').inner_text() == 'Your vehicles'
    button(1)
    assert 'D-pad' in page.locator('#controls').inner_text()
    assert page.locator('#listTitle').inner_text() == 'Available contracts'
    button(1)
    focus('reopen')
    with page.expect_navigation():
        page.evaluate('pad.buttons[0].pressed=true')
    page.wait_for_selector('#nav0')
    page.evaluate('pad.buttons[4].pressed=true')
    button(15)
    focus('reopen')
    page.goto(base + 'Guide.html#controller-and-keyboard-controls')
    page.locator('#controller-and-keyboard-controls').wait_for()
    print('Harbor browser keyboard, simulated pad, stick, flatbed, Back, shortcut & guide PASS', errors)
    assert not errors
    b.close()
