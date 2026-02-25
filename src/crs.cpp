#include <cpp11.hpp>
#include <proj.h>
#include <string>

using namespace cpp11;

// ---------------------------------------------------------------------------
// Helper: assign const char* to writable::strings slot, NA if NULL
// ---------------------------------------------------------------------------
static void set_string_or_na(writable::strings& out, int i, const char* s) {
  if (s) {
    out[i] = s;
  } else {
    out[i] = NA_STRING;
  }
}

// Custom deleter — PJ is incomplete type, must use proj_destroy not delete
static void pj_deleter(PJ* p) {
  if (p) proj_destroy(p);
}

// ---------------------------------------------------------------------------
// CRS creation — returns external pointer
// ---------------------------------------------------------------------------

[[cpp11::register]]
sexp proj_crs_create_(std::string definition) {
  PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
  PJ* pj = proj_create(ctx, definition.c_str());
  if (!pj) {
    int err = proj_context_errno(ctx);
    stop("PROJ error: %s", proj_context_errno_string(ctx, err));
  }
  return as_sexp(external_pointer<PJ>(pj, false, pj_deleter));
}

[[cpp11::register]]
sexp proj_crs_from_wkt_(std::string wkt) {
  PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
  PROJ_STRING_LIST warnings = NULL;
  PROJ_STRING_LIST errors = NULL;
  PJ* pj = proj_create_from_wkt(ctx, wkt.c_str(), NULL,
                                &warnings, &errors);
  if (errors) {
    std::string msg = errors[0] ? errors[0] : "unknown WKT parse error";
    proj_string_list_destroy(errors);
    proj_string_list_destroy(warnings);
    if (pj) proj_destroy(pj);
    stop("WKT error: %s", msg.c_str());
  }
  proj_string_list_destroy(warnings);
  proj_string_list_destroy(errors);
  if (!pj) stop("Failed to create CRS from WKT");

  return as_sexp(external_pointer<PJ>(pj, false, pj_deleter));
}

// ---------------------------------------------------------------------------
// Export
// ---------------------------------------------------------------------------

[[cpp11::register]]
std::string proj_as_wkt_(sexp pj_xptr, std::string type) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");

  PJ_WKT_TYPE wt = PJ_WKT2_2019;
  if (type == "WKT2_2019" || type == "WKT2:2019") wt = PJ_WKT2_2019;
  else if (type == "WKT2_2019_SIMPLIFIED") wt = PJ_WKT2_2019_SIMPLIFIED;
  else if (type == "WKT2_2015" || type == "WKT2:2015") wt = PJ_WKT2_2015;
  else if (type == "WKT2_2015_SIMPLIFIED") wt = PJ_WKT2_2015_SIMPLIFIED;
  else if (type == "WKT1_GDAL") wt = PJ_WKT1_GDAL;
  else if (type == "WKT1_ESRI") wt = PJ_WKT1_ESRI;
  else stop("Unknown WKT type: %s", type.c_str());

  const char* s = proj_as_wkt(PJ_DEFAULT_CTX, pj, wt, NULL);
  if (!s) stop("Failed to export as WKT");
  return std::string(s);
}

[[cpp11::register]]
std::string proj_as_proj_string_(sexp pj_xptr) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");
  const char* s = proj_as_proj_string(PJ_DEFAULT_CTX, pj, PJ_PROJ_5, NULL);
  if (!s) stop("Failed to export as PROJ string");
  return std::string(s);
}

[[cpp11::register]]
std::string proj_as_projjson_(sexp pj_xptr) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");
  const char* s = proj_as_projjson(PJ_DEFAULT_CTX, pj, NULL);
  if (!s) stop("Failed to export as PROJJSON");
  return std::string(s);
}

// ---------------------------------------------------------------------------
// Inspection
// ---------------------------------------------------------------------------

[[cpp11::register]]
std::string proj_get_type_(sexp pj_xptr) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");
  PJ_TYPE tp = proj_get_type(pj);
  switch (tp) {
  case PJ_TYPE_UNKNOWN: return "Unknown";
  case PJ_TYPE_ELLIPSOID: return "Ellipsoid";
  case PJ_TYPE_PRIME_MERIDIAN: return "PrimeMeridian";
  case PJ_TYPE_GEODETIC_REFERENCE_FRAME: return "GeodeticReferenceFrame";
  case PJ_TYPE_DYNAMIC_GEODETIC_REFERENCE_FRAME: return "DynamicGeodeticReferenceFrame";
  case PJ_TYPE_VERTICAL_REFERENCE_FRAME: return "VerticalReferenceFrame";
  case PJ_TYPE_DYNAMIC_VERTICAL_REFERENCE_FRAME: return "DynamicVerticalReferenceFrame";
  case PJ_TYPE_DATUM_ENSEMBLE: return "DatumEnsemble";
  case PJ_TYPE_CRS: return "CRS";
  case PJ_TYPE_GEODETIC_CRS: return "GeodeticCRS";
  case PJ_TYPE_GEOCENTRIC_CRS: return "GeocentricCRS";
  case PJ_TYPE_GEOGRAPHIC_CRS: return "GeographicCRS";
  case PJ_TYPE_GEOGRAPHIC_2D_CRS: return "Geographic2DCRS";
  case PJ_TYPE_GEOGRAPHIC_3D_CRS: return "Geographic3DCRS";
  case PJ_TYPE_VERTICAL_CRS: return "VerticalCRS";
  case PJ_TYPE_PROJECTED_CRS: return "ProjectedCRS";
  case PJ_TYPE_COMPOUND_CRS: return "CompoundCRS";
  case PJ_TYPE_TEMPORAL_CRS: return "TemporalCRS";
  case PJ_TYPE_ENGINEERING_CRS: return "EngineeringCRS";
  case PJ_TYPE_BOUND_CRS: return "BoundCRS";
  case PJ_TYPE_OTHER_CRS: return "OtherCRS";
  case PJ_TYPE_CONVERSION: return "Conversion";
  case PJ_TYPE_TRANSFORMATION: return "Transformation";
  case PJ_TYPE_CONCATENATED_OPERATION: return "ConcatenatedOperation";
  case PJ_TYPE_OTHER_COORDINATE_OPERATION: return "OtherCoordinateOperation";
  case PJ_TYPE_TEMPORAL_DATUM: return "TemporalDatum";
  case PJ_TYPE_ENGINEERING_DATUM: return "EngineeringDatum";
  case PJ_TYPE_PARAMETRIC_DATUM: return "ParametricDatum";
  case PJ_TYPE_DERIVED_PROJECTED_CRS: return "DerivedProjectedCRS";
  case PJ_TYPE_COORDINATE_METADATA: return "CoordinateMetadata";
  default: return "Unknown";
  }
}

[[cpp11::register]]
std::string proj_get_name_(sexp pj_xptr) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");
  const char* n = proj_get_name(pj);
  return n ? std::string(n) : std::string();
}

[[cpp11::register]]
list proj_get_id_(sexp pj_xptr, int index) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");
  const char* auth = proj_get_id_auth_name(pj, index);
  const char* code = proj_get_id_code(pj, index);

  writable::strings auth_out(1), code_out(1);
  set_string_or_na(auth_out, 0, auth);
  set_string_or_na(code_out, 0, code);

  using namespace cpp11::literals;
  return writable::list({
    "authority"_nm = auth_out,
      "code"_nm = code_out
  });
}

[[cpp11::register]]
bool proj_is_crs_(sexp pj_xptr) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");
  return proj_is_crs(pj) != 0;
}

[[cpp11::register]]
list proj_get_area_of_use_(sexp pj_xptr) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");
  double w, s, e, n;
  const char* area_name = NULL;
  int ok = proj_get_area_of_use(PJ_DEFAULT_CTX, pj, &w, &s, &e, &n, &area_name);
  if (!ok) stop("Failed to get area of use");

  writable::strings name_out(1);
  set_string_or_na(name_out, 0, area_name);

  using namespace cpp11::literals;
  return writable::list({
    "west"_nm = w, "south"_nm = s, "east"_nm = e, "north"_nm = n,
      "name"_nm = name_out
  });
}

// ---------------------------------------------------------------------------
// CRS decomposition
// ---------------------------------------------------------------------------

[[cpp11::register]]
sexp proj_crs_get_geodetic_crs_(sexp pj_xptr) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");
  PJ* gcrs = proj_crs_get_geodetic_crs(PJ_DEFAULT_CTX, pj);
  if (!gcrs) stop("Failed to get geodetic CRS");
  return as_sexp(external_pointer<PJ>(gcrs, false, pj_deleter));
}

[[cpp11::register]]
list proj_get_ellipsoid_params_(sexp pj_xptr) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");
  PJ* ellps = proj_get_ellipsoid(PJ_DEFAULT_CTX, pj);
  if (!ellps) stop("Failed to get ellipsoid");

  double semi_major, semi_minor, inv_flat;
  int is_semi_minor_computed;
  proj_ellipsoid_get_parameters(PJ_DEFAULT_CTX, ellps,
                                &semi_major, &semi_minor,
                                &is_semi_minor_computed, &inv_flat);
                                const char* ename = proj_get_name(ellps);

                                writable::strings name_out(1);
                                set_string_or_na(name_out, 0, ename);

                                proj_destroy(ellps);

                                using namespace cpp11::literals;
                                return writable::list({
                                  "name"_nm = name_out,
                                    "semi_major"_nm = semi_major,
                                    "semi_minor"_nm = semi_minor,
                                    "inv_flattening"_nm = inv_flat,
                                    "is_semi_minor_computed"_nm = (bool)is_semi_minor_computed
                                });
}

// ---------------------------------------------------------------------------
// CRS identification
// ---------------------------------------------------------------------------

[[cpp11::register]]
list proj_identify_(sexp pj_xptr, std::string auth_name) {
  auto* pj = external_pointer<PJ>(pj_xptr).get();
  if (!pj) stop("NULL PJ pointer");

  int* confidence = NULL;
  PJ_OBJ_LIST* results = proj_identify(PJ_DEFAULT_CTX, pj,
                                       auth_name.empty() ? NULL : auth_name.c_str(),
                                       NULL, &confidence);

  if (!results) {
    writable::strings empty_s;
    writable::integers empty_i;
    using namespace cpp11::literals;
    return writable::list({"authority"_nm = empty_s,
                          "code"_nm = empty_s,
                          "confidence"_nm = empty_i});
  }

  int n = proj_list_get_count(results);
  writable::strings auths(n), codes(n);
  writable::integers confs(n);

  for (int i = 0; i < n; i++) {
    PJ* obj = proj_list_get(PJ_DEFAULT_CTX, results, i);
    set_string_or_na(auths, i, proj_get_id_auth_name(obj, 0));
    set_string_or_na(codes, i, proj_get_id_code(obj, 0));
    confs[i] = confidence[i];
    proj_destroy(obj);
  }
  proj_int_list_destroy(confidence);
  proj_list_destroy(results);

  using namespace cpp11::literals;
  return writable::list({"authority"_nm = auths, "code"_nm = codes,
                        "confidence"_nm = confs});
}

// ---------------------------------------------------------------------------
// Projection factors
// ---------------------------------------------------------------------------

[[cpp11::register]]
list proj_factors_(doubles lon, doubles lat, std::string crs_def) {
  PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
  PJ* P = proj_create(ctx, crs_def.c_str());
  if (!P) {
    int err = proj_context_errno(ctx);
    stop("PROJ error: %s", proj_context_errno_string(ctx, err));
  }

  R_xlen_t n = lon.size();
  if (lat.size() != n) { proj_destroy(P); stop("lon and lat must be same length"); }

  writable::doubles h(n), k(n), s(n), omega(n), theta_p(n), conv(n),
  a_scl(n), b_scl(n),
  dx_dlam(n), dx_dphi(n), dy_dlam(n), dy_dphi(n);

  for (R_xlen_t i = 0; i < n; i++) {
    if (ISNAN(lon[i]) || ISNAN(lat[i])) {
      h[i] = k[i] = s[i] = omega[i] = theta_p[i] = conv[i] = NA_REAL;
      a_scl[i] = b_scl[i] = NA_REAL;
      dx_dlam[i] = dx_dphi[i] = dy_dlam[i] = dy_dphi[i] = NA_REAL;
      continue;
    }
    PJ_COORD lp = proj_coord(proj_torad(lon[i]), proj_torad(lat[i]), 0, 0);
    PJ_FACTORS f = proj_factors(P, lp);
    h[i] = f.meridional_scale;
    k[i] = f.parallel_scale;
    s[i] = f.areal_scale;
    omega[i] = proj_todeg(f.angular_distortion);
    theta_p[i] = proj_todeg(f.meridian_parallel_angle);
    conv[i] = proj_todeg(f.meridian_convergence);
    a_scl[i] = f.tissot_semimajor;
    b_scl[i] = f.tissot_semiminor;
    dx_dlam[i] = f.dx_dlam;
    dx_dphi[i] = f.dx_dphi;
    dy_dlam[i] = f.dy_dlam;
    dy_dphi[i] = f.dy_dphi;
  }
  proj_destroy(P);

  using namespace cpp11::literals;
  return writable::list({
    "meridional_scale"_nm = h, "parallel_scale"_nm = k,
      "areal_scale"_nm = s, "angular_distortion"_nm = omega,
      "meridian_parallel_angle"_nm = theta_p,
      "meridian_convergence"_nm = conv,
      "tissot_semimajor"_nm = a_scl, "tissot_semiminor"_nm = b_scl,
      "dx_dlam"_nm = dx_dlam, "dx_dphi"_nm = dx_dphi,
      "dy_dlam"_nm = dy_dlam, "dy_dphi"_nm = dy_dphi
  });
}

// ---------------------------------------------------------------------------
// Version / info
// ---------------------------------------------------------------------------

[[cpp11::register]]
list proj_version_() {
  PJ_INFO info = proj_info();

  writable::strings version(1), searchpath(1), paths(1);
  if (info.version) version[0] = info.version; else version[0] = "";
  if (info.searchpath) searchpath[0] = info.searchpath; else searchpath[0] = "";
  if (info.paths && info.paths[0]) paths[0] = info.paths[0]; else paths[0] = "";

  using namespace cpp11::literals;
  return writable::list({
    "version"_nm = version,
      "searchpath"_nm = searchpath,
      "paths"_nm = paths
  });
}

// ---------------------------------------------------------------------------
// Database queries
// ---------------------------------------------------------------------------

[[cpp11::register]]
strings proj_get_authorities_() {
  PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
  PROJ_STRING_LIST auths = proj_get_authorities_from_database(ctx);
  if (!auths) {
    writable::strings empty;
    return empty;
  }

  int n = 0;
  for (auto p = auths; *p; p++) n++;

  writable::strings out(n);
  for (int i = 0; i < n; i++) {
    out[i] = auths[i];
  }
  proj_string_list_destroy(auths);
  return out;
}

[[cpp11::register]]
strings proj_get_codes_(std::string auth, std::string type_str) {
  PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;

  PJ_TYPE pj_type = PJ_TYPE_CRS;
  if (type_str == "GeographicCRS" || type_str == "Geographic2DCRS")
    pj_type = PJ_TYPE_GEOGRAPHIC_2D_CRS;
  else if (type_str == "Geographic3DCRS") pj_type = PJ_TYPE_GEOGRAPHIC_3D_CRS;
  else if (type_str == "ProjectedCRS") pj_type = PJ_TYPE_PROJECTED_CRS;
  else if (type_str == "VerticalCRS") pj_type = PJ_TYPE_VERTICAL_CRS;
  else if (type_str == "CompoundCRS") pj_type = PJ_TYPE_COMPOUND_CRS;
  else if (type_str == "Ellipsoid") pj_type = PJ_TYPE_ELLIPSOID;
  else if (type_str == "PrimeMeridian") pj_type = PJ_TYPE_PRIME_MERIDIAN;
  else if (type_str == "Datum" || type_str == "GeodeticReferenceFrame")
    pj_type = PJ_TYPE_GEODETIC_REFERENCE_FRAME;
  else if (type_str == "Conversion") pj_type = PJ_TYPE_CONVERSION;
  else if (type_str == "Transformation") pj_type = PJ_TYPE_TRANSFORMATION;

  PROJ_STRING_LIST codes = proj_get_codes_from_database(ctx,
                                                        auth.c_str(), pj_type, 1);
  if (!codes) {
    writable::strings empty;
    return empty;
  }

  int n = 0;
  for (auto p = codes; *p; p++) n++;

  writable::strings out(n);
  for (int i = 0; i < n; i++) out[i] = codes[i];
  proj_string_list_destroy(codes);
  return out;
}

[[cpp11::register]]
std::string proj_db_path_() {
  const char* p = proj_context_get_database_path(PJ_DEFAULT_CTX);
  return p ? std::string(p) : std::string();
}
