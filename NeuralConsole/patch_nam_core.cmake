# Patch NeuralAmpModelerCore so it builds with a macOS 10.13 deployment
# target: std::filesystem only exists on macOS 10.15+, and NAM Core uses it
# solely for file-path parameters (get_dsp / validate_nam_file / load_wav_ir)
# plus a few unused includes. We replace std::filesystem::path with
# std::string everywhere; the DSP code itself is untouched.
# Runs with the NAM Core source dir as working directory (FetchContent
# PATCH_COMMAND), after checkout of tag v0.6.2.
set(_files
    NAM/convnet.h NAM/convnet.cpp
    NAM/dsp.h NAM/dsp.cpp
    NAM/get_dsp.h NAM/get_dsp.cpp
    NAM/nam_file.h NAM/nam_file.cpp
    NAM/wav.h NAM/wav.cpp)
foreach(_f IN LISTS _files)
    file(READ "${_f}" _c)
    string(REPLACE "#include <filesystem>\n" "#include <string>\n" _c "${_c}")
    string(REPLACE "const std::filesystem::path&" "const std::string&" _c "${_c}")
    string(REPLACE "const std::filesystem::path" "const std::string&" _c "${_c}")
    string(REPLACE "filename.string()" "filename" _c "${_c}")
    file(WRITE "${_f}" "${_c}")
endforeach()

# dsp.h: drop the legacy directory loader declaration (only filesystem user left)
file(READ "NAM/dsp.h" _c)
string(REGEX REPLACE "std::unique_ptr<DSP> get_dsp_legacy\\([^;]*;" "" _c "${_c}")
file(WRITE "NAM/dsp.h" "${_c}")

# nam_file.cpp: existence check without std::filesystem
file(READ "NAM/nam_file.cpp" _c)
string(REPLACE "if (!std::filesystem::exists(filename))"
               "if (!std::ifstream(filename).good())" _c "${_c}")
file(WRITE "NAM/nam_file.cpp" "${_c}")

# get_dsp.cpp: extension extraction without std::filesystem::path
file(READ "NAM/get_dsp.cpp" _c)
string(REPLACE "auto extension = config_filename.extension().string();"
               "auto extension = config_filename.substr(config_filename.find_last_of('.'));" _c "${_c}")
file(WRITE "NAM/get_dsp.cpp" "${_c}")

message(STATUS "NAM Core patched for macOS 10.13 (no std::filesystem)")
