Left stick tank controls for the Onimusha games on PC. The games only do tank controls on the d-pad, so this makes the left stick count as the d-pad. I didn't want to deal with Steam Input as it adds latency.

Onimusha: Warlords (Steam): put XINPUT9_1_0.dll from the release next to game.exe. If you already have a mod using that name (Genma Onimusha does), rename that one to XINPUT9_1_0_next.dll first and it keeps working.

Onimusha 2 (Steam): needs REFramework. Put stick_tank_controls.dll from the release in reframework\plugins, or stick_tank_controls.lua in reframework\autorun. Use one of the two, they do the same thing.

Onimusha 3 (2005 PC port): needs OnimushaEnhanced with `xinput 1` in ONI3HD.cfg. Put xinput1_3.dll from the release next to ONI3.exe.
