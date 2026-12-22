# Bugs in the retail game

Bugs in the original January 2000 `HotWheels.exe`. The source keeps them, because it has to match. Do not fix them there.

Found by reading the code; none has been reproduced in the running game. An entry needs a byte-identical function, or
says that it does not have one.

## Can happen in the game

| Where | Bug | Effect |
|---|---|---|
| `fileReadPart` `0x00410bf0` | returns on a short read without `fclose` | leaks a file handle |
| `fileSave` `0x00410f90` | returns on a failed write (disk full) without `fclose` | leaks a file handle; the file may stay locked until exit |
| `fileLoad` `0x00410c60`, `fileLoadSize` `0x00410d60`, `fileLoadText` `0x00410e80` | return 0 without freeing the buffer if the second `fopen` or the read fails | leaks the buffer until its heap is destroyed |
| `fileLoadSize` `0x00410d60` | sets `*sizeOut` before it allocates and reads, and does not reset it on those failures | returns 0 with a non-zero size |
| `memAlloc` `0x004230d0` | when it adds a page to an existing group, it clears blocks 1-15 only. If the `malloc` for the caller's block then fails, block 0 keeps uninitialised contents | out of memory only: `memHeapDestroy` may later `free` a garbage pointer |
| `memAlloc` `0x004230d0` | the three search loops test the array element before the index (`groups[i] && i < MEM_GROUPS`) | reads one element past a full array; the result is still right |
| `memFree` `0x004232c0` | finds the block by pointer without checking that it is in use, and leaves the old pointer in freed blocks | freeing twice calls `free` twice, unless the slot was reused |
| `memAlloc`, `memFree`, `memHeapDestroy` | do not check the heap number, though `memHeapCreate` returns -1 on failure | reads `memHeaps[-1]` |
| `gte_rtps` `0x004220e0`, `gte_rtpt` `0x00422320` | a screen coordinate below -0x2000 is clamped to +0x2000, the same as one above it | a point far off the left or top lands far off the right or bottom. FLAG bit 14 is set, so a caller that checks FLAG can drop the polygon |
| all `gte_rt*`, `gte_llir` | results are clamped to 0x8000, not 0x7fff, and then stored in a `short` | a positive overflow becomes -32768: the vector flips direction. The hardware stops at 32767 |
| `gte_rtps`, `gte_rtpt` | the depth is taken from the value already clamped to 0x8000 and stored in a `short` | a point 32768 or more away gets depth -32768, and `gte_avsz3` (`0x00422e70`) can sort its polygon as nearest |
| `gte_dpcs` `0x004229f0`, `gte_dpct` `0x00422b70` | colour bytes are read as signed | a component of 128 or more counts as negative, so partial fades to the far colour come out wrong |
| `textureFree` `0x00405770` | when it frees the last page in the list, it does not clear the previous page's `next` pointer (the check sits in the wrong branch) | freeing that previous page next, with no new page in between, writes into freed memory |
| `textureFree` `0x00405770` | lowers one page counter but not the other (`0x00468ce0`) | `texturePagesLeft` never goes up again until all pages are freed |
| `textureAlloc` `0x00405690` | allocates the page before it looks for a free slot | with all 32 pages in use it leaks 128 KB; both callers then exit the game anyway |
| `polyListCopy` `0x00405810` | the switch over the polygon type has no default, so for a type above 15 the size is an uninitialised variable | a bad model file would allocate and copy a random number of bytes |
| `drawList0Begin` `0x00407100`, `drawList1Begin` `0x00408a30` | the mesh count goes into one byte, but `sceneRender` allows 496 and 396 | with 256 or more meshes in a list, 256 of them are not drawn |
| `bodyGround` `0x0042c040` | notes the polys near a car in an array of 256 (`polysFound`) without checking the number. `wallsFind` checks its own array of 256, but only after filling it | more than 256 polys in range would overwrite the arrays behind it. Whether a track has such a place was not checked |
| `carWalls` `0x0042c7b0` | notes the walls that a car touches in an array of 32 on the stack without checking the number; up to 256 walls can be near the car | touching more than 32 wall triangles at once would overwrite the stack. Whether a track has such a place was not checked |
| `lodTransform` `0x0040bd70` (suspected) | after `gte_rtpt`, vertex 0 gets the screen position of vertex 2 and the other way round; the depths are paired correctly. The other renderers read the three positions in the same reversed order, but there `DrawPrim` reverses the texture corners too | in every group of three vertices of a detail-level mesh, two would trade places on screen, unless the model files number them that way. Not checked in the game |

## In code that nothing calls

| Where | Bug | Effect |
|---|---|---|
| `DrawTriShade` `0x0041e710` | the 64-pixel loop passes the whole remaining width instead of 64 (`DrawTri` passes 64) | wide spans are drawn again and again; slow, the picture is about the same |
| `DrawTriShade` `0x0041e710`, `DrawTriGouraud` `0x0041f8a0` | index `tableMem`, the unaligned start of the allocated block. The span routines replace the low address byte, so they need a 256-byte aligned table | would read the wrong table entries |
| same two, and `DrawTriFlat` `0x00420490` | read `triColor` / `triShade`, which nothing sets | always 0 |

## Detail-level models (`src/lodlist.cpp`)

- Nothing calls the functions that make detail levels (`src/lodmake.cpp`, `0x0040b8a0`-`0x0040bc23`), so the entries below should not
  show in the game. Not checked: whether something else fills `ObjectType.lodList`.

- `lodDraw` `0x0040c3a0` stores the corner colours through a `u_long` pointer but uses offsets that count bytes, so they land
  four times too far. Colour 0 goes to offset 16, the others to 48 to 160, behind the primitive; the next primitive overwrites
  them, but after the last one they can pass the end of the buffer. The colour fields themselves are never set. The code for
  the reflection on top does it right. Effect on screen: only if `DrawPrim` reads the colours of these primitives; not checked.
- The same function weights the third vertex twice in the average depth (`z0 + z1 + 2 * z2`), also for quads, where the fourth
  one is left out. Possibly meant as an approximation.

## Lists 0 and 1 (`src/list0.cpp`, `src/list1.cpp`)

- `drawList0Facing` `0x00408160` never loads the colour of the fourth corner. It draws with the one that the last quad of
  `drawList0` left in the scratchpad.
- `drawList0` `0x004073c0` and `drawList0Facing` write the corner depths as `short` into `int` fields. `drawList0` then compares
  the whole `int` with the near distance, so the upper half is whatever was there before: a depth of 0x8000 or more, or a
  field another renderer used, gives a wrong answer.

- `drawList1` `0x00408e20` skips a quad when its first three corners are too near and never tests the fourth, although it has
  just stored that depth. `drawList0` tests all four. A quad with only its last corner in view disappears.
- `drawList1Facing` `0x0040a160` never loads the colour of the fourth corner either. It also ignores the fixed colour and the
  scale of the object, which `drawList1` applies.
- `drawList1Facing` reads the rotation of the object before the loop without a test, but tests the same pointer for 0 before it
  restores the light matrix at the end.

- `drawList1` finds the normal of a corner with a byte offset (number * 8) applied to a pointer to `short`, so it reads normal
  2 * n instead of n: wrong reflections, and for the upper half of the normals a read past the end of the array.

## Clipped polygons (`src/clipped.cpp`)

- `clippedCut` `0x0040e260` draws only one quad of what is left after a cut. With one corner too near, five corners remain and
  a triangle is missing; with three too near, or two that lie diagonally, nothing is drawn. The table of cuts (`0x0045f0b0`)
  holds corner numbers for the missing triangle, but nothing reads them. The version for triangles draws both parts.
  Effect: holes in quads close to the camera.
- `clipped2Split` `0x0040eaa0` (not byte-identical yet, but the read is plain in the disassembly) compares the x coordinates with
  the top edge of the clip rectangle, not the left one. Triangles left of the picture are dropped only if they are also left of
  that number; harmless while both are 0.
- `drawClipped` `0x0040d070` and `drawClipped2` `0x0040e880` prepare untextured polygons but never draw them. Not checked: whether a
  model has untextured polygons that are marked for clipping.

## Lights (`src/light.c`)

- `lightApply` `0x0040b590` walks the ordering table with PlayStation addresses: it keeps 24 bits and sets the top bit
  (`& 0xffffff | 0x80000000`), and expects 0xffffff at the end. The PC's `AddPrim` stores plain addresses and `ClearOTag` ends with
  0. Its first read is above 0x80000000, which a normal Windows program cannot access: a crash as soon as a scene has a lamp in
  `Scene.lights`. Read from the code, not tried; probably no scene has one.
- `lightProject` `0x0040b1b0` returns nothing when it succeeds. The caller tests the result, and it works only because the register
  still holds a value that is not 0.

## List 2, translucent meshes (`src/list2.cpp`)

- `drawList2` `0x00406350` and `facingMatrix` `0x00406010` read matrix columns 0, 2 and 4 where 0, 1 and 2 are meant: byte offsets
  used as numbers of shorts. Column 1 is replaced by column 2, and the third read takes one value from behind the matrix. In
  `drawList2` this makes the rotation of every translucent mesh wrong.
- `drawList2` finds vertices with `(short *)vertices + n`. While it transforms, n is the number of the vertex, so vertices overlap
  (2 bytes apart, not 8). While it draws, n is the value stored in the face, which lists 0 and 1 use as a byte offset.
- `drawList2` clears the counters of 16 nodes and has room for 64 vertices in each, without checking either.

## Text and fonts (`src/text.c`)

- `textDeleteTree` `0x004419a0` does not clear `Text.used`; only `textDelete` does. Child texts deleted with their parent keep
  their slot until the heap is destroyed, and enough of them end in `SystemError('F', 2)`.
- `textDelete` `0x00441920` and `textDeleteTree` read `coord->child->owner` and `coord->next->owner` without checking `child`
  and `next`. A last child or sibling without one reads near address 0. Not checked: whether any caller deletes a tree.
- `textCreate` `0x00441770` and `textSet` `0x00441820` read the slot before they compare the index with the count: with a full
  table they read one entry past its end.
- `fontLoad` `0x00441a90`: a file with only one of the two chunks leaks that chunk. If the texture fails, the font is returned
  without a texture page and without being added to the list.

## Animation (`src/anim.c`)

- `animStep` `0x00401930` and `animBetween` `0x00401ad0` test `nodes[i].mode` where `nodes[n]` is meant (n = `list[i]`): the changes of
  a node are lost or added by the state of another one. No effect if the node list is 0, 1, 2, ...; not checked in the data.
- `animStep` and `animApplyStep` use the stored rotations by node number, `animBetween`, `animBlend` and `animCopy` by position in the
  list. The same condition applies.
- `animBlend` `0x00401d00` tests `nodes0[n]` for a node of the second animation that did not change; `nodes1[n]` is meant. Such a node
  is then blended with old values.
- `animCollect` `0x004024d0` subtracts `frameCount + 0x1000` when the second animation wraps, from a number that is already in frames. It gets
  far below 0, so the changes of one frame are added to the first pose.
- `animAdvance` `0x004029b0` takes one frame too many from the time when the second animation wraps; the time can become negative.
- `animPlay` `0x00402e20`: an animation that is blended in gets the speed as asked for, without the factor `AnimSet.speed` that it gets when
  started alone. The search for a free pose has no limit, and two are needed while blending: with all in use it runs past the end.
  The searches for a free animation read one entry past the table when it is full.

## Cameras (`src/camera.c`)

- `cameraShow` `0x00410300` and `cameraUnshare` `0x004105c0` look for free ordering tables among `viewCount` (10) entries, but `cameraInit`
  allocates only as many as its last argument says (4 in the one call checked). A fifth camera gets a null pointer instead of an error.
- `cameraHide` `0x00410450` and `cameraShare` `0x004104c0` free the ordering tables of a camera although others may share them.
- `cameraInit` `0x0040fc80` allocates `viewCount * 4 + 1` bytes for the views; `(viewCount + 1) * 4` seems meant.
- The searches for a free camera, buffer or callback read one entry past the table when it is full.

## Input (`src/input.cpp`)

- `joystickFound` `0x0041b8b0` does not limit the number of joysticks. There is room for 10 ids but only 9 names; more overwrite what follows.
- `joystickOpen` `0x0041b930`: when a step after `QueryInterface` fails, it releases the device but keeps the pointer. `joystickClose`
  `0x0041bb10` then uses the released device. If `QueryInterface` itself fails, the first device is never released.
- `joystickOpen` replaces an open joystick of the same player without releasing it.
- `inputInit` `0x0041b6a0` returns 0 when DirectInput fails, but its caller `0x00450170` ignores that. `joysticksFind` `0x0041b890` or `inputRead`
  `0x0041bb80` then uses a null pointer.
- `inputRead` returns early when the keyboard is lost and leaves the buttons of the last frame pressed.

## Direct3D (`src/d3d.cpp`)

`D3d::DrawPrim` `0x00445520` is identical only with the compiler flag `/GX`, see `EXTRA_FLAGS` in `tools/hw.py`.

- `D3d::DrawPrim` never sets the depth `z` of its vertices: Direct3D gets whatever is on the stack. Harmless as long as no depth buffer is used.
- `D3d::DrawPrim` limits the height of a polygon to `h * 1000 / 240`, the software renderer to `h * 2100 / 240`. Tall polygons
  near the camera can be missing with Direct3D only.
- `D3d::FindFormat` `0x00445010`: the last wish asks for a 16-bit format with 8 bits each of red, green and blue. That cannot exist; 32 or 24 bits
  were probably meant. A card with only such formats gets no hardware textures.
- `D3d::FindFormat` starts at the second wish if 4 MB or more are free and never goes back to the first, so a card with much memory that
  offers only palette textures is refused.
- `D3d::SetTexture` `0x004453b0` does not delete a texture whose page number is out of range; it is lost.
- `D3d::CreateDevice` `0x00444d00` logs the bits of alpha, blue, green, blue; red is missing. If the viewport fails, it reports the result of an
  earlier call. (Not identical by `match.py`; identical with `/GX`.)
- `Viewport` `0x00444a90` and `TextureFormat` `0x00444970` read through `list` before they test it for 0. All callers pass a list.

## DirectDraw (`src/ddraw.cpp`)

- `DDraw::Create` `0x00446f40`: if the cooperative level cannot be set, the `D3d` object is not deleted, only its device is released. The object and its
  `IDirect3D3` are lost. (Not identical by `match.py`; identical with `/GX`.)
- `DDraw::SetMode` `0x004473a0` (not identical, the end differs): passes a `DDSCAPS2` to `GetAttachedSurface` of which only the first of four numbers
  is set. If the pixel format cannot be read, it reports the result of the call before.
- `DDraw::Unlock` `0x00447c40`: if unlocking the off-screen surface fails, the temporary one stays locked, but `locked` is already false.
- `DDraw::UnpackColor` `0x00448340` shifts the lowest colour by `bits - 8`, a negative number, where `8 - bits` was meant. For 5 bits the
  result is always 0. Nothing calls it.
- `VideoMode` `0x00446c60` reads through `list` before it tests it for 0, like `Viewport`. All callers pass a list.

## Model loader and text parser (`src/tree.c`)

`modelLoad` `0x0043b670` is not byte-identical: two variables use each other's stack slot. All its instructions are the same.
Most of this needs a faulty `.dat` or model file.

- `modelLoad` with a `.dat` file writes the name of the model file over the end of the name the caller passed. A longer name overruns
  the caller's buffer.
- `modelLoad` never frees the two blocks with texture names and records it reads for a `.dat` file. Each such load leaks them.
- `modelLoad` adds 1 to the result of `textWord` before it tests it for 0, six times. The test never fails, so after an error the next
  `textWord` reads from address 1 and crashes.
- `modelLoad` passes the result of `strstr` for "SFP" to `textWord` without a check. A `.dat` file without "SFP" crashes.
- `modelLoad`: a broken section other than TEXDATA gives position 0. The loop goes on for that value and reads from address 0.
- `modelLoad` uses the result of `objectFind` for a node without a check. A node of an unknown object crashes.
- `modelLoad` has room for 40 textures and does not check it.
- `modelLoad`, searching a texture name, compares the entry before it tests the index: it reads one past the table.
- `textClose` `0x0043d000`: when an inner section is not closed, the inner call returns 0, the outer one adds 1 and reads from address 1.
- `textSection` `0x0043cd50` limits where a word starts to 256 bytes, not where it ends. Its last word can run up to 255 bytes past the buffer.
- `textWord` `0x0043ce10` and `textLine` `0x0043cf20` take a single `/` for a comment, and stop one character before it.

## Objects (`src/tree.c`)

- `objectAttach` `0x0043d810`: without mode 1 the children should go to the old parent, but attaching the first child clears its `next`,
  which ends the loop. The others stay in the list the first one has left.
- `coordsMoveLocal` `0x0043dcd0` tests a local variable that was never set, so whether it goes on to the parent depends on chance.
- `coordClear` `0x0043d520` works out how many words a new `Coord` has and counts through them, but clears nothing. A `Coord` taken from the
  free list keeps its old rotation, angles and links.
- `coordFindNode` `0x0043e2c0` returns no value when it finds nothing. `objectNode` ignores the result.
- `objectMove` `0x0043d9c0` with a mode other than 1, 2 or 4 moves the children by uninitialized numbers.

## Scene (`src/view.c`, `src/tree.c`)

- `treeInit` `0x0043b320` allocates 320 bytes for `Scene.views`, enough for 7 `SceneView`s of 44 bytes. `gateView` `0x0043f420` takes the next one
  for every gate and mirror seen, without a check. An eighth overwrites the memory behind it.
- `gateView` `0x0043f420` multiplies matrices with the columns 0, 2 and 4 instead of 0, 1 and 2, six times. "Column 4" is the middle number of
  the second row and what follows; its last number lies behind the matrix. The second and third column of the results are wrong, so the
  direction of the view through a gate is off, and with it possibly what is left out as not visible.
- `gateView` clamps corners behind the viewer to a distance of 1 instead of cutting the outline, so the area of a gate very close to the
  camera is only approximate.
- `gateEnter` `0x0043f300` takes the next of 40 `ViewLevel`s without a check.
- `sceneBuild` `0x0043e310` and `sceneAddOverlay` `0x0043e710` do not check the 400 places for objects of kinds 0x40 and 0x60; the other lists are checked.

## Skid marks (`src/skid.c`)

- `skidAdd` `0x00448620` (not identical, but the original's instructions show it): the start of a mark is put on the ground (`y + height`), the end of
  each piece at the height of the wheel (`y`). As later pieces start at that end, a mark leaves the ground after its first corners.
- `skidAlloc` `0x00448a00` takes the last piece of an old mark when all 1500 are used, without looking whether a wheel is still drawing that mark. If it
  was its only piece, `skidAdd` reads through a null pointer the next time.

## Ground (`src/physics.c`)

- `polysDistance` `0x0042e600` returns 0 both for a place exactly on the ground and for a place with no ground above or below it, and leaves the kind of
  ground unset in the second case. `skidAdd` takes 0 as "close enough", so a wheel beyond the edge of the track can draw a mark in the air.

## Wheels (`src/cars.c`)

- `wheelMove0`-`3` `0x00432840`-`0x00433ab0` (not identical, but the original's instructions show it) divide the sideways force by its length without
  the shift by 12 that other places have, so each part of the direction is 0 or 1 where 4096 stands for 1. The push from the side of a steep ground is
  4096 times too weak, which is nothing at all.

## Pushes (`src/forces.c`)

- `wheelsPush` `0x00434fb0` (not identical, but all instructions agree): the second part of each spring's force is scaled by the force of wheel 0, for
  all four wheels. For wheel 0 that is its own force; the other three look like copies that were not changed. Their force depends on wheel 0.
- `wheelsPush`: counts the steps without a back wheel near the ground in a `char` and limits it to 200. A `char` never gets there: after 127
  it goes on at -128. Nothing that is known so far reads the number.
- `wheelsPush`: the height at which wheel 3 counts as near the ground comes from the table for the back, but with the entry of the front
  (`Car.frontSprings`). No effect as long as the entries of the table are equal, as they are in the exe.
- `carsDrive` `0x00436e30`: works out the grip along the way for the two front wheels and then never calls `bodyPush` with it; the next force overwrites it.
  For the two back wheels it is used.
- `carsDrive`: the limit of the sideways grip is always that of car kind 0 (`frontLimits[0]`, `backLimits[0]`). No effect with the values in the
  exe: all seven are 200.
- `carsDrive`: for the two front wheels it looks at the ground below the body (its first point), not below the wheel. Both copies do, so it may be intended.
- `motorPush` `0x00437e70`: `Car.reverse` above a speed of 50 sets the force to 1 and leaves its direction unset. The share of 1/4 then makes the force
  0, so the motor does not brake at all at that speed.
- `motorPush`: divides the speed by the top speed as whole numbers, so the extra push does not fall evenly: it is full below the top speed and half from there on.
- `carFriction` `0x00436490`: adds z of the speed from turning to x of the car's speed, and x to z. It looks like a mix-up; whether it is one was not
  established. The friction at the corners of a turning car then points another way.

- `carsRollDamp` `0x004387f0` and `carsPitchDamp` `0x004389c0` go through all cars but `return` where they should go on with the next one: at the first car that
  slides, or whose wheels are alike. The cars after it are not damped in that step.
- `fadeStep` `0x00439710` tests `fadingIn > 1`, but `fadingIn` is only ever 0 or 1. So the number of steps is not counted down: it falls back to 1, and the
  fade is complete in the second step whatever length was asked for. Without effect, as nothing calls `fadeIn`.
- `bodyPush` `0x00434120` (not identical, but this part is) drops a push without notice when all 20 entries of the body are in use.

## Dust (`src/carfx.cpp`, `src/race.cpp`)

- `raceInit` `0x00416f00` frees the first puff of dust with the counter of the loop before it: `dusts[i].used` with `i` = number of cars instead of 0. The first puff
  is therefore still in use when a second race starts, if it was at the end of the first.
- `dustAdd` `0x0041a010` looks at entry `[100]` of 100 before it tests the bound, once all are in use. That is a pointer to a picture, never 1, so nothing
  happens.

## Files (`src/game.cpp`)

- `fileFind` `0x004110e0` (not identical, but this part is) puts folder and name together, then tries to open the bare name instead of the result. So the first folder is
  taken if the file is in the current folder, and none otherwise. No effect: nothing calls it.

## Cameras (`src/race.cpp`)

- `chaseCamera` `0x00415610` (not identical, but this part is) creates a third object of kind 0x24 when it starts and at once overwrites the pointer with a copy of the
  start camera's object. The first one is never freed: one object is lost each time a chase camera is set up.

## Bodies (`src/body.c`)

- `bodySet` `0x004318d0` (not identical, but the original's instructions show it) compares a local text with "APA_TRAC" that was never filled in; only its
  end is set. No effect: both outcomes store the same two numbers (960).

## Loading the cars (`src/vehicle.c`)

- `carsInit` `0x00441bf0` multiplies the top speed and the extra push of a player's car by 0.9, 1.0 or 1.1, depending on the level. `carsExit` `0x004439b0`
  puts back the saved values only for the computer's cars. Effect: the factor stays and is applied again in each race. On the easiest level the
  player's kind of car loses 10 % top speed with every race, on the hardest it gains 10 %, until the game is started again.
- With two players who choose the same kind of car, the factor is applied twice in one race.

## Best times (`src/records.cpp`)

- `Records::Default` `0x00444430` first writes 45 prepared times and cars for each list, then a loop overwrites all of them with 599999.
  Effect: the prepared times are never seen. The fourth of the lists in the second dimension gets no value at all.

## Odd, but not shown to be a bug

- `carRespawn` `0x00443680` calculates a square root whose result nothing uses.
- `carsInit` allocates 13 kinds of car; there are 7.
- `DrawPrim` `0x0041c1e0` gives corner 0 the texture coordinates of corner 2 and the other way round. The code that builds
  the polygons may swap them too; check when it is written.
- `memAlloc` `0x004230d0` stores the address 1234 for a missing heap and then uses it, which crashes. Probably on purpose.
- `PCopen` `0x00410b20` opens every mode except 1 read-only. In PsyQ, mode 2 is read and write.
- `fileLoad` and its variants treat an empty file as a missing one.
- `gte_rtir`, `gte_rtirtr` and `gte_llir` push their z result into the depth queue. The hardware does that only for RTPS/RTPT.
  It matters only if a caller rotates a vector between projecting a polygon and `gte_avsz3`.
- `gte_sqr0` `0x00422d50` and `gte_op0` `0x00422ee0` clamp the MAC results to 0x8000, where the hardware clamps only IR. Squared
  distances therefore stop growing at 181 units per axis. Check against the callers (`0x0042eea0`).
- `SoundPlayer::StopAll` `0x0044f2d0` takes an entry out of the list and still counts on, so it skips every second sound. It also stops only copies: a sound that
  is no copy is taken out of the list but goes on playing. `SoundPlayer::Step` `0x0044f400` skips in the same way; there the next step catches up.
- `SoundPlayer::Play` `0x0044fa00` uses the result of `Copy` without a test: it crashes if DirectSound cannot make a copy.
- `SoundPlayer::Load` `0x0044f0f0` never frees the samples when reading them or creating the buffer fails.
- `Cheats::Add` `0x0044ef10` takes the key as `char`: keys from 0x80 on (arrows, right Ctrl, ..) become negative and read in front of `keyNames`.
- `runsAlready` `0x00450970` never closes its snapshot. Where Windows lacks these functions (NT 4) it returns true, so the game does not start.
- `initHotWheels` `0x00450170` ignores whether the CD could be opened; all later commands then go to device 0.
- `Shards::Step` `0x0044c7d0` returns when the time of the last piece in the list is over, without deleting it: it stays in the air until the race ends. After a deletion
  it also skips one piece for this step.
- `Shard::Shard` `0x0044c8c0` sets `du` twice in its loop, where the second should be `dv`: pieces show only a flat strip of the texture.
- `Trail::Add` `0x0044e320` stores the square of the distance as length. `Trail::Step` calculates it again, so it shows only until then.
- The second constructor of `TextureFormat` `0x004448a0` tests `DDPF_PALETTEINDEXEDTO8` where the first tests `DDPF_PALETTEINDEXED8`. Nothing reads the result.
- `ScreenEffect::Bend2`, `Bend5` and the halves of `Bend4` (`0x00449f40`, `0x0044ae50`, `0x0044a580`) read the pixels as signed numbers. Colours from 128 on are looked up 256 bytes too early in
  `lightTable`: the same colour, one level darker. For level 0 that lies before the table.
- `ScreenEffect::Stamp` `0x00449df0` centres the ring at line 90 of 120, not in the middle. Whether that is on purpose is unknown.
- `ScreenEffect::ScreenEffect` `0x00449140` keeps the heap "SHOCKWAVE" if `shock.bin` is missing, and the table then holds what was in memory.
- `menuTurn` `0x00424f90` counts the steps of the turn and the items in one of its inner loops with the same variable. After the menu has changed, the steps that were left are skipped if they
  are not more than the new menu has items; with more they start again from that number.
- `menuLeave` `0x004253b0` returns nothing at its end (whatever is in `eax`), and the number of its picture has no value if `world` or `twoPlayers` is out of range.
- `KindItem::Next`, `KindItem::Previous` `0x00426010`, `0x004260d0` use a place without a value if the kind of car is not in `kindOrder` (a damaged `settings.dat`). `optionsLoad`
  `0x00426bf0` checks only the devices, not the kinds, the track or the level.
- `Menu::AddChoice` `0x00426a00` tests for the 11th object inside a loop that ends after ten, so it would write it over the choice of the item. No item has more than seven.
- `MenuSprites::Mouse` `0x00427470` plays the sound of a step even if the item can not be left and nothing moves.
- `polyInsideCross` `0x0043afe0` takes x where z should be (first and third number of each vector are the same), so it does not tell whether a place lies inside a poly. Nothing calls it.
- `shadowBuild` `0x00439cd0` moves the corners of the shadow 25 units apart in x, but 25 units together in z (minus at the largest z, plus at the smallest): the shadow becomes wider and shorter.
  Perhaps a wrong sign, perhaps meant so.
- `shadowBuild2` `0x0043a330` gives errors 22, 23 and 25 of letter S for both the second and the third model, so the number does not say which is meant.
- `shapeCreate` `0x00427f50` has no `break` after the flat textured triangle (0x12), so it becomes a shaded one (0x14).
- `shapeDelete` `0x00428270` gives the primitives free in the table of the shapes (`shapeSlots`) instead of `primSlots`: primitives are never free again, and other shapes are marked free although they are used.
- `shapesDraw` `0x004283e0` reads `coord->owner` of the shapes without an object, whose `coord` is 0: it would crash. It also goes on to `next` after `shapeDelete` has cleared the shape.
- `shapeSetUV4` `0x00429910` writes the texture corners of a shaded quad into its second primitive as if it were a flat one.
- `shapeFlatten` `0x00429b80` counts to a variable without a value if the kind is unknown; `slotTake` `0x00427ee0` returns nothing when no slot is free, so the test for 0 after it is useless.
  Nothing in the game uses these shapes.
- `particlesDraw` `0x00429fe0` and `matrixTurn` `0x0042aa00` multiply matrices with the columns 0, 2 and 4 of the second one instead of 0, 1 and 2: the result is wrong, and one number lies behind the matrix.
- `particlesDrawOne` `0x0042a420` takes the size for three particles from the one that follows them; after the last group that lies behind the array. The rule for depths below 10 is never used, since all up to 200 are left out.
  Nothing in the game uses the particles.
- `lineDraw` `0x00438b00` and `triangleDraw` `0x00438e60` multiply matrices with the same wrong columns as `particlesDraw`. The last number read was never set.
- `triangleDrawInside` `0x004393e0` tests only two of the three corners. Nothing calls these three.
