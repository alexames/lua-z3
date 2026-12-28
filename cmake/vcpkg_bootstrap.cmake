include(FetchContent)

set(CMAKE_TOOLCHAIN_FILE "${FETCHCONTENT_BASE_DIR}/vcpkg-src/scripts/buildsystems/vcpkg.cmake"
  CACHE STRING "Vcpkg toolchain file")

FetchContent_Declare(
  "vcpkg"
  GIT_REPOSITORY "https://github.com/microsoft/vcpkg.git"
  GIT_TAG        "359aa637b2a8d2d29d9c9a2790c5e11757e154c5"
)

FetchContent_MakeAvailable("vcpkg")
