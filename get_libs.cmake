# Jalankan sekali dari folder proyek:  cmake -P get_libs.cmake
function(get_lib name url)
  if(NOT EXISTS "components/${name}")
    execute_process(COMMAND git clone --depth 1 ${url} components/${name} RESULT_VARIABLE r)
    if(NOT r EQUAL 0)
      message(FATAL_ERROR "Gagal mengunduh ${name}")
    endif()
  endif()
endfunction()
get_lib(Adafruit_NeoPixel https://github.com/adafruit/Adafruit_NeoPixel)
get_lib(U8g2 https://github.com/olikraus/U8g2_Arduino)
file(WRITE components/Adafruit_NeoPixel/CMakeLists.txt
  "idf_component_register(SRCS \"Adafruit_NeoPixel.cpp\" \"esp.c\"\n INCLUDE_DIRS \".\" REQUIRES arduino-esp32)\n")
file(WRITE components/U8g2/CMakeLists.txt
  "idf_component_register(SRC_DIRS \"src\" \"src/clib\"\n INCLUDE_DIRS \"src\" \"src/clib\" REQUIRES arduino-esp32)\n")
