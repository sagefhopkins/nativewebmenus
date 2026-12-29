# Native Web Menus test package

`NativeWebMenus.zip` contains the compiled addon for developer playtests. The three files under `NativeWebMenus/` are `addon.gproj`, `data.pak` and `resourceDatabase.rdb`.

When testing with a paired game build, use the commit recorded in the game's `deployment/pair.json` under `nwm`. The game package contains a manifest with a SHA-256 checksum for each file. The launcher checks these before starting Reforger.

Edit the sources in `../NativeWebMenus/` and rebuild the package through the paired build workflow. A source commit alone leaves the packaged addon unchanged.
