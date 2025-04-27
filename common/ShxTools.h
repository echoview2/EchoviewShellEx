#ifndef _SHX_EXT_TOOLS_H_
#define _SHX_EXT_TOOLS_H_

#include "CommonApiDecl.h"

class COMMON_API ShxTools
{
public:
  static HICON loadIcon(const std::wstring &iconPath);

  static void showWarnMessage(HWND hWnd,
                              const wchar_t *lpCaption,
                              const wchar_t *pLeadingMesg,
                              const wchar_t *pFileName, int nLineNo);

  static void showWarnMessage(HWND hWnd,
                              const wchar_t *lpCaption,
                              const wchar_t *pLeadingMesg,
                              const wchar_t *pFileName, int nLineNo,
                              DWORD      nLastError);

  static void showWarnMessage(HWND hWnd,
                              const wchar_t *lpCaption,
                              const wchar_t *lpMessage,
                              DWORD nLastError);

  static void showWarnMessage(HWND hWnd,
                              const wchar_t *lpCaption,
                              const wchar_t *lpMsgBuf);
private:
  ShxTools();

  // コピー防止
  ShxTools(const ShxTools &) = delete;
  ShxTools &operator=(const ShxTools &) = delete;
};

#endif // _SHX_EXT_TOOLS_H_
