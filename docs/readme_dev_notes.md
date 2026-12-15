# Bert Retaining Blocks 066 developer notes

[Build instructions](../README.md)

The DLL separates shop identity, rendering, rigid contact, terrain sampling and water transport. File references to meshes and manifests describe the matching runtime package.

## Working dimensions and tuning

| Parameter | Compact | Double compact |
|---|---:|---:|
| Shop key | bert_rc066 | bert_rd066 |
| Price | $1,500 | $3,000 |
| Body length along local Z | 3 m | 6 m |
| Width and body height | 1.23772 m | 1.23772 m |
| Mass | 3,500 kg | 7,000 kg |
| Rigid bodies | 1 | 1 |
| Child boxes | 11 | 22 |
| Key and socket centres along Z | 0 | −1.5 and +1.5 m |
| Top eye coordinates, X / Y / Z | ±0.43 / 0.65386 / ±1.05 | ±0.43 / 0.65386 / ±2.55 |
| End eyes, X / Y / Z | 0 / 0.16 / ±1.52 | 0 / 0.16 / ±3.02 |

Measurements are relative to the body centre in metres. Y is up. The key adds 0.22279 m above the body. Each socket is about 0.61886 m wide, 1.5 m long and 0.24754 m deep. The nominal vertical clearance is 24.75 mm. Two singles placed end to end match one double.

**Where to edit**

- Mass comes from `sizes[]` in main.cpp, copied by spec. The TOML body mass does not control this delivery route. Update the shop description to match.
- Prices and taglines live in the loader mod.toml shop append. Material names live in the two item TOMLs. A new key also requires updates to indexOf, variant, matching lengths, shop registration, asset mapping.
- Grip is 0.95. The holdFactor multiplier is 1,200. A stock input of 25 becomes 30,000. That figure is a coefficient, not a measured pull-out force.
- Change eyes() for functional targets. The function recalculates coordinates from width and length after reading anchors. Move the visible rings in both mesh assets separately if targets move.
- A different block length also needs changes in flatCut, draw, shape construction, eyes, mesh ranges and runtime assets. Size alone cannot generate a new working variant.

## How a purchase becomes a block

**Registration.** The in-game mod defines two IDs. The loader appends prices and text to shop.toml. Frame periodically inspects the live catalogue on a new site. TestCatalog checks the expected code layout, 34 stock rows, two stock pipe categories and one matching added row. Rows are 32 bytes. It changes only the low 16 flag bits from 0x101 to 0x103 with an atomic compare/exchange after checking the field is writable. An existing 0x103 is accepted. Attempts occur every 60 frames for up to 600 frames. A visible shop card proves classification only.

**Delivery.** dispatch copies pipe_small into the temporary type for either known key. The delivery retains its name. variant recognises delivered_bert_rc066 and delivered_bert_rd066 with optional numeric suffixes, including an underscore before digits. The legacy lab names bert066 and wall066 select the compact. factory establishes a thread-local scope and restores the previous scope on return. Only an eligible offline delivery enters this path.

**Specification.** spec checks site, kind 1 and the first eligible lookup. Expected dimensions are length between 7.10 and 7.13 m and bore between 1.066 and 1.068 m. It copies 0x370 bytes for synchronous construction. The first four floats are length, bore, mass and grip. Bore is half body height divided by 0.58. The nested data remains borrowed. Never retain the temporary copy beyond construction.

**Drawing.** The 066 runtime installer extracts props/pipes.mesh from the player's game and checks SHA-256 against the known asset. It expects DIGM v2 with three parts and five ranges. It appends the two custom models and rebases indices. The resulting file is a loader override. The original game archive stays intact. draw borrows a local 32-byte description, hides the original socket and end ranges, selects barrel part 3 or 4 and applies the calibrated length and height factors. A neutral multiplier preserves vertex colours. The amber lab name is a diagnostic exception. Another mod replacing the same mesh can conflict.

**Contact and stacking.** chooseShape checks the requested radius and half-length, then sends a contiguous span of 64-byte children to the native compound builder. Each module uses a slab, four feet around a hollow pocket and six progressively smaller boxes approximating the tapered key. The double offsets two sets within one body. Failure can fall back to the round native shape. A square-looking block that rolls warrants a log check.

**Soil.** flatCut first calls the native query. For accepted cells it checks the name, dimensions, session, pose and 0.125 m cell half-width. interval transforms the eight body corners, clips each face against the vertical cell and returns the lowest and highest intersections. This supports tilt. The 0.25 m grid still limits edge precision. The native hit test limits the footprint. The soil envelope is a box and omits individual keys, pockets and rings. The detailed stack collider is separate.

**Holding.** The MASM bridge passes RBX from this call site as the fifth x64 argument. scaleHold scales the input once for matching offline blocks before calling the original calculation. Backfill and contact still matter. Multiplication cannot create resistance from a zero sample. Previous trials showed track impacts could dislodge partly buried blocks even after increasing the value. A surface-area formula, cap or separate impact release remains unconfirmed.

**Chains.** The game initially generates six pipe targets. eyes validates the full 6 × 0x90-byte span and all original distances before writing any positions. Position is at row +0x10. The first four directions at +0x20 point up. The last two preserve native directions. A mismatch leaves native targets intact.

**Damage.** Two known fracture callers used to turn concrete into broken pipe pieces. Each wrapper skips the native split for a matching offline block and forwards other calls to its own original. These paths do not distinguish excavator contact from TNT. Selective TNT destruction remains open. Re-enabling pipe splitting would bring the pipe debris back.

**Water.** No independent water-off boolean was identified in the inspected pipe settings. The laid state participates in both soil and culvert processing. Clearing it risks losing bedding. In 066 waterRecord calls the original builder, checks the owner slot, machine identity and finite heights, then raises only the two virtual mouth elevations by 100 m in the temporary record. The culvert still exists. Body elevation, bore and soil bounds are unchanged by this function. This tests end-to-end transport. Adjacent terrain cells, gaps under the block and overtopping can still carry water.

## Version-specific reference for maintainers

These are observed relative virtual addresses for the supported executable. They are implementation details and can move with every update. The loader owns call redirection. DllMain checks game ID and API version ≥ 5 before registration. A failed registration can leave earlier callbacks registered. Treat a missing factory-ready line as a failed build check and exit the site.

| Callback | Call site RVA | Expected target RVA |
|---|---|---|
| spec | 0xF0CE0D | 0xEF4BC0 |
| factory | 0x105852A | 0xF0CDA0 |
| flatCut | 0xD20B0B | 0x45A7B0 |
| draw | 0x45C5D5 | 0x45B910 |
| holdBridge | 0xD4849C | 0x45A110 |
| chooseShape | 0x44DDF0 | 0x44DA30 |
| eyes | 0x45D78E | 0x458B60 |
| dispatch | 0x1055C5A | 0x1BC7F40 |
| fracture route 0 | 0xCE208C | 0xCDEE60 |
| fracture route 1 | 0xD4DA77 | 0xCDEE60 |
| waterRecord | 0xD48F88 | 0xCDE4A0 |

| Observed location | Interpretation for this build |
|---|---|
| Game + 0x44E480 | Compound shape builder |
| Game + 0x50BD60 | Catalogue getter. Stock byte count checked at +0x50BEE3 |
| Site + 0x11890 | Pointer to machine slot range. Slots can be empty |
| Machine + 0xFF0 and +0xFF4 | Length and bore used by the native culvert builder |
| Machine + 0x1380 | Pose. First three padded axes followed by position at pose +0x40 |
| Machine + 0x1400 | Inferred laid-state byte used in terrain and culvert logic |
| Site + 0x3800 and +0x3808 | Observed culvert begin and end pointers. Record stride 0xB8 |
| Culvert +0x04 and +0x10 | Endpoint Y values. Owner slot checked at +0x98 |

On a game update, first compare stock deliveries and dumps with the prior build. Verify loader ABI, catalogue layout, each call signature, the RBX assumption, structure sizes and mesh header before changing the version gate. A matching call target alone gives no guarantee about register contents or record layout.

## Suggested loader support

The most useful stable interfaces would be an independent Materials registration API, per-delivery body and mesh selection, a compound shape builder, editable chain targets, a terrain interval callback and a per-item switch for culvert transport. A damage callback carrying a cause would also allow selective removal without pipe debris. These would reduce dependence on executable layouts and make updates easier to validate.

Keep the current build offline and use disposable sites. Treat persistence, online sessions, other pipe overrides, TNT-only destruction and a completely waterproof retaining wall as separate follow-up tests.
