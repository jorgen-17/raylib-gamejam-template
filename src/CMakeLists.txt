file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS *.c)
# remove CMakeFiles causing multiple definitions of main error.
list(FILTER SOURCE_FILES EXCLUDE REGEX ".*/CMakeFiles/.*")
file(GLOB_RECURSE HEADER_FILES CONFIGURE_DEPENDS *.h)

target_sources(${PROJECT_NAME} PRIVATE ${SOURCE_FILES} ${HEADER_FILES})
