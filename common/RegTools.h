#ifndef _REG_TOOLS_
#define _REG_TOOLS_

#include "CommonApiDecl.h"

#include <string>
#include <vector>

class COMMON_API RegTools
{
public:
  static bool findStringValue(HKEY hKey,
                              const wchar_t *pSubKey,
                              const wchar_t *pValueName,
                              std::wstring &foundValue);

  static bool findBytesValue(HKEY hKey,
                             const wchar_t *pSubKey,
                             const wchar_t *pValueName,
                             std::vector<unsigned char> &foundBytes);

  static std::wstring convertGuidString(const GUID *pGuid);
  static bool registerHandler(const wchar_t *pSubKey, const std::wstring &guid);
  static bool registerCom(const wchar_t *pShellExtensionName, const std::wstring &guid, const wchar_t *pDllPath);
  static bool unregisterHandler(const wchar_t *pSubKey);
  static bool unregisterCom(const std::wstring &guid);

private:
  RegTools();

  // コピー禁止
  RegTools(const RegTools &) = delete;
  RegTools &operator=(const RegTools &) = delete;
};

#endif // _REG_TOOLS_
