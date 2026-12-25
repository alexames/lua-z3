# vcpkg's luajit has no CMake package: defines the target luajit::luajit.
if(NOT TARGET luajit::luajit)
  find_path(LUAJIT_INCLUDE_DIR luajit.h PATH_SUFFIXES luajit luajit-2.1 REQUIRED)
  find_library(LUAJIT_LIBRARY NAMES lua51 luajit-5.1 luajit REQUIRED)
  add_library(luajit::luajit UNKNOWN IMPORTED)
  set_target_properties(luajit::luajit PROPERTIES
    IMPORTED_LOCATION "${LUAJIT_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${LUAJIT_INCLUDE_DIR}")
  if(UNIX AND NOT APPLE)
    set_property(TARGET luajit::luajit PROPERTY
      INTERFACE_LINK_LIBRARIES m ${CMAKE_DL_LIBS})
  endif()
endif()
