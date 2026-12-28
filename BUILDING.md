Steps for Building TWDSASMULTI

Most people don't need this page. To play, get the Setup from https://github.com/DroopyDude/TWDSASMULTI/releases.

What is in here
- "Native" is the code of the mod (C)
- "Content" holds the blueprints, menus and models (Unreal Engine 4.27)
- "Blender" holds the custom models as ".blend" files, with their textures inside
- "Setup" holds the installer and the packing script

What you need
- MinGW-w64 ("x86_64-w64-mingw32-gcc")
- The Epic Online Services C SDK, from the Epic developer portal
- Unreal Engine 4.27.2
- NSIS 3
- Your own Epic Online Services product and client, if you want your own servers

The code
1. Copy the SDK's "Include" files into "Native/eos".
2. If you use your own Epic product, put your own IDs in "Native/eos.c".
3. Run "Native/build.sh". You get "XINPUT1_3.dll".

The blueprints
1. Make an Unreal project called "TWD" and copy the folders from "Content" into its Content folder.
2. The blueprints point at things that belong to the game. Those are not in here, because they belong to Skydance Interactive. You need empty stand-ins with the same names and folders.
3. Cook for Windows and pack the "TWDMP" folder into "TWDMP_P.pak".

These parts of the released pak are left out, because they are based on the game's own files: the avatar pictures, the walkie-talkie texture, the knife item and Mama's letter.

The Setup
- Setup has no mod files inside. It downloads "version.txt" and the mod zip from the "Latest" release and checks them before it installs anything.

1. Copy "License.txt" to "Setup/LICENSE.txt" and to "Setup/LICENSE".
2. If you share your own version, change "LATEST" in "setup.nsi" to your own releases page.
3. Run "makensis setup.nsi".

The release files
1. Make a folder called "Setup/files" with "TWDMP_P.pak", "XINPUT1_3.dll" and "EOSSDK-Win64-Shipping.dll".
2. Put your Epic client secret in "Setup/epic_key.txt". Never upload that file.
3. Run "Make_Release.ps1". It makes both zips and "version.txt" in your Downloads folder.
4. Upload the mod zip and "version.txt" to the release tagged "Latest", and the Setup zip to the one tagged "Setup".