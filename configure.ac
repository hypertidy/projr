AC_INIT([projr], [0.0.1])

# Find PROJ using pkg-config
PKG_CHECK_MODULES([PROJ], [proj >= 9.0.0], [
  PKG_CPPFLAGS="${PROJ_CFLAGS}"
  PKG_LIBS="${PROJ_LIBS}"
], [
  # Fallback: try proj_api directly
  AC_CHECK_LIB([proj], [proj_create], [
    PKG_LIBS="-lproj"
  ], [
    AC_MSG_ERROR([PROJ library not found. Install PROJ >= 9.0.0])
  ])
])

AC_SUBST([PKG_CPPFLAGS])
AC_SUBST([PKG_LIBS])
AC_CONFIG_FILES([src/Makevars])
AC_OUTPUT
