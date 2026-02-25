# ---- Option A: typed variants ----

#' Transform xy coordinates
#'
#' @param x,y numeric vectors of coordinates (degrees for geographic CRS)
#' @param source,target CRS definition strings (EPSG codes, WKT, PROJ strings)
#' @return Named list with `x` and `y` numeric vectors
#' @export
#' @examples
#' proj_trans_xy(147:148, c(-42, -45), "OGC:CRS84", "EPSG:32755")
proj_trans_xy <- function(x, y, source, target) {
  proj_trans_xy_(as.double(x), as.double(y), source, target)
}

#' Transform xyz coordinates
#'
#' @inheritParams proj_trans_xy
#' @param z numeric vector of elevation/vertical values
#' @return Named list with `x`, `y`, and `z` numeric vectors
#' @export
#' @examples
#' proj_trans_xyz(147, -42, 100, "OGC:CRS84", "EPSG:4978")
proj_trans_xyz <- function(x, y, z, source, target) {
  proj_trans_xyz_(as.double(x), as.double(y), as.double(z), source, target)
}

#' Transform xyzt coordinates
#'
#' @inheritParams proj_trans_xyz
#' @param t numeric vector of time values (decimal year for dynamic CRS)
#' @return Named list with `x`, `y`, `z`, and `t` numeric vectors
#' @export
proj_trans_xyzt <- function(x, y, z, t, source, target) {
  proj_trans_xyzt_(as.double(x), as.double(y), as.double(z), as.double(t),
                   source, target)
}


# ---- Option B: single function, optional args, output shape matches input ----

#' Transform coordinates
#'
#' Transforms coordinates between CRS. Supply just x/y for 2D, add z for 3D,
#' add t for 4D. Output list shape mirrors input — you get back only the
#' components you put in.
#'
#' @param x,y numeric vectors (required)
#' @param z numeric vector or NULL
#' @param t numeric vector or NULL
#' @param source,target CRS definition strings
#' @return Named list of numeric vectors (x, y, and optionally z, t)
#' @export
#' @examples
#' # 2D
#' proj_trans(147:148, c(-42, -45), source = "OGC:CRS84", target = "EPSG:32755")
#'
#' # 3D — just add z
#' proj_trans(147, -42, z = 100, source = "OGC:CRS84", target = "EPSG:4978")
proj_trans <- function(x, y, z = NULL, t = NULL, source, target) {
  x <- as.double(x)
  y <- as.double(y)
  if (!is.null(z)) z <- as.double(z)
  if (!is.null(t)) t <- as.double(t)
  proj_trans_v_(x, y, z, t, source, target)
}


# ---- Option C: with direction for inverse ----

#' Transform coordinates with explicit direction
#'
#' @inheritParams proj_trans
#' @param direction One of `"forward"` (source to target),
#'   `"inverse"` (target to source), or `"identity"`.
#' @return Named list of numeric vectors
#' @export
#' @examples
#' # Forward
#' pt <- proj_transform(147, -42, source = "OGC:CRS84", target = "EPSG:32755")
#' # Inverse — swap conceptually without swapping source/target
#' proj_transform(pt$x, pt$y, source = "OGC:CRS84", target = "EPSG:32755",
#'                direction = "inverse")
proj_transform <- function(x, y, z = NULL, t = NULL,
                            source, target,
                            direction = c("forward", "inverse", "identity")) {
  direction <- match.arg(direction)
  dir_int <- switch(direction, forward = 1L, inverse = -1L, identity = 0L)
  x <- as.double(x)
  y <- as.double(y)
  if (!is.null(z)) z <- as.double(z)
  if (!is.null(t)) t <- as.double(t)
  proj_trans_dir_(x, y, z, t, source, target, dir_int)
}


# ---- Bounds ----

#' Transform a bounding box
#'
#' Handles densification, antimeridian crossings, and polar regions correctly.
#'
#' @param xmin,ymin,xmax,ymax extent in source CRS
#' @param source,target CRS definition strings
#' @param densify_pts number of points per edge for densification
#' @return Named numeric vector: xmin, ymin, xmax, ymax
#' @export
#' @examples
#' proj_trans_bounds(140, -50, 155, -35, "OGC:CRS84", "EPSG:32755")
proj_trans_bounds <- function(xmin, ymin, xmax, ymax,
                               source, target, densify_pts = 21L) {
  proj_trans_bounds_(as.double(xmin), as.double(ymin),
                     as.double(xmax), as.double(ymax),
                     source, target, as.integer(densify_pts))
}
