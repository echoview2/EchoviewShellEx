#include <Windows.h>

#include <string>
#include <sstream>
#include <vector>

#pragma comment(lib, "Rpcrt4.lib")

#include "RegTools.h"

static const DWORD MAX_REG_VALUE_LEN = 1024;
static const DWORD MAX_REG_BYTES = 1024;

static void s_showErrorMessage(HWND hWnd,
                               const wchar_t *lpCaption,
                               const wchar_t *lpMsgBuf);

static void s_showErrorMessage(HWND hWnd,
                               const wchar_t *lpCaption,
                               const wchar_t *lpMessage,
                               LSTATUS status,
                               DWORD nLastError);

static bool s_isDellSuccess(LSTATUS status, DWORD nLastError);

bool RegTools::findStringValue(HKEY hKey, 
                               const wchar_t *pSubKey, 
                               const wchar_t *pValueName, 
                               std::wstring &value)
{
  // キーから値を取り出す。
  std::vector<BYTE> buffer(MAX_REG_VALUE_LEN + 1);
  DWORD size = static_cast<DWORD>(buffer.size());
  long rc = ::RegGetValue(hKey,            // hKey
                          pSubKey,         // lpSubKey
                          pValueName,      // lpValue
                          RRF_RT_REG_SZ,   // pdwType
                          NULL,            // pvData
                          buffer.data(),   // pvData
                          &size            // pcbData
                          );  

  if (rc == ERROR_MORE_DATA)
    {
      // バッファが足りなかった。
      buffer.resize(size + 1);

      rc = ::RegGetValue(hKey,            // hKey
                         pSubKey,         // lpSubKey
                         pValueName,      // lpValue
                         RRF_RT_REG_SZ,   // pdwType
                         NULL,            // pvData
                         buffer.data(),   // pvData
                         &size            // pcbData
                         );  
    }

  if (rc != ERROR_SUCCESS)
    {
      // 値の取り出しに失敗した
      return false;
    }

  value = (const wchar_t *)buffer.data();

  return true;
}

bool RegTools::findBytesValue(HKEY hKey, 
                              const wchar_t *pSubKey, 
                              const wchar_t *pValueName, 
                              std::vector<unsigned char> &bytes)
{
  // キーから値を取り出す。
  std::vector<BYTE> buffer(MAX_REG_BYTES);
  DWORD size = static_cast<DWORD>(buffer.size());
  long rc = ::RegGetValue(hKey,              // hKey
                          pSubKey,           // lpSubKey
                          pValueName,        // lpValue
                          RRF_RT_REG_BINARY, // pdwType
                          NULL,              // pvData
                          buffer.data(),     // pvData
                          &size              // pcbData
                          );  

  if (rc == ERROR_MORE_DATA)
    {
      // バッファが足りなかった。
      buffer.resize(size);

      rc = ::RegGetValue(hKey,              // hKey
                         pSubKey,           // lpSubKey
                         pValueName,        // lpValue
                         RRF_RT_REG_BINARY, // pdwType
                         NULL,              // pvData
                         buffer.data(),     // pvData
                         &size              // pcbData
                         );  
    }

  if (rc != ERROR_SUCCESS)
    {
      // 値の取り出しに失敗した
      return false;
    }

  // バッファサイズの調整
  bytes.resize(size);

  return true;
}



std::wstring RegTools::convertGuidString(const GUID *pGuid)
{
  RPC_WSTR pStrGuid;
  ::UuidToStringW(pGuid, &pStrGuid);
  std::wstring guid = L"{";
  guid += (wchar_t*)pStrGuid;
  guid += L"}";
  ::RpcStringFree(&pStrGuid);

  return guid;
}  


//----------------------------------------------------------------------
// レジストリの登録
//----------------------------------------------------------------------
bool RegTools::registerHandler(const wchar_t *pSubKey, const std::wstring &guid)
{
  HKEY hKeyResult;
  DWORD dwDisposition;

  LSTATUS status = ::RegCreateKeyExW(HKEY_CLASSES_ROOT,
                                     pSubKey,
                                     0, // Reserved
                                     NULL, // ユーザー定義クラス型
                                     REG_OPTION_NON_VOLATILE,
                                     KEY_WRITE,
                                     NULL, // SECURITY_ATTRIBUTES
                                     &hKeyResult,
                                     &dwDisposition);

  if (status != ERROR_SUCCESS) {
    return false;
  }
  
  status = ::RegSetValueExW(hKeyResult,
                            NULL,
                            0, // Reserved
                            REG_SZ,
                            (const BYTE *)guid.c_str(),
                            ((DWORD)guid.size() + 1) * 2);
  
  ::RegCloseKey(hKeyResult);

  return (status == ERROR_SUCCESS);
}

bool RegTools::registerCom(const wchar_t *pShellExtensionName, const std::wstring &guid, const wchar_t *pDllPath)
{

  std::wstring subKey = L"CLSID\\";
  subKey += guid;

  // キーの作成
  HKEY hKeyClsId;
  DWORD dwDisposition;
  LSTATUS status = ::RegCreateKeyExW(HKEY_CLASSES_ROOT,
                                     subKey.c_str(),
                                     0, // Reserved
                                     NULL, // ユーザー定義クラス型
                                     REG_OPTION_NON_VOLATILE,
                                     KEY_WRITE,
                                     NULL, // SECURITY_ATTRIBUTES
                                     &hKeyClsId,
                                     &dwDisposition);

  if (status != ERROR_SUCCESS) {
    return false;
  }
  
  // 値の設定
  status = ::RegSetValueExW(hKeyClsId,
                            NULL, // デフォルト
                            0, // Reserved
                            REG_SZ,
                            (const BYTE *)pShellExtensionName,
                            ((DWORD)wcslen(pShellExtensionName) * 2) + 1);

  if (status != ERROR_SUCCESS) {
    return false;
  }

  // キーの作成
  HKEY hKeyInProcServer32;
  status = ::RegCreateKeyExW(hKeyClsId,
                             L"InProcServer32",
                             0, // Reserved
                             NULL, // ユーザー定義クラス型
                             REG_OPTION_NON_VOLATILE,
                             KEY_WRITE,
                             NULL, // SECURITY_ATTRIBUTES
                             &hKeyInProcServer32,
                             &dwDisposition);

  if (status != ERROR_SUCCESS) {
    return false;
  }

  // 値の設定
  status = ::RegSetValueExW(hKeyInProcServer32,
                            NULL, // デフォルト
                            0, // Reserved
                            REG_SZ,
                            (const BYTE *)pDllPath,
                            ((DWORD)wcslen(pDllPath) * 2) + 1);

  if (status != ERROR_SUCCESS) {
    return false;
  }

  // 値の設定
  const wchar_t APARTMENT[] = L"Apartment";
  status = ::RegSetValueExW(hKeyInProcServer32,
                            L"ThreadingModel",
                            0, // Reserved
                            REG_SZ,
                            (const BYTE *)APARTMENT,
                            ((DWORD)wcslen(APARTMENT) * 2) + 1);

  return (status == ERROR_SUCCESS);
}


//----------------------------------------------------------------------
// レジストリの削除
//----------------------------------------------------------------------
bool RegTools::unregisterHandler(const wchar_t *pSubKey)
{
  LSTATUS status = ::RegDeleteKeyExW(HKEY_CLASSES_ROOT,
                                     pSubKey,
                                     KEY_WOW64_64KEY,
                                     0); // Reserved

  DWORD nLastError = GetLastError();
  bool bSuccess = s_isDellSuccess(status, nLastError);

  if (!bSuccess) {
    s_showErrorMessage(NULL,
                       L"DllUnregisterServer",
                       L"s_unregisterHandler failed",
                       status,
                       nLastError);
  }

  return bSuccess;
}

bool RegTools::unregisterCom(const std::wstring &guid)
{
  std::wstring inProcServer32subKey = L"CLSID\\";
  inProcServer32subKey += guid;
  inProcServer32subKey += L"\\InProcServer32";

  LSTATUS status = ::RegDeleteKeyExW(HKEY_CLASSES_ROOT,
                                     inProcServer32subKey.c_str(),
                                     KEY_WOW64_64KEY,
                                     0); // Reserved


  DWORD nLastError = GetLastError();
  bool bSuccess = s_isDellSuccess(status, nLastError);
  if (!bSuccess) {
    s_showErrorMessage(NULL,
                       L"DllUnregisterServer",
                       L"s_unregisterCom failed(InProcServer32)",
                       status,
                       nLastError);
  }

    
  std::wstring clsId = L"CLSID\\";
  clsId += guid;

  status = ::RegDeleteKeyExW(HKEY_CLASSES_ROOT,
                             clsId.c_str(),
                             KEY_WOW64_64KEY,
                             0); // Reserved

  nLastError = GetLastError();
  bSuccess = s_isDellSuccess(status, nLastError);
  if (!bSuccess) {
    s_showErrorMessage(NULL,
                       L"DllUnregisterServer",
                       L"s_unregisterCom failed(CLSID)",
                       status,
                       nLastError);
  }

  return bSuccess;
}

void s_showErrorMessage(HWND hWnd,
                        const wchar_t *lpCaption,
                        const wchar_t *lpMessage,
                        LSTATUS status,
                        DWORD nLastError)
{
  //
  // 以下のコーディングは FormastMessage のヘルプから流用した
  //
  wchar_t *lpMsgBuf = NULL;

  ::FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
                   NULL,
                   nLastError,
                   // Default language
                   MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                   (wchar_t*)&lpMsgBuf,
                   0,
                   NULL);

  std::wstring msg(lpMessage);
  msg += L"\n";
  msg += lpMsgBuf;

  std::wostringstream os;
  os << msg << L"(" << status << L":" << nLastError << L")";

  // Free the buffer.
  ::LocalFree(lpMsgBuf);

  s_showErrorMessage(hWnd,
                     lpCaption,
                     os.str().c_str());

}

void s_showErrorMessage(HWND hWnd,
                        const wchar_t *lpCaption,
                        const wchar_t *lpMsgBuf)
{
  // Display the string.
  ::MessageBox(hWnd,
               lpMsgBuf,
               lpCaption,
               MB_OK | MB_ICONWARNING);
}

bool s_isDellSuccess(LSTATUS status, DWORD nLastError)
{
  return
    (status == ERROR_SUCCESS) ||
    (status == ERROR_FILE_NOT_FOUND) ||
    (nLastError == ERROR_NO_TOKEN);
}
