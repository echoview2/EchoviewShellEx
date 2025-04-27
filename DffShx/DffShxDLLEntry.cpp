#include <windows.h>
#include <Guiddef.h>
#include <olectl.h>
#include <string>
#include <sstream>

#include "../common/RegTools.h"
#include "DffShxFactory.h"

#pragma comment(lib, "Rpcrt4.lib")

//
// この CLSID は guidgen.exe を使用して生成しました
//
// {B63E0DD0-D15B-11d2-9DD0-0000E21F7734}
static const GUID CLSID_ShellExtension =
  {0x595387ef, 0x86d2, 0x419d, { 0x8f, 0x75, 0x42, 0x16, 0x37, 0xef, 0x50, 0xa7 } };

//----------------------------------------------------------------------
//
// Global variables
//
//----------------------------------------------------------------------

// Reference count of this DLL.
UINT g_refCount = 0;

// Handle to this DLL itself.
HMODULE g_hModule = NULL;

// Dll path (4096に特に根拠はない)
WCHAR s_pDllPath[4096];


#define SHELL_EXTENSION_NAME L"DffShx"

extern "C" HRESULT APIENTRY
DllRegisterServer(void)
{
  // GUID文字列の生成
  std::wstring guid = RegTools::convertGuidString(&CLSID_ShellExtension);

  // Directory Background
  if (!RegTools::registerHandler(L"Directory\\Background\\shellex\\ContextMenuHandlers\\" SHELL_EXTENSION_NAME, guid))
    {
      return SELFREG_E_CLASS;
    }

  // LibraryFolder Background
  if (!RegTools::registerHandler(L"LibraryFolder\\Background\\shellex\\ContextMenuHandlers\\" SHELL_EXTENSION_NAME, guid))
    {
      return SELFREG_E_CLASS;
    }

  // COMの登録
  if (!RegTools::registerCom(SHELL_EXTENSION_NAME, guid, s_pDllPath))
    {
      return SELFREG_E_CLASS;
    }

  return S_OK;
}

extern "C" HRESULT APIENTRY
DllUnregisterServer(void)
{
  // GUID文字列の生成
  std::wstring guid = RegTools::convertGuidString(&CLSID_ShellExtension);

  // Directory Background
  if (!RegTools::unregisterHandler(L"Directory\\Background\\shellex\\ContextMenuHandlers\\" SHELL_EXTENSION_NAME))
    {
      return SELFREG_E_CLASS;
    }

  // LibraryFolder Background
  if (!RegTools::unregisterHandler(L"LibraryFolder\\Background\\shellex\\ContextMenuHandlers\\" SHELL_EXTENSION_NAME))
    {
      return SELFREG_E_CLASS;
    }

  // COMの登録
  if (!RegTools::unregisterCom(guid))
    {
      return SELFREG_E_CLASS;
    }

  return S_OK;
}

extern "C" BOOL APIENTRY
DllMain(HMODULE hModule, DWORD dwReason, LPVOID lpReserved)
{
  switch (dwReason)
    {
    case DLL_PROCESS_ATTACH:
      // Hold the instance of this DLL module, we will use it to get the
      // path of the DLL to register the component.
      g_hModule = hModule;
      DisableThreadLibraryCalls(hModule);
      ::GetModuleFileNameW(hModule,
                           s_pDllPath,
                           sizeof(s_pDllPath));
      break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
      break;
    }
  return TRUE;
}


//
//   FUNCTION: DllGetClassObject
//
//   PURPOSE: Create the class factory and query to the specific interface.
//
//   PARAMETERS:
//   * rclsid - The CLSID that will associate the correct data and code.
//   * riid - A reference to the identifier of the interface that the caller
//     is to use to communicate with the class object.
//   * ppv - The address of a pointer variable that receives the interface
//     pointer requested in riid. Upon successful return, *ppv contains the
//     requested interface pointer. If an error occurs, the interface pointer
//     is NULL.
//
STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, void **ppv)
{
  HRESULT hr = CLASS_E_CLASSNOTAVAILABLE;

  if (IsEqualIID(rclsid, CLSID_ShellExtension))
    {
      hr = E_OUTOFMEMORY;

      DffShxFactory *pClassFactory = new DffShxFactory();
      if (pClassFactory)
        {
          hr = pClassFactory->QueryInterface(riid, ppv);
          pClassFactory->Release();
        }
    }

  return hr;
}


//
//   FUNCTION: DllCanUnloadNow
//
//   PURPOSE: Check if we can unload the component from the memory.
//
//   NOTE: The component can be unloaded from the memory when its reference
//   count is zero (i.e. nobody is still using the component).
//
STDAPI DllCanUnloadNow(void)
{
  return g_refCount > 0 ? S_FALSE : S_OK;
}
