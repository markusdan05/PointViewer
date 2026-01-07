cmake_minimum_required(VERSION 4.2.0)

project(Viewer)
find_package(OpenCV REQUIRED)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/out/bin)

add_executable(${PROJECT_NAME}
	./source/Source.cpp
	./source/include/Utility.cpp
)

target_include_directories(${PROJECT_NAME}
	PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/source/include/
    ${OpenCV_INCLUDE_DIRS}
	C:/dep/boost_1_90_0
)

target_link_directories(${PROJECT_NAME}
	PRIVATE
	C:/dep/boost_1_90_0/lib64-msvc-14.3
)

target_link_libraries(${PROJECT_NAME}
	${OpenCV_LIBRARIES}
)