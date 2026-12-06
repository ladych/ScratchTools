stools_add_plugin(Tuner NAME "ScratchTools Tuner" CODE Stun SOURCES ${CMAKE_CURRENT_SOURCE_DIR} /
                  AnalysisThread.cpp ${CMAKE_CURRENT_SOURCE_DIR} /
                  JuceSettingsStore.cpp ${CMAKE_CURRENT_SOURCE_DIR} /
                  TunerEditor.cpp ${CMAKE_CURRENT_SOURCE_DIR} / TunerProcessor.cpp LINK stools_core)
