# vcpkg's luajit has no CMake package: defines the target luajit::luajit.
if(NOT TARGET luajit::luajit)
  find_path(LUAJIT_INCLUDE_DIR luajit.h PATH_SUFFIXES luajit luajit-2.1 REQUIRED)
  # Elsewhere than on Windows, lua51 is the library of the port lua51.
  if(WIN32)
    find_library(LUAJIT_LIBRARY NAMES lua51 REQUIRED)
  else()
    find_library(LUAJIT_LIBRARY NAMES luajit-5.1 luajit REQUIRED)
  endif()
  add_library(luajit::luajit UNKNOWN IMPORTED)
  set_target_properties(luajit::luajit PROPERTIES
    IMPORTED_LOCATION "${LUAJIT_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${LUAJIT_INCLUDE_DIR}")
  if(UNIX AND NOT APPLE)
    set_property(TARGET luajit::luajit PROPERTY
      INTERFACE_LINK_LIBRARIES m ${CMAKE_DL_LIBS})
  endif()
endif()
