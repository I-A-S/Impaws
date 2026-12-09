include(FetchContent)

FetchContent_Declare(
  glm
  GIT_REPOSITORY https://github.com/g-truc/glm
  GIT_TAG        1.0.3
  OVERRIDE_FIND_PACKAGE
)

FetchContent_Declare(
  meshoptimizer
  GIT_REPOSITORY https://github.com/zeux/meshoptimizer
  GIT_TAG        v1.3
  OVERRIDE_FIND_PACKAGE
)

FetchContent_Declare(
  earcut
  GIT_REPOSITORY https://github.com/mapbox/earcut.hpp
  GIT_TAG        v3.2.4
  OVERRIDE_FIND_PACKAGE
)

FetchContent_MakeAvailable(glm meshoptimizer earcut)
