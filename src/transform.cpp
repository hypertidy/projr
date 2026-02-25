#include <cpp11.hpp>
#include <proj.h>

using namespace cpp11;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static void check_pj(PJ* P, PJ_CONTEXT* ctx, const char* label) {
 if (!P) {
   int err = proj_context_errno(ctx);
   const char* msg = proj_context_errno_string(ctx, err);
   stop("PROJ error (%s): %s", label, msg ? msg : "unknown");
 }
}

static PJ* make_norm(PJ_CONTEXT* ctx, const char* src, const char* tgt) {
 PJ* P = proj_create_crs_to_crs(ctx, src, tgt, NULL);
 check_pj(P, ctx, "create_crs_to_crs");
 PJ* norm = proj_normalize_for_visualization(ctx, P);
 proj_destroy(P);
 check_pj(norm, ctx, "normalize_for_visualization");
 return norm;
}

// ---------------------------------------------------------------------------
// Option A: separate typed functions  proj_trans_xy / _xyz / _xyzt
// ---------------------------------------------------------------------------

[[cpp11::register]]
list proj_trans_xy_(doubles x, doubles y,
                    std::string source, std::string target) {
 PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
 PJ* P = make_norm(ctx, source.c_str(), target.c_str());

 R_xlen_t n = x.size();
 if (y.size() != n) {
   proj_destroy(P);
   stop("x and y must be the same length");
 }

 writable::doubles xo(n), yo(n);

 for (R_xlen_t i = 0; i < n; i++) {
   if (ISNAN(x[i]) || ISNAN(y[i])) {
     xo[i] = NA_REAL; yo[i] = NA_REAL;
     continue;
   }
   PJ_COORD a = proj_coord(x[i], y[i], 0, HUGE_VAL);
   PJ_COORD b = proj_trans(P, PJ_FWD, a);
   if (b.v[0] == HUGE_VAL) {
     xo[i] = NA_REAL; yo[i] = NA_REAL;
   } else {
     xo[i] = b.v[0]; yo[i] = b.v[1];
   }
 }
 proj_destroy(P);

 using namespace cpp11::literals;
 return writable::list({"x"_nm = xo, "y"_nm = yo});
}

[[cpp11::register]]
list proj_trans_xyz_(doubles x, doubles y, doubles z,
                     std::string source, std::string target) {
 PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
 PJ* P = make_norm(ctx, source.c_str(), target.c_str());

 R_xlen_t n = x.size();
 if (y.size() != n || z.size() != n) {
   proj_destroy(P);
   stop("x, y, and z must be the same length");
 }

 writable::doubles xo(n), yo(n), zo(n);

 for (R_xlen_t i = 0; i < n; i++) {
   if (ISNAN(x[i]) || ISNAN(y[i]) || ISNAN(z[i])) {
     xo[i] = NA_REAL; yo[i] = NA_REAL; zo[i] = NA_REAL;
     continue;
   }
   PJ_COORD a = proj_coord(x[i], y[i], z[i], HUGE_VAL);
   PJ_COORD b = proj_trans(P, PJ_FWD, a);
   if (b.v[0] == HUGE_VAL) {
     xo[i] = NA_REAL; yo[i] = NA_REAL; zo[i] = NA_REAL;
   } else {
     xo[i] = b.v[0]; yo[i] = b.v[1]; zo[i] = b.v[2];
   }
 }
 proj_destroy(P);

 using namespace cpp11::literals;
 return writable::list({"x"_nm = xo, "y"_nm = yo, "z"_nm = zo});
}

[[cpp11::register]]
list proj_trans_xyzt_(doubles x, doubles y, doubles z, doubles t,
                      std::string source, std::string target) {
 PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
 PJ* P = make_norm(ctx, source.c_str(), target.c_str());

 R_xlen_t n = x.size();
 if (y.size() != n || z.size() != n || t.size() != n) {
   proj_destroy(P);
   stop("x, y, z, and t must be the same length");
 }

 writable::doubles xo(n), yo(n), zo(n), to(n);

 for (R_xlen_t i = 0; i < n; i++) {
   if (ISNAN(x[i]) || ISNAN(y[i])) {
     xo[i] = NA_REAL; yo[i] = NA_REAL;
     zo[i] = NA_REAL; to[i] = NA_REAL;
     continue;
   }
   PJ_COORD a = proj_coord(x[i], y[i], z[i], t[i]);
   PJ_COORD b = proj_trans(P, PJ_FWD, a);
   if (b.v[0] == HUGE_VAL) {
     xo[i] = NA_REAL; yo[i] = NA_REAL;
     zo[i] = NA_REAL; to[i] = NA_REAL;
   } else {
     xo[i] = b.v[0]; yo[i] = b.v[1];
     zo[i] = b.v[2]; to[i] = b.v[3];
   }
 }
 proj_destroy(P);

 using namespace cpp11::literals;
 return writable::list({"x"_nm = xo, "y"_nm = yo,
                         "z"_nm = zo, "t"_nm = to});
}

// ---------------------------------------------------------------------------
// Option B: single entry point, variable args at C level
// ---------------------------------------------------------------------------

[[cpp11::register]]
list proj_trans_v_(doubles x, doubles y,
                   sexp z_sxp, sexp t_sxp,
                   std::string source, std::string target) {
 PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
 PJ* P = make_norm(ctx, source.c_str(), target.c_str());

 R_xlen_t n = x.size();
 if (y.size() != n) {
   proj_destroy(P);
   stop("x and y must be the same length");
 }

 bool has_z = (z_sxp != R_NilValue);
 bool has_t = (t_sxp != R_NilValue);

 doubles z_in = has_z ? cpp11::as_cpp<doubles>(z_sxp) : doubles();
 doubles t_in = has_t ? cpp11::as_cpp<doubles>(t_sxp) : doubles();

 if (has_z && z_in.size() != n) { proj_destroy(P); stop("z must match x length"); }
 if (has_t && t_in.size() != n) { proj_destroy(P); stop("t must match x length"); }

 writable::doubles xo(n), yo(n);
 writable::doubles zo, to;
 if (has_z) zo = writable::doubles(n);
 if (has_t) to = writable::doubles(n);

 for (R_xlen_t i = 0; i < n; i++) {
   if (ISNAN(x[i]) || ISNAN(y[i])) {
     xo[i] = NA_REAL; yo[i] = NA_REAL;
     if (has_z) zo[i] = NA_REAL;
     if (has_t) to[i] = NA_REAL;
     continue;
   }
   double zi = has_z ? z_in[i] : 0.0;
   double ti = has_t ? t_in[i] : HUGE_VAL;
   PJ_COORD a = proj_coord(x[i], y[i], zi, ti);
   PJ_COORD b = proj_trans(P, PJ_FWD, a);
   if (b.v[0] == HUGE_VAL) {
     xo[i] = NA_REAL; yo[i] = NA_REAL;
     if (has_z) zo[i] = NA_REAL;
     if (has_t) to[i] = NA_REAL;
   } else {
     xo[i] = b.v[0]; yo[i] = b.v[1];
     if (has_z) zo[i] = b.v[2];
     if (has_t) to[i] = b.v[3];
   }
 }
 proj_destroy(P);

 using namespace cpp11::literals;
 if (has_z && has_t) {
   return writable::list({"x"_nm = xo, "y"_nm = yo,
                           "z"_nm = zo, "t"_nm = to});
 } else if (has_z) {
   return writable::list({"x"_nm = xo, "y"_nm = yo, "z"_nm = zo});
 } else {
   return writable::list({"x"_nm = xo, "y"_nm = yo});
 }
}

// ---------------------------------------------------------------------------
// Option C: inverse transform — all variants get _inv siblings,
//           or a direction argument?  Here: direction enum
// ---------------------------------------------------------------------------

[[cpp11::register]]
list proj_trans_dir_(doubles x, doubles y,
                     sexp z_sxp, sexp t_sxp,
                     std::string source, std::string target,
                     int direction) {
 // direction: 1 = FWD, -1 = INV, 0 = IDENT
 PJ_DIRECTION dir;
 if (direction == 1) dir = PJ_FWD;
 else if (direction == -1) dir = PJ_INV;
 else dir = PJ_IDENT;

 PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
 PJ* P = make_norm(ctx, source.c_str(), target.c_str());

 R_xlen_t n = x.size();
 if (y.size() != n) { proj_destroy(P); stop("x and y must be same length"); }

 bool has_z = (z_sxp != R_NilValue);
 bool has_t = (t_sxp != R_NilValue);
 doubles z_in = has_z ? cpp11::as_cpp<doubles>(z_sxp) : doubles();
 doubles t_in = has_t ? cpp11::as_cpp<doubles>(t_sxp) : doubles();

 writable::doubles xo(n), yo(n);
 writable::doubles zo, to;
 if (has_z) zo = writable::doubles(n);
 if (has_t) to = writable::doubles(n);

 for (R_xlen_t i = 0; i < n; i++) {
   if (ISNAN(x[i]) || ISNAN(y[i])) {
     xo[i] = NA_REAL; yo[i] = NA_REAL;
     if (has_z) zo[i] = NA_REAL;
     if (has_t) to[i] = NA_REAL;
     continue;
   }
   double zi = has_z ? z_in[i] : 0.0;
   double ti = has_t ? t_in[i] : HUGE_VAL;
   PJ_COORD a = proj_coord(x[i], y[i], zi, ti);
   PJ_COORD b = proj_trans(P, dir, a);
   if (b.v[0] == HUGE_VAL) {
     xo[i] = NA_REAL; yo[i] = NA_REAL;
     if (has_z) zo[i] = NA_REAL;
     if (has_t) to[i] = NA_REAL;
   } else {
     xo[i] = b.v[0]; yo[i] = b.v[1];
     if (has_z) zo[i] = b.v[2];
     if (has_t) to[i] = b.v[3];
   }
 }
 proj_destroy(P);

 using namespace cpp11::literals;
 if (has_z && has_t) {
   return writable::list({"x"_nm = xo, "y"_nm = yo,
                           "z"_nm = zo, "t"_nm = to});
 } else if (has_z) {
   return writable::list({"x"_nm = xo, "y"_nm = yo, "z"_nm = zo});
 } else {
   return writable::list({"x"_nm = xo, "y"_nm = yo});
 }
}

// ---------------------------------------------------------------------------
// Bounds transformation
// ---------------------------------------------------------------------------

[[cpp11::register]]
doubles proj_trans_bounds_(double xmin, double ymin, double xmax, double ymax,
                           std::string source, std::string target,
                           int densify_pts) {
 PJ_CONTEXT* ctx = PJ_DEFAULT_CTX;
 PJ* P = make_norm(ctx, source.c_str(), target.c_str());

 double out_xmin, out_ymin, out_xmax, out_ymax;
 int status = proj_trans_bounds(ctx, P, PJ_FWD,
                                 xmin, ymin, xmax, ymax,
                                 &out_xmin, &out_ymin,
                                 &out_xmax, &out_ymax,
                                 densify_pts);
 proj_destroy(P);

 if (status == 0) {
   stop("proj_trans_bounds failed");
 }

 writable::doubles out(4);
 out[0] = out_xmin; out[1] = out_ymin;
 out[2] = out_xmax; out[3] = out_ymax;
 out.names() = {"xmin", "ymin", "xmax", "ymax"};
 return out;
}
