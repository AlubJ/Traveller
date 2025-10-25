set(DXSDK_DIR "$ENV{DXSDK_DIR}")

set(SHADERHOOKMOD_SOURCE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/DllMain.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/ShaderHookMod.cpp")

add_library(ShaderHookMod SHARED ${SHADERHOOKMOD_SOURCE_FILES})

# Include DirectX SDK
target_include_directories(ShaderHookMod PUBLIC "${DXSDK_DIR}/Include")
target_link_directories(ShaderHookMod PUBLIC "${DXSDK_DIR}/Lib/x86")

# Include own headers
target_include_directories(ShaderHookMod PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Include")

target_link_libraries(ShaderHookMod PUBLIC DINPUT8 d3dx9)

# TODO: Add way to configure this
install(TARGETS ShaderHookMod DESTINATION "${TRAVELLER_INSTALL_DIRECTORY}/plugins")
