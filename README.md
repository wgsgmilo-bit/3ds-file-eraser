# 3DS File Eraser

Delete any file on your Nintendo 3DS SD card. One file at a time, with a warning.

> [!WARNING]
> **Make sure you're not deleting important files. It might mess up your Nintendo 3DS.**
>
> Deleted files do not go to a bin. Keep a copy of your SD card on a PC.

## Install

Main build: **FileEraser3DS.cia**

1. Open FBI on the 3DS, then `Remote Install` -> `Scan QR Code`.
2. Scan this code:

   ![CIA QR code](docs/qr-cia.png)

   Or type this address:

   ```
   https://github.com/wgsgmilo-bit/3ds-file-eraser/releases/latest/download/FileEraser3DS.cia
   ```

3. Pick `Install and delete CIA`.

Second build: **FileEraser3DS.3dsx**

1. Download `FileEraser3DS.3dsx` from the [releases page](https://github.com/wgsgmilo-bit/3ds-file-eraser/releases).
2. Copy it to `/3ds/` on the SD card.
3. Start it from the Homebrew Launcher.

The build is unsigned. Use a CFW that allows unsigned titles, such as Luma3DS.

## The warning

The app shows this warning every time it starts:

> Make sure you're not deleting important files. It might mess up your Nintendo 3DS.

Press **A** to agree, or **B** to quit. The warning also stays on the bottom screen while you browse.

## Use it

1. The list shows the folders and files in `sdmc:/`.
2. Press **A** on a folder to open it. Press **B** to go up.
3. Press **A** on a file to open the delete question.
4. Read the name. Press **Y** to delete. Press **B** to cancel.
5. A folder must be empty before you delete it.

| Button | Action |
|---|---|
| Up / Down | move one row |
| L / R | move one page |
| A | open a folder, or ask to delete a file |
| Y | delete, on the question screen |
| B | cancel, or go up one folder |
| X | reload the list |
| Start | quit |

## Red rows

These rows are red and marked `SYSTEM` when they are in the top folder:

- `Nintendo 3DS`: your installed games, updates, DLC and saves.
- `luma`: your CFW settings.
- `boot9strap`: the files that start your CFW.
- `Nintendo DSiWare`: your DSi games.
- any `.firm` file: the CFW boot file.

The app asks again before it deletes one of them.

## What it cannot do

- It reads and changes the SD card only. It cannot touch the 3DS system memory (NAND).
- It has no bin and no undo.
- It does not delete a folder that has files inside.

If you delete a system file by mistake, put your SD card in a PC and copy the file back from your backup.

## Build

You need devkitPro with devkitARM and libctru, plus `makerom`, `bannertool` and `smdhtool`.

```
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH=$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH
make            # FileEraser3DS.3dsx and FileEraser3DS.cia
make 3dsx       # Homebrew Launcher build only
make cia        # installable build only
```

The workflow builds the icon, the banner and the QR code with `tools/gen_gfx.py`. That needs Python 3 with `pillow` and `qrcode`.

Try the screens on a PC:

```
gcc -O2 -DERASER_ROOT='"/tmp/demo/"' -Isource -o build/preview \
    tools/preview.c source/app.c source/draw.c -lm
./build/preview out
```

`source/app.c` has no 3DS headers. `source/main.c` does the screens and the buttons. `source/draw.c` draws the pixels.

## Credits

- **wsgmilo-bit** - app and build: <https://github.com/wgsgmilo-bit>
- devkitPro and libctru - toolchain and 3DS library
- makerom by 3DSGuy, bannertool by Steveice10
- font8x8 by Daniel Hepper / Marcel Sondaar, public domain

Not affiliated with Nintendo. Nintendo 3DS is a trademark of its owner. This is a homebrew tool for your own console.
