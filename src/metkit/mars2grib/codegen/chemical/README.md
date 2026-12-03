# Chemical mappings code generation

`mappings.csv` is the single source of the mapping from the legacy atmospheric composition params to the
param/chem split. `generate.py` generates two headers from it:

| Template                    | Generated header                                               | Content                                            |
|-----------------------------|----------------------------------------------------------------|----------------------------------------------------|
| `m2m-chemical.h`            | `src/metkit/mars2mars/mappings/rules/chemical.h`               | mars2mars rule: legacy param -> param, chem (, wavelength) |
| `m2g-compositionMatcher.h`  | `src/metkit/mars2grib/backend/concepts/composition/compositionMatcher.h` | mars2grib matcher: supported param/chem combinations |

The generated headers must not be edited by hand. To change a mapping, edit `mappings.csv` (or a template) and
run, from any directory:

```
python3 src/metkit/mars2grib/codegen/chemical/generate.py
```

`clang-format` has to be on the `PATH`: the generated headers are formatted with the style of the repository.
Commit `mappings.csv`, the templates and both generated headers together.

## Scope

The mars2mars rule only converts requests of the atmospheric composition classes:

| class | content              |
|-------|----------------------|
| `mc`  | CAMS operations (MACC) |
| `gg`  | greenhouse gases     |
| `a5`  | CAMS reanalysis      |
| `cr`  | CAMS research        |

Requests of any other class keep their legacy param. The class guard is in the template `m2m-chemical.h`, not in
`mappings.csv`. mars2grib deduces the model component IFS-compo (`backgroundProcess=252`) for the same classes,
see `backend/deductions/backgroundProcess.h`.

## Columns of `mappings.csv`

The separator is `;`.

| Column                            | Meaning                                                                                  |
|-----------------------------------|------------------------------------------------------------------------------------------|
| `stream`                          | Stream the mapping applies to: `oper` or `gfas`                                          |
| `levtype`                         | Empty: any levtype. `sfc`: the mapping at `levtype=sfc` (see below)                      |
| `old_paramId`                     | Legacy param                                                                             |
| `new_paramId`                     | Param of the param/chem split                                                            |
| `chemId`                          | Constituent, the MARS key `chem`                                                         |
| `wavelength`                      | Wavelength in nm for the optical params, otherwise empty                                 |
| `productDefinitionTemplateNumber` | Expected GRIB2 product definition template. Informative: not read by `generate.py`       |
| `compositionConceptType`          | Variant of the mars2grib `composition` concept: `Chem`, `Aerosol`, `AerosolOptical` or `ChemicalSource` |

A (`stream`, `old_paramId`) pair has one row with an empty `levtype`. The only levtype-dependent mapping that is
supported is the single-scattering albedo, which has a second row with `levtype=sfc`: 482000 at `levtype=sfc` and
458000 on levels, with the same `chemId` and `wavelength`.

The mars2grib matcher accepts a `new_paramId`/`chemId` combination (with or without `wavelength`, as in the row)
for every row, whatever the stream. The last digit of the param (the time statistics) is ignored. A combination
without a row is rejected by the encoder, so a new legacy param needs a row here even when its new param already
exists for other constituents.

## Greenhouse gases

The legacy greenhouse gas params map as follows (`stream=oper`, `compositionConceptType=Chem`, template 40):

| Legacy param | Legacy name                        | `new_paramId`                                            | `chemId`             |
|--------------|------------------------------------|----------------------------------------------------------|----------------------|
| 210061       | Carbon dioxide mass mixing ratio   | 402000 (mass mixing ratio)                               | 25 (carbon dioxide)  |
| 210062       | Methane                            | 402000 (mass mixing ratio)                               | 404 (methane)        |
| 210063       | Nitrous oxide                      | 402000 (mass mixing ratio)                               | 31 (nitrous oxide)   |
| 210064       | CO2 column-mean molar fraction     | 401000 (total column vertically-integrated mass density) | 25 (carbon dioxide)  |
| 210065       | CH4 column-mean molar fraction     | 401000 (total column vertically-integrated mass density) | 404 (methane)        |
| 210066       | Total column nitrous oxide         | 401000 (total column vertically-integrated mass density) | 31 (nitrous oxide)   |
