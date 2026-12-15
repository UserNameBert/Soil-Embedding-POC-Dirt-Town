# Bert’s Retaining Blocks 066

**Dirt Town mod development summary** · Windows x64 · Game build `25c710534b58` · Mod Loader 4.0.1

## What we built

Bert’s Retaining Blocks adds two interlocking concrete blocks to **Forward Station → Shop → Materials**. Players can buy them, lift them with chains, stack them and backfill around them. The original creek pipes keep their own shop entries.

The key discovery was that **the game handles machine contact, soil embedding and water transport separately**. A player could stand on one early prototype while dumped soil passed through its top. Another prototype looked rectangular and embedded in soil, yet rolled away when pushed. Each test exposed a different part of the game that needed to understand the block.

Our solution gives each block its own shop identity and borrows the native small creek pipe construction process when the order is delivered. A C++ DLL changes selected parts of that process for the two block types. Dirt Town continues to simulate the resulting object, including the native pipe states that make burial possible.

| Property | Compact | Double compact |
|---|---:|---:|
| Material ID | `bert_rc066` | `bert_rd066` |
| Price | $1,500 | $3,000 |
| Length | 3 m | 6 m |
| Body width and height | 1.238 m each | 1.238 m each |
| Mass | 3.5 t | 7 t |
| Raised keys and underside sockets | 1 of each | 2 of each |
| Physical collision boxes | 11 | 22 |
| Lifting and towing points | 4 top, 2 end | 4 top, 2 end |

The double is one rigid body. Its two keys are 3 m apart, so it can bridge the joint between two compacts. Both sizes share the same cross-section because that profile gave the most convincing soil behaviour in playtesting.

## How we got here

| Builds | Experiment and result | Decision |
|---|---|---|
| 040–048 | We tried ordinary custom bodies, props and thin walls. Characters and machinery could make contact while soil accumulated underneath or crossed the visible surface. Some shapes appeared to retain a corner. The open-ground comparison stayed flat, so we could not quantify retention. | Find a native object with a working burial system. |
| 049–050 | We spawned stock and custom IDs under different names. The stock pipes retained F8 endpoint spans of about 10.66 m and 7.12 m. Matching the custom name and ID still produced no native pipe state or unique nearby culvert. | Trace what the game actually constructs at delivery. |
| 051–053 | A shared mesh replacement made standard pipe purchases look like blocks. A separate shop card then appeared alongside both stock pipes, but the new purchase still lacked the desired bedding. | Keep shop identity, construction and rendering independent. |
| 054 | We aligned a hollow concrete shell over a native pipe. Backfill lifted the shell off the pipe. The two objects remained physically independent. | Build one object that owns both the block shape and the native burial state. |
| 055–058 | Native pipe construction, terrain experiments and custom rendering produced a block that could be buried. It still rolled and inherited pipe attachment points. | Change the physical shape and chain targets separately. |
| 059–062 | We compared an amber box with a cylindrical control, tested thin deposits near edges, added rotated terrain sampling and built colliders for the keys and sockets. Players could stack and bury blocks. Hard impacts also exposed the native pipe fracture effect. | Keep the rectangular body and control the inherited damage behaviour. |
| 063–065 | Larger profiles showed stretched embedding and heavy lifts. After a quarter-weight trial we kept the compact section, built a double-length version, added visible eyes and introduced a flowing-river test site. | Repeat the proven 3 m geometry and investigate water separately. |
| 066 | We changed the virtual elevations used by the culvert system. The player reported that the build worked well. | Keep 066 as the working baseline. A controlled flow comparison is still needed to establish how much water it blocks. |

## The Ghidra investigation

### What the files could tell us

We used the Mod Loader tools to inspect game assets and TOML definitions, then compared the game’s F8 diagnostics before and after delivery, lifting and backfilling. The logs told us what loaded. The F8 dumps told us what existed in the running site.

For example, a successful shop purchase could produce a named machine with no `pipe laid` line. A stock pipe also had fields such as `covered`, `bedded`, `hold_kn`, `loosened`, `broken` and `flanked`. Culvert records separately described endpoints and water conditions. That gave us a way to tell whether a new experiment reached the native pipe system.

The missing piece was how Dirt Town created and updated those records. We investigated that in the compiled game executable.

### What we did in Ghidra

1. **Analysed the local Windows executable offline.** We used Ghidra 11.3.1 and its headless analyser to examine selected routines in `dirttown.exe`. Headless mode let us repeat the analysis from scripts as new questions came up.
2. **Wrote targeted Java and Python scripts.** The scripts took a relative virtual address (RVA), added the executable’s image base, disassembled the instructions and found or created a function in Ghidra’s analysis database. They called Ghidra’s decompiler and saved the resulting C-like text for comparison.
3. **Followed calls and data.** We compared the routines that select the pipe specification, construct the body, generate attachment points, draw the pipe and update terrain. Repeated reads of the same fields helped connect otherwise unnamed functions.
4. **Checked important details against x64 instructions.** Decompilers can miss arguments and assign misleading types. We used instruction listings to verify details such as which register held the current machine and where the water builder wrote its output.
5. **Tested one interpretation at a time.** We used a separate DLL through Mod Loader, compared stock and custom deliveries, then checked the loader log, F8 records and visible behaviour. A successful decompilation alone could not tell us whether a block would stack, embed or stop water.

Ghidra produced an interpretation of compiled instructions. The original developer names, comments and complete C++ types were unavailable. Names such as `flatCut`, `chooseShape` and `waterRecord` are names we gave our own functions. The executable on disk stayed unchanged.

### Three findings that shaped the mod

**Construction.** The early `SoilCheck.java` and `PipeCheck.py` scripts targeted routines including the specification lookup at RVA `0xEF4BC0` and a delivery routine at `0x1055A80`. Tracing the calls showed where we could select the small pipe builder and supply a temporary per-delivery specification. This explained why an item with a convincing name and model could still lack pipe behaviour.

**Terrain.** `Trace.py` examined the native intersection routine at `0x45A7B0` and related functions. We could see a place where the game requested a lower and upper height for a terrain cell. That gave us a much narrower place to intervene than trying to reproduce the whole soil simulation. We checked the interpretation against level and tilted blocks.

**Water.** The decompiled update routine at `0xD47E70` showed a laid-state check and a call to a culvert builder. The x64 listing clarified that the builder also received the machine slot. It wrote two endpoint positions and an owner index into a temporary record. We used that owner to identify our blocks before changing the two vertical coordinates. We found no independent water-off switch in the settings we inspected.

Later scripts examined additional shape, damage and simulation routines. The working address map is specific to this executable. The raw analysis files and game executable are outside the public source package.

## What happens when a player buys a block

### 1. The loader and the game register different parts

The player package has two sibling folders inside `mods`. This separation matters because Mod Loader treats a folder containing `official/` as an installer for native game content and skips its outer plugin behaviour.

| Folder | Responsibility |
|---|---|
| `mods/bert_material066/` | Supplies the native format 2 package under `official/bert_material066/`. The loader can copy it into detected player profiles. It contains the two item definitions, supporting mesh and shop pictures. |
| `mods/bert_pipe066/` | Supplies the DLL, loader manifest, shop additions and merged `override/props/pipes.mesh`. |

The game registers the material IDs. The loader appends the prices and descriptions to `shop.toml`. The DLL checks the live catalogue for both original pipes and one unique row for each custom item. It changes the category of eligible custom rows from `0x101` to the Materials category `0x103`, preserving the other flag bits.

The shop pictures use the item IDs as filenames. They are 640 × 480 baseline JPEGs placed alongside the item TOMLs. The first files had JPEG extensions but contained PNG data. Converting the files and using the exact `.jpg` names cleared the loader checker’s missing-picture warnings.

### 2. A custom order enters the small pipe builder

Suppose the player buys the double compact for $3,000. The order uses `bert_rd066`. At dispatch the plugin substitutes `pipe_small` in the temporary type passed to the builder. The delivery retains a recognisable name such as `delivered_bert_rd066_2`.

The factory checks the session, construction type and delivery name. It establishes a temporary context on the current thread so the relevant calls know which block is being created. The previous context is restored when construction returns.

The specification callback checks the expected small pipe dimensions, then copies the specification for this delivery. It sets the length to 6 m, mass to 7,000 kg and grip to 0.95. The bore is derived from the required half-height using the native scale factor of 0.58. The stock specification remains available for ordinary pipe orders.

### 3. The renderer and physics engine get different geometry

The visible model comes from the combined mesh override. During packaging we checked the original pipe mesh, retained its three stock parts and appended the two custom models. The draw callback selects part 3 or 4 for an eligible block and hides the original pipe ends for that draw. A mod that also replaces `props/pipes.mesh` can conflict with this arrangement.

For physical contact the plugin asks the game to create a compound shape. Each 3 m module contains one main slab, four feet surrounding the underside socket and six thin boxes approximating the tapered top key. The double repeats the module at −1.5 m and +1.5 m along the local length axis.

The socket is about 0.248 m deep and the key rises about 0.223 m. The resulting 25 mm of vertical clearance helps the flat faces seat together. The interlock works through physical contact. There is no scripted snapping or permanent joint.

### 4. Chains attach to the body

The game generates six pipe attachment records. The plugin checks their count and expected original positions before moving four targets onto the top and two onto the ends. The four upper targets point upwards and sit 450 mm in from the ends. Their spacing adapts to the length of the block.

The visible rings are part of the model. The attachment records determine where the chain actually connects. If the original layout fails validation, the plugin leaves the native targets in place.

## What happens when soil, water or machinery reaches the block

### Soil embedding

The game asks which vertical interval an object occupies in a terrain cell. In 066 the native pipe query runs first. When it reports a hit for a recognised block, the plugin calculates the corresponding interval for an oriented rectangular body.

The calculation transforms the eight corners using the block’s current orientation, clips its six faces to the horizontal boundaries of the cell and takes the lowest and highest surviving points. These heights follow the block when it tilts. The game uses the adjusted bounds in its normal terrain processing.

This explains why the interlocks and the soil can behave differently. Machinery and stacked blocks encounter the detailed compound collider. Terrain sampling sees the main rectangular envelope on a 0.25 m grid. The original pipe query still decides which cells qualify for adjustment. Small gaps, corners, sockets and lifting rings therefore cannot be assumed to seal every cell.

### Resistance to being pulled out

Bedding describes how the game recognises a settled pipe in the ground. Holding describes how strongly it resists movement. A convincing burial does not guarantee a high release force.

The native holding call had the current machine available in the x64 RBX register. The small assembly adapter in `hold.asm` passes that machine to the C++ callback as an additional argument. This lets the callback scale the coefficient for a recognised block while forwarding ordinary pipe calculations unchanged.

The multiplier is **1,200**. A native coefficient of 25 becomes 30,000. That value is an input to the game’s calculation. It is not 30,000 kN of measured holding force. Multiplying a zero sample still gives zero. Tests showed that tracks could dislodge partly buried blocks. We have not established a surface-area formula, an internal cap or a separate impact threshold.

### Water and culverts

A native pipe can transfer water between its ends. Turning off the inferred laid state risked interfering with soil behaviour, so 066 modifies the separate culvert record instead.

After the native builder creates a record, the DLL checks the owning machine and raises both virtual opening heights by **100 m** for the two custom block types. The block stays where the player placed it. Its collision body, terrain bounds and physical bore are unchanged by this operation.

The intended result is to keep the virtual openings above ordinary water levels. A culvert record can still appear in F8. Water may also travel around the ends, under the block, over the top or through terrain cells. **A complete watertight dam remains unverified.**

The development river site used a spring at X7, Z72 and a graded channel towards X128. A useful comparison is a stock pipe and a block placed separately along the current under similar water levels. Confirm flow through the stock pipe first. Repeat with the block across the current and seal visible gaps to investigate side leakage. The player distribution omits this lab site.

### Impact and fracture

During testing, a damaged block sometimes broke into pieces of creek pipe. That revealed another inherited behaviour. Two known callers reach the same native splitting routine. The DLL intercepts both and skips the split for recognised offline blocks. Other calls continue to their original handlers.

Neither interception currently distinguishes excavator impacts from in-game TNT damage. Selective destruction and concrete debris remain future work. The two known routes are covered, but other possible destruction paths have not been ruled out.

## How we checked the results

| Evidence | What it establishes | What still needs a live test |
|---|---|---|
| Loader log | Plugin initialisation, catalogue changes and which callbacks ran | Correct placement, stability and interaction |
| F8 `state.txt` | Machine identity, position, orientation, pipe state and culvert endpoints at capture time | What changed between captures and why |
| Terrain samples and `ceilings.csv` where available | Local height changes and sampled bounds | Whole-wall retention, especially if the body moved |
| Offline C++ tests | Geometry calculations, stock fallbacks, attachment positions, damage routing and selective water-record changes under simulated inputs | The actual game’s calling conventions and simulation |
| In-game trials | Lifting, stacking, visible embedding and failure modes such as rolling or pipe debris | Behaviour on other game builds, saves and multiplayer |

For a repeatable test, take F8 after delivery, after settling, after backfilling and after a controlled contact. Compare the same machine’s position and angle before interpreting fixed ground samples. In the log, look for `066 factory ready`, both `066 listed` entries, the chosen length, 11 or 22 collision parts and the attachment confirmation. Some diagnostic messages appear only once per session.

For water, look for `066 raised water openings` and inspect the second coordinate of each endpoint after `a` and `b` in the F8 culvert row. Heights around 100 m above the ordinary openings confirm that the record changed. A downstream flow measurement is needed to confirm the effect on water.

## Source and compatibility

The public Visual Studio 2022 solution contains the C++20 DLL source in `src/main.cpp` and the x64 assembly bridge in `src/hold.asm`. The Mod Loader SDK supplies `modloader.h`. The player package also needs the manifests, material definitions, images and combined mesh. Compiling the DLL alone does not generate those files.

The DLL uses Mod Loader’s frame event and **11 call-site hooks**. A hook lets the loader route a particular game call through a callback. Most callbacks validate the context, then call the original game function with the original or adjusted data. The fracture callbacks can skip that call for a matching block.

| Responsibility | Source callbacks | Call sites |
|---|---|---:|
| Material delivery and specification | `dispatch`, `factory`, `spec` | 3 |
| Shape, drawing and chain points | `chooseShape`, `draw`, `eyes` | 3 |
| Terrain and holding | `flatCut`, `holdBridge` → `scaleHold` | 2 |
| Pipe splitting | `fracture<0>`, `fracture<1>` | 2 |
| Water record | `waterRecord` | 1 |

The DLL checks the game ID and loader API before registration. The catalogue, field layouts, machine identifiers, mesh indices and register assumptions are specific to the supported version. A game update can invalidate them even when the mod compiles successfully. Keep the guards and repeat the stock-versus-custom comparisons after an update.

**Use a fresh offline site.** Multiplayer replication and reliably restoring custom bodies from saved sites remain unverified. The full developer notes in the source distribution’s `docs/README.md` contain the version-specific address map.

## What would make this easier for other modders

The most valuable loader extensions would let a mod register an independent material, choose its body and rendering model at delivery, supply compound collision geometry, define chain targets and return terrain bounds for a cell. Separate controls for bedding, culvert flow and damage cause would remove much of the dependence on pipe-specific behaviour.

The broader lesson from 066 is that a convincing physical material needs several game systems to agree about the same object. Reusing one native body gave us a practical way to keep those systems connected while changing the parts that make it behave like a concrete block.

