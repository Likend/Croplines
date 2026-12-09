# Disable CMP0207 Warning
install(CODE [[
    if(POLICY CMP0207)
        cmake_policy(SET CMP0207 NEW)
    endif()
]])

install(TARGETS Croplines
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION bin
)

# Collect runtime dependencies.
if (WIN32)
    install(TARGETS Croplines RUNTIME_DEPENDENCY_SET CroplinesDeps)

    install(RUNTIME_DEPENDENCY_SET CroplinesDeps
        DESTINATION bin
        DIRECTORIES
            $<TARGET_RUNTIME_DLL_DIRS:Croplines>
            $<PATH:GET_PARENT_PATH,${CMAKE_CXX_COMPILER}>
        PRE_EXCLUDE_REGEXES
            [[api-ms-win-.*]]
            [[ext-ms-.*]]
            [[kernel32\.dll]]
        POST_EXCLUDE_REGEXES
            [[.*[/\]system32/.*\.dll]]
    )
elseif (APPLE)
    install(CODE "
        include(BundleUtilities)
        set(BU_CHMOD_BUNDLE_ITEMS TRUE)
        file(REAL_PATH \"\${CMAKE_INSTALL_PREFIX}\" install_prefix)
        fixup_bundle(
            \"\$ENV{DESTDIR}\${install_prefix}/Croplines.app\"
            \"\" \"\"
        )
        execute_process(
            COMMAND codesign --force --deep --sign -
                \"\$ENV{DESTDIR}\${install_prefix}/Croplines.app\"
            RESULT_VARIABLE codesign_result
        )
    ")
endif()
