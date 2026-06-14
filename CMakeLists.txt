cmake_minimum_required(VERSION 3.10)

project(sdl2_gameframework)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- SDL2 Configuration ---
# Assuming SDL2 is installed at C:/dev/sdl2-2.32.10 (as provided by user)
# We use the full path for robustness on Windows, or rely on environment variables if possible.
# For this initial fix, we set the include and library paths explicitly based on the known location.

set(SDL2_DIR "C:/dev/sdl2-2.32.10")

# Find SDL2 package (if using find_package) - This is highly dependent on how SDL was installed
find_package(SDL2 REQUIRED)

# Add include directories for SDL2 headers
target_include_directories(${PROJECT_NAME} PRIVATE ${SDL2_DIR}/include)

# Add libraries to the target
target_link_libraries(${PROJECT_NAME} PRIVATE SDL2::SDL2)