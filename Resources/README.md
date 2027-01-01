# PlayableUIKit artwork

Open [PlayableUIKit.blend](Icon/PlayableUIKit.blend) to edit the lighting, materials and individual parts. The red marks move with their fader caps. [PlayableUIKit.3mf](Icon/PlayableUIKit.3mf) opens in SolidCraft as 24 named meshes. The export uses a 100 mm plate width for convenience. Lighting and shaders stay in Blender.

## Update the artwork

1. Save a copy before making changes. In Blender, render and save the transparent 1024 px image as [the PNG master](Icon/PNG/PlayableUIKit-1024.png).
2. Run `Resources/Icon/export.sh` from the repository root with Blender and ImageMagick installed. It exports the saved scene to 3MF and derives the smaller PNGs from the master.
3. Run `node Resources/Hero/render.cjs` with Playwright and Chrome available to rebuild the [README banner](Hero/readme-banner.png). Its [source](Hero/banner.html) uses the same local [Gugi font](Fonts/Gugi-OFL.txt) as the documentation.

To regenerate the original scene from its dimensions, run `blender -b -t 2 --factory-startup --python-exit-code 1 -P Resources/Icon/render.py -- 1024 32`. This replaces the Blender file and master PNG, including any manual edits. Use a smaller size to render a preview without replacing either file.

## README badges

GitHub supplies the live status of Checks on main. The web build runs `Scripts/update/badges.sh` for the other badges. Run it directly after editing the version header or Package.swift to refresh just those SVGs.
