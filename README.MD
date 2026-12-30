# KB_FRMAC.SYS

A French Mac keyboard for MS-DOS: type what is printed on the keys of an Apple AZERTY keyboard, in an emulator such as UTM, QEMU or 86Box.

These files are not device drivers: they replace `KEYBOARD.SYS`, the data file read by the `KEYB` command of MS-DOS.

## Installation

| File | Use it when |
|---|---|
| `FRMAC.SYS` | The emulator swaps the `@ #` and `< >` keys, as European Macs do |
| `FRMACN.SYS` | It does not swap them |

If `@` and `<` are exchanged when you type, use the other file. Copy it to `C:\DOS`.

In `CONFIG.SYS`:

```
COUNTRY=033,850,C:\DOS\COUNTRY.SYS
DEVICEHIGH=C:\DOS\DISPLAY.SYS CON=(EGA,,1)
```

In `AUTOEXEC.BAT`, in place of the current `KEYB` line:

```
MODE CON CODEPAGE PREPARE=((850) C:\DOS\EGA.CPI)
MODE CON CODEPAGE SELECT=850
LH KEYB FR,,C:\DOS\FRMAC.SYS
```

If `KEYB` says that it cannot create its table in memory, remove `LH`.

If you use Karabiner-Elements, turn off any rule that turns the Mac keyboard into a PC one for the emulator, or keys will be converted twice.

## Keys

| Keys | Result |
|---|---|
| Alone, or with Shift | What is printed on the key |
| Caps Lock | Capitals, and É È Ç À Ù on the top row, as on a Mac |
| Right Option | `{ }` ë « ¡ Ç ¶ ø æ ê ® º î ƒ ¬ µ © ß ÷ |
| Shift + right Option | `[ ]` `\|` `\` » Ø Æ ¢ ¿ ± |
| Left Option | Alt, for menus |

Dead keys: `^`, `¨`, `` ` `` and, with right Option + N, `~`.

Characters missing from the code page, such as € or œ, cannot be typed. Code page 437 also works, with fewer accented capitals.

## Building

With MASM 6.0 and Microsoft C 6.0, in the source directory:

| Command | Effect |
|---|---|
| `NMK` | Builds everything |
| `NMK TEST` | Checks both files |
| `NMK INSTALL` | Checks both files, then copies them to `C:\DOS` |
| `NMK INSTALL DEST=D:\` | Copies them elsewhere |
| `NMK CLEAN` | Deletes what was built |

`NMAKE` works too, but leaves less memory for the compiler. Unlike `NMAKE`, `NMK` goes on after an error: read the end of its output. `NMK INSTALL` is safe either way, and copies nothing if a check fails.

| File | Contents |
|---|---|
| `FRMAC.ASM` | The keyboard: layout, dead keys, Shift and Option logic |
| `KEYBDEF.INC` | Macros that write the format expected by `KEYB` |
| `VERIF.C` | The checking program |
| `INSTALL.BAT` | Used by `NMK INSTALL` |

## Changing a key

Edit its line in `FRMAC.ASM`:

```asm
        beginKeys THIRD_SHIFT           ; right Option
        key     K_5, '{'
```

Then make the same change in the `layout[]` table of `VERIF.C`. That table is written separately on purpose: a slip in one of them shows up in `NMK TEST`.

## Checking

`VERIF` reads a file the way `KEYB` does, without installing it. It checks every length and address, runs the state logic for all 127 key codes in both code pages, and compares the result with the expected layout. The exit code is 0 if everything is right.

```
C:\>VERIF /T FRMAC.SYS          also shows the table of keys
C:\>VERIF /N FRMACN.SYS         for the version without the swap
```

## License

Derived from `KDFNOW.ASM` and `KDFFR189.ASM`, from the MS-DOS 4.0 sources, (c) Microsoft Corporation, MIT license.
