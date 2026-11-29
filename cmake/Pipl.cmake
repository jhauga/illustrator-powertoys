# Generates the plug-in's PiPL resource with the SDK's PiPL tool.
#
#   ipt_generate_pipl(<out-var> <pipl.json>)
#
# Sets <out-var> to the generated plugin.pipl. On Windows the resource script
# includes it; on macOS it is copied into the bundle (see ipt_bundle_pipl).

find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

function(ipt_generate_pipl out_var pipl_json)
    set(_out "${IPT_GENERATED_DIR}/pipl/plugin.pipl")
    add_custom_command(
        OUTPUT "${_out}"
        COMMAND "${Python3_EXECUTABLE}" -I "${CMAKE_SOURCE_DIR}/cmake/pipl.py"
                "${AI_SDK_PIPL_TOOL_DIR}" "${pipl_json}" "${_out}"
        DEPENDS "${pipl_json}" "${CMAKE_SOURCE_DIR}/cmake/pipl.py"
        COMMENT "Generating plugin.pipl"
        VERBATIM)
    set(${out_var} "${_out}" PARENT_SCOPE)
endfunction()

# macOS: the PiPL lives at <bundle>/Contents/Resources/pipl/plugin.pipl.
function(ipt_bundle_pipl target pipl_file)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Resources/pipl"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${pipl_file}"
                "$<TARGET_BUNDLE_CONTENT_DIR:${target}>/Resources/pipl/plugin.pipl"
        VERBATIM)
endfunction()
