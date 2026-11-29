# CMakeList.txt : CMake project for Prsi

# Add source to this project's executable.
add_executable (Prsi "Prsi.cpp" "Prsi.h")

# balicek.txt sa skopiruje k Prsi.exe (program ho cita z aktualneho priecinka)
configure_file(balicek.txt ${CMAKE_CURRENT_BINARY_DIR}/balicek.txt COPYONLY)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET Prsi PROPERTY CXX_STANDARD 20)
endif()
