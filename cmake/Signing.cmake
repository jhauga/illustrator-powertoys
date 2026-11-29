# Optional code signing after the plug-in is built. Nothing happens unless the
# identity is set in the environment, so ordinary builds stay unsigned.
#
#   Windows: IPT_SIGN_CERT_SHA1      thumbprint of a certificate in the user's store
#            IPT_SIGN_TIMESTAMP_URL  RFC 3161 timestamp server (required with the above)
#   macOS:   IPT_CODESIGN_IDENTITY   for example "Developer ID Application: <Name> (<TEAMID>)"
#
# Credentials stay in the OS certificate store or keychain, never in this
# repository.

function(ipt_sign_target target)
    if(WIN32 AND DEFINED ENV{IPT_SIGN_CERT_SHA1})
        if(NOT DEFINED ENV{IPT_SIGN_TIMESTAMP_URL})
            message(FATAL_ERROR "IPT_SIGN_CERT_SHA1 is set but IPT_SIGN_TIMESTAMP_URL is not")
        endif()
        find_program(IPT_SIGNTOOL signtool
            HINTS "$ENV{ProgramFiles\(x86\)}/Windows Kits/10/bin/${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}/x64"
            REQUIRED)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${IPT_SIGNTOOL}" sign /sha1 "$ENV{IPT_SIGN_CERT_SHA1}"
                    /fd SHA256 /tr "$ENV{IPT_SIGN_TIMESTAMP_URL}" /td SHA256
                    "$<TARGET_FILE:${target}>"
            COMMENT "Signing ${target}"
            VERBATIM)
        message(STATUS "Signing ${target} with certificate $ENV{IPT_SIGN_CERT_SHA1}")
    elseif(APPLE AND DEFINED ENV{IPT_CODESIGN_IDENTITY})
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND codesign --force --options runtime --timestamp
                    --sign "$ENV{IPT_CODESIGN_IDENTITY}"
                    "$<TARGET_BUNDLE_DIR:${target}>"
            COMMENT "Signing ${target}"
            VERBATIM)
        message(STATUS "Signing ${target} as $ENV{IPT_CODESIGN_IDENTITY}")
    endif()
endfunction()
