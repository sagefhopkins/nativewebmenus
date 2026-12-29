# Native Web Menus

## Short description

Build native Arma Reforger interfaces with a compact HTML, CSS and JavaScript interpreter. Includes the Harbor dashboard demo.

## Description

Build and share your own menus in your Arma mods. Add Native Web Menus as a dependency (BC51783E9017C0D2) and call NWM_Menu.Open(markup, css, script). Includes native widgets, packaged images, sprite sheets, JavaScript events and Enforce callbacks. No external runtime required.

Open Harbor during gameplay with other menus closed. Press F7 or hold LB / L1 and tap D-pad Right. Navigate with the D-pad, left stick or arrows. Use A / Cross / Enter to select and B / Circle / Esc to go back or close. Mouse input is supported. Console hardware testing is pending. Supports a subset of web standards.

Guide and demo
https://sagefhopkins.github.io/nativewebmenus/Guide.html

APL-ND with additional permissions
You may adapt and share the included menu examples and artwork in your own noncommercial Arma content using the unchanged dependency. Credit Native Web Menus by sagefhopkins, retain notices, link to the terms and identify changes. No modified framework releases. Please contribute fixes upstream.

Terms and contribution permissions
https://github.com/sagefhopkins/nativewebmenus/blob/main/LICENSE

## 1.0.1 update notes (draft)

- Use the D-pad or left stick to navigate existing clickable elements. A / Cross selects and B / Circle goes back or closes.
- Open Harbor with LB / L1 + D-pad Right. F7, mouse, arrow keys, Enter and Escape are also supported.
- Added focus outlines, automatic input hints, developer-configurable shortcuts and scaling with TV margins.
- Tested in Reforger PC diagnostics and the browser preview with simulated inputs. Physical console validation is pending.

## 1.0.0 release notes

- Native widget rendering with hover and selection states
- Image switching, background images and sprite-sheet cropping using native ImageWidgets. Remote images must be bundled before release.
- Per-menu scripting with named Enforce callbacks and deferred replies
- Harbor dashboard with eight sample contracts, four vehicle choices and a simulated transaction ledger
