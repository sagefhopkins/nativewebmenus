# Native Web Menus

## Short description

Build native Arma Reforger interfaces with a compact HTML, CSS and JavaScript interpreter. Includes the Harbor dashboard demo.

## Description

Native Web Menus is a dependency for mod authors. Build menus with nested layouts, styled buttons, text, packaged textures, named sprites, custom polygon artwork and JavaScript click handlers. Connect your own Enforce code through named events and synchronous or deferred requests.

**Try Harbor**  
Enable the add-on and enter gameplay. Close the editor and other menus, then press F7. Choose a vehicle, accept a contract and complete the delivery to see a simulated wallet payment. Use Close or F7 to exit. The example resets when closed.

**For developers**  
Add NativeWebMenus as a project dependency using GUID `BC51783E9017C0D2`. Open a menu with `NWM_Menu.Open(markup, css, script)`. Each menu has independent state. The runtime supports a subset of JavaScript including arrays, objects, arrow functions, classes, named modules, promises and direct await statements.

**Compatibility**  
The demo uses keyboard and mouse. Players need no extra browser or JavaScript runtime. Web standards support is partial. There is no browser DOM, built-in fetch, remote script loader or custom web font loader. This add-on does not include a persistent economy, vehicles or a live backend.

## Initial release notes

- Native widget rendering with hover and selection states
- Image switching, background images and sprite-sheet cropping using native ImageWidgets. Remote images must be bundled before release.
- Per-menu scripting with named Enforce callbacks and deferred replies
- Harbor dashboard with eight sample contracts, four vehicle choices and a simulated transaction ledger
