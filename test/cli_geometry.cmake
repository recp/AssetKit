set(asset "${CMAKE_CURRENT_BINARY_DIR}/assetkit_cli_geometry.obj")
file(WRITE "${asset}" "o Triangle\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n")

execute_process(COMMAND "${ASSETKIT}" --inspect "${asset}" --json
                RESULT_VARIABLE status OUTPUT_VARIABLE default_report)
if(NOT status EQUAL 0 OR default_report MATCHES "\"geometry\"")
  message(FATAL_ERROR "Default inspection should retain its existing fields")
endif()

execute_process(COMMAND "${ASSETKIT}" --inspect "${asset}" --json --geometry
                RESULT_VARIABLE status OUTPUT_VARIABLE report)
if(NOT status EQUAL 0)
  message(FATAL_ERROR "Geometry inspection failed: ${status}")
endif()

foreach(expected IN ITEMS
        "\"geometry\": {"
        "\"meshes\": 1,"
        "\"primitives\": 1,"
        "\"triangles\": 1,"
        "\"polygon_faces\": 0,"
        "\"meters_per_unit\": null")
  string(FIND "${report}" "${expected}" found)
  if(found EQUAL -1)
    message(FATAL_ERROR "Geometry inspection is missing ${expected}: ${report}")
  endif()
endforeach()
