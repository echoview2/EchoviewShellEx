#include <Windows.h>
#include <Shlobj.h>
#include <Shlwapi.h>
#include <Strsafe.h>
#include <ctype.h>

#include <string>
#include <regex>

#include "GpShx.h"
#include "GpShxDraggedFiles.h"

//----------------------------------------------------------------------
// ファイルスタティックな関数
//----------------------------------------------------------------------
//----------------------------------------------------------------------
// コンテキストメニューの文字列
//----------------------------------------------------------------------
const wchar_t *MENU_TEXT_MAIN               = L"&Get path name";
const wchar_t *MENU_TEXT_MS_DOS_STYLE       = L"&MS-DOS style";
const wchar_t *MENU_TEXT_UNIX_STYLE         = L"&UNIX style";
const wchar_t *MENU_TEXT_AS_URL             = L"as U&RL";
const wchar_t *MENU_TEXT_FILE_NAME_ONLY     = L"&File name only";

static void setPathNameToClipboard(UINT idCmd, LPDATAOBJECT m_pDataObj);

static std::wstring changePathName(int iCmd,
                                   const std::wstring &pathName);
static std::wstring dos2unix(const std::wstring &pathName);
static std::wstring convertToURL(const std::wstring &pathName);
static std::wstring getFileNameOnly(const std::wstring &pathName);

static bool isReserved(unsigned char ch);
static bool isUnreserved(unsigned char ch);

static std::wstring percentEncode(unsigned char ch);
static std::wstring toHexStr(unsigned char ch);
static wchar_t toHexChar(unsigned int ch);

static void setClipboard(const std::wstring &str);
static HGLOBAL copyStrToHGlobal(const wchar_t *pStr, size_t len);

// Reference count of this DLL.
extern UINT g_refCount;

//----------------------------------------------------------------------
// コンストラクタ
//----------------------------------------------------------------------
GpShx::GpShx() : m_cRef(1)
{
  m_pDataObj = NULL;
  InterlockedIncrement(&g_refCount);
}

//----------------------------------------------------------------------
// デストラクタ
//----------------------------------------------------------------------
GpShx::~GpShx()
{
  m_pDataObj->Release();
  InterlockedDecrement(&g_refCount);
}

// Query to the interface the component supported.
IFACEMETHODIMP GpShx::QueryInterface(REFIID riid, void **ppv)
{
  static const QITAB qit[] =
    {
      QITABENT(GpShx, IContextMenu),
      QITABENT(GpShx, IShellExtInit),
      { 0 },
    };
  return QISearch(this, qit, riid, ppv);
}

// Increase the reference count for an interface on an object.
IFACEMETHODIMP_(ULONG) GpShx::AddRef()
{
  return InterlockedIncrement(&m_cRef);
}

// Decrease the reference count for an interface on an object.
IFACEMETHODIMP_(ULONG) GpShx::Release()
{
  ULONG cRef = InterlockedDecrement(&m_cRef);
  if (0 == cRef)
    {
      delete this;
    }

  return cRef;
}

//----------------------------------------------------------------------
// Initialize(LPCITEMIDLIST, LPDATAOBJECT, HKEY)
//
// 目的:
//   コンテキストメニューまたはプロパティーシートを初期化するときに
//   シェルによってコールされる。
//
// パラメータ:
//   pIDFolder : 親ディレクトリ
//   pDataObj  : フォルダの中の選択されたアイテムの集合
//   hRegKey   : 選択された中のフォーカスされたアイテムのタイプ
//
// RETURN VALUE:
//   NOERROR in all cases.
//
// COMMENTS:
//   この関数がコールされた時点では，初期化される shell extention の
//   タイプは関知しない。 それ(shell extention の タイプ)は,
//   コンテキストメニューまたはプロパーティシートである。
//----------------------------------------------------------------------
IFACEMETHODIMP GpShx::Initialize(PCIDLIST_ABSOLUTE pIDFolder,
                                 LPDATAOBJECT pDataObj,
                                 HKEY hRegKey)
{
  // Initialize can be called more than once
  if (m_pDataObj)
    m_pDataObj->Release();

  // duplicate the object pointer and registry handle
  if (pDataObj)
    {
      m_pDataObj = pDataObj;
      pDataObj->AddRef();
    }

  return NOERROR;
}


//**********************************************************************
//
// ここから IUnknown members のメソッド
//
//**********************************************************************


//----------------------------------------------------------------------
// IContextMenu::QueryContextMenu(HMENU, UINT, UINT, UINT, UINT)
//
// 目的:
// コンテキストメニューが出力される前に shell によってコールされる
// これは，個別のメニューを追加する場所である。
//
// パラメータ
//    hMenu      : コンテキストメニューへのハンドル
//    indexMenu  : メニューアイテムを挿入する(開始)位置の index
//    idCmdFirst : 新規メニュー ID の最小値
//    idCmtLast  : 新規メニュー ID の最大値
//    uFlags     : メニューイベントの内容
//----------------------------------------------------------------------
IFACEMETHODIMP GpShx::QueryContextMenu(HMENU hMenu,
                                       UINT indexMenu,
                                       UINT idCmdFirst,
                                       UINT idCmdLast,
                                       UINT uFlags)
{
  UINT idCmd = idCmdFirst;

  //------------------------------------------------------------
  // メニュを表示するかどうかの判定
  //------------------------------------------------------------
  if (((uFlags & 0x000f) == CMF_NORMAL) ||
      (uFlags & CMF_EXPLORE) ||
      (uFlags & CMF_VERBSONLY))
    {
      //
      // 特に処理なし
      //
    }
  else
    {
      //
      // メニューを表示しない
      //
      return NOERROR;
    }

  if (m_pDataObj == NULL)
    return NOERROR;

  try {
    //
    // メニュー作成
    //
    HMENU hSubMenu = CreateMenu();

    // MS-DOS style
    InsertMenu(hSubMenu, 0,
               MF_BYCOMMAND | MF_STRING,
               idCmd++,
               MENU_TEXT_MS_DOS_STYLE);

    // UNIX style
    InsertMenu(hSubMenu, 1,
               MF_BYCOMMAND | MF_STRING,
               idCmd++,
               MENU_TEXT_UNIX_STYLE);

    // as URL
    InsertMenu(hSubMenu, 2,
               MF_BYCOMMAND | MF_STRING,
               idCmd++,
               MENU_TEXT_AS_URL);

    // File name only
    InsertMenu(hSubMenu, 3,
               MF_BYCOMMAND | MF_STRING,
               idCmd++,
               MENU_TEXT_FILE_NAME_ONLY);

    // GpShx メインメニュー
    ::InsertMenu(hMenu, indexMenu,
                 MF_BYPOSITION | MF_STRING | MF_POPUP,
                 (UINT_PTR)hSubMenu,
                 MENU_TEXT_MAIN);

    //
    // Must return number of menu
    //
    return MAKE_HRESULT(SEVERITY_SUCCESS, 0, idCmd - idCmdFirst);

  } 
  catch (...) 
    {
      //
      // 特にエラー処理はなし
      // (メニューは出力せず)
      //
      return NOERROR;
    }
}

//----------------------------------------------------------------------
// IContextMenu::InvokeCommand(LPCMINVOKECOMMANDINFO)
//
// 目的:
//   QueryContextMenu で追加されたメニューアイテムを選択した後に
//   shell によってコールされる。
//
// パラメータ:
//   lpcmi - CMINVOKECOMMANDINFO 構造体へのポインタ
//----------------------------------------------------------------------
IFACEMETHODIMP GpShx::InvokeCommand(LPCMINVOKECOMMANDINFO lpcmi)
{
  HRESULT hr = E_INVALIDARG;

  //
  // If HIWORD(lpcmi->lpVerb) then we have been called programmatically
  // and lpVerb is a command that should be invoked.  Otherwise, the shell
  // has called us, and LOWORD(lpcmi->lpVerb) is the menu ID the user has
  // selected.  Actually, it's (menu ID - idCmdFirst) from QueryContextMenu().
  //
  if (!HIWORD(lpcmi->lpVerb))
    {
      UINT idCmd = LOWORD(lpcmi->lpVerb);

      //
      // このケース文の並びは，作成したメニューの並びに依存している
      // (QueryContextMenu() 参照)
      //
      switch (idCmd)
        {
        case 0:  // MS-DOS style
        case 1:  // UNIX style
        case 2:  // as URL
        case 3:  // file name only
          setPathNameToClipboard(idCmd, m_pDataObj);
          hr = NOERROR;
          break;

        default:
          hr = E_INVALIDARG;
          break;
        }
    }

  return hr;
}

//----------------------------------------------------------------------
// IContextMenu::GetCommandString
//----------------------------------------------------------------------
IFACEMETHODIMP GpShx::GetCommandString(UINT_PTR idCmd,
                                       UINT uFlags,
                                       UINT FAR *reserved,
                                       LPSTR pszName,
                                       UINT cchMax)
{
  // サポートしていない
  return E_NOTIMPL;
}

//**********************************************************************
//
// ここからクラス独自のメソッド
//
//**********************************************************************

//----------------------------------------------------------------------
//  ドラッグされたファイルのパス名をクリップボードに転送する
//----------------------------------------------------------------------
void setPathNameToClipboard(UINT idCmd, LPDATAOBJECT m_pDataObj)
{
  GpShxDraggedFiles draggedFiles(m_pDataObj);

  std::wstring pathNameTBC;
  const int size = draggedFiles.size();

  //
  // 先頭パス名を処理する
  //
  pathNameTBC = draggedFiles.getName(0);

  // ファイル名変換
  pathNameTBC = changePathName(idCmd, pathNameTBC);

  //
  // 2 番目以降のパス名を処理する
  //
  int i = 1;
  while (i < size)
    {
      // セパレータをつける
      pathNameTBC += L"\r\n";

      // ファイル名を取得
      std::wstring pathName(draggedFiles.getName(i));

      // ファイル名変換
      pathName = changePathName(idCmd, pathName);

      // ファイル名追加
      pathNameTBC += pathName;

      i++;
    }

  setClipboard(pathNameTBC);
}

std::wstring changePathName(int                 idCmd,
                            const std::wstring &pathName)
{
  std::wstring retPathName = pathName;

  //
  // メインのパスの処理
  //
  switch (idCmd)
    {
    case 0:
      // 変換はしない
      break;

    case 1:
      retPathName = dos2unix(retPathName);
      break;

    case 2:
      retPathName = convertToURL(retPathName);
      break;

    case 3:
      retPathName = getFileNameOnly(retPathName);
      break;

    default:
      break;
    }

  return retPathName;
}


std::wstring dos2unix(const std::wstring &pathName)
{
  std::wstring retPathName = pathName;

  const size_t len = retPathName.size();

  size_t i = 0;
  while (i < len)
    {
      wchar_t cur = retPathName[i];

      if (cur == L'\\')
        {
          retPathName[i] = L'/';
        }

      i++;
    }

  return retPathName;
}


//
// RFC3986(http://tools.ietf.org/html/rfc3986#section-2.1)を参考にした
//
std::wstring convertToURL(const std::wstring &pathName)
{
  std::wstring url = L"file:///";

  std::wregex localDrive(L"^[A-z]:.*");
  std::wstring fileName = pathName;
  if (std::regex_match(pathName, localDrive))
    {
      url += pathName[0];
      url += L":";

      fileName = pathName.substr(2);
    }

  // バックスラッシュをスラッシュに変換
  fileName = std::regex_replace(fileName, std::wregex(L"\\\\"), L"/");

  //
  // UNICODE->UTF-8
  //
  // 必要なバッファサイズを求める
  int utf8Len = (int)::WideCharToMultiByte(CP_UTF8,
                                           0,
                                           fileName.c_str(), -1,
                                           NULL, 0,
                                           NULL, NULL);
  if (utf8Len == 0)
    {
      // 変換に失敗した
      return pathName;
    }

  // 変換
  char *pUtf8 = new char[utf8Len];
  if (::WideCharToMultiByte(CP_UTF8,
                            0,
                            fileName.c_str(), -1,
                            pUtf8, utf8Len,
                            NULL, NULL) == 0)
    {
      // 変換に失敗した
      delete[] pUtf8;
      return pathName;
    }

  std::string fileNameUtf8 = pUtf8;
  delete[] pUtf8;

  std::string::iterator it  = fileNameUtf8.begin();
  std::string::iterator end = fileNameUtf8.end();
  for (; it != end; it++)
    {
      if (isReserved((unsigned char)*it))
        {
          // *it は reserved だった
          url += *it;
        }
      else
        {
          if (isUnreserved((unsigned char)*it))
            {
              url += (*it);
            }
          else
            {
              // *it を%で表示
              url += percentEncode((unsigned char)*it);
            }
        }
    }

  return url;
}


bool isReserved(unsigned char ch)
{
  return (ch == ':' ||
          ch == '/' ||
          ch == '?' ||
          ch == '#' ||
          ch == '[' ||
          ch == ']' ||
          ch == '@' ||
          ch == '!' ||
          ch == '$' ||
          ch == '&' ||
          ch == '\'' ||
          ch == '(' ||
          ch == ')' ||
          ch == '*' ||
          ch == '+' ||
          ch == ',' ||
          ch == ';' ||
          ch == '=');
}

bool isUnreserved(unsigned char ch)
{
  if ((ch < 0) || (ch > 255))
    return false;

  return
    isalpha(ch) ||
    isdigit(ch) ||
    (ch == '-') || (ch == '.') || (ch == '_') || (ch == '~');
}

std::wstring percentEncode(unsigned char ch)
{
  std::wstring escaped(L"%");
  escaped += toHexStr((unsigned int)ch);

  return escaped;
}

std::wstring toHexStr(unsigned char ch)
{
  std::wstring hexStr;
  hexStr.resize(2);

  unsigned int hi = (int(ch) & 0xF0) >> 4;
  unsigned int lo = (int(ch) & 0x0F);

  hexStr[0] = toHexChar(hi);
  hexStr[1] = toHexChar(lo);

  return hexStr;
}


wchar_t toHexChar(unsigned int i)
{
  if (i < 10) {
    return L'0' + i;
  } else {
    return L'A' + (i - 10);
  }
}

std::wstring getFileNameOnly(const std::wstring &pathName)
{
  const size_t len = pathName.size();

  // パスの中の最後のバックスラッシュが見つける
  size_t i = 0;
  size_t lastBackslashPos = len;
  while (i < len)
    {
      wchar_t cur = pathName[i];
      if (cur == L'\\')
        lastBackslashPos = i;

      i++;
    }

  if (lastBackslashPos < len)
    {
      // バックスラッシュが見つかった
      return pathName.substr(lastBackslashPos+1);
    }

  // 見つからないときはパスそのものをリターンする
  return pathName;
}

//----------------------------------------------------------------------
// 以下のコーディングは INSIDE OLE 改訂新版 アスキー出版局 P.579 を
// 参考にした
//----------------------------------------------------------------------
void setClipboard(const std::wstring &str)
{
  HGLOBAL hMem = copyStrToHGlobal(str.c_str(), str.length()+1);

  if (hMem != NULL)
    {
      if (OpenClipboard(NULL))
        {
          if (EmptyClipboard())
            {
              SetClipboardData(CF_UNICODETEXT, hMem);
            }
          else
            {
              CloseClipboard();
            }

          CloseClipboard();
        }
      else
        {
          GlobalFree(hMem);
        }
    }
}

HGLOBAL copyStrToHGlobal(const wchar_t *pStr, size_t len)
{
  HGLOBAL hMem = GlobalAlloc(GHND, (DWORD)(wcsnlen(pStr, len) + 1) * 2);

  if (hMem != NULL)
    {
      wchar_t *pDstStr = (wchar_t *)GlobalLock(hMem);
      wcscpy_s(pDstStr, wcslen(pStr) + 1, pStr);
      GlobalUnlock(hMem);
    }

  return hMem;
}
