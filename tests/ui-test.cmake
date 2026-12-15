# ctest ui_test_phone / ui_test_wide: qupil --ui-test (the important flows, see
# src/app/UiTest.h), then the restart half on the same data (the unsaved note is back),
# then the reset (Settings › Data) and the backup from before it restored.
#   cmake -DQUPIL=<qupil> -DSIZE=390x844 -DOUT=<folder> -P ui-test.cmake
file(REMOVE_RECURSE "${OUT}")
file(MAKE_DIRECTORY "${OUT}/data")
# On a local Linux desktop with PulseAudio/PipeWire, keep the metronome/UI-test audio off
# the real speakers. CI runners without a running audio server run Qupil directly.
set(_qupil_cmd "${QUPIL}")
if(UNIX AND NOT APPLE)
    find_program(_pactl pactl)
    get_filename_component(_source_dir "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
    set(_audio_wrapper "${_source_dir}/tools/dev/with-test-audio-sink.sh")
    if(_pactl AND EXISTS "${_audio_wrapper}")
        execute_process(COMMAND "${_pactl}" info RESULT_VARIABLE _pactl_result OUTPUT_QUIET ERROR_QUIET)
        if(_pactl_result EQUAL 0)
            set(_qupil_cmd "${_audio_wrapper}" "${QUPIL}")
        endif()
    endif()
endif()
foreach(phase first restart reset)
    set(args --ui-test "${OUT}/${phase}" --lang de --ui-test-size ${SIZE} --data-dir "${OUT}/data")
    if(NOT phase STREQUAL "first")
        list(APPEND args --ui-test-phase ${phase})
    endif()
    execute_process(COMMAND ${_qupil_cmd} ${args} RESULT_VARIABLE result)
    if(EXISTS "${OUT}/${phase}/results.md")
        file(READ "${OUT}/${phase}/results.md" text)
        message("${text}")
    endif()
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "UI test (${phase}, ${SIZE}) failed: ${result} – screenshots and screens in ${OUT}/${phase}")
    endif()
endforeach()
