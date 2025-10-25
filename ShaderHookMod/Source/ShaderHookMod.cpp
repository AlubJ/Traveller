#include "pch.h"

#include <d3dx9.h>
#include <direct.h>
#include <imgui.h>
#include <minhook.h>

#include "Mod.h"
#include "Traveller.h"

static HRESULT (_stdcall *originalD3DXCompileShader)(
    LPCSTR pSrcData, UINT SrcDataLen, const D3DXMACRO* pDefines, LPD3DXINCLUDE pInclude,
    LPCSTR pFunctionName, LPCSTR pProfile, DWORD Flags,
	LPD3DXBUFFER* ppShader, LPD3DXBUFFER* ppErrorMsgs, LPD3DXCONSTANTTABLE* ppConstantTable) = nullptr;

static std::atomic<int> shaderCounter{ 0 };

HRESULT _stdcall newD3DXCompileShader(LPCSTR pSrcData, UINT SrcDataLen, const D3DXMACRO* pDefines, LPD3DXINCLUDE pInclude, LPCSTR pFunctionName, LPCSTR pProfile, DWORD Flags, LPD3DXBUFFER* ppShader, LPD3DXBUFFER* ppErrorMsgs, LPD3DXCONSTANTTABLE* ppConstantTable)
{
    int id = shaderCounter.fetch_add(1);
    char fname[MAX_PATH];
    sprintf_s(fname, "ShaderHookMod\\captured_shader_%04d.hlsl", id);
    Traveller::log("Captured Shader");

    FILE* f = nullptr;
    if (pSrcData) {
        fopen_s(&f, fname, "wb");
        if (f) {
            UINT len = SrcDataLen ? SrcDataLen : (UINT)strlen(pSrcData);
            fwrite(pSrcData, 1, len, f);
            fclose(f);
        }
    }

    DWORD newFlags = Flags | D3DXSHADER_DEBUG | D3DXSHADER_SKIPOPTIMIZATION;

    return originalD3DXCompileShader(
        pSrcData, SrcDataLen, pDefines, pInclude,
        pFunctionName, pProfile, newFlags,
        ppShader, ppErrorMsgs, ppConstantTable);
}

class ShaderHookMod : public Mod {
  std::string getName() override { return "ShaderHookMod"; }

public:
  void earlyInit() override
  { 
	  Traveller::log("Initializing..."); 

      int mkdirStatus = _mkdir("ShaderHookMod");
      if (mkdirStatus != 0 && errno != EEXIST) {
          Traveller::log("Failed to create ShaderHookMod directory");
          return;
      } else {
		  Traveller::log("ShaderHookMod directory created or already exists");
      }

      HMODULE targetModule = LoadLibraryA("d3dx9_35.dll");
      if (targetModule == nullptr) {
          Traveller::log("Failed to load d3dx9_35.dll");
          return;
      } else {
		  Traveller::log("d3dx9_35.dll loaded successfully");
      }

      LPVOID D3DXCompileShader = reinterpret_cast<LPVOID>(GetProcAddress(targetModule, "D3DXCompileShader"));
      if(D3DXCompileShader == nullptr) {
          Traveller::log("Failed to get address of D3DXCompileShader");
          return;
      } else {
		  Traveller::log("Address of D3DXCompileShader obtained successfully");
      }

	  MH_STATUS initStatus = MH_Initialize();
      if (initStatus != MH_OK) {
          Traveller::log("Failed to initialize MinHook");
          Traveller::log(MH_StatusToString(initStatus));
		  return;
      } else {
		  Traveller::log("MinHook initialized successfully");
      }

	  MH_STATUS createHookStatus = MH_CreateHook(D3DXCompileShader, &newD3DXCompileShader, reinterpret_cast<LPVOID*>(&originalD3DXCompileShader));
      if (createHookStatus != MH_OK) {
		  Traveller::log("Failed to create hook for D3DXCompileShader");
		  Traveller::log(MH_StatusToString(createHookStatus));
          return;
      } else {
		  Traveller::log("Hook for D3DXCompileShader created successfully");
      }

	  MH_STATUS enableHookStatus = MH_EnableHook(D3DXCompileShader);
      if (enableHookStatus != MH_OK) {
          Traveller::log("Failed to enable hook for D3DXCompileShader");
          Traveller::log(MH_StatusToString(enableHookStatus));
		  return;
      } else {
		  Traveller::log("Hook for D3DXCompileShader enabled successfully");
      }
  };
};

extern "C" __declspec(dllexport) Mod *getModInstance() { return new ShaderHookMod(); }
