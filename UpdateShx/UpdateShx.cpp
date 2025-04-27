#include <strsafe.h>
#include <Shlwapi.h>
#include <Shellapi.h>
#pragma comment(lib, "shlwapi.lib")

#include <ctime>
#include <cstdio>
#include <cstring>

#include <regex>
#include <string>
#include <utility>
#include <memory.h>

#include "../common/RegTools.h"
#include "UpdateShx.h"

//----------------------------------------------------------------------
// 列挙子
//----------------------------------------------------------------------
enum class Operation { RENAME, COPY };

//----------------------------------------------------------------------
// ヘルパー関数
//----------------------------------------------------------------------
static HMENU createSubMenu(UINT &idCmd);
static boolean prepareOperation(const wchar_t *pDir,
                                const std::wstring &pathName,
                                int idCmd,
                                std::pair<std::wstring, std::wstring> &pair);

static std::wstring getUpdatedFileName(const std::wstring &fileName, UINT idCmd);
static boolean hasDate(const std::wstring &updatedFileName);
static std::wstring  getCurrentDate();
static std::pair<std::wstring, std::wstring> splitFileName(const std::wstring &fileName);
static std::wstring createDateFormat(const std::wstring &fileName, UINT idCmd);
static std::wstring getFileName(const std::wstring &pathName);
static boolean operationFiles(HWND hwnd, std::vector<std::pair<std::wstring, std::wstring>> &, Operation);

static std::pair<size_t, size_t>
getTotalSize(const std::vector<std::pair<std::wstring, std::wstring>> &pairs);

static void getTargetTime(SYSTEMTIME *pTarget, const std::wstring &fileName, UINT idCmd);

static void insertCopyMenuItem(HMENU hMenu, UINT &idCmd, UINT idx);
static std::vector<std::pair<std::wstring, int>> getCopyMenuInfos();

static int getDeferenceDay(UINT idCmd);

// Reference count of this DLL.
extern UINT g_refCount;

//----------------------------------------------------------------------
// コンストラクタ
//----------------------------------------------------------------------
UpdateShx::UpdateShx() : m_cRef(1)
{
  InterlockedIncrement(&g_refCount);
}

//----------------------------------------------------------------------
// デストラクタ
//----------------------------------------------------------------------
UpdateShx::~UpdateShx()
{
  InterlockedDecrement(&g_refCount);
}

// Query to the interface the component supported.
IFACEMETHODIMP UpdateShx::QueryInterface(REFIID riid, void **ppv)
{
  static const QITAB qit[] =
    {
      QITABENT(UpdateShx, IContextMenu),
      QITABENT(UpdateShx, IShellExtInit),
      { 0 },
    };
  return QISearch(this, qit, riid, ppv);
}

// Increase the reference count for an interface on an object.
IFACEMETHODIMP_(ULONG) UpdateShx::AddRef()
{
  return InterlockedIncrement(&m_cRef);
}

// Decrease the reference count for an interface on an object.
IFACEMETHODIMP_(ULONG) UpdateShx::Release()
{
  ULONG cRef = InterlockedDecrement(&m_cRef);
  if (0 == cRef)
    {
      delete this;
    }

  return cRef;
}

// Initialize the context menu handler.
IFACEMETHODIMP UpdateShx::Initialize(PCIDLIST_ABSOLUTE pidlFolder,
                                     LPDATAOBJECT pDataObj,
                                     HKEY hKeyProgID)
{
  if (NULL == pDataObj)
    {
      return E_INVALIDARG;
    }

  HRESULT hr = S_OK;

  FORMATETC fe = { CF_HDROP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
  STGMEDIUM stm;

  // The pDataObj pointer contains the objects being acted upon. In this
  // example, we get an HDROP handle for enumerating the selected files and
  // folders.
  if (SUCCEEDED(pDataObj->GetData(&fe, &stm)))
    {
      // Get an HDROP handle.
      HDROP hDrop = static_cast<HDROP>(::GlobalLock(stm.hGlobal));
      if (hDrop != NULL)
        {
          // Determine how many files are involved in this operation. This
          // code sample displays the custom context menu item when only
          // one file is selected.
          UINT nFiles = ::DragQueryFileW(hDrop, 0xFFFFFFFF, NULL, 0);
          for (UINT i = 0; i < nFiles; i++)
            {
              // ファイル名の長さを求める
              int fileNameSize = 0;
              fileNameSize = ::DragQueryFileW(hDrop, i, NULL, 0);
              if (fileNameSize == 0)
                {
                  // ファイルサイズの取得に失敗した
                  continue;
                }

              wchar_t *pFileName = new wchar_t[fileNameSize+1];

              // Get the path of the file.
              if (0 == ::DragQueryFileW(hDrop, i,
                                        pFileName,
                                        fileNameSize+1))
                {
                  // コピーに失敗した
                  delete[] pFileName;
                  continue;
                }

              m_selectedFiles.push_back(std::wstring(pFileName));
              delete[] pFileName;
            }

          ::GlobalUnlock(stm.hGlobal);
        }

      ::ReleaseStgMedium(&stm);
    }
  else
    {
      hr = E_FAIL;
    }

  // If any value other than S_OK is returned from the method, the context
  // menu item is not displayed.
  return hr;
}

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
IFACEMETHODIMP UpdateShx::QueryContextMenu(HMENU hMenu,
                                           UINT indexMenu,
                                           UINT idCmdFirst,
                                           UINT idCmdLast,
                                           UINT uFlags)
{
  UINT idCmd = idCmdFirst;

  // If uFlags include CMF_DEFAULTONLY then we should not do anything.
  if (CMF_DEFAULTONLY & uFlags)
    {
      return MAKE_HRESULT(SEVERITY_SUCCESS, 0, USHORT(0));
    }

  // // Use either InsertMenu or InsertMenuItem to add menu items.
  // // Learn how to add sub-menu from:
  // // http://www.codeproject.com/KB/shell/ctxextsubmenu.aspx

  // MENUITEMINFO mii = { sizeof(mii) };
  // mii.fMask = MIIM_BITMAP | MIIM_STRING | MIIM_FTYPE | MIIM_ID | MIIM_STATE;
  // mii.wID = idCmdFirst + IDM_DISPLAY;
  // mii.fType = MFT_STRING;
  // mii.dwTypeData = m_pszMenuText;
  // mii.fState = MFS_ENABLED;
  // mii.hbmpItem = static_cast<HBITMAP>(m_hMenuBmp);
  // if (!InsertMenuItem(hMenu, indexMenu, TRUE, &mii))
  // {
  //     return HRESULT_FROM_WIN32(GetLastError());
  // }

  // // Add a separator.
  // MENUITEMINFO sep = { sizeof(sep) };
  // sep.fMask = MIIM_TYPE;
  // sep.fType = MFT_SEPARATOR;
  // if (!InsertMenuItem(hMenu, indexMenu + 1, TRUE, &sep))
  // {
  //     return HRESULT_FROM_WIN32(GetLastError());
  // }

  // // Return an HRESULT value with the severity set to SEVERITY_SUCCESS.
  // // Set the code value to the offset of the largest command identifier
  // // that was assigned, plus one (1).
  try
    {
      //
      // メニュー作成
      //

      // 新規作成サブメニューを生成する。
      HMENU hSubMenu = createSubMenu(idCmd);

      // DiffShxExt メインメニュー
      ::InsertMenu(hMenu, indexMenu,
                   MF_BYPOSITION | MF_STRING | MF_POPUP,
                   (UINT_PTR)hSubMenu,
                   L"&Update Filename");
      idCmd++;

      //
      // Must return number of menu
      //
      return MAKE_HRESULT(SEVERITY_SUCCESS, 0, USHORT(idCmd - idCmdFirst));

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
IFACEMETHODIMP UpdateShx::InvokeCommand(LPCMINVOKECOMMANDINFO pici)
{
  HRESULT hr = E_INVALIDARG;

  // メンバ lpmci->cbSize
  if (pici->cbSize != sizeof(CMINVOKECOMMANDINFOEX))
    {
      // 予期していないパラメタ
      return E_INVALIDARG;
    }

  CMINVOKECOMMANDINFOEX *pInvokeCommandInfoEx =
    reinterpret_cast<CMINVOKECOMMANDINFOEX*>(pici);

  if (!IS_INTRESOURCE(pInvokeCommandInfoEx->lpVerb))
    {
      return E_INVALIDARG;
    }

  //
  // ファイル名の変更準備をする
  //
  UINT idCmd = LOWORD(pInvokeCommandInfoEx->lpVerb);

  std::vector<std::pair<std::wstring, std::wstring>> pairs;
  for (size_t i = 0; i < m_selectedFiles.size(); i++)
    {
      std::pair<std::wstring, std::wstring> pair;
      boolean bAppend = prepareOperation(pInvokeCommandInfoEx->lpDirectoryW,
                                         m_selectedFiles[i],
                                         idCmd,
                                         pair);

      if (bAppend)
        {
          pairs.push_back(pair);
        }
    }

  //
  // ファイル名を変更する
  //
  if (!pairs.empty())
    {
      Operation op =  Operation::RENAME;

      switch (idCmd)
        {
        case 0:
        case 1:
        case 2:
          break;
        default:
          op = Operation::COPY;
          break;
        }

      operationFiles(pInvokeCommandInfoEx->hwnd,
                     pairs,
                     op);
    }

  // BOOL fUnicode = FALSE;

  // // Determine which structure is being passed in, CMINVOKECOMMANDINFO or
  // // CMINVOKECOMMANDINFOEX based on the cbSize member of lpcmi. Although
  // // the lpcmi parameter is declared in Shlobj.h as a CMINVOKECOMMANDINFO
  // // structure, in practice it often points to a CMINVOKECOMMANDINFOEX
  // // structure. This struct is an extended version of CMINVOKECOMMANDINFO
  // // and has additional members that allow Unicode strings to be passed.
  // if (pici->cbSize == sizeof(CMINVOKECOMMANDINFOEX))
  // {
  //     if (pici->fMask & CMIC_MASK_UNICODE)
  //     {
  //         fUnicode = TRUE;
  //     }
  // }

  // // Determines whether the command is identified by its offset or verb.
  // // There are two ways to identify commands:
  // //
  // //   1) The command's verb string
  // //   2) The command's identifier offset
  // //
  // // If the high-order word of lpcmi->lpVerb (for the ANSI case) or
  // // lpcmi->lpVerbW (for the Unicode case) is nonzero, lpVerb or lpVerbW
  // // holds a verb string. If the high-order word is zero, the command
  // // offset is in the low-order word of lpcmi->lpVerb.

  // // For the ANSI case, if the high-order word is not zero, the command's
  // // verb string is in lpcmi->lpVerb.
  // if (!fUnicode && HIWORD(pici->lpVerb))
  // {
  //     // Is the verb supported by this context menu extension?
  //     if (StrCmpIA(pici->lpVerb, m_pszVerb) == 0)
  //     {
  //         OnVerbDisplayFileName(pici->hwnd);
  //     }
  //     else
  //     {
  //         // If the verb is not recognized by the context menu handler, it
  //         // must return E_FAIL to allow it to be passed on to the other
  //         // context menu handlers that might implement that verb.
  //         return E_FAIL;
  //     }
  // }

  // // For the Unicode case, if the high-order word is not zero, the
  // // command's verb string is in lpcmi->lpVerbW.
  // else if (fUnicode && HIWORD(((CMINVOKECOMMANDINFOEX*)pici)->lpVerbW))
  // {
  //     // Is the verb supported by this context menu extension?
  //     if (StrCmpIW(((CMINVOKECOMMANDINFOEX*)pici)->lpVerbW, m_pwszVerb) == 0)
  //     {
  //         OnVerbDisplayFileName(pici->hwnd);
  //     }
  //     else
  //     {
  //         // If the verb is not recognized by the context menu handler, it
  //         // must return E_FAIL to allow it to be passed on to the other
  //         // context menu handlers that might implement that verb.
  //         return E_FAIL;
  //     }
  // }

  // // If the command cannot be identified through the verb string, then
  // // check the identifier offset.
  // else
  // {
  //     // Is the command identifier offset supported by this context menu
  //     // extension?
  //     if (LOWORD(pici->lpVerb) == IDM_DISPLAY)
  //     {
  //         OnVerbDisplayFileName(pici->hwnd);
  //     }
  //     else
  //     {
  //         // If the verb is not recognized by the context menu handler, it
  //         // must return E_FAIL to allow it to be passed on to the other
  //         // context menu handlers that might implement that verb.
  //         return E_FAIL;
  //     }
  // }

  return S_OK;
}


//
//   FUNCTION: CUpdateShx::GetCommandString
//
//   PURPOSE: If a user highlights one of the items added by a context menu
//            handler, the handler's IContextMenu::GetCommandString method is
//            called to request a Help text string that will be displayed on
//            the Windows Explorer status bar. This method can also be called
//            to request the verb string that is assigned to a command.
//            Either ANSI or Unicode verb strings can be requested. This
//            example only implements support for the Unicode values of
//            uFlags, because only those have been used in Windows Explorer
//            since Windows 2000.
//
IFACEMETHODIMP UpdateShx::GetCommandString(UINT_PTR idCommand,
                                           UINT uFlags,
                                           UINT *pwReserved,
                                           LPSTR pszName,
                                           UINT cchMax)
{
  // サポートしていない
  return E_NOTIMPL;
}


//----------------------------------------------------------------------
// サブメニューを作成する
//----------------------------------------------------------------------
HMENU createSubMenu(UINT &idCmd)
{
  HMENU hSubMenu = ::CreateMenu();

  MENUITEMINFO menuItemInfo;
  ::ZeroMemory(&menuItemInfo, sizeof(menuItemInfo));
  menuItemInfo.cbSize = sizeof(menuItemInfo);
  menuItemInfo.fMask  = MIIM_TYPE | MIIM_ID;
  menuItemInfo.fType  = MFT_STRING;

  //----------------------------------------------------------------------
  // 更新メニュー
  //----------------------------------------------------------------------
  menuItemInfo.wID = idCmd;
  menuItemInfo.dwTypeData = L"&Up-to-date";

  ::InsertMenuItemW(hSubMenu, 0, TRUE, &menuItemInfo);
  idCmd++;

  // セパレータを追加
  ::InsertMenu(hSubMenu, 1, MF_SEPARATOR, NULL, NULL);

  //----------------------------------------------------------------------
  // 追加メニュー
  //----------------------------------------------------------------------
  menuItemInfo.wID = idCmd;
  menuItemInfo.dwTypeData = L"&Insert date into file";

  ::InsertMenuItemW(hSubMenu, 2, TRUE, &menuItemInfo);
  idCmd++;

  menuItemInfo.wID = idCmd;
  menuItemInfo.dwTypeData = L"&Append date to file";

  ::InsertMenuItemW(hSubMenu, 3, TRUE, &menuItemInfo);
  idCmd++;


  //----------------------------------------------------------------------
  // コピーメニュー
  //----------------------------------------------------------------------
  insertCopyMenuItem(hSubMenu, idCmd, 4);

  return hSubMenu;
}

//----------------------------------------------------------------------
// コピーメニューを作成する
//----------------------------------------------------------------------
static void insertCopyMenuItem(HMENU hMenu, UINT &idCmd, UINT idx)
{
  MENUITEMINFO menuItemInfo;
  ::ZeroMemory(&menuItemInfo, sizeof(menuItemInfo));
  menuItemInfo.cbSize = sizeof(menuItemInfo);
  menuItemInfo.fMask  = MIIM_TYPE | MIIM_ID;
  menuItemInfo.fType  = MFT_STRING;

  std::vector<std::pair<std::wstring, int>> copyMenuInfos = getCopyMenuInfos();

  if (copyMenuInfos.empty())
    {
      return;
    }

  // セパレータを追加
  ::InsertMenu(hMenu, idx, MF_SEPARATOR, NULL, NULL);
  idx++;

  for (size_t i = 0; i < copyMenuInfos.size(); i++)
    {
      menuItemInfo.wID = idCmd;
      menuItemInfo.dwTypeData = const_cast<wchar_t *>(copyMenuInfos[i].first.c_str());

      ::InsertMenuItemW(hMenu, idx, TRUE, &menuItemInfo);

      idCmd++;
      idx++;
    }

}

//----------------------------------------------------------------------
// コピーメニューの情報を取得する
//----------------------------------------------------------------------
static std::vector<std::pair<std::wstring, int>> getCopyMenuInfos()
{
  std::vector<std::pair<std::wstring, int>> retValue;

  std::wregex menuPattern(L"\\{\\s*(.*)\\s*,\\s*([0-9]+)\\s*\\}");
  std::wsmatch matcher;

  const int MAX_COPY_MENU_SIZE = 5;
  std::wstring valueNamePrefix = L"copyMenuItem.";
  for (int i = 0; i < MAX_COPY_MENU_SIZE; i++)
    {
      std::wstring valueName = valueNamePrefix;
      std::wstring copyMenuInfo;
      valueName += std::to_wstring(i);

      if (! RegTools::findStringValue(HKEY_CURRENT_USER,
                                      L"Software\\UpdateShx",
                                      valueName.c_str(),
                                      copyMenuInfo))
        {
          // 見つからなかった
          return retValue;
        }

      if (std::regex_match(copyMenuInfo, matcher, menuPattern))
        {
          // パターンに当てはまるものだけを対象にする
          retValue.push_back(std::pair<std::wstring, int>(matcher[1],
                                                          std::stoi(matcher[2])));
        }
    }

  return retValue;
}

//----------------------------------------------------------------------
// ファイル操作の準備をする
//----------------------------------------------------------------------
static boolean prepareOperation(const wchar_t *pDir,
                                const std::wstring &pathName,
                                int idCmd,
                                std::pair<std::wstring, std::wstring> &pair)
{
  //----------------------------------------------------------------------
  // ファイル名を取り出す
  //----------------------------------------------------------------------
  std::wstring fileName = getFileName(pathName);

  //----------------------------------------------------------------------
  // 変更後のファイル名を求める
  //----------------------------------------------------------------------
  std::wstring updatedFileName = getUpdatedFileName(fileName, idCmd);
  if (updatedFileName == fileName)
    {
      // 日付をファイル名に持っているか
      if (hasDate(updatedFileName))
        {
          // 何もすることがない
          return false;
        }

      // 日付をファイル名に持っていない
      std::wstring date = getCurrentDate();
      if (idCmd == 1)
        {
          // 日付を先頭につける
          date += L"-";
          updatedFileName.insert(0, date);
        }
      else
        {
          if (idCmd == 2)
            {
              // 日付を最後につける
              std::pair<std::wstring, std::wstring> fileNamePair
                = splitFileName(updatedFileName);
              std::wstring baseName = fileNamePair.first;
              std::wstring ext      = fileNamePair.second;

              updatedFileName = baseName;
              updatedFileName += L"-";
              updatedFileName += date;

              if (!ext.empty())
                {
                  updatedFileName += L".";
                  updatedFileName += ext;
                }
            }
          else
            {
              if (idCmd == 0)
                {
                  // 日付は更新済
                  return false;
                }
              else
                {
                  // 想定外
                  return false;
                }
            }
        }
    }

  //----------------------------------------------------------------------
  // ファイル名のペアを作る
  //----------------------------------------------------------------------
  std::wstring origPath(pDir);
  origPath += L"\\";
  origPath += fileName;

  std::wstring renamedPath(pDir);
  renamedPath += L"\\";
  renamedPath += updatedFileName;

  pair.first = origPath;
  pair.second = renamedPath;

  return true;
}


//----------------------------------------------------------------------
// シェルの機能を使ってファイルを操作する
//----------------------------------------------------------------------
boolean operationFiles(HWND hwnd,
                       std::vector<std::pair<std::wstring, std::wstring>> &pairs,
                       Operation op)
{
  std::pair<size_t, size_t> totalSize = getTotalSize(pairs);

  wchar_t *pFrom = new wchar_t[totalSize.first + 1];
  wchar_t *pTo   = new wchar_t[totalSize.second + 1];
  wchar_t *pCurrentFrom = pFrom;
  wchar_t *pCurrentTo   = pTo;

  for (size_t i = 0; i < pairs.size(); i++)
    {
      std::wstring from = pairs[i].first;
      std::wstring to   = pairs[i].second;

      size_t fromSize = from.size();
      from._Copy_s(pCurrentFrom, fromSize, fromSize);
      pCurrentFrom += fromSize;
      *pCurrentFrom = L'\0';
      pCurrentFrom++;

      size_t toSize = to.size();
      to._Copy_s(pCurrentTo, toSize, toSize);
      pCurrentTo += toSize;
      *pCurrentTo = L'\0';
      pCurrentTo++;
    }

  *pCurrentFrom  = L'\0';
  *pCurrentTo    = L'\0';

  SHFILEOPSTRUCT fileOp;
  ::memset((void *)&fileOp, 0, sizeof(SHFILEOPSTRUCT));
  fileOp.hwnd = hwnd;
  fileOp.wFunc = (op == Operation::RENAME) ?  FO_MOVE : FO_COPY;
  fileOp.pFrom = pFrom;
  fileOp.pTo   = pTo;
  fileOp.fFlags = FOF_ALLOWUNDO | FOF_RENAMEONCOLLISION | FOF_SILENT | FOF_MULTIDESTFILES;

  int rc = ::SHFileOperation(&fileOp);

  delete[] pFrom;
  delete[] pTo;

  return (rc == 0);
}


//----------------------------------------------------------------------
// ファイル名サイズの合計を求める
//----------------------------------------------------------------------
std::pair<size_t, size_t>
getTotalSize(const std::vector<std::pair<std::wstring, std::wstring>> &pairs)
{
  size_t fromTotal = 0;
  size_t toTotal   = 0;

  for (size_t i = 0; i < pairs.size(); i++)
    {
      fromTotal += pairs[i].first.size();
      fromTotal += 1;

      toTotal += pairs[i].second.size();
      toTotal += 1;
    }

  return std::pair<size_t, size_t>(fromTotal, toTotal);
}


//----------------------------------------------------------------------
// 変更後のファイル名を求める
//----------------------------------------------------------------------
const wchar_t * const DATE_PATTERN = L"(\\d{4})(-|_)?(\\d{2})(-|_)?(\\d{2})";
std::wstring getUpdatedFileName(const std::wstring &fileName, UINT idCmd)
{
  // マッチするパターンがあったら置き換える
  //
  //  20140523
  //  2014_05_23
  //  2014-05-23 など
  //

  std::wregex regex(DATE_PATTERN);
  std::wstring format = createDateFormat(fileName, idCmd);
  std::wstring retValue = std::regex_replace(fileName, regex, format);

  return retValue;
}

//----------------------------------------------------------------------
// 変換フォーマットを作成する
//----------------------------------------------------------------------
std::wstring createDateFormat(const std::wstring &fileName, UINT idCmd)
{
  SYSTEMTIME target;
  getTargetTime(&target, fileName, idCmd);

  wchar_t year[1024];
  wchar_t month[1024];
  wchar_t day[1024];

  ::StringCbPrintf(year,  sizeof(year),  L"%04d", target.wYear);
  ::StringCbPrintf(month, sizeof(month), L"%02d", target.wMonth);
  ::StringCbPrintf(day,   sizeof(day)  , L"%02d", target.wDay);

  std::wstring format;
  format += year;
  format += L"$02";
  format += month;
  format += L"$04";
  format += day;

  return format;
}

//----------------------------------------------------------------------
// 変換後日付を作成する
//----------------------------------------------------------------------
void getTargetTime(SYSTEMTIME *pTarget, const std::wstring &fileName, UINT idCmd)
{
  int deferenceDay = getDeferenceDay(idCmd);

  if (deferenceDay == 0)
    {
      // 現在時刻を起点とする
      ::GetLocalTime(pTarget);
    }
  else
    {
      // ファイル名に付随する日付を起点とする
      SYSTEMTIME localTime;
      ::ZeroMemory(&localTime, sizeof(SYSTEMTIME));

      std::wregex regex(DATE_PATTERN);
      std::wsmatch matcher;

      if (std::regex_search(fileName, matcher, regex))
        {
          localTime.wYear  = std::stoi(matcher[1]);
          localTime.wMonth = std::stoi(matcher[3]);
          localTime.wDay   = std::stoi(matcher[5]);
        }
      else
        {
          // パターンにマッチしなかった
          // 現在時刻を起点とする
          ::GetLocalTime(&localTime);
        }

      FILETIME localFileTime;
      ::SystemTimeToFileTime(&localTime,
                             &localFileTime);

      ULARGE_INTEGER targetInt;
      ::ZeroMemory(&targetInt, sizeof(targetInt));
      targetInt.LowPart  = localFileTime.dwLowDateTime;
      targetInt.HighPart = localFileTime.dwHighDateTime;

      ULONGLONG nano100sec = deferenceDay * 24ULL * 60ULL * 60ULL * 1000ULL * 1000ULL * 10ULL;
      targetInt.QuadPart += nano100sec;

      localFileTime.dwLowDateTime  = targetInt.LowPart;
      localFileTime.dwHighDateTime = targetInt.HighPart;

      ::FileTimeToSystemTime(&localFileTime,
                             pTarget);
    }
}

//----------------------------------------------------------------------
// 日付差分を取り出す
//----------------------------------------------------------------------
int getDeferenceDay(UINT idCmd)
{
  if (idCmd == 0 ||
      idCmd == 1 ||
      idCmd == 2)
    return 0;

  std::vector<std::pair<std::wstring, int>> copyMenuInfos = getCopyMenuInfos();

  return copyMenuInfos[idCmd - 3].second;
}

//----------------------------------------------------------------------
// 日付を持つファイル名かどうか確認する
//----------------------------------------------------------------------
boolean hasDate(const std::wstring &fileName)
{
  std::wregex regex(DATE_PATTERN);
  return std::regex_search(fileName, regex);
}

//----------------------------------------------------------------------
// 現在日付を作成する
//----------------------------------------------------------------------
static std::wstring getCurrentDate()
{
  std::wstring dateFormat;
  if (! RegTools::findStringValue(HKEY_CURRENT_USER,
                                  L"Software\\UpdateShx",
                                  L"dateFormat",
                                  dateFormat))
    {
      // レジストリが見つからなかった
      dateFormat = L"%Y%m%d";
    }

  wchar_t date[1024];
  time_t ltime;
  struct tm now;

  ::time(&ltime);
  ::_localtime64_s(&now, &ltime);

  ::wcsftime(date, sizeof(date) / sizeof(wchar_t), dateFormat.c_str(), &now);

  return std::wstring(date);
}

//----------------------------------------------------------------------
// ファイル名をベースネームと拡張子に分ける
//----------------------------------------------------------------------
static std::pair<std::wstring, std::wstring>
splitFileName(const std::wstring &fileName)
{
  std::wregex re(L"^([^.]*)\\.(.*)");
  std::wsmatch matcher;

  if (std::regex_match(fileName, matcher, re))
    {
      // マッチした
      return std::pair<std::wstring, std::wstring>(matcher.str(1), matcher.str(2));
    }

  // マッチしなかった
  return std::pair<std::wstring, std::wstring>(fileName, L"");
}

//----------------------------------------------------------------------
// ファイル名を取り出す
//----------------------------------------------------------------------
static std::wstring getFileName(const std::wstring &pathName)
{
  std::wregex regex(L"^.*\\\\(.*)$");
  std::wsmatch matcher;

  if (std::regex_match(pathName, matcher, regex))
    {
      // マッチした
      return matcher.str(1);
    }

  // マッチしなかった
  return pathName;
}
