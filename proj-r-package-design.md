# Design: A Full PROJ R Package

## Package name candidates

**`proj7`** or **`projr`** or **`rproj`** — avoiding collision with the existing `PROJ` on CRAN (which you maintain). Could also just supersede `PROJ` with a major version bump, but a new name keeps both available during transition. I'll use **`projr`** as a working name below.

## Target: PROJ ≥ 9.6.0

The key win from 9.6 is `EMBED_RESOURCE_FILES` / `USE_ONLY_EMBEDDED_RESOURCE_FILES` — proj.db and proj.ini can be compiled directly into libproj. This means a self-contained R package is theoretically possible without needing to locate or ship proj.db at runtime. This is similar to what DuckDB Spatial does and what Dewey Dunnington's `libproj` package achieves (bundling an older PROJ source). For an R package that links to system PROJ (as yours does on CRAN), the embedded resources story is less about bundling and more about guaranteeing the database is always found — a problem that has plagued PROJ/reproj/sf on CRAN for years.

For CRAN distribution with system PROJ, 9.6 is aspirational — Ubuntu 24.04 ships PROJ 9.4, Homebrew and rtools will catch up in time. The package can have a `configure` check for `PROJ_VERSION_MAJOR >= 9 && PROJ_VERSION_MINOR >= 6` and degrade gracefully or just fail informatively for older versions. This is the geographiclib model — target a specific version and be clear about it.

## Relationship to existing hypertidy packages

| Package | What it does | Overlap / relationship |
|---|---|---|
| **PROJ** (CRAN) | `proj_trans()` for coordinate transformation, basic CRS info via proj_crs_text() | `projr` would supersede entirely — PROJ is a thin wrapper around a small slice of the same C API |
| **reproj** (CRAN) | Generic `reproj()` dispatch, can use PROJ or sf backends | `reproj` could gain a `projr` backend method. reproj stays as the user-facing convenience; projr provides the engine |
| **geographiclib** | Geodesic functions (direct, inverse, area, etc.) via GeographicLib C++ | No overlap — PROJ has `proj_geod()` / `proj_lp_dist()` but they are less capable than GeographicLib's full API. Don't duplicate |
| **tissot** | Cartographic distortion analysis | Could use `projr::proj_factors()` instead of its current approach |
| **vaster** | Raster grid logic | No overlap |
| **vapour** | GDAL data access | Complementary — vapour uses GDAL's OGRSpatialReference which wraps PROJ internally. projr provides direct PROJ access without the GDAL layer |

The key point: **projr fills a gap**. None of the existing hypertidy packages expose the ISO 19111 object model (CRS decomposition, operation factory, database queries). sf exposes some of this through GDAL but it's filtered through the sf data model. gdalraster exposes OGRSpatialReference but not the PROJ API directly.

## What the PROJ C API offers (and what to wrap)

The PROJ C API naturally divides into several functional areas. I'll go through each and assess what's worth exposing.

### 1. Coordinate Transformation (MUST HAVE — core)

This is what your existing `PROJ` package already does, but projr would do it better with cpp11.

```r
# The workhorse — vectorized x, y, z, t transformation
proj_trans(x, y, z = 0, t = Inf, source, target)

# Bounds transformation (for extent reprojection)
proj_trans_bounds(xmin, ymin, xmax, ymax, source, target, densify_pts = 21L)

# Normalize for visualization (lon/lat order, degrees)
# This is handled internally, not exposed — always use x/y order
```

**cpp11 approach**: Accept `doubles` vectors for x, y, z, t, create a single PJ* with `proj_create_crs_to_crs()`, normalize with `proj_normalize_for_visualization()`, loop with `proj_trans()` on PJ_COORD structs. Return a list of doubles. This is essentially what PROJ does now but with cpp11 instead of bare `.C()` or Rcpp.

Key design decision: always use `proj_normalize_for_visualization()` internally so the R user always works in x/y (lon/lat) order with degrees. This avoids the entire axis order mess.

### 2. CRS Creation and Parsing (MUST HAVE)

```r
# Create from any representation
proj_crs("EPSG:4326")
proj_crs("+proj=laea +lon_0=147 +lat_0=-42 +datum=WGS84")
proj_crs(wkt_string)
proj_crs(projjson_string)

# Smart creation from database
proj_crs_from_db(auth = "EPSG", code = "4326")
```

Internally these all call `proj_create()` or `proj_create_from_wkt()` or `proj_create_from_database()`. The returned R object is an external pointer (`cpp11::external_pointer<PJ>`) with a custom print method and finalizer that calls `proj_destroy()`.

### 3. CRS Export / Serialization (MUST HAVE)

```r
# Export to different formats
proj_as_wkt(crs, type = c("WKT2_2019", "WKT2_2015", "WKT1_GDAL", "WKT1_ESRI"))
proj_as_proj_string(crs)  
proj_as_projjson(crs)
```

These are trivial wrappers around `proj_as_wkt()`, `proj_as_proj_string()`, `proj_as_projjson()`. The WKT variants are important — R users constantly need to convert between WKT dialects and this isn't well served anywhere.

### 4. CRS Inspection / Decomposition (HIGH VALUE — novel)

This is where projr really differentiates itself. None of sf, terra, gdalraster, or PROJ expose the CRS component model cleanly.

```r
# Type identification
proj_get_type(crs)
# Returns: "GeographicCRS", "ProjectedCRS", "CompoundCRS", 
#          "VerticalCRS", "BoundCRS", "EngineeringCRS", etc.

proj_is_crs(obj)

# Name and authority
proj_get_name(crs)
proj_get_id(crs)  # returns list(auth_name = "EPSG", code = "4326")

# Area of use
proj_get_area_of_use(crs)
# Returns: list(west = ..., south = ..., east = ..., north = ..., name = "...")

# Decompose a CRS
proj_crs_get_geodetic_crs(crs)      # base geographic/geodetic CRS
proj_crs_get_datum(crs)              # datum or datum ensemble
proj_crs_get_coordinate_system(crs)  # coordinate system object
proj_crs_get_sub_crs(crs, index)     # for compound CRS

# Coordinate system axes
proj_cs_get_type(cs)       # "Cartesian", "ellipsoidal", "vertical", "spherical"
proj_cs_get_axis_count(cs)
proj_cs_get_axis_info(cs, index)  
# Returns: list(name, abbrev, direction, unit_name, unit_conv_factor, unit_auth_code)

# Ellipsoid
proj_get_ellipsoid(crs)
proj_ellipsoid_get_parameters(ellipsoid)
# Returns: list(semi_major_m, semi_minor_m, inv_flattening, is_semi_minor_computed)

# Prime meridian  
proj_get_prime_meridian(crs)
proj_prime_meridian_get_parameters(pm)
# Returns: list(longitude_rad, unit_conv_factor, unit_name)
```

This is a large surface area but each function is a thin wrapper over a single C call. The value is enormous — R users currently cannot easily decompose a CRS into its components. sf gives you `st_crs()` which returns WKT and an EPSG code, but you can't easily ask "what ellipsoid does this CRS use?" without parsing WKT yourself.

### 5. CRS Identification (HIGH VALUE)

```r
# Given a CRS, identify it in the database
proj_identify(crs, auth_name = NULL)
# Returns data.frame: auth_name, code, confidence (0-100)
```

Wraps `proj_identify()`. This is incredibly useful — "I have this WKT, what EPSG code is it?" Currently you have to go through sf or GDAL to do this.

### 6. Operation Discovery (HIGH VALUE — novel)

The operation factory is one of PROJ's most powerful features and is essentially invisible to R users.

```r
# Find all candidate transformations between two CRS
proj_create_operations(source, target, 
                        area_of_interest = NULL,
                        authority = NULL,
                        accuracy = Inf)
# Returns a list of operation objects

# Inspect an operation
proj_get_name(op)
proj_op_get_accuracy(op)  
proj_op_get_grid_used(op, index)
# Returns: list(short_name, full_name, url, available, direct_download)
proj_op_is_instantiable(op)  # can it actually be used (grids available?)

# Get the suggested operation for a specific coordinate
proj_get_suggested_operation(operations, coord)
```

This is completely absent from R's spatial ecosystem today. When sf does `st_transform()`, it uses `proj_create_crs_to_crs()` which internally picks the "best" operation, but the user has zero visibility into what was chosen, what alternatives exist, or what accuracy to expect. With projr you could do:

```r
ops <- proj_create_operations("EPSG:4326", "EPSG:28355")
# Inspect each candidate operation, its accuracy, required grids
```

### 7. Projection Factors (MEDIUM VALUE)

```r
# Cartographic projection distortion at a point
proj_factors(crs, longitude, latitude)
# Returns data.frame with columns:
#   meridional_scale, parallel_scale, areal_scale,
#   angular_distortion, meridian_parallel_angle,
#   meridian_convergence, tissot_semimajor, tissot_semiminor,
#   dx_dlam, dx_dphi, dy_dlam, dy_dphi
```

Wraps `proj_factors()`. Note PROJ 9.6 specifically optimized this function for repeated calls on the same CRS. This would directly serve tissot and any cartographic distortion analysis. Currently tissot has to compute this numerically or go through other means.

### 8. Database Queries (MEDIUM VALUE — novel)

```r
# List authorities
proj_get_authorities()
# Returns: character vector ("EPSG", "IGNF", "ESRI", ...)

# List codes for an authority
proj_get_codes(auth_name, type = NULL)
# type can be "GeographicCRS", "ProjectedCRS", "Ellipsoid", etc.

# Get CRS info list (fast bulk query)
proj_get_crs_info_list(auth_name, type = NULL)
# Returns data.frame: auth, code, name, type, area_name, 
#   projection_method, west, south, east, north

# Database metadata
proj_get_db_metadata(key)  # e.g. "EPSG.VERSION"
proj_get_db_path()

# Unit info
proj_get_units_from_database(auth = NULL, type = c("linear", "angular", "all"))
# Returns data.frame: auth, code, name, conv_factor, category
```

This opens up the entire PROJ database to R. Currently if you want to search the EPSG database from R you have to use rgdal2 (gone), query sf's GDAL layer, or manually parse the WKT for every code. A direct query interface is far more useful.

### 9. Geodetic Distance (LOW PRIORITY — defer to geographiclib)

PROJ has `proj_geod()` and `proj_lp_dist()` but geographiclib's implementation is more complete, more accurate, and already fully vectorized in your package. Don't duplicate this. If anything, just expose:

```r
proj_lp_dist(crs, lon1, lat1, lon2, lat2)  # ellipsoidal distance on CRS ellipsoid
```

as a lightweight alternative when someone just wants distance on the ellipsoid of a particular CRS without constructing a geographiclib object.

### 10. Utility Functions (EASY WINS)

```r
# Version info
proj_version()       # e.g. "9.6.0"
proj_db_version()    # e.g. "1.4" (EPSG dataset version)

# Unit conversion
proj_torad(degrees)
proj_todeg(radians)

# Coordinate epoch
proj_get_epoch(crs)

# Pipeline string for a crs-to-crs operation  
proj_get_pipeline(source, target)
# Returns the PROJ pipeline string used
```

### 11. Context Control (DEFER)

As you said, context management (`PJ_CONTEXT`) is a future consideration. For now, use `PJ_DEFAULT_CTX` throughout. Context becomes relevant for multi-threaded use, custom search paths, and network configuration. A future version could expose:

```r
proj_context_new()
proj_context_set_search_paths(ctx, paths)
proj_context_set_network(ctx, enabled)
```

But this is cleanly deferrable.

## What NOT to include

- **Geodesic calculations** beyond basic distance — geographiclib covers this completely
- **Vectorized projection params** — you explicitly don't want this, and it would add significant complexity
- **Network grid access** — `proj_context_set_enable_network()`, `proj_download_file()` etc. are useful but complex and could be a separate concern
- **Legacy API** — nothing from the old proj_api.h
- **File API callbacks** — too specialized

## Package structure

```
projr/
├── DESCRIPTION
├── NAMESPACE
├── R/
│   ├── projr-package.R        # package doc, .onLoad
│   ├── crs.R                  # proj_crs(), print/format methods
│   ├── transform.R            # proj_trans(), proj_trans_bounds()
│   ├── export.R               # proj_as_wkt(), proj_as_proj_string(), proj_as_projjson()
│   ├── inspect.R              # proj_get_type(), proj_get_name(), etc.
│   ├── decompose.R            # proj_crs_get_geodetic_crs(), axes, ellipsoid, etc.
│   ├── identify.R             # proj_identify()
│   ├── operations.R           # proj_create_operations(), operation inspection
│   ├── factors.R              # proj_factors()
│   ├── database.R             # proj_get_authorities(), proj_get_codes(), etc.
│   └── utils.R                # proj_version(), unit conversion
├── src/
│   ├── cpp11.cpp              # auto-generated
│   ├── init.c                 # R_init_projr
│   ├── transform.cpp          # proj_trans bindings
│   ├── crs.cpp                # CRS creation/destruction
│   ├── export.cpp             # WKT/PROJ string/PROJJSON export
│   ├── inspect.cpp            # type, name, id, area_of_use
│   ├── decompose.cpp          # datum, CS, ellipsoid, PM extraction
│   ├── identify.cpp           # proj_identify wrapper
│   ├── operations.cpp         # operation factory
│   ├── factors.cpp            # proj_factors wrapper
│   ├── database.cpp           # database query functions
│   └── utils.cpp              # version, unit helpers
├── configure                  # check for PROJ >= 9.6.0
├── configure.ac
├── inst/
│   └── include/
│       └── projr.h            # if we want to be LinkingTo-able
└── tests/
    └── testthat/
```

## cpp11 approach — following geographiclib's model

Like geographiclib, use `cpp11::external_pointer` for PJ* objects with custom deleters:

```cpp
#include <cpp11.hpp>
#include <proj.h>

using namespace cpp11;

// Custom PJ destructor
struct PJDeleter {
  void operator()(PJ* p) const {
    if (p) proj_destroy(p);
  }
};

using PJPtr = cpp11::external_pointer<PJ, PJDeleter>;

[[cpp11::register]]
sexp proj_crs_create(std::string definition) {
  PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
  PJ* pj = proj_create(ctx, definition.c_str());
  if (!pj) {
    int err = proj_context_errno(ctx);
    stop("PROJ error: %s", proj_context_errno_string(ctx, err));
  }
  return PJPtr(pj);
}

[[cpp11::register]]
list proj_trans_xy(doubles x, doubles y, doubles z, doubles t,
                   std::string source, std::string target) {
  PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
  PJ* P = proj_create_crs_to_crs(ctx, source.c_str(), target.c_str(), NULL);
  if (!P) {
    int err = proj_context_errno(ctx);
    stop("PROJ error: %s", proj_context_errno_string(ctx, err));
  }
  
  PJ* norm = proj_normalize_for_visualization(ctx, P);
  proj_destroy(P);
  if (!norm) stop("Failed to normalize");
  
  R_xlen_t n = x.size();
  writable::doubles xout(n), yout(n), zout(n), tout(n);
  
  for (R_xlen_t i = 0; i < n; i++) {
    PJ_COORD a = proj_coord(x[i], y[i], z[i], t[i]);
    PJ_COORD b = proj_trans(norm, PJ_FWD, a);
    if (proj_errno(norm)) {
      xout[i] = NA_REAL; yout[i] = NA_REAL;
      zout[i] = NA_REAL; tout[i] = NA_REAL;
      proj_errno_reset(norm);
    } else {
      xout[i] = b.v[0]; yout[i] = b.v[1];
      zout[i] = b.v[2]; tout[i] = b.v[3];
    }
  }
  
  proj_destroy(norm);
  
  using namespace cpp11::literals;
  return writable::list({"x"_nm = xout, "y"_nm = yout, 
                          "z"_nm = zout, "t"_nm = tout});
}
```

This pattern — create PJ*, operate, destroy, return R data — is the same for every function. The CRS inspection functions return strings or named lists. The operation factory returns a list of external pointers.

## Comparison with libproj (paleolimbot)

Dewey's `libproj` takes a fundamentally different approach: it bundles the entire PROJ source and exports the C API for other packages to link against. It's infrastructure, not a user-facing package. `projr` would be user-facing — R functions with R documentation, not C function pointers. The two approaches are complementary:

- On systems with system PROJ ≥ 9.6: `projr` links to system PROJ (like your PROJ does now)
- On systems without: `projr` could optionally depend on `libproj` for the C library (though libproj bundles a much older PROJ)

For CRAN, linking to system PROJ is the pragmatic path. The `configure` script checks for PROJ availability just as PROJ/reproj/sf do today.

## Phased implementation plan

**Phase 1: Core (replaces PROJ on CRAN)**
- `proj_trans()`, `proj_trans_bounds()`
- `proj_crs()` creation from any format
- `proj_as_wkt()`, `proj_as_proj_string()`, `proj_as_projjson()`
- `proj_get_type()`, `proj_get_name()`, `proj_get_id()`
- `proj_version()`
- External pointer CRS objects with print methods

**Phase 2: Inspection (the novel stuff)**
- `proj_get_area_of_use()`
- `proj_crs_get_geodetic_crs()`, `proj_crs_get_datum()`
- `proj_cs_get_axis_info()`, `proj_get_ellipsoid()`, `proj_get_prime_meridian()`
- `proj_identify()`
- `proj_factors()`

**Phase 3: Operation factory + database**
- `proj_create_operations()` with full operation inspection
- `proj_get_authorities()`, `proj_get_codes()`, `proj_get_crs_info_list()`
- `proj_get_units_from_database()`

**Phase 4: Future**
- Context control for multi-threading
- Network grid access
- Custom search paths
- Possibly: make LinkingTo-able so other packages can use projr's configured PROJ

## CRAN considerations

The PROJ package on CRAN already deals with `configure` for system PROJ. The same approach works for projr with a higher minimum version requirement. Key concerns:

1. **proj.db availability**: On CRAN's macOS and Windows builds, proj.db comes from rtools/recipes or Homebrew. The same mechanism works. If targeting 9.6+ embedded resources, a package could potentially ship proj.db itself, but that's a ~700KB+ compressed database — feasible but unusual.

2. **SQLite3 linkage**: PROJ needs libsqlite3. On macOS this requires `PKG_LIBS=-lsqlite3` in the static build. You already solved this for PROJ on CRAN.

3. **Version availability**: PROJ 9.6 was released March 2025. It won't be on CRAN's build infrastructure immediately. The package could initially target 9.4+ (what Ubuntu 24.04 has) and conditionally use 9.6 features when available, but honestly, for a "see what it looks like" package, just target 9.6 and let CRAN catch up.

## Summary of what's genuinely novel for R users

The things you can't do today from R without this package:

1. **Decompose a CRS into its components** — datum, ellipsoid, coordinate system, axes, prime meridian
2. **Query the PROJ database directly** — list all EPSG codes, search for CRSes by region, get unit definitions
3. **Inspect transformation pipelines** — see what operations PROJ chose, their accuracy, required grids
4. **Identify a CRS** — given arbitrary WKT, find matching database entries with confidence scores
5. **Get projection factors** — cartographic distortion metrics at arbitrary points
6. **Round-trip between WKT dialects and PROJJSON** — clean conversion between all CRS representation formats
7. **Transform bounds** — `proj_trans_bounds()` handles antimeridian, poles, and densification correctly

These are all things that PROJ the library can do but that no R package currently exposes directly.
