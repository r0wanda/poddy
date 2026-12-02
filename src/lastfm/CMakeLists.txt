cmake_minimum_required(VERSION 3.23)

add_library(LastFm)

target_sources(LastFm
	PRIVATE
		lastfm.cpp
	PUBLIC
		FILE_SET lastfmheaders
		TYPE HEADERS
		FILES
			lastfm.hpp
)

find_package(OpenSSL COMPONENTS Crypto REQUIRED)

target_link_libraries(LastFm PRIVATE PodSettingsOpenSSL::Crypto httplib GpodXX)
