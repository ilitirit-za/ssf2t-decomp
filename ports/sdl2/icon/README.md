# The application's icon

| File | What |
|---|---|
| `ssf2t-logo-ii-512px.png` | The drawing itself, 512 x 512: the master the rest is made from |
| `ssf2t-logo-ii.svg` | The same drawing, the PNG inside an `<image>` (not vector: nothing scales past the master) |
| `ssf2t-logo-ii.ico` | For Windows: 256, 64, 32 and 16, in the executable's resources through `ssf2t.rc` |
| `ssf2t.bmp` | The window's icon, 128 x 128 with its alpha, beside the executable (SDL2 reads only BMP) |
| `hicolor/` | 16 to 256 for the desktops' icon theme, installed as `ssf2t.png` (the 512 master goes in as well) |
| `ssf2t.desktop` | The Linux launcher; its `Icon` and `StartupWMClass` are `ssf2t`, the name SDL gives the window |

The derived files come from the master:

```bash
magick ssf2t-logo-ii-512px.png -resize 128x128 BMP:ssf2t.bmp
for size in 16 32 48 64 128 256; do magick ssf2t-logo-ii-512px.png -resize ${size}x${size} hicolor/$size.png; done
```
