# Native Web Menus

[Live documentation](https://sagefhopkins.github.io/nativewebmenus/) · [Playground](https://sagefhopkins.github.io/nativewebmenus/Guide.html#playground) · [Harbor demo](https://sagefhopkins.github.io/nativewebmenus/Harbor.html)

Build interactive Arma Reforger menus with HTML, CSS and a JavaScript subset. The add-on parses your source in Enforce Script and draws native widgets. Players need the packaged add-on and its game dependency. There is no browser, Node service or DLL to install.

[Search the guide and try the playground](Guide.html) · [Open Harbor](Harbor.html) · [First menu](#your-first-menu) · [Workshop checklist](#workshop-release)

## Start here

**Release status.** [Workshop 1.0.0](https://reforger.armaplatform.com/workshop/BC51783E9017C0D2-NativeWebMenus) uses F7 and mouse input. [Controller and keyboard navigation](#controller-and-keyboard-controls) is available in the source build and browser demo for the upcoming 1.0.1 update.

| Goal | Start with |
| --- | --- |
| Try the sample without installing tools | Open [Harbor.html](Harbor.html) in a browser. Its delivery response is simulated. |
| Try the add-on in a game session | Close other menus in gameplay and press **F7**. In the 1.0.1 preview you can also hold **LB / L1** and tap **D-pad Right**. |
| Build menus for another mod | Add the project dependency and follow [Your first menu](#your-first-menu). |
| Work on the framework | Start with [Local development](#local-development) and run [Verification](#verification) before publishing. |

**What runs where** — Workbench packages Enforce code, native resources and embedded menu sources. At runtime the client creates a frame for each element, draws native backgrounds and labels, then runs the initialization script once. A click executes in that menu's own scope. Closing the menu discards local state. Save persistent changes through your game code.

## Local development

Use Windows, Steam, Arma Reforger and Arma Reforger Tools. Start Steam, open PowerShell in the repository root and run one command at a time. The scripts and HTML files live in the source distribution. Workshop players do not run them.

```powershell
.\WebMenus\Play.ps1 -Showcase
```

The showcase opens Harbor automatically on Everon. For a regular session run `.\WebMenus\Play.ps1`, leave the Game Master editor or deployment screen, then press **F7** or hold **LB / L1** and tap **D-pad Right**. For a different Steam library use `.\WebMenus\Play.ps1 -SteamCommon 'D:\SteamLibrary\steamapps\common'`.

| File | Purpose |
| --- | --- |
| [addon.gproj](NativeWebMenus/addon.gproj) | Open this project in Workbench. Its ID is `NativeWebMenus` and GUID is `BC51783E9017C0D2`. |
| [menu.html](example/menu.html) and [menu.css](example/menu.css) | Structure and styling |
| [menu.js](example/menu.js) and [fleet.js](example/fleet.js) | Entry script, vehicle data and driver state |
| [art.txt](example/art.txt) | Named polygons for the native canvas and browser preview |
| [Pack.ps1](Pack.ps1) | Regenerates `Example.c`, `Art.c` and `Harbor.html` from the sample |
| [Play.ps1](Play.ps1) | Packs the sample, rebuilds the Workbench resource database and launches a diagnostic client |

Edit the sources under `example/`. Running `.\WebMenus\Pack.ps1` overwrites generated files. Relaunch the client after a change. The browser template is specific to Harbor and its fleet module. The native module packer also includes other sibling JavaScript files. For PNG or JPEG changes, follow [Images and backgrounds](#images-and-backgrounds) before packing.

## Your first menu

Create a small counter in your own add-on. The example below is also available as a [complete Enforce class](examples/NWM_FirstMenu.c).

1. Add `"BC51783E9017C0D2"` to the existing `Dependencies` block of your project's `addon.gproj`. Keep the rest of your dependencies. Make the framework available to Workbench and reload your project.
2. Copy [NWM_FirstMenu.c](examples/NWM_FirstMenu.c) into your add-on's `Scripts/Game/` directory. It wraps the following three snippets into one client-side class. The demo shortcuts still open Harbor.
3. Call `NWM_FirstMenu.Open();` from an existing local player action when the workspace is ready and other menus are closed. The caller supplies the input binding. The function returns the menu, or null if opening fails.
4. Press **Add parcel** twice. The caption should read **Parcels 2**. Close and reopen the counter to verify that it resets to zero.

### Markup

Give the label an ID so the script can find it. Only leaf elements can receive clicks.

```html
<main>
  <h2 id="count">Parcels 0</h2>
  <button onclick="add()">Add parcel</button>
  <button id="exit" onclick="ui.close()">Close</button>
</main>
```

### Styles

The buttons fill the available width. Centering and bold weight are applied to each button.

```css
main { width: 360px; padding: 24px; gap: 12px; background-color: #f4f7f7; color: #123d3b; border-radius: 18px; }
h2 { font-size: 24px; font-weight: 700; }
button { height: 46px; font-weight: 700; text-align: center; border-radius: 10px; background-color: #10675c; color: #ffffff; --hover: #094e47; }
#exit { background-color: #deeeea; color: #123d3b; --hover: #c8e8df; }
```

### Logic

Declare persistent variables once in the initialization script. Click handlers reuse the same scope.

```js
let parcels = 0;
function add() {
  parcels = parcels + 1;
  ui.setText("count", "Parcels " + parcels);
}
```

In [the interactive guide](Guide.html#playground), edit these snippets and press **Run**. The playground uses browser JavaScript. Verify game compatibility with the native interpreter before shipping.

## Harbor walkthrough

[Try the dashboard](Harbor.html) or launch the showcase. All players, contracts, vehicles and amounts are sample data.

1. Open **Garage**, select **View** beside Flatbed and choose **Use this vehicle**. The vehicle summary changes.
2. Open **Contracts**, choose **Next four**, then **View** beside Relief packages. Check the distance and $940 payout.
3. Choose **Accept contract**, then **Complete delivery**. The wallet should move from $8,420 to $9,360. Relief packages appears first in the ledger.
4. Try **Oldest first** in Wallet, then return to Overview. Close the menu to clear the simulation.

The sample does not spawn vehicles, perform server transactions or connect to a database. [Demo.c](NativeWebMenus/Scripts/Game/NWM/Demo.c) returns a local acknowledgment. Follow the call from `act()` through `settle()` in [menu.js](example/menu.js) to `Driver.finish()` in [fleet.js](example/fleet.js).

## Controller and keyboard controls

These controls apply to the 1.0.1 preview. Workshop 1.0.0 players should use F7 and the mouse.

| Action | Xbox | PlayStation | Keyboard |
| --- | --- | --- | --- |
| Open Harbor during gameplay | Hold LB, tap D-pad Right | Hold L1, tap D-pad Right | F7 |
| Move focus | D-pad or left stick | D-pad or left stick | Arrow keys |
| Select | A | Cross | Enter |
| Back | B | Circle | Escape |

Start with other menus closed. Release the opening chord before navigating. Harbor goes back to Overview from Contracts, Garage or Wallet. Back on Overview closes Harbor. A custom menu closes on Back by default. Use the on-screen Close button to leave Harbor from any page.

The **amber outline** marks what Select will activate. The filled tab or row shows the current selection. With no focus yet, the first navigation input focuses the first available control. Hold a direction to repeat after 380 ms, then every 150 ms. The stick threshold is 55% on the dominant axis. Moving the mouse switches to pointer interaction. Navigation restores the focus indicator and input hints.

**Try a delivery.** Move across the header to Garage and select it. Move down past the filter to the second View button, select the flatbed, then move right and choose Use this vehicle. Open Contracts, choose a route, accept and complete it. Check the payment in Wallet. Press Back twice to return home and close.

**Browser preview.** Open [Harbor](Harbor.html) in a focused tab. Use the arrows and Enter or connect a standard-mapped gamepad and press a button. Gamepad access depends on browser support and a secure origin such as GitHub Pages or localhost. The preview starts open. The shortcut toggles the demo and reopening resets it. The guide playground runs snippets separately.

### Integrate a custom menu

Every visible, enabled element with an `onclick` handler is a navigation target. The framework ranks targets by distance and alignment in the requested direction. Use the same handler for clicks and Select. Keep controls separated and check that every action can be reached. To change the inner outline color set `--focus: #42d8cf;` on a button.

```c
NWM_Menu menu = NWM_Menu.Open(markup, css, script);
if (menu) menu.navigation.backScript = "goBack()";
```

Define `goBack()` in your menu script to handle subpages and call `ui.close()` at the top level. Omit the assignment for a single-page menu. To set initial focus after opening, call `menu.navigation.Focus(menu.document.ids.Get("start").view)` with an existing clickable ID.

**Custom shortcuts.** Bind your own button and optional modifier in your add-on's input context. Poll the helper once per local gameplay update, with a player present. Replace these sample action names with your own. Keep the returned menu reference if your integration needs it.

```c
if (!GetGame().GetMenuManager().GetTopMenu() &&
    NWM_Navigation.Shortcut("Parcel_Context", "Parcel_Open", "Parcel_Modifier"))
{
 NWM_FirstMenu.Open();
}
```

Omit the third argument for a single button. The helper activates the named context and checks for a fresh button press while the modifier is held. See [input bindings](NativeWebMenus/Configs/System/chimeraInputCommon.conf) and [Harbor's opener](NativeWebMenus/Scripts/Game/NWM/Demo.c). The shipped demo uses `NWM_Modifier` and `NWM_Shortcut`. Choose a different combination for your own mod. These are author-configured bindings. There is no in-menu remapping screen.

**TV layout.** The native renderer centers the root and scales it down to leave at least 5% on each edge, reserving room for hints. Text, images, artwork, widgets and hit areas scale together. Keep children within the declared root dimensions. Use large type and test at your target viewing distance.

**Verification scope.** PC diagnostics exercise the bindings, spatial focus, selection, Back and scaling. Xbox Series X|S and PS5 hardware, physical controllers and conflicts with gameplay bindings still need playtesting.

## HTML and events

| Source | Native behavior |
| --- | --- |
| `main`, `section`, `header`, `div`, `aside` | Containers with children use a frame and stack their children. |
| `h1`, `p`, `span`, `strong` | A leaf displays one plain-text caption. Set size and weight explicitly. |
| `button` or another leaf with `onclick` | The handler runs on left-button release after a press. Leaving the element cancels the press. |
| `id="total"` | Unique, case-sensitive lookup key for scripts and ID selectors |
| `class="row stat"` | Space-separated names, matched separately by class selectors |
| `onclick="buy('van')"` | Use double quotes outside and single quotes for strings inside. Move comparisons containing angle brackets into a named function. |

Tags act as selector names. There are no built-in browser controls, links or default heading styles. Use one root, matching closing tags and the attributes above. Images also accept `src` and `alt`. Keep text inside leaves. Mixed text and child nodes, HTML comments, entities, self-closing tags other than `img`, inline styles and script tags are unsupported. The parser accepts up to 24 nested levels and 256 paired elements.

## CSS reference

Use one selector per rule. IDs outrank classes, which outrank tag names. Later rules win at equal priority. Only color and font size inherit. Use integer design units, optionally followed by `px`. The game scales them with the interface.

| Property | Accepted values and behavior |
| --- | --- |
| `width`, `height` | Positive integers including padding. Root width defaults to 560. Children default to the inner parent width. Height defaults to content. |
| `padding`, `gap` | One integer each. Padding applies to all sides. Gap separates siblings. |
| `flex-direction` | Defaults to a column. Use `row` and set explicit child widths. The native renderer ignores `display`. |
| `color`, `background-color` | Six-digit hex such as `#10675c`. Omit the background for transparency. |
| `font-size`, `font-weight` | Default size 18. Weight `700` selects bundled Roboto Bold. Other weights use Roboto Regular. |
| `text-align` | Left by default. `center` centers a leaf caption. |
| `border-radius` | Integer corner radius limited to half the shorter side |
| `--hover`, `--active` | Six-digit hex background colors. Set a base background on the clickable leaf. Active takes priority over hover. |
| `background-image`, `background-size`, `object-fit` | [Packaged images](#images-and-backgrounds), centered cover or contain, or stretch to fill |
| `--art` | A named image from the generated polygon catalog, for example `--art: coast`. Each art line contains a name, six hex digits without a hash and x/y pairs. |

For a 360-unit row with 20 units of padding and a 12-unit gap, two 154-unit children fit exactly. Text changes do not reflow the layout. Allow room for the longest label. Unsupported properties are ignored. There is no automatic wrapping, scrolling, percentage sizing, media query support, grid or general flexbox layout.

## Images and backgrounds

Harbor's logo is a PNG, the coastline is a CSS background, and Garage switches between four crops of a single JPEG. Try [Harbor](Harbor.html) → **Garage** → **View** on different vehicles, then return to Overview. The game uses Workbench textures. The browser demo embeds all three source images and makes no remote image requests.

### Import a local image

1. Put a PNG, JPG or JPEG in `example/images/`. Use a unique filename stem made of letters, digits, underscores and hyphens. Keep each side at or below 4096 pixels. Use PNG for transparency.
2. From PowerShell 7 on Windows run the following commands from the repository root. For another Steam library pass `-SteamCommon` to the importer and launcher.
3. Reference the original filename as `images/name.png` in the menu. Use exact casing. Give each image a width and height in CSS. The native layout does not derive its size from the texture.

```powershell
.\WebMenus\Import-Images.ps1
.\WebMenus\Pack.ps1
.\WebMenus\Play.ps1 -Showcase
```

[Import-Images.ps1](Import-Images.ps1) stages a Workbench plugin outside the shipping project. It converts JPEGs to PNG for import, registers UI textures and preserves existing GUIDs when rebuilding. The plugin runs once per source image. Pack.ps1 reads the generated metadata and creates [ImageCatalog.c](NativeWebMenus/Scripts/Game/NWM/ImageCatalog.c). Commit the source files, catalog.json, the generated texture sources, EDDS files, metadata and catalog together. If an asset is retired, check for references and remove obsolete generated files manually. These are authoring steps. Players only install the packaged add-on.

### Markup and styling

```html
<section class="banner">
  <img id="brand" src="images/logo.png" alt="Harbor">
  <h2>Harbor dispatch</h2>
</section>
```

```css
.banner { width: 548px; height: 110px; padding: 12px; background-image: url("images/coast.png"); background-size: cover; }
#brand { width: 40px; height: 40px; object-fit: contain; }
```

- `img` is a void element. Use `<img ...>` or `<img ... />` without a closing tag. The optional `alt` caption appears when no image is available. A missing replacement keeps the last good texture.
- `object-fit` sizes the foreground. `background-size` sizes the CSS background. Both support centered `cover` (crop edges), `contain` (show the full image) and `fill` (stretch, the default). Cropping is rectangular. Radius rounds the color fill only. Bake transparent corners into the PNG if needed.
- `ui.setImage(id, path)` targets an image. `ui.setBackgroundImage(id, path)` works on any mounted element. Pass an empty string to clear a layer. A failed load returns false. A missing ID raises a script error. Click handlers still belong to the element.
- Mods that depend on the framework can reference their own imported resources directly using the full Workbench resource name. This avoids editing the framework's catalog. Keep the supplying add-on in the dependency list.

### Vehicle sprites

In the [playground](Guide.html#playground) choose **Vehicle images**. This example cycles through four frames of [fleet.jpg](example/images/fleet.jpg). The suffix is `#x,y,width,height` in **source pixels** measured from the upper left of the imported texture. Use nonnegative integer offsets and positive dimensions entirely inside the texture.

```html
<main>
  <img id="van" alt="Fleet">
  <button onclick="nextVehicle()">Next vehicle</button>
</main>
```

```css
main { width: 312px; padding: 12px; gap: 12px; background-color: #d4eeed; border-radius: 12px; }
#van { width: 288px; height: 72px; object-fit: contain; }
button { height: 44px; text-align: center; background-color: #10675c; color: #ffffff; border-radius: 8px; }
```

```js
let frame = 0;
function nextVehicle() {
  ui.setImage("van", "images/fleet.jpg#0," + frame * 256 + ",1024,256");
  frame = frame + 1;
  if (frame === 4) { frame = 0; }
}
nextVehicle();
```

The playground supports the bundled logo, coast and fleet through the two image methods. Its sandbox blocks external image requests. Use the game to test Workbench resource names, native image sets and the exact visual result.

### Reforger resources and image sets

Use an EDDS resource directly or append a named entry to an image set. The runtime calls [ImageWidget.LoadImageTexture or LoadImageFromSet](https://community.bistudio.com/wikidata/external-data/arma-reforger/EnfusionScriptAPIPublic/interfaceImageWidget.html). These two base-game references were tested on PC.

```html
<img class="icon" src="{3262679C50EF4F01}UI/Textures/Icons/icons_wrapperUI.imageset#check" alt="OK">
```

```js
ui.setImage("van", "{390AC136295B0088}UI/Imagesets/Commanding/Commanding_Icons-100_atlas.edds");
```

For a new asset in Workbench, see [Bohemia's texture import guide](https://community.bistudio.com/wiki/Arma_Reforger%3ATextures). Copy the actual resource name including braces. An image-set fragment selects a named entry. A texture fragment selects a pixel rectangle.

### Remote sources

**URLs are supported at build time only.** Use [Get-RemoteImage.ps1](Get-RemoteImage.ps1) for a trusted image you have permission to redistribute. Provide the expected SHA-256 from the asset owner. The tool requires HTTPS, rejects redirects and files above 8 MiB, verifies the content and refuses to overwrite an existing file. Use a new name, then run the normal import and packaging commands. Changes on the source server require a new build.

```powershell
# Supply a trusted URL and the expected hash before running.
.\WebMenus\Get-RemoteImage.ps1 -Uri $imageUrl -Name "poster.jpg" -Sha256 $expectedHash
.\WebMenus\Import-Images.ps1
.\WebMenus\Pack.ps1
```

Reference `images/poster.jpg` in the menu. No URL or access token is needed on the client. The diagnostic client loaded a local JPEG and EDDS with local-storage mode but rejected raw PNG. The installed engine marked RestContext.FILE unsupported and documented BackendApi.OnDownloadFile as Workbench-only. This release deliberately rejects direct HTTP(S) and profile paths. For a live selection, have an Enforce handler return a packaged image key.

## Compatibility

| Capability | In-game status |
| --- | --- |
| Native frames, text, polygon art and mouse interaction | Implemented |
| Named imports, classes, promises and async functions | Subset described below |
| Client-to-Enforce calls | Implemented through registered handlers |
| PNG/JPEG source imports, EDDS, named sprites and sprite crops | Implemented. Remote sources must be imported before packaging. |
| HTTP, `fetch()`, JSON parsing and custom web fonts | No built-in script API. The sample uses game fonts and local replies. |
| Browser DOM, JavaScript timers and remote scripts | Unsupported |
| Console and controller navigation | Framework navigation implemented. [Controls and testing scope](#controller-and-keyboard-controls). |

## Enforce integration

Add NativeWebMenus (`BC51783E9017C0D2`) as a dependency. On the client, call this from a UI action when the workspace is ready.

```c
NWM_Menu menu = NWM_Menu.Open(markup, css, script);
if (menu) menu.actions.onNative.Insert(OnNative);
```

Supply raw strings at runtime. The optional third argument runs once after widgets mount. To call custom handlers during initialization, open with two arguments, register the handlers, then call `menu.actions.Run(menu.document, script)`. On failure read `menu.actions.lastError`. See [Demo.c](NativeWebMenus/Scripts/Game/NWM/Demo.c). Keep the input configuration and menu preset for framework navigation. Use a separate input context in your own add-on.

## JavaScript API

This separate example expects a label with `id="role"`, a label with `id="task"` and a button with `onclick="confirmRole()"`. Each menu has independent state. This example uses a custom Enforce handler and reads its reply synchronously.

```js
function confirmRole() {
  const role = ui.getText("role");
  const message = game.call("preview", role);
  ui.setText("task", message);
}
```

```c
void OnNative(NWM_NativeCall request, NWM_Document doc)
{
 if (request.name == "preview" && request.args.Count() == 1)
  request.Reply("Selected " + request.args[0]);
}
```

| Script function | Effect |
| --- | --- |
| `ui.getText(id)`, `ui.setText(id, text)` | Read a caption or update a leaf widget |
| `ui.setImage(id, path)`, `ui.setBackgroundImage(id, path)` | Replace a mounted image or background and return success. An empty path clears it. |
| `ui.active(id, flag)` | Toggle the selected background of a mounted button using its `--active` color |
| `ui.close()` | Close the menu and stop execution |
| `game.getPlayerId()` | Read the local controller ID, or -1 if unavailable |
| `game.emit(name)` | Notify `actions.onEvent` listeners with the name and document |
| `game.call(name, ...args)` | Send string arguments to `actions.onNative` and require a string reply |
| `game.callAsync(name, ...args)` | Return a promise for an immediate or deferred native string reply |

For a one-way event, insert a callback with the signature `void OnMenuEvent(string name, NWM_Document doc)` into `menu.actions.onEvent`. Enforce can update a caption directly with `menu.actions.SetText(menu.document, "task", "Ready")`.

Expose only explicitly checked operations. A script cannot look up arbitrary engine methods. Use trusted menu sources and validate gameplay requests on the server. A synchronous reply cannot wait for a server round trip. Use a deferred request for that case.

## Deferred replies and promises

```js
const teams = [{name: "Medical", open: true}, {name: "Rescue", open: false}];
const available = teams.filter(team => team.open).map(team => team.name);
const preview = index => {
  const role = available[index];
  game.callAsync("preview", role)
    .then(message => ui.setText("task", role + " / " + message))
    .catch(reason => ui.setText("task", reason));
};
```

Call `preview(0)` from a button. The example above works with the synchronous preview handler in Demo.c. To reply later, register a handler like this on the menu's `onNative` invoker.

```c
void OnNative(NWM_NativeCall request, NWM_Document doc)
{
 if (request.name != "preview" || request.args.Count() != 1) return;
 if (request.Defer())
  GetGame().GetCallqueue().CallLater(FinishPreview,100,false,request);
}

void FinishPreview(NWM_NativeCall request)
{
 request.Reply("Preview ready for "+request.args[0]);
}
```

Call `request.Reject(reason)` on failure. The first reply wins. An unhandled call rejects automatically. Deferred requests have no automatic timeout, so always finish them. Closing the menu discards pending callbacks and ignores late replies. Any underlying server work continues independently.

- Dense arrays support indexed reads and writes, append at length, `length`, `push`, `pop`, `join`, `map`, `filter` and `forEach`. Iteration callbacks receive the element, index and array.
- Plain objects support explicit key/value pairs, nested values, dot and bracket reads and writes. Use strings or numbers at the native boundary. The bridge does not serialize collections.
- Arrows capture lexical variables. Use `x => x + 1`, `(x, y) => { return x + y; }` or `() => ({ready: true})`.
- `new Promise((resolve, reject) => { ... })` runs the executor immediately. `Promise.resolve`, `Promise.reject`, `.then(success, failure)` and `.catch(failure)` support chaining and returned promises. Handlers run through the game call queue after the current script. This timing differs from browser microtasks.

The interpreter supports initialized `let` and `const`, assignment statements, top-level named functions, parameters, return, braced if/else and while, quoted strings, integer literals, booleans, arithmetic, concatenation, comparisons, strict equality and short-circuit logic. Use semicolons between statements and `//` for comments. Legacy `setText`, `emit` and `close` remain available.

## Async functions, classes and modules

- Use `async function`, async instance methods, or async arrows. In an async body use a direct statement such as `const result = await game.callAsync("delivery", name);` or `return await task;`. Up to 24 awaits per body are converted into promise continuations. For awaits inside loops, branches or larger expressions, move the operation to a separate async function and call it from a direct statement. Catch rejections with `.catch()` on the returned promise.
- `Promise.all([a, b])` accepts a dense array of promises or plain values. Results retain input order and the first rejection rejects the group.
- Classes support constructors, `new`, instance methods and instance fields assigned through `this`. Methods are bound per instance. There are no prototypes, inheritance or static methods.
- Place sibling JavaScript files in `example/` and use named imports such as `import { Driver as Player } from './fleet.js';`. Pack.ps1 bundles these files alongside menu.js. The interpreter loads each requested module once per menu in its own scope. Export constants, functions and classes. Import paths match bundled names exactly. No default imports, circular dependencies, remote scripts or dynamic imports are supported. The maximum dependency depth is 16.

This is a JavaScript subset. Numeric operations use Enforce floats and division by zero fails. There is no finally, browser DOM or JavaScript timer API. Each source is capped at 32,768 bytes and 4,096 tokens. Execution stops after 2,048 syntax node evaluations or 48 nested evaluations per invocation. Earlier changes persist on error. Each menu allows up to 1,024 heap entries, 256 elements per collection, 64 outstanding native requests and 256 queued reactions. Each queue drain shares an evaluation budget and drops excess jobs.

## Integration recipes

These snippets assume that your menu defines labels with IDs `summary` and `status` and registers any named Enforce operations. They illustrate how to extend the framework. No live inventory or banking backend ships with Harbor.

### Inventory

Compute a visible total from local items. For a real inventory, obtain the quantities from your game code.

```js
const cargo = [{name: "Crate", qty: 2}, {name: "Parcel", qty: 4}];
let total = 0;
cargo.forEach(item => { total = total + item.qty; });
ui.setText("summary", "Items " + total);
```

### Banking

Bind a refresh button to `refresh()`. A native handler for `balance` must provide a display string. If there is no handler, the error path updates the status.

```js
function refresh() {
  game.callAsync("balance")
    .then(amount => ui.setText("status", amount))
    .catch(reason => ui.setText("status", "Balance unavailable"));
}
```

### Vehicle dealership

Pass a vehicle ID to a registered operation. The server should determine eligibility, price and ownership from its own state. Never treat client wallet values or displayed prices as authorization.

```js
function requestQuote() {
  game.callAsync("vehicleQuote", "flatbed")
    .then(quote => ui.setText("summary", quote))
    .catch(reason => ui.setText("status", "Quote unavailable"));
}
```

## Verification

Run this from the repository root with the test client closed.

```powershell
.\WebMenus\Play.ps1 -Smoke
```

The launcher stages a separate diagnostic build, checks the guide's example, parser, native widgets, event dispatch, async behavior and Harbor payout, then stops only its own test process. Read the latest `console.log` under `.local/NWMtest/client/logs`. Showcase logs are under `.local/HarborDemo/client/logs`.

Run `python tests/browser_navigation.py` from the repository root with Python Playwright and Microsoft Edge to check the offline guide and Harbor using a simulated standard gamepad and keyboard.

Before a release, manually exercise the controller shortcut, D-pad and stick repeat, device switching, Select, Back, F7, hover, press-and-drag cancellation, close and reopen, and text fit at multiple resolutions. Test one consuming add-on against the packaged dependency. The browser preview cannot verify engine input, native fonts or Workshop packaging.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| F7 does nothing | Confirm the demo is enabled, close other menus and leave the editor. Look for conflicting F7 bindings in other mods. |
| Menu preset missing | Rebuild the resource database with Play.ps1. Verify the menu preset, layout and their metadata files are present. |
| Blank or stale image | Check filename case, the GUID, source bounds and the dimensions. Run Import-Images.ps1 then Pack.ps1. Review `.local/NWMImport/wb/logs` for conversion errors. |
| Invalid menu source | Check one root, balanced tags, double-quoted attributes, duplicate IDs and CSS braces. Reduce to the counter example. |
| Script failed or Click failed | Check the game log for `[NWM]` and inspect `actions.lastError` after a failed Run. Token numbers refer to parsed tokens, not line numbers. |
| Unknown text element | Check casing and ensure the target ID belongs to a leaf. |
| Missing or cyclic module | Check exact sibling names, remove dependency cycles and run Pack.ps1 again. |
| Unregistered native call | Register the callback before invoking it. For startup calls use the two-step initialization above. |
| A promise never finishes | Check every deferred path calls Reply or Reject. Menu close discards pending callbacks. |
| Script execution limit | Split large handlers, bound loops and reduce repeated rendering. Earlier side effects persist. |
| Browser and game differ | Check the compatibility table. Browser CSS and JavaScript support exceed the game subset. |

## Menu rights and contributions

Create and publish menus in your own Arma add-on with Native Web Menus as an unchanged dependency. Your original menu code and artwork remain yours. You can also adapt Harbor or the tutorial examples for noncommercial Arma use. Credit Native Web Menus by sagefhopkins, retain notices, link to the [project terms](https://github.com/sagefhopkins/nativewebmenus/blob/main/LICENSE) and describe your changes.

For example, a garage add-on can replace Harbor's vehicle art and connect its buttons to a server. A separate release of a modified interpreter is outside the permission. [APL-ND](https://www.bohemia.net/en/licenses/arma-public-license-nd) permits private modifications for noncommercial Arma use.

Please [open an issue](https://github.com/sagefhopkins/nativewebmenus/issues) or submit a pull request for framework improvements. The contribution permission covers development forks for that purpose. Include a minimal example and verification results. Read the [license and additional permissions](LICENSE) before submitting.

## Workshop release

**Release scope.** The publishable project is [NativeWebMenus/addon.gproj](NativeWebMenus/addon.gproj). The repository, preview site, tests, launchers and local profiles stay outside the shipping folder. The included demo adds F7 and LB / L1 + D-pad Right. Keep it enabled for Harbor. Removing it changes the player instructions and requires retesting.

1. **Prepare the build.** Run Pack.ps1, then the verification steps above. Check that the project GUID is `BC51783E9017C0D2` and that test-only scripts were not copied into `NativeWebMenus/`.
2. **Prepare the listing.** Review the [Workshop copy](WORKSHOP.md). Use APL-ND and retain the menu and contribution permissions in the listing. Verify the release version and visibility. Use actual in-game captures for the preview and screenshots. Keep each JPG or PNG at or below 2 MB. If using a custom license include its full text in `license.txt` at the add-on root.
3. **Review in Workbench.** Open this project, link the publishing account and choose **File → Publish to Workshop**. Verify the author, description, dependencies, images, license and release notes. Stop before submitting until the owner approves publication.
4. **After publication.** Verify the installed Workshop build with the local source copy disabled. Confirm the GUID resolves as a dependency and the advertised controls work. Record the listing URL and release version in the source documentation.

See Bohemia's [Mod Publishing Process](https://community.bistudio.com/wiki/Arma_Reforger%3APublishing_Process) for the current Workbench submission and update steps.

## Maintaining the guide

[BrowserNavigation.js](BrowserNavigation.js) supplies the preview controls. Run Pack.ps1 after editing them. Edit [README.md](README.md) and [Guide.template.html](Guide.template.html). [BrowserImages.js](BrowserImages.js) supplies the browser image methods for both the guide and Harbor. Run `.\WebMenus\Build-Docs.ps1` with PowerShell 7 to regenerate Guide.html and the downloadable first-menu class. The first HTML, CSS and JavaScript code blocks under Your first menu are the tutorial source. Ship the source folder alongside the guide if readers need the linked project files. The add-on itself has no documentation build dependency.
