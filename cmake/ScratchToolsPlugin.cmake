# JUCE and the helper that turns one effect into a VST3 plugin.
#
# Only the plugins use JUCE. Every plugin is its own juce_add_plugin target: JUCE compiles its modules into
# each one, which is how JUCE plugins are meant to be built and keeps the plugins independent of each other.
# The effect's DSP and logic live in stools_core (or a library on top of it) and are tested there; the plugin
# target holds only the JUCE glue (E-03), which keeps JUCE's own warning level.

add_subdirectory(external/JUCE EXCLUDE_FROM_ALL)

# stools_add_plugin(<target>
#     NAME "<name shown in the host>"
#     CODE <four characters, first upper case, unique within the suite>
#     SOURCES <JUCE glue sources>
#     [LINK <libraries with the effect's logic>]
#     [JUCE_MODULES <modules beyond juce_audio_utils and juce_dsp>])
#
# Builds <target>_VST3. Our sources get warnings as errors; JUCE's module sources do not.
function(stools_add_plugin target)
    cmake_parse_arguments(PLUGIN "" "NAME;CODE" "SOURCES;LINK;JUCE_MODULES" ${ARGN})
    if(NOT PLUGIN_NAME OR NOT PLUGIN_CODE OR NOT PLUGIN_SOURCES)
        message(FATAL_ERROR "stools_add_plugin(${target}) needs NAME, CODE and SOURCES")
    endif()

    juce_add_plugin(${target}
        PRODUCT_NAME "${PLUGIN_NAME}"
        COMPANY_NAME "ScratchTools"
        BUNDLE_ID "io.github.ladych.scratchtools.${target}"
        PLUGIN_MANUFACTURER_CODE Stoo
        PLUGIN_CODE ${PLUGIN_CODE}
        FORMATS VST3
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        VST3_CATEGORIES Fx
        COPY_PLUGIN_AFTER_BUILD ${STOOLS_COPY_PLUGINS})

    target_sources(${target} PRIVATE ${PLUGIN_SOURCES})
    stools_enable_warnings_for_sources(${PLUGIN_SOURCES})
    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${target}
        PRIVATE
            ${PLUGIN_LINK}
            juce::juce_audio_utils
            juce::juce_dsp
            ${PLUGIN_JUCE_MODULES}
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags)
endfunction()
