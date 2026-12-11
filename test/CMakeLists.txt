add_executable(assetkit_tests
  runner.c
  src/core/animation.c
  src/core/memory.c
  src/core/coord.c
  src/core/gsplat.c
  src/io/lgsc/import.c
  src/core/format_edge.c
  src/core/render.c
  src/io/common/package.c
  src/io/dae/exp/core.c
  src/io/dae/exp/material.c
  src/io/dae/exp/scene.c
  src/io/dae/exp/animation.c
  src/io/dae/exp/geometry.c
  src/io/dae/imp/scene.c
  src/io/dae/imp/animation_clip.c
  src/io/dae/imp/morph.c
  src/io/dae/imp/skin.c
  src/io/dae/imp/folder.c
  src/io/dae/imp/archive.c
  src/io/gltf/exp/core.c
  src/io/gltf/exp/material.c
  src/io/gltf/exp/textures.c
  src/io/gltf/exp/extensions.c
  src/io/gltf/exp/scene.c
  src/io/gltf/exp/animation.c
  src/io/obj/exp/core.c
  src/io/stl/exp/core.c
  src/io/ply/exp/core.c
  src/io/3mf/exp/core.c
  src/instance/test_instance_core.c
  src/material/material.c
)

target_include_directories(assetkit_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${PROJECT_SOURCE_DIR}/include
  ${PROJECT_SOURCE_DIR}/src
  ${PROJECT_SOURCE_DIR}/deps/cglm/include
  ${PROJECT_SOURCE_DIR}/deps/ds/include
)

ak_target_exporter_definitions(assetkit_tests PRIVATE)

target_link_libraries(assetkit_tests PRIVATE ${PROJECT_NAME})
target_link_libraries(assetkit_tests PRIVATE libdeflate::libdeflate_static)

add_test(NAME assetkit_tests COMMAND assetkit_tests)

if(AK_BUILD_CLI)
  add_test(NAME assetkit_cli_geometry
           COMMAND "${CMAKE_COMMAND}"
                   "-DASSETKIT=$<TARGET_FILE:assetkit_cli>"
                   -P "${CMAKE_CURRENT_SOURCE_DIR}/cli_geometry.cmake")
endif()

if(TARGET assetkit_spz AND TARGET spz::spz)
  add_executable(assetkit_splat_tests src/io/spz/import.cc)
  target_compile_features(assetkit_splat_tests PRIVATE cxx_std_17)
  target_include_directories(assetkit_splat_tests PRIVATE ${AK_SPZ_INCLUDE_DIR})
  target_link_libraries(assetkit_splat_tests PRIVATE assetkit spz::spz)
  add_dependencies(assetkit_splat_tests assetkit_spz)
  add_test(NAME assetkit_splat_tests COMMAND assetkit_splat_tests $<TARGET_FILE:assetkit_spz>)
endif()
