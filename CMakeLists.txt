CMAKE_MINIMUM_REQUIRED(VERSION 3.23)
PROJECT(Shell)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_BUILD_TYPE Debug)

include(FetchContent)
include(CTest)

FetchContent_Declare(
  doctest
  URL https://github.com/doctest/doctest/archive/refs/tags/v2.4.12.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(doctest)

# ---- the shell ----
file(GLOB SOURCES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB HEADERS CONFIGURE_DEPENDS "include/*.hpp")

ADD_EXECUTABLE(ChSh)
# ChSh = Chetan Shell BTW

TARGET_INCLUDE_DIRECTORIES(ChSh
  PRIVATE
    include
)

TARGET_SOURCES(ChSh
  PRIVATE
    ${SOURCES}
    ${HEADERS}
)

# ---- the tests ----
ADD_EXECUTABLE(ChSh_Tests
  tests/tests.cpp
  src/parser.cpp
)

TARGET_INCLUDE_DIRECTORIES(ChSh_Tests
  PRIVATE
    include
)

TARGET_LINK_LIBRARIES(ChSh_Tests PRIVATE doctest::doctest)

ADD_TEST(NAME ChSh_Tests COMMAND ChSh_Tests)
