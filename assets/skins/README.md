# Skins

All skins share the same tracks. A skin supplies geometry and RGB24 palette colors. Regenerate the catalog with `python tools/compile_assets.py` after changes.

Classic and Amber use the selected smooth eye backend. The optional `pixel_size` field selects solid, opaque square cells with a size of 6–12 design units. Pixel uses 8, corresponding to 8 × 8 physical pixels on K151. The engine scales the cells to each face slot. Decorations use separate bitmap sprites with smaller cells for legibility. Omit the field for smooth rendering.
