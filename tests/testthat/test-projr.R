test_that("proj_trans_xy works", {
  result <- proj_trans_xy(147, -42, "OGC:CRS84", "EPSG:32755")
  expect_named(result, c("x", "y"))
  expect_length(result$x, 1)
  expect_true(result$x > 0)
  expect_true(result$y < 0)  # southern hemisphere UTM northing
})

test_that("proj_trans_xyz works for geocentric", {
  result <- proj_trans_xyz(147, -42, 0, "OGC:CRS84", "EPSG:4978")
  expect_named(result, c("x", "y", "z"))
  expect_length(result$z, 1)
})

test_that("proj_trans (option B) xy returns only x,y", {
  result <- proj_trans(147, -42, source = "OGC:CRS84", target = "EPSG:32755")
  expect_named(result, c("x", "y"))
})

test_that("proj_trans (option B) xyz returns x,y,z", {
  result <- proj_trans(147, -42, z = 0, source = "OGC:CRS84", target = "EPSG:4978")
  expect_named(result, c("x", "y", "z"))
})

test_that("proj_transform inverse round-trips", {
  fwd <- proj_transform(147, -42,
                         source = "OGC:CRS84", target = "EPSG:32755")
  inv <- proj_transform(fwd$x, fwd$y,
                         source = "OGC:CRS84", target = "EPSG:32755",
                         direction = "inverse")
  expect_equal(inv$x, 147, tolerance = 1e-8)
  expect_equal(inv$y, -42, tolerance = 1e-8)
})

test_that("all three interfaces agree", {
  a <- proj_trans_xy(147, -42, "OGC:CRS84", "EPSG:32755")
  b <- proj_trans(147, -42, source = "OGC:CRS84", target = "EPSG:32755")
  c <- proj_transform(147, -42, source = "OGC:CRS84", target = "EPSG:32755")
  expect_equal(a$x, b$x)
  expect_equal(a$y, b$y)
  expect_equal(a$x, c$x)
})

test_that("NA propagation", {
  result <- proj_trans_xy(c(147, NA), c(-42, -42), "OGC:CRS84", "EPSG:32755")
  expect_false(is.na(result$x[1]))
  expect_true(is.na(result$x[2]))
})

test_that("vectorized input", {
  lon <- seq(140, 155, by = 5)
  lat <- rep(-42, length(lon))
  result <- proj_trans_xy(lon, lat, "OGC:CRS84", "EPSG:32755")
  expect_length(result$x, length(lon))
  # eastings should increase with longitude in UTM 55S
  expect_true(all(diff(result$x) > 0))
})

test_that("proj_trans_bounds works", {
  b <- proj_trans_bounds(140, -50, 155, -35, "OGC:CRS84", "EPSG:32755")
  expect_named(b, c("xmin", "ymin", "xmax", "ymax"))
  expect_true(b["xmin"] < b["xmax"])
  expect_true(b["ymin"] < b["ymax"])
})

test_that("proj_crs creation and print", {
  crs <- proj_crs("EPSG:4326")
  expect_s3_class(crs, "projr_crs")
  expect_output(print(crs), "WGS 84")
  expect_output(print(crs), "GeographicCRS")
})

test_that("WKT export variants", {
  crs <- proj_crs("EPSG:4326")
  wkt2 <- proj_as_wkt(crs, "WKT2_2019")
  wkt1 <- proj_as_wkt(crs, "WKT1_GDAL")
  expect_match(wkt2, "GEOGCRS")
  expect_match(wkt1, "GEOGCS")
})

test_that("CRS decomposition", {
  crs <- proj_crs("EPSG:32755")
  gcrs <- proj_crs_get_geodetic_crs(crs)
  expect_s3_class(gcrs, "projr_crs")
  expect_equal(proj_get_type(gcrs), "Geographic2DCRS")

  e <- proj_get_ellipsoid(crs)
  expect_equal(e$name, "WGS 84")
  expect_equal(e$semi_major, 6378137, tolerance = 1)
})

test_that("proj_identify finds EPSG:4326", {
  crs <- proj_crs("+proj=longlat +datum=WGS84 +type=crs")
  ids <- proj_identify(crs)
  expect_true("4326" %in% ids$code)
})

test_that("proj_factors returns expected columns", {
  f <- proj_factors(147, -42, "+proj=utm +zone=55 +datum=WGS84")
  expect_true("meridional_scale" %in% names(f))
  expect_true("tissot_semimajor" %in% names(f))
  expect_nrow(f, 1)
})

test_that("database queries", {
  auths <- proj_get_authorities()
  expect_true("EPSG" %in% auths)

  codes <- proj_get_codes("EPSG", "Ellipsoid")
  expect_true(length(codes) > 10)

  expect_true(nchar(proj_db_path()) > 0)
})

test_that("proj_version returns info", {
  v <- proj_version()
  expect_true("version" %in% names(v))
  expect_match(v$version, "\\d+\\.\\d+")
})
