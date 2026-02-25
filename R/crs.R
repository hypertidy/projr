# ---------------------------------------------------------------------------
# CRS creation
# ---------------------------------------------------------------------------

#' Create a CRS object
#'
#' Create from any supported representation: EPSG code, PROJ string, WKT,
#' PROJJSON, or database name (e.g. "WGS 84").
#'
#' @param x CRS definition string
#' @return An external pointer to a PROJ PJ object, with class "projr_crs"
#' @export
#' @examples
#' proj_crs("EPSG:4326")
#' proj_crs("EPSG:32755")
#' proj_crs("+proj=laea +lon_0=147 +lat_0=-42 +datum=WGS84 +type=crs")
proj_crs <- function(x) {
  stopifnot(is.character(x), length(x) == 1L)
  ptr <- proj_crs_create_(x)
  structure(ptr, class = "projr_crs", definition = x)
}

#' @export
print.projr_crs <- function(x, ...) {
  nm <- proj_get_name_(x)
  tp <- proj_get_type_(x)
  id <- proj_get_id_(x, 0L)
  cat(sprintf("<projr_crs> %s\n", nm))
  cat(sprintf("  Type: %s\n", tp))
  if (!is.na(id$authority)) {
    cat(sprintf("  ID:   %s:%s\n", id$authority, id$code))
  }
  invisible(x)
}

#' @export
format.projr_crs <- function(x, ...) {
  nm <- proj_get_name_(x)
  tp <- proj_get_type_(x)
  sprintf("%s [%s]", nm, tp)
}

# ---------------------------------------------------------------------------
# Export
# ---------------------------------------------------------------------------

#' Export CRS as WKT
#'
#' @param x a `projr_crs` object
#' @param type WKT variant
#' @return character string
#' @export
#' @examples
#' proj_as_wkt(proj_crs("EPSG:4326"))
#' proj_as_wkt(proj_crs("EPSG:4326"), type = "WKT1_GDAL")
proj_as_wkt <- function(x, type = c("WKT2_2019", "WKT2_2019_SIMPLIFIED",
                                     "WKT2_2015", "WKT2_2015_SIMPLIFIED",
                                     "WKT1_GDAL", "WKT1_ESRI")) {
  type <- match.arg(type)
  proj_as_wkt_(x, type)
}

#' Export CRS as PROJ string
#' @param x a `projr_crs` object
#' @return character string
#' @export
proj_as_proj_string <- function(x) {
  proj_as_proj_string_(x)
}

#' Export CRS as PROJJSON
#' @param x a `projr_crs` object
#' @return character string (JSON)
#' @export
proj_as_projjson <- function(x) {
  proj_as_projjson_(x)
}

# ---------------------------------------------------------------------------
# Inspection
# ---------------------------------------------------------------------------

#' Get the type of a PROJ object
#' @param x a `projr_crs` object
#' @return character string
#' @export
proj_get_type <- function(x) proj_get_type_(x)

#' Get the name of a PROJ object
#' @param x a `projr_crs` object
#' @return character string
#' @export
proj_get_name <- function(x) proj_get_name_(x)

#' Get the authority and code of a PROJ object
#' @param x a `projr_crs` object
#' @param index zero-based identifier index (usually 0)
#' @return list with `authority` and `code`
#' @export
proj_get_id <- function(x, index = 0L) proj_get_id_(x, as.integer(index))

#' Test if a PROJ object is a CRS
#' @param x a `projr_crs` object
#' @return logical
#' @export
proj_is_crs <- function(x) proj_is_crs_(x)

#' Get the area of use of a CRS
#' @param x a `projr_crs` object
#' @return list with `west`, `south`, `east`, `north`, `name`
#' @export
#' @examples
#' proj_get_area_of_use(proj_crs("EPSG:32755"))
proj_get_area_of_use <- function(x) proj_get_area_of_use_(x)

# ---------------------------------------------------------------------------
# Decomposition
# ---------------------------------------------------------------------------

#' Get the geodetic CRS underlying a projected or compound CRS
#' @param x a `projr_crs` object
#' @return a `projr_crs` object
#' @export
#' @examples
#' proj_crs_get_geodetic_crs(proj_crs("EPSG:32755"))
proj_crs_get_geodetic_crs <- function(x) {
  ptr <- proj_crs_get_geodetic_crs_(x)
  structure(ptr, class = "projr_crs", definition = NA_character_)
}

#' Get ellipsoid parameters
#' @param x a `projr_crs` object
#' @return list with `name`, `semi_major`, `semi_minor`, `inv_flattening`,
#'   `is_semi_minor_computed`
#' @export
#' @examples
#' proj_get_ellipsoid(proj_crs("EPSG:4326"))
#' proj_get_ellipsoid(proj_crs("EPSG:4283"))
proj_get_ellipsoid <- function(x) proj_get_ellipsoid_params_(x)

# ---------------------------------------------------------------------------
# Identification
# ---------------------------------------------------------------------------

#' Identify a CRS from its definition
#'
#' Given a CRS (especially one parsed from WKT), find matching entries in the
#' PROJ database with confidence scores.
#'
#' @param x a `projr_crs` object
#' @param auth_name optional authority to restrict search (e.g. "EPSG")
#' @return data.frame with `authority`, `code`, `confidence`
#' @export
#' @examples
#' crs <- proj_crs("+proj=longlat +datum=WGS84 +type=crs")
#' proj_identify(crs)
proj_identify <- function(x, auth_name = NULL) {
  result <- proj_identify_(x, auth_name %||% "")
  data.frame(authority = result$authority,
             code = result$code,
             confidence = result$confidence,
             stringsAsFactors = FALSE)
}

# ---------------------------------------------------------------------------
# Factors
# ---------------------------------------------------------------------------

#' Cartographic projection distortion factors
#'
#' Compute scale, angular distortion, Tissot indicatrix parameters and
#' partial derivatives at given geographic coordinates for a projected CRS.
#'
#' @param lon,lat numeric vectors of geographic coordinates (degrees)
#' @param crs projected CRS definition string
#' @return data.frame with distortion metrics
#' @export
#' @examples
#' proj_factors(seq(140, 155, by = 5), rep(-42, 4),
#'              "+proj=utm +zone=55 +datum=WGS84")
proj_factors <- function(lon, lat, crs) {
  result <- proj_factors_(as.double(lon), as.double(lat), crs)
  as.data.frame(result)
}

# ---------------------------------------------------------------------------
# Version / Database
# ---------------------------------------------------------------------------

#' PROJ version info
#' @return list with `version`, `searchpath`, `paths`
#' @export
proj_version <- function() proj_version_()

#' List database authorities
#' @return character vector
#' @export
proj_get_authorities <- function() proj_get_authorities_()

#' List codes for an authority and type
#' @param auth authority name (e.g. "EPSG")
#' @param type object type (e.g. "ProjectedCRS", "GeographicCRS", "Ellipsoid")
#' @return character vector
#' @export
#' @examples
#' head(proj_get_codes("EPSG", "Ellipsoid"))
proj_get_codes <- function(auth, type = "CRS") {
  proj_get_codes_(auth, type)
}

#' Path to the PROJ database
#' @return character string
#' @export
proj_db_path <- function() proj_db_path_()
