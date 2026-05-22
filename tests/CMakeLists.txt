# Gathers all .cpp test runners and case files inside tests/
file(GLOB TEST_FILES "*.cpp")

# Define the final executable target
add_executable(db_test_runner ${TEST_FILES})

# Link the executable with your compiled src library
target_link_libraries(db_test_runner PRIVATE database_engine)