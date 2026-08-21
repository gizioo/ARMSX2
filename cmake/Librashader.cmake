# librashader — RetroArch (.slangp) shader chains, cargo-built from a pinned commit.
# Rust is optional: without cargo the feature compiles out via ARMSX2_HAS_LIBRASHADER.
# Keep LIBRASHADER_PIN in lockstep with the Android CMakeLists.

set(LIBRASHADER_PIN "87e8a97b50516d997defeaa168173dcd185d4022"
    CACHE STRING "Pinned librashader commit. Bump deliberately — never track a branch.")

# Not PARENT_SCOPE: this file is include()d, so it already shares the caller's scope.
set(ARMSX2_HAVE_LIBRASHADER OFF)

if(NOT APPLE)
	message(STATUS "librashader: desktop support is macOS-only for now -> DISABLED.")
	return()
endif()

find_program(CARGO_EXECUTABLE cargo HINTS "$ENV{HOME}/.cargo/bin" "$ENV{CARGO_HOME}/bin")
if(NOT CARGO_EXECUTABLE)
	message(STATUS "librashader: cargo not found -> RetroArch shader support DISABLED. "
	               "Install Rust (https://rustup.rs) to enable it.")
	return()
endif()

set(_lrs_rust_target "aarch64-apple-darwin")

# No root CMakeLists upstream, so SOURCE_SUBDIR points at a path that cannot exist:
# that populates the tree without add_subdirectory()'ing it.
include(FetchContent)
FetchContent_Declare(librashader_src
	GIT_REPOSITORY https://github.com/SnowflakePowered/librashader.git
	GIT_TAG        ${LIBRASHADER_PIN}
	SOURCE_SUBDIR  cmake-does-not-exist
)
FetchContent_MakeAvailable(librashader_src)

set(_lrs_out_dir "${CMAKE_BINARY_DIR}/librashader-cargo")
set(_lrs_lib "${_lrs_out_dir}/${_lrs_rust_target}/release/liblibrashader_capi.dylib")

# cdylib rather than the ~80 MB staticlib: keeps the Rust objects out of the C++ LTO link.
add_custom_command(
	OUTPUT "${_lrs_lib}"
	COMMAND ${CARGO_EXECUTABLE} build --release
		--manifest-path "${librashader_src_SOURCE_DIR}/librashader-capi/Cargo.toml"
		--target ${_lrs_rust_target}
		--target-dir "${_lrs_out_dir}"
		--no-default-features
		--features runtime-metal,runtime-vulkan
	WORKING_DIRECTORY "${librashader_src_SOURCE_DIR}"
	COMMENT "librashader: cargo build (${_lrs_rust_target}, metal+vulkan)"
	VERBATIM
)
add_custom_target(librashader_cargo DEPENDS "${_lrs_lib}")

add_library(librashader SHARED IMPORTED GLOBAL)
set_target_properties(librashader PROPERTIES IMPORTED_LOCATION "${_lrs_lib}")
target_include_directories(librashader INTERFACE "${librashader_src_SOURCE_DIR}/include")
add_dependencies(librashader librashader_cargo)

set(ARMSX2_HAVE_LIBRASHADER ON)
set(ARMSX2_LIBRASHADER_DYLIB "${_lrs_lib}")
message(STATUS "librashader: ENABLED (${_lrs_rust_target}, metal+vulkan)")
