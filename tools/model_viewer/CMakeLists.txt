# Standalone model viewer for src/models (no gameplay code). Build after the main build so the
# vendored raylib library exists:
#   cmake -S tools/model_viewer -B build-viewer -DDIGGER_RAYLIB_LIB=$PWD/build-models/third_party/raylib/raylib/libraylib.a
#   cmake --build build-viewer -j4 && ln -sf $PWD/assets build-viewer/assets
#   xvfb-run -a -s "-screen 0 1280x720x24" ./build-viewer/mviewer --model cars --cam 6,4,12 --target 0,0.8,0 --out cars.png
# Models: see models::showcase() (cars, car, block, block9, shop, garage, entrance, people, items,
# items2, creatures, shelter, shelter2, props, trees, playground, sport). Prints the triangle count.
cmake_minimum_required(VERSION 3.16)
project(mviewer C CXX)
set(CMAKE_CXX_STANDARD 17)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()
get_filename_component(R ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)
set(DIGGER_RAYLIB_LIB "${R}/build/third_party/raylib/raylib/libraylib.a" CACHE FILEPATH "prebuilt raylib")
file(GLOB SRCS CONFIGURE_DEPENDS ${R}/src/models/*.cpp ${R}/src/gfx/*.cpp ${R}/src/tex/*.cpp ${R}/src/core/*.cpp)
add_executable(mviewer main.cpp ${SRCS})
target_include_directories(mviewer PRIVATE ${R}/src ${R}/third_party/raylib/src)
target_compile_definitions(mviewer PRIVATE DIGGER_DESKTOP=1)
target_link_libraries(mviewer PRIVATE ${DIGGER_RAYLIB_LIB} pthread m dl GL X11)
