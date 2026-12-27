Left stick tank controls for the Onimusha games on PC. The games only do tank controls on the d-pad, so this makes the left stick count as the d-pad. I didn't want to deal with Steam Input as it adds latency.

## Install

Download the zip for your game from the latest release and extract it into the game folder.

- **Onimusha-Warlords.zip**: if you use Genma Onimusha, rename its XINPUT9_1_0.dll to XINPUT9_1_0_next.dll first.
- **Onimusha-2.zip**: needs REFramework. Onimusha-2-lua-script.zip is the same thing as a script, use one or the other.
- **Onimusha-3.zip**: for the 2005 PC port, needs OnimushaEnhanced with `xinput 1` in ONI3HD.cfg.

## Linux

Same files, same folders. Proton uses its own copies of these DLLs unless you tell it to use the ones in the game folder, so set the game's **launch options** in Steam.

**Onimusha: Warlords**

```
WINEDLLOVERRIDES="xinput9_1_0=n,b" %command%
```

**Onimusha 2** (this is the override REFramework needs anyway)

```
WINEDLLOVERRIDES="dinput8=n,b" %command%
```

**Onimusha 3** (add ONI3.exe as a non-Steam game and pick a Proton version)

```
WINEDLLOVERRIDES="dinput8,xinput1_3=n,b" %command%
```
