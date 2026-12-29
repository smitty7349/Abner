# Match the Theater encounter simulation, excluding the desktop presentation,
# local profiles and Windows checkpoint reader.
set(FIELD_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../src")
set(FIELD_SOURCES
    game orders forecast ai terrain landscape templates access waves tiers
    opening campaign career commander dominion resources crew space facilities
    academy unit_drills support_drills supply_pods specialists recovery battle_economy)
target_sources(empires PRIVATE field.cpp)
foreach(module IN LISTS FIELD_SOURCES)
    target_sources(empires PRIVATE "${FIELD_DIR}/${module}.cpp")
endforeach()
target_include_directories(empires PRIVATE "${FIELD_DIR}")
