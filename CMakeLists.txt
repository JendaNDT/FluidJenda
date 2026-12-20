cmake_minimum_required(VERSION 3.20)
project(FluidJenda LANGUAGES CXX)

set(plugin_source Plugins/FluidJenda/Source)
add_library(FluidJendaCore STATIC
    ${plugin_source}/FluidJendaCore/Private/Volume/MacGrid.cpp
    ${plugin_source}/FluidJendaCore/Private/Volume/DomainWorld.cpp
    ${plugin_source}/FluidJendaCore/Private/Volume/VolumeStep.cpp
    ${plugin_source}/FluidJendaCore/Private/Volume/Projection.cpp
    ${plugin_source}/FluidJendaCore/Private/Volume/Advection.cpp
    ${plugin_source}/FluidJendaCore/Private/KnownLevel.cpp
    ${plugin_source}/FluidJendaCore/Private/Observations.cpp
    ${plugin_source}/FluidJendaCore/Private/WaterView.cpp
    ${plugin_source}/FluidJendaCore/Private/Aeration.cpp
    ${plugin_source}/FluidJendaCore/Private/Mixture.cpp
    ${plugin_source}/FluidJendaCore/Private/MixtureState.cpp
    ${plugin_source}/FluidJendaCore/Private/Thermal.cpp
    ${plugin_source}/FluidJendaCore/Private/ThermalState.cpp
    ${plugin_source}/FluidJendaCore/Private/WaterSound.cpp
    ${plugin_source}/FluidJendaCore/Private/WaterSoundPcm.cpp
    ${plugin_source}/FluidJendaCore/Private/Whitewater.cpp
    ${plugin_source}/FluidJendaCore/Private/Region.cpp
    ${plugin_source}/FluidJendaCore/Private/RegionCodec.cpp
    ${plugin_source}/FluidJendaCore/Private/Drainage.cpp
    ${plugin_source}/FluidJendaCore/Private/Flow.cpp
    ${plugin_source}/FluidJendaCore/Private/Particles.cpp
    ${plugin_source}/FluidJendaCore/Private/Viscosity.cpp
    ${plugin_source}/FluidJendaCore/Private/Capillarity.cpp
    ${plugin_source}/FluidJendaCore/Private/SurfaceWaves.cpp
    ${plugin_source}/FluidJendaCore/Private/BodyTank.cpp
    ${plugin_source}/FluidJendaCore/Private/Impact.cpp
    ${plugin_source}/FluidJendaCore/Private/SurfaceExchange.cpp
    ${plugin_source}/FluidJendaCore/Private/Immersion.cpp
    ${plugin_source}/FluidJendaCore/Private/OpenVessel.cpp
    ${plugin_source}/FluidJendaCore/Private/HingedVessel.cpp
    ${plugin_source}/FluidJendaCore/Private/FloatingVessel.cpp
    ${plugin_source}/FluidJendaCore/Private/VesselLoad.cpp
    ${plugin_source}/FluidJendaCore/Private/FillSource.cpp
    ${plugin_source}/FluidJendaCore/Private/FreeVessel.cpp
    ${plugin_source}/FluidJendaCore/Private/Muscl.cpp
)
target_include_directories(FluidJendaCore PUBLIC ${plugin_source}/FluidJendaCore/Public)
target_compile_features(FluidJendaCore PUBLIC cxx_std_17)
# Unreal Build Tool supplies this export macro when building the engine module.
target_compile_definitions(FluidJendaCore PUBLIC FLUIDJENDACORE_API=)

# The web build, Unreal host and command-line tests use the same scene.
add_library(FluidJendaValley STATIC
    Source/FluidJendaLab/Private/Valley.cpp
    Source/FluidJendaLab/Private/Checkpoint.cpp)
target_include_directories(FluidJendaValley PUBLIC Source/FluidJendaLab/Public)
target_link_libraries(FluidJendaValley PUBLIC FluidJendaCore)

add_executable(VolumeLab Lab/Volume3D/Run.cpp)
add_executable(TankComparison Lab/Volume3D/TankComparison.cpp)
target_include_directories(TankComparison PRIVATE Source/FluidJendaLab/Public)
target_link_libraries(TankComparison PRIVATE FluidJendaCore)
add_executable(SurfaceLab Lab/Volume3D/SurfaceLab.cpp)
target_link_libraries(SurfaceLab PRIVATE FluidJendaCore)
add_executable(ProjectionLab Lab/Volume3D/ProjectionLab.cpp)
target_link_libraries(ProjectionLab PRIVATE FluidJendaCore)
target_link_libraries(VolumeLab PRIVATE FluidJendaCore)
if(MSVC)
    target_compile_options(VolumeLab PRIVATE /utf-8)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(TankTests Tests/Core/TankTests.cpp)
    target_include_directories(TankTests PRIVATE Source/FluidJendaLab/Public)
    target_link_libraries(TankTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Volume.Tank69 COMMAND TankTests)
    add_executable(TankFilmTests Tests/Core/TankFilmTests.cpp)
    target_include_directories(TankFilmTests PRIVATE Source/FluidJendaLab/Public)
    target_link_libraries(TankFilmTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Volume.TankFilm COMMAND TankFilmTests)
    add_test(NAME FluidJenda.Volume.TankFineImpact COMMAND TankComparison 2 5 45)
    add_executable(TransportTests Tests/Core/TransportTests.cpp)
    target_link_libraries(TransportTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Periodic Momentum Viscosity Guards Gates Rigid Wall Impact Air Film Transverse Spray Cut Deposition Drag Flight Landing
                           Compact CompactFlight Capture CaptureReverse Plate PlateReverse Isolated Edge Contact Slab
                         Sheet Sheet3D SheetContact SheetSlab SideFlow Rim RimContact RimSlab)
        add_test(NAME FluidJenda.Transport.${suite} COMMAND TransportTests ${suite})
    endforeach()
    add_test(NAME FluidJenda.Transport.Reservoir COMMAND SurfaceLab marin 20 1000 1 --spray --cut --deposit --flight --compact --capture --reservoir)
    add_test(NAME FluidJenda.Transport.InvalidCompact COMMAND SurfaceLab marin 20 1000 1 --spray --cut --deposit --compact)
    set_tests_properties(FluidJenda.Transport.InvalidCompact PROPERTIES WILL_FAIL TRUE)
    add_test(NAME FluidJenda.Transport.InvalidContact COMMAND SurfaceLab marin 20 1000 1 --spray --cut --contact)
    set_tests_properties(FluidJenda.Transport.InvalidContact PROPERTIES WILL_FAIL TRUE)
    add_test(NAME FluidJenda.Transport.InvalidMomentum COMMAND SurfaceLab marin 20 1000 1 --spray --cut --deposit --momentum)
    set_tests_properties(FluidJenda.Transport.InvalidMomentum PROPERTIES WILL_FAIL TRUE)
    add_test(NAME FluidJenda.Transport.Translate COMMAND SurfaceLab translate 20 500 1)
    add_test(NAME FluidJenda.Transport.Rotate COMMAND SurfaceLab rotate 20 500 1)
    add_test(NAME FluidJenda.Transport.MinuteRotate COMMAND SurfaceLab rotate 20 500 60)
    add_test(NAME FluidJenda.Transport.MinuteTranslate COMMAND SurfaceLab translate 20 500 60)
    add_test(NAME FluidJenda.Transport.Fall COMMAND SurfaceLab fall 20 4000 165)
    add_test(NAME FluidJenda.Transport.Jet COMMAND SurfaceLab jet 20 1000 35)
    add_test(NAME FluidJenda.Transport.JetSpray COMMAND SurfaceLab jet 20 1000 35 --spray)
    add_test(NAME FluidJenda.Transport.JetSprayFine COMMAND SurfaceLab jet 40 1000 35 --spray)
    add_test(NAME FluidJenda.Transport.Channel COMMAND SurfaceLab channel 20 2000 115)
    add_test(NAME FluidJenda.Transport.PBF COMMAND SurfaceLab pbf 10 1000 115)

    add_executable(ProjectionTests Tests/Core/ProjectionTests.cpp)
    target_link_libraries(ProjectionTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Cavities Column Failure Irregular Limits Precision Sources Zero)
        add_test(NAME FluidJenda.Projection.${suite} COMMAND ProjectionTests ${suite})
    endforeach()
    add_test(NAME FluidJenda.Projection.Rest COMMAND ProjectionLab 20 60 60)

    add_executable(VolumeTests Tests/Core/VolumeTests.cpp)
    target_include_directories(VolumeTests PRIVATE Lab)
    target_link_libraries(VolumeTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Invalid Budget Layout Masks Probes Schedule Transaction Hydrostatic Sweep)
        add_test(NAME FluidJenda.Volume.${suite} COMMAND VolumeTests ${suite})
    endforeach()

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
    add_test(NAME FluidJenda.Flow.DryMomentum COMMAND FlowTests DryMomentum)
    foreach(suite IN ITEMS Breach Rotated Lakes Sources Sinks Shores Terrain)
        add_test(NAME FluidJenda.${suite} COMMAND FlowTests ${suite})
    endforeach()

    add_executable(ValleyTests Tests/Core/ValleyTests.cpp Lab/Channel.cpp)
    target_include_directories(ValleyTests PRIVATE Lab)
    target_link_libraries(ValleyTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Valley COMMAND ValleyTests)
    add_test(NAME FluidJenda.Valley.AtomicTick COMMAND ValleyTests AtomicTick)
    add_executable(Audit3D EXCLUDE_FROM_ALL Tests/Reference/Audit3D.cpp)
    target_include_directories(Audit3D PRIVATE Lab/Operations)
    target_link_libraries(Audit3D PRIVATE FluidJendaValley)
    add_executable(ValleyRuns EXCLUDE_FROM_ALL Tests/Reference/ValleyRuns.cpp Lab/Channel.cpp)
    target_include_directories(ValleyRuns PRIVATE Lab)
    target_link_libraries(ValleyRuns PRIVATE FluidJendaValley)
    add_executable(FordRuns EXCLUDE_FROM_ALL Tests/Reference/FordRuns.cpp Lab/Channel.cpp)
    target_include_directories(FordRuns PRIVATE Lab)
    target_link_libraries(FordRuns PRIVATE FluidJendaValley)
    add_executable(PassageTests Tests/Core/PassageTests.cpp Lab/Channel.cpp)
    target_include_directories(PassageTests PRIVATE Lab)
    target_link_libraries(PassageTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Passages COMMAND PassageTests)

    add_executable(DriveRuns EXCLUDE_FROM_ALL Tests/Reference/DriveRuns.cpp Lab/Channel.cpp)
    target_include_directories(DriveRuns PRIVATE Lab)
    target_link_libraries(DriveRuns PRIVATE FluidJendaValley)
    add_executable(ForecastTests Tests/Core/ForecastTests.cpp)
    target_include_directories(ForecastTests PRIVATE Lab)
    target_link_libraries(ForecastTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Forecast COMMAND ForecastTests)

    add_executable(ForecastRuns EXCLUDE_FROM_ALL Tests/Reference/ForecastRuns.cpp Lab/Channel.cpp)
    target_include_directories(ForecastRuns PRIVATE Lab)
    target_link_libraries(ForecastRuns PRIVATE FluidJendaValley)
    add_executable(ReliabilityRuns EXCLUDE_FROM_ALL Tests/Reference/ReliabilityRuns.cpp)
    target_include_directories(ReliabilityRuns PRIVATE Lab)
    target_link_libraries(ReliabilityRuns PRIVATE FluidJendaValley)
    add_executable(BypassTests Tests/Core/BypassTests.cpp)
    target_include_directories(BypassTests PRIVATE Lab Tests/Reference)
    target_link_libraries(BypassTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.BypassSampling COMMAND BypassTests)
    add_executable(BypassRuns EXCLUDE_FROM_ALL Tests/Reference/BypassRuns.cpp)
    target_include_directories(BypassRuns PRIVATE Lab)
    target_link_libraries(BypassRuns PRIVATE FluidJendaValley)
    add_executable(WaveTests Tests/Core/WaveTests.cpp)
    target_include_directories(WaveTests PRIVATE Lab Tests/Reference)
    target_link_libraries(WaveTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.WaveReplay COMMAND WaveTests)
    add_executable(ProfileTests Tests/Core/ProfileTests.cpp)
    target_include_directories(ProfileTests PRIVATE Lab Tests/Reference)
    target_link_libraries(ProfileTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Profiles COMMAND ProfileTests)
    add_executable(ShiftTests Tests/Core/ShiftTests.cpp)
    target_include_directories(ShiftTests PRIVATE Lab Tests/Reference)
    target_link_libraries(ShiftTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Shift COMMAND ShiftTests)
    add_executable(GhostTests Tests/Core/GhostTests.cpp)
    target_include_directories(GhostTests PRIVATE Lab Tests/Reference)
    target_link_libraries(GhostTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Ghost COMMAND GhostTests)
    add_executable(CoupledTests Tests/Core/CoupledTests.cpp)
    target_link_libraries(CoupledTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Coupled COMMAND CoupledTests)
    add_executable(ApproachTests Tests/Core/ApproachTests.cpp)
    target_include_directories(ApproachTests PRIVATE Lab Tests/Reference)
    target_link_libraries(ApproachTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Approach COMMAND ApproachTests)
    add_executable(UniformTests Tests/Core/UniformTests.cpp)
    target_include_directories(UniformTests PRIVATE Lab Tests/Reference)
    target_link_libraries(UniformTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Uniform COMMAND UniformTests)
    add_executable(UniformRuns EXCLUDE_FROM_ALL Tests/Reference/UniformRuns.cpp)
    target_include_directories(UniformRuns PRIVATE Lab)
    target_link_libraries(UniformRuns PRIVATE FluidJendaValley)
    add_executable(CoupledRuns EXCLUDE_FROM_ALL Tests/Reference/CoupledRuns.cpp)
    target_include_directories(CoupledRuns PRIVATE Lab)
    target_link_libraries(CoupledRuns PRIVATE FluidJendaValley)
    add_executable(WaveRuns EXCLUDE_FROM_ALL Tests/Reference/WaveRuns.cpp)
    target_include_directories(WaveRuns PRIVATE Lab)
    target_link_libraries(WaveRuns PRIVATE FluidJendaValley)
    # The full minute of departures takes several minutes of CPU time.
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME FluidJenda.Transport.Sampling
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/WallSampling.py"
                $<TARGET_FILE:SurfaceLab>)
        add_test(NAME FluidJenda.Transport.Clock
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/WallSampling.py"
                $<TARGET_FILE:SurfaceLab> --clock)
        add_test(NAME FluidJenda.Transport.ContactClock
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/WallSampling.py"
                $<TARGET_FILE:SurfaceLab> --clock --contact)
        add_test(NAME FluidJenda.Transport.MomentumClock
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/WallSampling.py"
                $<TARGET_FILE:SurfaceLab> --clock --contact --momentum)
        add_test(NAME FluidJenda.Volume.Export
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/VolumeExport.py"
                $<TARGET_FILE:VolumeLab>)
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
        add_test(NAME FluidJenda.FixedAnalysis
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/FixedTests.py")
        set(fixed_root "${CMAKE_CURRENT_BINARY_DIR}/fixed")
        add_custom_target(CheckFixed
            COMMAND $<TARGET_FILE:UniformRuns> --fixed "${fixed_root}/uniform"
            COMMAND $<TARGET_FILE:CoupledRuns> fixed "${fixed_root}"
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/CompareFixed.py"
                    "${fixed_root}" --out "${fixed_root}/report" --check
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

if(BUILD_TESTING)
    add_executable(WaterSoundTests Tests/Core/WaterSoundTests.cpp)
    target_link_libraries(WaterSoundTests PRIVATE FluidJendaCore)
    target_include_directories(WaterSoundTests PRIVATE Lab/Sound)
    foreach(suite IN ITEMS Contact Budget Listener Occlusion Restore Envelope Invalid Heat Independence rain walk stream weir pitcher dive kettle)
        add_test(NAME FluidJenda.Sound.${suite} COMMAND WaterSoundTests ${suite})
    endforeach()
    add_executable(SoundLab EXCLUDE_FROM_ALL Lab/Sound/Run.cpp)
    target_link_libraries(SoundLab PRIVATE FluidJendaCore)
    add_executable(ThermalTests Tests/Core/ThermalTests.cpp)
    target_link_libraries(ThermalTests PRIVATE FluidJendaCore)
    target_include_directories(ThermalTests PRIVATE Lab/Thermal)
    foreach(suite IN ITEMS Table Equal Winter Melt Transfer Boil Humidity Closed Open Mist Legacy Drying Replay Errors)
        add_test(NAME FluidJenda.Thermal.${suite} COMMAND ThermalTests ${suite})
    endforeach()
    add_executable(ThermalLab EXCLUDE_FROM_ALL Lab/Thermal/Run.cpp)
    target_link_libraries(ThermalLab PRIVATE FluidJendaCore)
    add_executable(MixtureTests Tests/Core/MixtureTests.cpp)
    target_link_libraries(MixtureTests PRIVATE FluidJendaValley)
    foreach(suite Pairs Rest Exchange Walls Shake Buoyancy Thin Solution Diffusion Dissolution Layers Resume Corrupt Optics)
        add_test(NAME FluidJenda.Mixture.${suite} COMMAND MixtureTests ${suite})
    endforeach()
    add_executable(MixtureLab EXCLUDE_FROM_ALL Lab/Mixtures/Run.cpp)
    target_link_libraries(MixtureLab PRIVATE FluidJendaCore)
    add_executable(SpillwayLab EXCLUDE_FROM_ALL Lab/Spillway/Run.cpp)
    target_link_libraries(SpillwayLab PRIVATE FluidJendaCore)
    add_executable(AerationTests Tests/Core/AerationTests.cpp)
    target_include_directories(AerationTests PRIVATE Lab/Spillway)
    target_link_libraries(AerationTests PRIVATE FluidJendaCore)
    foreach(suite Quiet Transport Decay Bubble Barrier Trigger Detail Rollback Replay Presentation Resolution)
        add_test(NAME FluidJenda.Aeration.${suite} COMMAND AerationTests ${suite})
    endforeach()
    add_executable(RegionTests Tests/Core/RegionTests.cpp)
    target_include_directories(RegionTests PRIVATE Lab/Operations)
    target_link_libraries(RegionTests PRIVATE FluidJendaValley)
    foreach(suite IN ITEMS Readings Wall Sources Detail Corrupt Transfer Render DropConflict)
        add_test(NAME FluidJenda.Region.${suite} COMMAND RegionTests ${suite})
    endforeach()
    add_executable(RegionReplay Lab/Operations/Replay.cpp)
    target_link_libraries(RegionReplay PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Region.Replay COMMAND RegionReplay ${CMAKE_CURRENT_BINARY_DIR}/operations)
    set_tests_properties(FluidJenda.Region.Replay PROPERTIES TIMEOUT 180)
    add_executable(RegionLifecycle EXCLUDE_FROM_ALL Lab/Operations/Lifecycle.cpp)
    target_link_libraries(RegionLifecycle PRIVATE FluidJendaValley)
    add_executable(CpuBaseline EXCLUDE_FROM_ALL Tests/Reference/CpuBaseline.cpp Lab/Operations/Profile.cpp)
    if(WIN32)
        target_link_libraries(CpuBaseline PRIVATE psapi)
    endif()
    target_link_libraries(CpuBaseline PRIVATE FluidJendaCore)
    add_executable(SedimentTests Tests/Core/SedimentTests.cpp)
    target_include_directories(SedimentTests PRIVATE Lab)
    target_link_libraries(SedimentTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Sediment COMMAND SedimentTests)
    add_executable(SurfaceTests Tests/Core/SurfaceTests.cpp)
    target_include_directories(SurfaceTests PRIVATE Lab)
    target_link_libraries(SurfaceTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Surfaces COMMAND SurfaceTests)
    add_executable(DrainageTests Tests/Core/DrainageTests.cpp)
    target_include_directories(DrainageTests PRIVATE Lab)
    target_link_libraries(DrainageTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Drainage COMMAND DrainageTests)
    add_executable(HostTests Tests/Core/HostTests.cpp)
    target_link_libraries(HostTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.HostClock COMMAND HostTests)
    if(Python3_Interpreter_FOUND)
        add_test(NAME FluidJenda.HostLayout COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Reference/HostLayout.py")
    endif()
    add_executable(ObservationTests Tests/Core/ObservationTests.cpp)
    target_include_directories(ObservationTests PRIVATE Tests/Reference)
    target_link_libraries(ObservationTests PRIVATE FluidJendaValley)
    add_test(NAME FluidJenda.Observations COMMAND ObservationTests)
endif()

# Blender is optional. The simulation regression needs only the portable core.
add_executable(BrookRun Lab/Blender/Brook.cpp)
target_link_libraries(BrookRun PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_test(NAME FluidJenda.Brook COMMAND BrookRun)
endif()

add_executable(ParticleBrook EXCLUDE_FROM_ALL Lab/Particles/ParticleBrook.cpp)
target_link_libraries(ParticleBrook PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_executable(ParticleTests Tests/Core/ParticleTests.cpp)
    target_include_directories(ParticleTests PRIVATE Lab/Particles)
    target_link_libraries(ParticleTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Fall Momentum Separation Reject Layers Jug Partial Pour ZeroVelocities)
        add_test(NAME FluidJenda.Particles.${suite} COMMAND ParticleTests ${suite})
    endforeach()
endif()

add_executable(ParticleFlume Lab/Hybrid/Flume.cpp)
target_link_libraries(ParticleFlume PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_test(NAME FluidJenda.Particles.Flume COMMAND ParticleFlume)
endif()
add_executable(CarryRuns EXCLUDE_FROM_ALL Lab/Hybrid/Run.cpp)
target_link_libraries(CarryRuns PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_executable(SurfaceWaveTests Tests/Core/SurfaceWaveTests.cpp)
    target_link_libraries(SurfaceWaveTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Dispersion VolumeEnergy Reflection Interference Decay Guards)
        add_test(NAME FluidJenda.SurfaceWaves.${suite} COMMAND SurfaceWaveTests ${suite})
    endforeach()
    add_executable(BodyTankTests Tests/Core/BodyTankTests.cpp)
    target_link_libraries(BodyTankTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Passive Stone Mirror Guards Hull Replay Capacity)
        add_test(NAME FluidJenda.Bodies.${suite} COMMAND BodyTankTests ${suite})
    endforeach()

    add_executable(BodyTankRun Lab/Bodies/Run.cpp)
    target_link_libraries(BodyTankRun PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Bodies.Scenarios COMMAND BodyTankRun ${CMAKE_CURRENT_BINARY_DIR}/bodies)

    add_executable(ImpactRun Lab/Impact/Run.cpp)
    target_link_libraries(ImpactRun PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Exchange.Scenarios COMMAND ImpactRun ${CMAKE_CURRENT_BINARY_DIR}/impact)
    add_executable(SurfaceWaveRun Lab/Waves/Run.cpp)
    target_link_libraries(SurfaceWaveRun PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.SurfaceWaves.Scenarios COMMAND SurfaceWaveRun
        ${CMAKE_CURRENT_BINARY_DIR}/waves)

    add_executable(CapillarityRun Lab/Capillarity/Run.cpp)
    target_link_libraries(CapillarityRun PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Capillarity.Scenarios COMMAND CapillarityRun
             "${CMAKE_CURRENT_BINARY_DIR}/capillarity")
    add_executable(CapillarityTests Tests/Core/CapillarityTests.cpp)
    target_link_libraries(CapillarityTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Laplace Pair Floor Guards)
        add_test(NAME FluidJenda.Capillarity.${suite} COMMAND CapillarityTests ${suite})
    endforeach()

    add_executable(ViscosityRun Lab/Viscosity/Run.cpp)
    target_link_libraries(ViscosityRun PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Viscosity.Scenarios COMMAND ViscosityRun
             "${CMAKE_CURRENT_BINARY_DIR}/viscosity")

    add_executable(ViscosityTests Tests/Core/ViscosityTests.cpp)
    target_link_libraries(ViscosityTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Shear Wall Conservation Vessel Rejection)
        add_test(NAME FluidJenda.Viscosity.${suite} COMMAND ViscosityTests ${suite})
    endforeach()

    add_executable(MaterialTests Tests/Core/MaterialTests.cpp)
    target_link_libraries(MaterialTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Properties Exchange Immersion Contents Impulse)
        add_test(NAME FluidJenda.Material.${suite} COMMAND MaterialTests ${suite})
    endforeach()

    add_executable(SurfaceExchangeTests Tests/Core/SurfaceExchangeTests.cpp)
    target_include_directories(SurfaceExchangeTests PRIVATE Lab/Hybrid)
    target_link_libraries(SurfaceExchangeTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS RoundTrip Landing Guards Quantum Carry Partial OilCarry HoneyCarry Impact ImpactBudget ImpactGuards)
        add_test(NAME FluidJenda.Exchange.${suite} COMMAND SurfaceExchangeTests ${suite})
    endforeach()
endif()

add_executable(ImmersionRuns EXCLUDE_FROM_ALL Lab/Immersion/Measure.cpp)
target_link_libraries(ImmersionRuns PRIVATE FluidJendaCore)
add_executable(ImmersionParticles EXCLUDE_FROM_ALL Lab/Immersion/Compare.cpp)
target_link_libraries(ImmersionParticles PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_executable(ImmersionTests Tests/Core/ImmersionTests.cpp)
    target_include_directories(ImmersionTests PRIVATE Lab/Immersion)
    target_link_libraries(ImmersionTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Archimedes Rim Progressive Float Reject Return)
        add_test(NAME FluidJenda.Immersion.${suite} COMMAND ImmersionTests ${suite})
    endforeach()
endif()

add_executable(TiltRuns EXCLUDE_FROM_ALL Lab/Tilt/Run.cpp)
target_link_libraries(TiltRuns PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_executable(TiltTests Tests/Core/TiltTests.cpp)
    target_link_libraries(TiltTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Geometry Displacement Contact Pressure Reaction Scoop)
        add_test(NAME FluidJenda.Tilt.${suite} COMMAND TiltTests ${suite})
    endforeach()
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/naklon/summary.csv")
        add_test(NAME FluidJenda.Tilt.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Tilt/web.py" --audit)
    endif()
endif()

add_executable(SpillRuns EXCLUDE_FROM_ALL Lab/Spill/Run.cpp)
target_link_libraries(SpillRuns PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_executable(SpillTests Tests/Core/SpillTests.cpp)
    target_include_directories(SpillTests PRIVATE Lab/Spill)
    target_link_libraries(SpillTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Lip Impulse Pendulum Feedback Reject)
        add_test(NAME FluidJenda.Spill.${suite} COMMAND SpillTests ${suite})
    endforeach()
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/odtok/summary.csv")
        add_test(NAME FluidJenda.Spill.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Spill/series.py" --audit)
    endif()
endif()

add_executable(FloatRuns EXCLUDE_FROM_ALL Lab/Float/Run.cpp)
target_link_libraries(FloatRuns PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_executable(FloatTests Tests/Core/FloatTests.cpp)
    target_link_libraries(FloatTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Dry Impulse Tank Smoothing Reject)
        add_test(NAME FluidJenda.Float.${suite} COMMAND FloatTests ${suite})
    endforeach()
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/plovani/summary.csv")
        add_test(NAME FluidJenda.Float.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Float/series.py" --audit)
    endif()
endif()

add_executable(LoadRuns EXCLUDE_FROM_ALL Lab/Load/Run.cpp)
target_link_libraries(LoadRuns PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_executable(LoadTests Tests/Core/LoadTests.cpp)
    target_link_libraries(LoadTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Placement Exchange FreeFall Floor Reject)
        add_test(NAME FluidJenda.Load.${suite} COMMAND LoadTests ${suite})
    endforeach()
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/napln/summary.csv")
        add_test(NAME FluidJenda.Load.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Load/series.py" --audit)
    endif()
endif()

add_executable(FillRuns EXCLUDE_FROM_ALL Lab/Free/Fill.cpp)
target_link_libraries(FillRuns PRIVATE FluidJendaCore)
add_executable(FillReference EXCLUDE_FROM_ALL Lab/Free/Reference.cpp)
target_link_libraries(FillReference PRIVATE FluidJendaCore)
add_executable(FreeRuns EXCLUDE_FROM_ALL Lab/Free/Motion.cpp)
target_link_libraries(FreeRuns PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_executable(FreeTests Tests/Core/FreeTests.cpp)
    target_link_libraries(FreeTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Rotation Impulse Contacts Feed Admit Reject)
        add_test(NAME FluidJenda.Free.${suite} COMMAND FreeTests ${suite})
    endforeach()
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/volnost/summary.csv")
        add_test(NAME FluidJenda.Free.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Free/series.py" --audit)
    endif()
endif()

add_executable(PressureProbe EXCLUDE_FROM_ALL Lab/Pressure/Probe.cpp)
target_link_libraries(PressureProbe PRIVATE FluidJendaCore)
if(BUILD_TESTING)
    add_executable(PressureTests Tests/Core/PressureTests.cpp)
    target_link_libraries(PressureTests PRIVATE FluidJendaCore)
    foreach(suite IN ITEMS Geometry Gradient Reactions Coupling Clearance Split)
        add_test(NAME FluidJenda.Pressure.${suite} COMMAND PressureTests ${suite})
    endforeach()
    if(Python3_Interpreter_FOUND)
        set_property(TARGET PressureProbe PROPERTY EXCLUDE_FROM_ALL FALSE)
        add_test(NAME FluidJenda.Pressure.Fresh
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Pressure/series.py"
                    --probe $<TARGET_FILE:PressureProbe>)
    endif()
    if(Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/tlak/summary.csv")
        add_test(NAME FluidJenda.Pressure.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Pressure/series.py" --audit)
    endif()
endif()

add_executable(CycleRuns EXCLUDE_FROM_ALL Lab/Cycle/Cycle.cpp)
target_link_libraries(CycleRuns PRIVATE FluidJendaCore)
add_executable(NudgeRuns EXCLUDE_FROM_ALL Lab/Cycle/Nudge.cpp)
target_link_libraries(NudgeRuns PRIVATE FluidJendaCore)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    set_property(TARGET CycleRuns PROPERTY EXCLUDE_FROM_ALL FALSE)
    add_test(NAME FluidJenda.Cycle.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Cycle/series.py"
                --fresh $<TARGET_FILE:CycleRuns>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/cyklus/summary.csv")
        add_test(NAME FluidJenda.Cycle.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Cycle/series.py" --audit)
    endif()
endif()

add_executable(RepulsionProbe EXCLUDE_FROM_ALL Lab/Repulsion/Probe.cpp)
target_link_libraries(RepulsionProbe PRIVATE FluidJendaCore)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    set_property(TARGET RepulsionProbe PROPERTY EXCLUDE_FROM_ALL FALSE)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/odpuzovani/summary.csv")
        add_test(NAME FluidJenda.Repulsion.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Repulsion/series.py" --audit)
    endif()
endif()

add_executable(LayerScan EXCLUDE_FROM_ALL Lab/Layers/Scan.cpp)
target_link_libraries(LayerScan PRIVATE FluidJendaCore)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    set_property(TARGET LayerScan PROPERTY EXCLUDE_FROM_ALL FALSE)
    add_test(NAME FluidJenda.Layers.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Layers/series.py"
                --fresh $<TARGET_FILE:LayerScan>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/vrstvy/summary.csv")
        add_test(NAME FluidJenda.Layers.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Layers/series.py" --audit)
    endif()
endif()

add_executable(FloodReference EXCLUDE_FROM_ALL Lab/Flooding/Reference.cpp)
target_link_libraries(FloodReference PRIVATE FluidJendaCore)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    set_property(TARGET FloodReference PROPERTY EXCLUDE_FROM_ALL FALSE)
    set_property(TARGET FillRuns PROPERTY EXCLUDE_FROM_ALL FALSE)
    add_test(NAME FluidJenda.Flooding.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Flooding/fresh.py"
                $<TARGET_FILE:FillRuns> $<TARGET_FILE:FloodReference>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/zaplaveni/summary.csv")
        add_test(NAME FluidJenda.Flooding.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Flooding/series.py"
                    --audit --reference $<TARGET_FILE:FloodReference>)
    endif()
endif()

add_executable(GapProbe EXCLUDE_FROM_ALL Lab/Gap/Probe.cpp)
target_link_libraries(GapProbe PRIVATE FluidJendaCore)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    set_property(TARGET GapProbe PROPERTY EXCLUDE_FROM_ALL FALSE)
    add_test(NAME FluidJenda.Gap.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Gap/series.py"
                --fresh $<TARGET_FILE:GapProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/mezera/summary.csv")
        add_test(NAME FluidJenda.Gap.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Gap/series.py" --audit)
    endif()
endif()

if(BUILD_TESTING)
    add_executable(HoldTests Tests/Core/HoldTests.cpp)
    target_link_libraries(HoldTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Hold.Layer COMMAND HoldTests)
endif()
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME FluidJenda.Hold.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Hold/series.py"
                --fresh $<TARGET_FILE:GapProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/vydrz/summary.csv"
       AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/mezera/gap-48.csv")
        add_test(NAME FluidJenda.Hold.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Hold/series.py" --audit)
    endif()
endif()

add_executable(RestartProbe EXCLUDE_FROM_ALL Lab/Restart/Probe.cpp)
target_link_libraries(RestartProbe PRIVATE FluidJendaCore)
if(BUILD_TESTING AND Python3_Interpreter_FOUND
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/restart/summary.csv"
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/vydrz/summary.csv")
    set_property(TARGET RestartProbe PROPERTY EXCLUDE_FROM_ALL FALSE)
    add_test(NAME FluidJenda.Restart.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Restart/series.py"
                --fresh $<TARGET_FILE:RestartProbe>)
    add_test(NAME FluidJenda.Restart.Archive
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Restart/series.py" --audit)
endif()

if(BUILD_TESTING)
    add_executable(RangeTests Tests/Core/RangeTests.cpp)
    target_link_libraries(RangeTests PRIVATE FluidJendaCore)
    add_test(NAME FluidJenda.Range.Spacing COMMAND RangeTests)
endif()
if(BUILD_TESTING AND Python3_Interpreter_FOUND
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/dosah/summary.csv"
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/restart/summary.csv"
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/vydrz/summary.csv")
    set_property(TARGET RestartProbe PROPERTY EXCLUDE_FROM_ALL FALSE)
    add_test(NAME FluidJenda.Range.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Range/series.py"
                --fresh $<TARGET_FILE:RestartProbe>)
    add_test(NAME FluidJenda.Range.Archive
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Range/series.py" --audit)
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/od-pocatku/summary.csv"
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/vydrz/summary.csv")
    add_test(NAME FluidJenda.Initial.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Initial/series.py"
                --fresh $<TARGET_FILE:GapProbe>)
    add_test(NAME FluidJenda.Initial.Archive
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Initial/series.py" --audit)
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/hloubka/summary.csv"
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/od-pocatku/summary.csv")
    add_test(NAME FluidJenda.Depth.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Depth/series.py"
                --fresh $<TARGET_FILE:GapProbe>)
    add_test(NAME FluidJenda.Depth.Archive
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Depth/series.py" --audit)
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME FluidJenda.Sinking.Motion
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Sinking/test_metrics.py")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/hloubka/summary.csv")
        add_test(NAME FluidJenda.Sinking.Fresh
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Sinking/series.py"
                    --fresh $<TARGET_FILE:GapProbe>)
        if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/klesani/summary.csv")
            add_test(NAME FluidJenda.Sinking.Archive
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Sinking/series.py" --audit)
        endif()
    endif()
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME FluidJenda.Mass.Balance
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Mass/test_mass.py")
    add_test(NAME FluidJenda.Mass.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Mass/test_mass.py"
                --fresh $<TARGET_FILE:GapProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/hmotnost/overview.csv")
        add_test(NAME FluidJenda.Mass.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Mass/series.py" --audit)
    endif()
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME FluidJenda.Return.Path
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Return/test_return.py")
    add_test(NAME FluidJenda.Return.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Return/test_return.py"
                --fresh $<TARGET_FILE:GapProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/navrat/overview.csv")
        add_test(NAME FluidJenda.Return.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Return/series.py" --audit)
    endif()
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/navrat/overview.csv")
    add_test(NAME FluidJenda.Arrival.Alignment
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Arrival/test_arrival.py")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/prijezd/paired.csv")
        add_test(NAME FluidJenda.Arrival.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Arrival/series.py" --audit)
    endif()
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME FluidJenda.Velocity.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Velocity/test_velocity.py"
                $<TARGET_FILE:GapProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/rychlosti/overview.csv")
        add_test(NAME FluidJenda.Velocity.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Velocity/series.py" --audit)
    endif()
endif()

add_executable(GravityProbe EXCLUDE_FROM_ALL Lab/Gravity/Probe.cpp)
target_link_libraries(GravityProbe PRIVATE FluidJendaCore)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    set_property(TARGET GravityProbe PROPERTY EXCLUDE_FROM_ALL FALSE)
    add_test(NAME FluidJenda.Gravity.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Gravity/test_gravity.py"
                $<TARGET_FILE:GapProbe> $<TARGET_FILE:GravityProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/gravitace/impulses.csv")
        add_test(NAME FluidJenda.Gravity.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Gravity/series.py" --audit)
    endif()
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME FluidJenda.Pairing.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Pairing/test_pairing.py"
                $<TARGET_FILE:GapProbe> $<TARGET_FILE:GravityProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/dvojice/impulses.csv")
        add_test(NAME FluidJenda.Pairing.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Pairing/series.py" --audit)
    endif()
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME FluidJenda.Wall.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Wall/test_wall.py"
                $<TARGET_FILE:GapProbe> $<TARGET_FILE:GravityProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/steny/forces.csv")
        add_test(NAME FluidJenda.Wall.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Wall/series.py" --audit)
    endif()
endif()

add_executable(CalibrationProbe EXCLUDE_FROM_ALL Lab/Calibration/Probe.cpp)
target_link_libraries(CalibrationProbe PRIVATE FluidJendaCore)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    set_property(TARGET CalibrationProbe PROPERTY EXCLUDE_FROM_ALL FALSE)
    add_test(NAME FluidJenda.Calibration.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Calibration/test_calibration.py"
                $<TARGET_FILE:GapProbe> $<TARGET_FILE:GravityProbe> $<TARGET_FILE:CalibrationProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/kalibrace/traces.csv")
        add_test(NAME FluidJenda.Calibration.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Calibration/series.py" --audit)
    endif()
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME FluidJenda.Prepared.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Prepared/test_prepared.py"
                $<TARGET_FILE:GapProbe> $<TARGET_FILE:CalibrationProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/priprava/traces.csv")
        add_test(NAME FluidJenda.Prepared.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Prepared/series.py" --audit)
    endif()
endif()

add_executable(ExcursionProbe EXCLUDE_FROM_ALL Lab/Excursion/Probe.cpp)
target_link_libraries(ExcursionProbe PRIVATE FluidJendaCore)
if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    set_property(TARGET ExcursionProbe PROPERTY EXCLUDE_FROM_ALL FALSE)
    add_test(NAME FluidJenda.Excursion.Fresh
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Excursion/test_excursion.py"
                $<TARGET_FILE:GapProbe> $<TARGET_FILE:ExcursionProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/vychyleni/traces.csv")
        add_test(NAME FluidJenda.Excursion.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Excursion/series.py" --audit)
    endif()
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(NAME FluidJenda.Speed.Windows
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Speed/test_speed.py"
                $<TARGET_FILE:GapProbe> $<TARGET_FILE:ExcursionProbe>)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/protokoly/tempo/traces.csv.gz")
        add_test(NAME FluidJenda.Speed.Archive
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Lab/Speed/series.py" --audit)
    endif()
endif()
