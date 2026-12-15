cmake_minimum_required(VERSION 3.20)
project(FluidJenda LANGUAGES CXX)

set(plugin_source Plugins/FluidJenda/Source)
add_library(FluidJendaCore STATIC
    ${plugin_source}/FluidJendaCore/Private/KnownLevel.cpp
    ${plugin_source}/FluidJendaCore/Private/Flow.cpp
    ${plugin_source}/FluidJendaCore/Private/Muscl.cpp
)
target_include_directories(FluidJendaCore PUBLIC ${plugin_source}/FluidJendaCore/Public)
target_compile_features(FluidJendaCore PUBLIC cxx_std_17)
# Unreal Build Tool supplies this export macro when building the engine module.
target_compile_definitions(FluidJendaCore PUBLIC FLUIDJENDACORE_API=)

include(CTest)
if(BUILD_TESTING)
    add_executable(FluidJendaTests Tests/Core/KnownLevelTests.cpp)
    target_link_libraries(FluidJendaTests PRIVATE FluidJendaCore)
    target_include_directories(FluidJendaTests PRIVATE
        Tests/Scenarios
        ${plugin_source}/FluidJendaRuntime/Public
    )
    foreach(suite IN ITEMS KnownLevel Bounds Validity Units)
        add_test(NAME FluidJenda.${suite} COMMAND FluidJendaTests ${suite})
    endforeach()

    add_executable(FlowTests Tests/Core/FlowTests.cpp)
    target_link_libraries(FlowTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Breach Rotated Lakes Sources Sinks Shores Terrain)
        add_test(NAME FluidJenda.${suite} COMMAND FlowTests ${suite})
    endforeach()

    add_executable(ValleyTests Tests/Core/ValleyTests.cpp Lab/Valley.cpp Lab/Checkpoint.cpp Lab/Channel.cpp)
    target_include_directories(ValleyTests PRIVATE Lab)
    target_link_libraries(ValleyTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Valley COMMAND ValleyTests)
    add_executable(ValleyRuns EXCLUDE_FROM_ALL Tests/Reference/ValleyRuns.cpp Lab/Valley.cpp Lab/Channel.cpp)
    target_include_directories(ValleyRuns PRIVATE Lab)
    target_link_libraries(ValleyRuns PRIVATE FluidJendaCore)
    add_executable(FordRuns EXCLUDE_FROM_ALL Tests/Reference/FordRuns.cpp Lab/Valley.cpp Lab/Channel.cpp)
    target_include_directories(FordRuns PRIVATE Lab)
    target_link_libraries(FordRuns PRIVATE FluidJendaCore)
    add_executable(PassageTests Tests/Core/PassageTests.cpp Lab/Valley.cpp Lab/Channel.cpp)
    target_include_directories(PassageTests PRIVATE Lab)
    target_link_libraries(PassageTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Passages COMMAND PassageTests)

    add_executable(DriveRuns EXCLUDE_FROM_ALL Tests/Reference/DriveRuns.cpp Lab/Valley.cpp Lab/Channel.cpp)
    target_include_directories(DriveRuns PRIVATE Lab)
    target_link_libraries(DriveRuns PRIVATE FluidJendaCore)
    add_executable(ForecastTests Tests/Core/ForecastTests.cpp Lab/Valley.cpp Lab/Checkpoint.cpp)
    target_include_directories(ForecastTests PRIVATE Lab)
    target_link_libraries(ForecastTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Forecast COMMAND ForecastTests)

    add_executable(ForecastRuns EXCLUDE_FROM_ALL Tests/Reference/ForecastRuns.cpp Lab/Valley.cpp Lab/Channel.cpp)
    target_include_directories(ForecastRuns PRIVATE Lab)
    target_link_libraries(ForecastRuns PRIVATE FluidJendaCore)
    add_executable(ReliabilityRuns EXCLUDE_FROM_ALL Tests/Reference/ReliabilityRuns.cpp Lab/Valley.cpp)
    target_include_directories(ReliabilityRuns PRIVATE Lab)
    target_link_libraries(ReliabilityRuns PRIVATE FluidJendaCore)
    add_executable(BypassTests Tests/Core/BypassTests.cpp Lab/Valley.cpp)
    target_include_directories(BypassTests PRIVATE Lab Tests/Reference)
    target_link_libraries(BypassTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.BypassSampling COMMAND BypassTests)
    add_executable(BypassRuns EXCLUDE_FROM_ALL Tests/Reference/BypassRuns.cpp Lab/Valley.cpp)
    target_include_directories(BypassRuns PRIVATE Lab)
    target_link_libraries(BypassRuns PRIVATE FluidJendaCore)
    add_executable(WaveTests Tests/Core/WaveTests.cpp Lab/Valley.cpp)
    target_include_directories(WaveTests PRIVATE Lab Tests/Reference)
    target_link_libraries(WaveTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.WaveReplay COMMAND WaveTests)
    add_executable(ProfileTests Tests/Core/ProfileTests.cpp Lab/Valley.cpp)
    target_include_directories(ProfileTests PRIVATE Lab Tests/Reference)
    target_link_libraries(ProfileTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Profiles COMMAND ProfileTests)
    add_executable(ShiftTests Tests/Core/ShiftTests.cpp Lab/Valley.cpp)
    target_include_directories(ShiftTests PRIVATE Lab Tests/Reference)
    target_link_libraries(ShiftTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Shift COMMAND ShiftTests)
    add_executable(GhostTests Tests/Core/GhostTests.cpp Lab/Valley.cpp)
    target_include_directories(GhostTests PRIVATE Lab Tests/Reference)
    target_link_libraries(GhostTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Ghost COMMAND GhostTests)
    add_executable(CoupledTests Tests/Core/CoupledTests.cpp)
    target_link_libraries(CoupledTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Coupled COMMAND CoupledTests)
    add_executable(ApproachTests Tests/Core/ApproachTests.cpp Lab/Valley.cpp)
    target_include_directories(ApproachTests PRIVATE Lab Tests/Reference)
    target_link_libraries(ApproachTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Approach COMMAND ApproachTests)
    add_executable(UniformTests Tests/Core/UniformTests.cpp Lab/Valley.cpp)
    target_include_directories(UniformTests PRIVATE Lab Tests/Reference)
    target_link_libraries(UniformTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Uniform COMMAND UniformTests)
    add_executable(UniformRuns EXCLUDE_FROM_ALL Tests/Reference/UniformRuns.cpp Lab/Valley.cpp)
    target_include_directories(UniformRuns PRIVATE Lab)
    target_link_libraries(UniformRuns PRIVATE FluidJendaCore)
    add_executable(CoupledRuns EXCLUDE_FROM_ALL Tests/Reference/CoupledRuns.cpp Lab/Valley.cpp)
    target_include_directories(CoupledRuns PRIVATE Lab)
    target_link_libraries(CoupledRuns PRIVATE FluidJendaCore)
    add_executable(WaveRuns EXCLUDE_FROM_ALL Tests/Reference/WaveRuns.cpp Lab/Valley.cpp)
    target_include_directories(WaveRuns PRIVATE Lab)
    target_link_libraries(WaveRuns PRIVATE FluidJendaCore)
    # The full minute of departures takes several minutes of CPU time.
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME FluidJenda.WaveAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/WaveTests.py")
        set(wave_root "${CMAKE_CURRENT_BINARY_DIR}/wave")
        add_custom_target(CheckWave
            COMMAND $<TARGET_FILE:WaveRuns> record "${wave_root}"
            COMMAND $<TARGET_FILE:WaveRuns> coarse "${wave_root}"
            COMMAND $<TARGET_FILE:WaveRuns> fine "${wave_root}"
            COMMAND $<TARGET_FILE:WaveRuns> matched "${wave_root}"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareWave.py"
                    "${wave_root}" --out "${wave_root}/report" --check
            DEPENDS WaveRuns USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.ProfileAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/ProfileTests.py")
        add_custom_target(CheckProfiles
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareProfiles.py"
                    "${wave_root}" --out "${wave_root}/report" --check
            DEPENDS CheckWave USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.ShiftAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/ShiftTests.py")
        add_custom_target(CheckShift
            COMMAND $<TARGET_FILE:WaveRuns> cut "${wave_root}"
            COMMAND $<TARGET_FILE:WaveRuns> shift-control "${wave_root}"
            COMMAND $<TARGET_FILE:WaveRuns> shift-fine "${wave_root}"
            COMMAND $<TARGET_FILE:WaveRuns> shift-clock "${wave_root}"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareShift.py"
                    "${wave_root}" --out "${wave_root}/report" --check
            DEPENDS CheckProfiles USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.GhostAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/GhostTests.py")
        add_custom_target(CheckGhost
            COMMAND $<TARGET_FILE:WaveRuns> ghost-control "${wave_root}"
            COMMAND $<TARGET_FILE:WaveRuns> ghost-fine "${wave_root}"
            COMMAND $<TARGET_FILE:WaveRuns> ghost-clock "${wave_root}"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareGhost.py"
                    "${wave_root}" --out "${wave_root}/report" --check
            DEPENDS CheckShift USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.CoupledAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CoupledTests.py")
        add_custom_target(CheckCoupled
            COMMAND $<TARGET_FILE:CoupledRuns> mixed "${wave_root}"
            COMMAND $<TARGET_FILE:CoupledRuns> control "${wave_root}"
            COMMAND $<TARGET_FILE:CoupledRuns> cut-control "${wave_root}"
            COMMAND $<TARGET_FILE:CoupledRuns> replay "${wave_root}"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareCoupled.py"
                    "${wave_root}" --out "${wave_root}/report" --check
            DEPENDS CheckGhost USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.PlacementAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/PlacementTests.py")
        set(placement_root "${CMAKE_CURRENT_BINARY_DIR}/placement")
        add_custom_target(CheckPlacement
            COMMAND $<TARGET_FILE:CoupledRuns> paired "${placement_root}"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/ComparePlacement.py"
                    "${placement_root}" --out "${placement_root}/report" --check
            USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.UniformAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/UniformTests.py")
        add_custom_target(CheckUniform
            COMMAND $<TARGET_FILE:UniformRuns> "${placement_root}/uniform"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareUniform.py"
                    "${placement_root}/uniform" --out "${placement_root}/report" --check
            USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.ApproachAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/ApproachTests.py")
        set(approach_root "${CMAKE_CURRENT_BINARY_DIR}/approach")
        add_custom_target(CheckApproach
            COMMAND $<TARGET_FILE:CoupledRuns> approach "${approach_root}"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareApproach.py"
                    "${approach_root}" --out "${approach_root}/report" --check
            USES_TERMINAL VERBATIM)
        set(drive_root "${CMAKE_CURRENT_BINARY_DIR}/drive")
        add_custom_target(CheckDrives
            COMMAND $<TARGET_FILE:DriveRuns> "${drive_root}/auto"
            COMMAND $<TARGET_FILE:DriveRuns> --fixed "${drive_root}/fixed"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareDrives.py"
                    "${drive_root}/auto" "${drive_root}/fixed" --out "${drive_root}/report" --check
            DEPENDS DriveRuns USES_TERMINAL VERBATIM)
        set(forecast_root "${CMAKE_CURRENT_BINARY_DIR}/forecast")
        add_custom_target(CheckForecasts
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${forecast_root}"
            COMMAND $<TARGET_FILE:ForecastRuns> "${forecast_root}/auto.csv"
            COMMAND $<TARGET_FILE:ForecastRuns> --fixed "${forecast_root}/fixed.csv"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareForecasts.py"
                    "${forecast_root}" "${drive_root}" --out "${forecast_root}/report"
            DEPENDS ForecastRuns CheckDrives USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.Reliability
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/ReliabilityTests.py")
        set(reliability_root "${CMAKE_CURRENT_BINARY_DIR}/reliability")
        add_custom_target(CheckReliability
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${reliability_root}"
            COMMAND $<TARGET_FILE:ReliabilityRuns> "${reliability_root}/journeys.csv"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareReliability.py"
                    "${reliability_root}/journeys.csv" --out "${reliability_root}/report" --check
            DEPENDS ReliabilityRuns USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.Refinement
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/RefinementTests.py")
        # Six full 72 s solves. Keep this explicit, outside the short CTest suite.
        set(refinement_root "${CMAKE_CURRENT_BINARY_DIR}/refinement")
        add_custom_target(CheckRefinement
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareRefinement.py"
                    "${refinement_root}" --run $<TARGET_FILE:ReliabilityRuns>
                    --out "${refinement_root}/report" --check
            DEPENDS ReliabilityRuns USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.BypassAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/BypassTests.py")
        set(bypass_root "${CMAKE_CURRENT_BINARY_DIR}/bypass")
        add_custom_target(CheckBypass
            COMMAND $<TARGET_FILE:BypassRuns> "${bypass_root}"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareBypass.py"
                    "${bypass_root}" --out "${bypass_root}/report" --check
            DEPENDS BypassRuns USES_TERMINAL VERBATIM)
        add_test(NAME FluidJenda.ValleyBed
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/ValleyBedTests.py")
        set(valley_bed_root "${CMAKE_CURRENT_BINARY_DIR}/valley-bed")
        add_custom_target(CheckValleyBed
            COMMAND $<TARGET_FILE:BypassRuns> --bed parent "${valley_bed_root}"
            COMMAND $<TARGET_FILE:BypassRuns> --bed fine "${valley_bed_root}"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareValleyBed.py"
                    "${valley_bed_root}" --out "${valley_bed_root}/report" --check
            DEPENDS BypassRuns USES_TERMINAL VERBATIM)
    endif()
endif()
