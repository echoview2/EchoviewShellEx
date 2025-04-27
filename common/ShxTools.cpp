#include <Windows.h>

#include <regex>
#include <string>
#include <sstream>

#include "ShxTools.h"

//
// リソースからアイコンハンドルを取得する。
// この関数で取得したハンドルは呼び側でDestoryIconを使って解放する必要がある。
//
HICON ShxTools::loadIcon(const std::wstring &iconPath)
{
  std::wregex regex(L"^\\\"?([^\"]*)\\\"?,(.*)$");
  std::match_results<std::wstring::const_iterator> mr;

  if (std::regex_match(iconPath, mr, regex))
    {
      // 正規表現にマッチした
      std::wstring fileName = mr[1];
      std::wstring number   = mr[2];
      int nIconIndex = _wtoi(number.c_str());

      HICON hIcon;
      UINT rc = ::ExtractIconEx(fileName.c_str(), nIconIndex, NULL, &hIcon, 1);
      if (rc != 1)
        {
          return NULL;
        }

      return hIcon;
    }

  // 予想外のフォーマット
  return NULL;
}


void ShxTools::showWarnMessage(HWND hWnd,
                               const wchar_t *lpCaption,
                               const wchar_t *pLeadingMesg,
                               const wchar_t *pFileName, int nLineNo)
{
  std::wostringstream os;

  os << pLeadingMesg << L"\n(" << pFileName << L":" << nLineNo << L")\n";

  // 固定
  std::wstring str = os.str();
  showWarnMessage(hWnd,
                  lpCaption,
                  str.c_str());
}

void ShxTools::showWarnMessage(HWND hWnd,
                               const wchar_t *lpCaption,
                               const wchar_t *pLeadingMesg,
                               const wchar_t *pFileName, int nLineNo,
                               DWORD         nLastError)
{
  //
  // 以下のコーディングは FormastMessage のヘルプから流用した
  //
  wchar_t *lpMsgBuf = NULL;

  ::FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER |
                  FORMAT_MESSAGE_FROM_SYSTEM,
                  NULL,
                  nLastError,
                  // Default language
                  MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                  lpMsgBuf,
                  0,
                  NULL
                  );

  std::wostringstream os;

  os << lpMsgBuf
     << L"\n(" << pFileName << L":" << nLineNo << L":" << nLastError << L")";

  // Free the buffer.
  ::LocalFree(lpMsgBuf);

  // 固定
  std::wstring str = os.str();

  showWarnMessage(hWnd,
                  lpCaption,
                  str.c_str());
}


void ShxTools::showWarnMessage(HWND hWnd,
                               const wchar_t *lpCaption,
                               const wchar_t *lpMessage,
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

  // Free the buffer.
  ::LocalFree(lpMsgBuf);

  showWarnMessage(hWnd,
                  lpCaption,
                  msg.c_str());

}

void ShxTools::showWarnMessage(HWND hWnd,
                               const wchar_t *lpCaption,
                               const wchar_t *lpMsgBuf)
{
  // Display the string.
  ::MessageBox(hWnd,
               lpMsgBuf,
               lpCaption,
               MB_OK | MB_ICONWARNING);
}
