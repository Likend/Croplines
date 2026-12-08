include(CMakeParseArguments)

# target_resource(<target>
#     [NAME <name> PATH <path>] ...
# )
#
# Adds one or more resources to a target in a cross-platform way.
#
# Each resource is identified by a NAME and a PATH:
#   - On Windows, the resources are written into a generated resource.rc
#     (as RCDATA entries) which is then added to the target via target_sources.
#   - On macOS, each resource file is copied to a file named <name> inside the
#     bundle's Contents/Resources directory (renaming it), using
#     set_source_files_properties, and added to the target via target_sources.
#
# Example:
#   target_resource(Croplines
#       NAME IMG_PREV_PAGE PATH assets/prevslide.png
#       NAME IMG_NEXT_PAGE PATH assets/nextslide.png)
function(target_resource target)
    set(options)
    set(oneValueArgs ICON ICON_PATH_WIN ICON_PATH_MAC)
    set(multiValueArgs NAME PATH)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}"
                          "${multiValueArgs}" ${ARGN})

    if(NOT ARG_NAME)
        message(FATAL_ERROR "No NAME argument given to target_resource")
    endif()
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR
                "Unexpected arguments to "
                "target_resource: ${ARG_UNPARSED_ARGUMENTS}")
    endif()

    list(LENGTH ARG_NAME name_count)
    list(LENGTH ARG_PATH path_count)
    if(NOT name_count EQUAL path_count)
        message(FATAL_ERROR
                "target_resource: every NAME must have a matching PATH")
    endif()

    math(EXPR last_index "${name_count} - 1")

    set(resource_dir "${CMAKE_CURRENT_BINARY_DIR}/resource")
    if(WIN32)
        set(resource_rc_in "${resource_dir}/resource.rc.in")
        set(resource_rc "${resource_dir}/resource.rc")
        set(resource_rc_content "
            #define wxUSE_DPI_AWARE_MANIFEST 2
            #include \"wx/msw/wx.rc\"
        ")
        set(resource_deps "")

        # Add icon resource
        get_filename_component(icon_path_full ${ARG_ICON_PATH_WIN} ABSOLUTE)
        string(APPEND resource_rc_content
            "${ARG_ICON} ICON \"${icon_path_full}\"\n")
        list(APPEND resource_deps "${icon_path_full}")

        # Add rcdata resource
        foreach(i RANGE ${last_index})
            list(GET ARG_NAME ${i} name)
            list(GET ARG_PATH ${i} path)
            get_filename_component(path_full ${path} ABSOLUTE)
            string(APPEND resource_rc_content
                   "${name} RCDATA \"${path_full}\"\n")
            list(APPEND resource_deps "${path_full}")
        endforeach()

        file(WRITE "${resource_rc_in}" "${resource_rc_content}")
        add_custom_command(
            OUTPUT "${resource_rc}"
            COMMAND ${CMAKE_COMMAND}
            ARGS -E copy "${resource_rc_in}" "${resource_rc}"
            DEPENDS ${resource_deps} "${resource_rc_in}")
        target_sources(${target} PRIVATE "${resource_rc}")
    elseif(APPLE)
        get_filename_component(icon_path_full ${ARG_ICON_PATH_MAC} ABSOLUTE)
        set(icon_output "${resource_dir}/${ARG_ICON}.icns")
        configure_file(${icon_path_full} ${icon_output} COPYONLY)
        set_source_files_properties(${icon_output}
            PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
        target_sources(${target} PRIVATE "${icon_output}")
        set_target_properties(${target} PROPERTIES
            MACOSX_BUNDLE_ICON_FILE "${ARG_ICON}.icns")

        foreach(i RANGE ${last_index})
            list(GET ARG_NAME ${i} name)
            list(GET ARG_PATH ${i} path)
            get_filename_component(path_full ${path} ABSOLUTE)
            get_filename_component(path_type ${path_full} EXT)
            set(resource_output "${resource_dir}/${name}${path_type}")
            configure_file(${path_full} ${resource_output} COPYONLY)
            set_source_files_properties(${resource_output}
                PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
            target_sources(${target} PRIVATE "${resource_output}")
        endforeach()
    endif()
endfunction()
