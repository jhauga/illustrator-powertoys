# Reads the one version source, VERSION at the repository root, and derives
# the fields other files need:
#
#   IPT_VERSION_FULL      1.2.0-beta.0.1.0   (for example)
#   IPT_VERSION_MAJOR     1
#   IPT_VERSION_MINOR     2
#   IPT_VERSION_PATCH     0
#   IPT_VERSION_NUMERIC3  1.2.0     (formats that take numbers only)
#   IPT_VERSION_NUMERIC4  1.2.0.0
#   IPT_VERSION_STAGE     beta      (empty for a release)
#   IPT_VERSION_IS_PRERELEASE  1 or 0
#
# The rules match tools/version.mjs.

set(IPT_VERSION_FILE "${CMAKE_SOURCE_DIR}/VERSION")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${IPT_VERSION_FILE}")

if(NOT EXISTS "${IPT_VERSION_FILE}")
    message(FATAL_ERROR "VERSION is missing at ${IPT_VERSION_FILE}")
endif()

file(READ "${IPT_VERSION_FILE}" _ipt_version_raw)
string(REGEX REPLACE "\r?\n$" "" IPT_VERSION_FULL "${_ipt_version_raw}")

set(_ipt_version_regex
    "^(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)(-(alpha|beta|rc)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*))?$")
if(NOT IPT_VERSION_FULL MATCHES "${_ipt_version_regex}")
    message(FATAL_ERROR
        "VERSION holds \"${IPT_VERSION_FULL}\", which is not a valid version. "
        "Run: node tools/version.mjs check")
endif()

set(IPT_VERSION_MAJOR "${CMAKE_MATCH_1}")
set(IPT_VERSION_MINOR "${CMAKE_MATCH_2}")
set(IPT_VERSION_PATCH "${CMAKE_MATCH_3}")
set(IPT_VERSION_STAGE "${CMAKE_MATCH_5}")
set(IPT_VERSION_NUMERIC3 "${IPT_VERSION_MAJOR}.${IPT_VERSION_MINOR}.${IPT_VERSION_PATCH}")
set(IPT_VERSION_NUMERIC4 "${IPT_VERSION_NUMERIC3}.0")
if(IPT_VERSION_STAGE)
    set(IPT_VERSION_IS_PRERELEASE 1)
else()
    set(IPT_VERSION_IS_PRERELEASE 0)
endif()

set(IPT_GENERATED_DIR "${CMAKE_BINARY_DIR}/generated")
configure_file("${CMAKE_SOURCE_DIR}/core/resources/Version.h.in"
               "${IPT_GENERATED_DIR}/include/ipt/Version.h" @ONLY)

message(STATUS "illustrator-powertoys ${IPT_VERSION_FULL}")
