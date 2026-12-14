project(test_cwrapper)

add_executable(${PROJECT_NAME} test_cwrapper.c)
target_link_libraries(${PROJECT_NAME} symengine)
add_test(${PROJECT_NAME} ${PROJECT_BINARY_DIR}/${PROJECT_NAME})

# Use the LLVM visitors from a shared symengine loaded with dlopen(RTLD_LOCAL),
# as from a Python extension module. The program does not link to symengine.
if (HAVE_SYMENGINE_LLVM AND BUILD_SHARED_LIBS AND UNIX)
    add_executable(test_llvm_dlopen test_llvm_dlopen.c)
    target_link_libraries(test_llvm_dlopen ${CMAKE_DL_LIBS})
    add_dependencies(test_llvm_dlopen symengine)
    add_test(NAME test_llvm_dlopen
             COMMAND test_llvm_dlopen $<TARGET_FILE:symengine>)
endif()
