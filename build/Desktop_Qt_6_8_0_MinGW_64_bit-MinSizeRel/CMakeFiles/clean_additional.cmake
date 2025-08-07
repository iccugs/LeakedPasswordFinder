# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "MinSizeRel")
  file(REMOVE_RECURSE
  "CMakeFiles\\LeakedPasswordFinder_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\LeakedPasswordFinder_autogen.dir\\ParseCache.txt"
  "LeakedPasswordFinder_autogen"
  )
endif()
