cmake_minimum_required(VERSION 3.23)

add_library(GpodXX)

target_sources(GpodXX
	PRIVATE
		gpod.cpp
		eject.cpp
		eject.hpp
	PUBLIC
		FILE_SET gpodheaders
		TYPE HEADERS
		FILES
			gpod.hpp
)

#target_include_directories(GpodXX PRIVATE ftxui::screen ftxui::dom ftxui::component)
#target_link_libraries(GpodXX PRIVATE ftxui::screen ftxui::dom ftxui::component)

gen_json(GpodXX gpodSchema)

find_package(TagLib REQUIRED)
target_link_libraries(GpodXX PRIVATE TagLib::TagLib)

if (UNIX)
find_package(PkgConfig REQUIRED)

pkg_check_modules(LIBGPOD REQUIRED libgpod-1.0)
pkg_check_modules(GDKPIXBUF REQUIRED gdk-pixbuf-2.0)

target_include_directories(GpodXX PUBLIC ${LIBGPOD_INCLUDE_DIRS} ${GDKPIXBUF_INCLUDE_DIRS})
target_compile_options(GpodXX PRIVATE ${LIBGPOD_CFLAGS_OTHER} ${GDKPIXBUF_CFLAGS_OTHER})
target_link_libraries(GpodXX PRIVATE PodUtil ${LIBGPOD_LIBRARIES} ${GDKPIXBUF_LIBRARIES} ftxui::dom)
endif()

#target_include_directories(GpodXX PUBLIC ${CMAKE_CURRENT_LIST_DIR})

