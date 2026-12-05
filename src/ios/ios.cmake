# Unofficial Dr. Robotnik's Ring Racers iOS port - target configuration.
# include()d from src/CMakeLists.txt when CMAKE_SYSTEM_NAME is iOS, so it runs
# in the directory that creates SRB2SDL2.
set(RR_IOS_DIR "${CMAKE_CURRENT_LIST_DIR}")

set(RR_IOS_BUNDLE_ID "org.kartkrew.ringracers.ios.unofficial" CACHE STRING
	"CFBundleIdentifier (placeholder; SideStore/AltStore rewrite it when signing)")
set(RR_IOS_DISPLAY_NAME "Ring Racers" CACHE STRING "Name shown under the home screen icon")
set(RR_IOS_BUILD_NUMBER "1" CACHE STRING "CFBundleVersion")
set(RR_IOS_DEPS_DIR "" CACHE PATH "Install prefix of the iOS dependencies built by ios/build-deps.sh")

if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
	message(WARNING "CMAKE_OSX_DEPLOYMENT_TARGET not set; the port targets iOS 14.0")
endif()

target_sources(SRB2SDL2 PRIVATE
	"${RR_IOS_DIR}/ios_main.c"
	"${RR_IOS_DIR}/i_ios.c"
	"${RR_IOS_DIR}/i_ios.h"
	"${RR_IOS_DIR}/ios_touch.c"
	"${RR_IOS_DIR}/ios_touch.h"
)

target_compile_definitions(SRB2SDL2 PRIVATE
	-DSRB2_IOS=1
	-DFORCESDLMAIN        # sdl/i_main.cpp defines SDL_main, ios_main.c defines main()
	-DGLES_SILENCE_DEPRECATION
	-DNOMUMBLE
	-DCURL_STATICLIB
)

if(RR_IOS_DEPS_DIR)
	target_include_directories(SRB2SDL2 PRIVATE "${RR_IOS_DEPS_DIR}/include/SDL2" "${RR_IOS_DEPS_DIR}/include")
endif()

# Static SDL2 / libcurl need these system frameworks.
foreach(fw
		Foundation UIKit CoreFoundation CoreGraphics QuartzCore OpenGLES Metal
		AudioToolbox AVFoundation CoreAudio CoreMotion CoreHaptics CoreBluetooth
		GameController Security ImageIO CoreVideo SystemConfiguration)
	target_link_libraries(SRB2SDL2 PRIVATE "-Wl,-framework,${fw}")
endforeach()
# -ObjC: load SDL2's Objective-C categories from the static library.
target_link_libraries(SRB2SDL2 PRIVATE iconv "-Wl,-ObjC")

# Info.plist (Files app sharing, landscape, launch screen, ...)
set(RR_IOS_VERSION "${SRB2_VERSION}")
configure_file(
	"${RR_IOS_DIR}/Info.plist.in"
	"${CMAKE_CURRENT_BINARY_DIR}/ios/Info.plist"
	@ONLY
)

set_target_properties(SRB2SDL2 PROPERTIES
	MACOSX_BUNDLE TRUE
	MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/ios/Info.plist"
	MACOSX_BUNDLE_GUI_IDENTIFIER "${RR_IOS_BUNDLE_ID}"
	XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${RR_IOS_BUNDLE_ID}"
	XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "${CMAKE_OSX_DEPLOYMENT_TARGET}"
	XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
	XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
	XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "NO"
	XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
)

# Game controller mappings that ship with the source tree are optional; the
# official gamecontrollerdb.txt from the asset zip is read from Documents.
# NO game data (.pk3) is ever bundled: the user copies it into Documents.
