#include <Windows.h>
#include <Shlobj.h>
#include <Shlwapi.h>
#include <Strsafe.h>

#include <memory>
#include <regex>
#include <string>
#include <vector>

#include <cassert>
#include <ctime>
#include <cstdio>
#include <cstring>

#include "../common/ShxTools.h"
#include "../common/ComPtr.h"
#include "../common/Handler.h"

#include "IdListAbsolutePtr.h"
#include "IdListRelativePtr.h"
#include "../common/IconTools.h"
#include "../common/RegTools.h"

#include "DffShx.h"
#include "ShellNewInfo.h"

//----------------------------------------------------------------------
// ファイルスタティックな定数
//----------------------------------------------------------------------

// メニュー文字列
const wchar_t * const MENU_TEXT_MAIN = L"New with date";

// サブメニュー
const wchar_t * const MENU_TEXT_FOLDER_PREFIX = L"Folder(prefix)";
const wchar_t * const MENU_TEXT_FOLDER_POSTFIX = L"Folder(postfix)";
const wchar_t * const MENU_TEXT_FOLDER  = L"Folder";

// MessageBox に表示する文字列
const wchar_t * const MBOX_CAPTION            = L"DffShx";
const wchar_t * const MBOX_UNEXPECTED_COMMAND = L"Unexpected command was selected.";
const wchar_t * const MBOX_MEMORY_EXHAUSTED   = L"Memory Exhausted.";

// デフォルトでサポートする拡張子
const wchar_t * const DEFAULT_SUPPORTED_EXT = L".docx,.xlsx,.txt";

//----------------------------------------------------------------------
// ファイルスタティックな関数
//----------------------------------------------------------------------
void putShellNewInfos(std::vector<std::shared_ptr<ShellNewInfo>> &cachedShellNewInfos);

static std::wstring createNewFile(HWND hwnd,
                                  const wchar_t *pDirectory,
                                  const ShellNewInfo *pShellNewInfo);


static std::wstring createFolderPrefix(HWND hwnd, const wchar_t *pDirectory);
static std::wstring createFolderPostfix(HWND hwnd, const wchar_t *pDirectory);
static std::wstring createFolder(HWND hwnd, const wchar_t *pDirectory);
static std::wstring createFolder(HWND hwnd, const wchar_t *pDirectory, const wchar_t *pDirName);

static std::wstring createDateString();

static bool selectFile(IUnknown *pUnknown,
                       CMINVOKECOMMANDINFOEX *pInvokeCommandInfoEx,
                       const std::wstring &fileName,
                       PCIDLIST_ABSOLUTE pIDFolder);

static HMENU createNewItemSubMenuWithIcon
(UINT &idCmd,
 const std::vector<std::shared_ptr<ShellNewInfo>> &cachedShellNewInfos);

static void insertMenuWithIcon(HMENU hSubMenu,
                               int index,
                               UINT idCmd,
                               const ShellNewInfo *pNewShellInfo);

static void insertMenuWithIcon(HMENU hSubMenu,
                               int index,
                               UINT idCmd,
                               const std::wstring &menuText,
                               HICON hIcon);

static std::vector<std::wstring> getSupportedExts();

static void showWarmMessage(HWND hwnd, DWORD nLastError);
static void showWarmMessage(HWND hwnd, const wchar_t *pMsg);

static std::wstring getShellNewFileName(const std::wstring &fileName);

// Reference count of this DLL.
extern UINT g_refCount;

//----------------------------------------------------------------------
// コンストラクタ
//----------------------------------------------------------------------
DffShx::DffShx() : m_cRef(1)
{
  m_pIDFolder = NULL;
  m_pDataObj = NULL;
  m_pUnkSite = NULL;

  InterlockedIncrement(&g_refCount);
}

//----------------------------------------------------------------------
// デストラクタ
//----------------------------------------------------------------------
DffShx::~DffShx()
{
  if (m_pDataObj)
    m_pDataObj->Release();

  if (m_pUnkSite)
    m_pUnkSite->Release();

  InterlockedDecrement(&g_refCount);
}

// Query to the interface the component supported.
IFACEMETHODIMP DffShx::QueryInterface(REFIID riid, void **ppv)
{
  static const QITAB qit[] =
    {
      QITABENT(DffShx, IContextMenu),
      QITABENT(DffShx, IShellExtInit),
      QITABENT(DffShx, IObjectWithSite),
      { 0 },
    };
  return QISearch(this, qit, riid, ppv);
}

// Increase the reference count for an interface on an object.
IFACEMETHODIMP_(ULONG) DffShx::AddRef()
{
  // XXX:呼び出したほうがいい?
  //  m_pUnkSite->AddRef();

  return InterlockedIncrement(&m_cRef);
}

// Decrease the reference count for an interface on an object.
IFACEMETHODIMP_(ULONG) DffShx::Release()
{
  // XXX:呼び出したほうがいい?
  //  m_pUnkSite->Release();

  ULONG cRef = InterlockedDecrement(&m_cRef);
  if (0 == cRef)
    {
      delete this;
    }

  return cRef;
}

// Initialize the context menu handler.
IFACEMETHODIMP DffShx::Initialize(PCIDLIST_ABSOLUTE pIDFolder,
                                  LPDATAOBJECT pDataObj,
                                  HKEY hRegKey)
{
  //------------------------------------------------------------
  // ライブラリフォルダの場合は対象外
  //------------------------------------------------------------
  IdListAbsolutePtr idLibrariesPtr;
  HRESULT rc = ::SHGetKnownFolderIDList(FOLDERID_Libraries,
                                        0,
                                        NULL,
                                        &idLibrariesPtr);

  if (::ILIsEqual(idLibrariesPtr.get(), pIDFolder))
    {
      // ライブラリフォルダは対象外
      return E_NOTIMPL;
    }

  // XXX:ILFree(m_pIDFolder) を呼び出したほうがいい?
  m_pIDFolder = (PCIDLIST_ABSOLUTE)pIDFolder;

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
IFACEMETHODIMP DffShx::QueryContextMenu(HMENU hMenu,
                                        UINT indexMenu,
                                        UINT idCmdFirst,
                                        UINT idCmdLast,
                                        UINT uFlags)
{
  UINT idCmd = idCmdFirst;

  //------------------------------------------------------------
  // メニュを表示するかどうかの判定
  //------------------------------------------------------------
  UINT cmfFlags = LOWORD(uFlags);
  if (cmfFlags & CMF_EXTENDEDVERBS)
    {
      // Shift key が押されていた(拡張メニュー)
      //
      // 特に処理なし
      //
      return NOERROR;
    }

  try
    {
      //
      // メニュー作成
      //

      // 新規作成サブメニューを生成する。
      putShellNewInfos(m_cachedShellNewInfos);
      HMENU hSubMenu = createNewItemSubMenuWithIcon(idCmd,
                                                    m_cachedShellNewInfos);

      // DiffShxExt メインメニュー
      ::InsertMenu(hMenu, indexMenu,
                   MF_BYPOSITION | MF_STRING | MF_POPUP,
                   (UINT_PTR)hSubMenu,
                   MENU_TEXT_MAIN);
      idCmd++;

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
IFACEMETHODIMP DffShx::InvokeCommand(LPCMINVOKECOMMANDINFO lpcmi)
{
  HRESULT hr = E_INVALIDARG;

  // メンバ lpmci->cbSize
  if (lpcmi->cbSize != sizeof(CMINVOKECOMMANDINFOEX))
    {
      // 予期していないパラメタ
      return E_INVALIDARG;
    }

  CMINVOKECOMMANDINFOEX *pInvokeCommandInfoEx =
    reinterpret_cast<CMINVOKECOMMANDINFOEX*>(lpcmi);

  // ライブラリフォルダを右クリックしてコマンドを実行すると NULL
  // になっている
  if (pInvokeCommandInfoEx->lpDirectoryW == NULL)
    {
      return E_INVALIDARG;
    }

  if (!IS_INTRESOURCE(pInvokeCommandInfoEx->lpVerb))
    {
      return E_INVALIDARG;
    }

  UINT idCmd = LOWORD(pInvokeCommandInfoEx->lpVerb);

  //
  // このケース文の並びは，作成したメニューの並びに依存している
  // (QueryContextMenu() 参照)
  //
  std::wstring createdFile;
  switch (idCmd)
    {
    case 0:
      //----------------------------------------------------------------------
      // フォルダを作成する(prefix)
      //----------------------------------------------------------------------
      createdFile = createFolderPrefix(pInvokeCommandInfoEx->hwnd,
                                       pInvokeCommandInfoEx->lpDirectoryW);
      break;

    case 1:
      //----------------------------------------------------------------------
      // フォルダを作成する(postfix)
      //----------------------------------------------------------------------
      createdFile = createFolderPostfix(pInvokeCommandInfoEx->hwnd,
                                        pInvokeCommandInfoEx->lpDirectoryW);
      break;

    case 2:
      //----------------------------------------------------------------------
      // フォルダを作成する
      //----------------------------------------------------------------------
      createdFile = createFolder(pInvokeCommandInfoEx->hwnd,
                                 pInvokeCommandInfoEx->lpDirectoryW);
      break;

    default:
      //----------------------------------------------------------------------
      // 新規ファイルを作成する
      //----------------------------------------------------------------------
      size_t index = idCmd - 3; // 上記3コマンド分のオフセット

      if (index >= m_cachedShellNewInfos.size())
        {
          return E_INVALIDARG;
        }

      // 対象ファイル拡張子
      createdFile = createNewFile(pInvokeCommandInfoEx->hwnd,
                                  pInvokeCommandInfoEx->lpDirectoryW,
                                  m_cachedShellNewInfos[index].get());
      break;
    }

  if (!createdFile.empty())
    {
      // 新規ファイルの作成に成功した
      selectFile(m_pUnkSite,
                 pInvokeCommandInfoEx,
                 createdFile,
                 m_pIDFolder);
    }

  return NOERROR;
}


//----------------------------------------------------------------------
// IContextMenu::GetCommandString
//----------------------------------------------------------------------
IFACEMETHODIMP DffShx::GetCommandString(UINT_PTR idCmd,
                                        UINT uFlags,
                                        UINT *reserved,
                                        LPSTR pszName,
                                        UINT cchMax)
{
  // サポートしていない
  return E_NOTIMPL;
}



//----------------------------------------------------------------------
// IObjectWithSite::SetSite
//----------------------------------------------------------------------
IFACEMETHODIMP DffShx::SetSite(IUnknown *pUnkSite)
{
  if (m_pUnkSite != NULL)
    {
      // 以前のオブジェクトは解放
      m_pUnkSite->Release();
    }

  m_pUnkSite = pUnkSite;
  if (m_pUnkSite != NULL)
    {
      m_pUnkSite->AddRef();
    }

  return S_OK;
}

//----------------------------------------------------------------------
// IObjectWithSite::GetSite
//----------------------------------------------------------------------
IFACEMETHODIMP DffShx::GetSite(REFIID riid, void **ppvSite)
{
  if (m_pUnkSite == NULL)
    {
      *ppvSite = NULL;
      return E_FAIL;
    }

  return m_pUnkSite->QueryInterface(riid, ppvSite);
}

//**********************************************************************
//
// ここからクラス独自のメソッド
//
//**********************************************************************

//----------------------------------------------------------------------
// ShellNewInfo の配列を作成
//----------------------------------------------------------------------
void putShellNewInfos(std::vector<std::shared_ptr<ShellNewInfo>> &cachedShellNewInfos)
{
  std::vector<std::wstring> supportedExts = getSupportedExts();

  const int maxSize = static_cast<int>(supportedExts.size());
  for (int i = 0; i < maxSize; i++)
    {
      std::wstring ext = supportedExts[i];
      ShellNewInfo *pShellNewInfo = ShellNewInfo::create(ext);

      if (pShellNewInfo != NULL)
        {
          cachedShellNewInfos.push_back(std::shared_ptr<ShellNewInfo>(pShellNewInfo));
        }
    }
}


//----------------------------------------------------------------------
// 拡張子のレジストリ情報からメニューを作成する
//----------------------------------------------------------------------
HMENU createNewItemSubMenuWithIcon(UINT &idCmd,
                                   const std::vector<std::shared_ptr<ShellNewInfo>> &cachedShellNewInfos)
{
  HMENU hSubMenu = ::CreateMenu();

  // フォルダメニューを追加
  std::wstring folderIconPath;
  RegTools::findStringValue(HKEY_CLASSES_ROOT,
                            L"Folder\\DefaultIcon",
                            NULL, // 規定値
                            folderIconPath);

  insertMenuWithIcon(hSubMenu,
                     0,
                     idCmd,
                     MENU_TEXT_FOLDER_PREFIX,
                     ShxTools::loadIcon(folderIconPath));
  idCmd++;

  insertMenuWithIcon(hSubMenu,
                     1,
                     idCmd,
                     MENU_TEXT_FOLDER_POSTFIX,
                     ShxTools::loadIcon(folderIconPath));
  idCmd++;

  insertMenuWithIcon(hSubMenu,
                     2,
                     idCmd,
                     MENU_TEXT_FOLDER,
                     ShxTools::loadIcon(folderIconPath));
  idCmd++;

  // セパレータを追加
  ::InsertMenu(hSubMenu, 3, MF_SEPARATOR, NULL, NULL);

  // 新規作成メニューを追加
  const int maxSize = static_cast<int>(cachedShellNewInfos.size());
  for (int i = 0; i < maxSize; i++)
    {
      // アイコン付きメニューにする
      insertMenuWithIcon(hSubMenu, i+4, idCmd, cachedShellNewInfos[i].get());
      idCmd++;
    }

  return hSubMenu;
}

//----------------------------------------------------------------------
// メニューにアイコンを追加する
//----------------------------------------------------------------------
static void insertMenuWithIcon(HMENU hSubMenu,
                               int index,
                               UINT idCmd,
                               const ShellNewInfo *pShellNewInfo)
{
  std::wstring menuText = pShellNewInfo->getMenuText();
  HICON hIcon = pShellNewInfo->existsIconPath() ?
    pShellNewInfo->getIconHandle() : NULL;

  if (hIcon != NULL)
    {
      insertMenuWithIcon(hSubMenu, index, idCmd, menuText, hIcon);
    }
}

static void insertMenuWithIcon(HMENU hSubMenu,
                               int index,
                               UINT idCmd,
                               const std::wstring &menuText,
                               HICON hIcon)
{
  MENUITEMINFO menuItemInfo;
  ::ZeroMemory(&menuItemInfo, sizeof(menuItemInfo));
  menuItemInfo.cbSize = sizeof(menuItemInfo);
  menuItemInfo.fMask  = MIIM_TYPE | MIIM_ID;
  menuItemInfo.fType  = MFT_STRING;
  menuItemInfo.wID    = idCmd;

  menuItemInfo.dwTypeData = const_cast<wchar_t *>(menuText.c_str());
  ::InsertMenuItemW(hSubMenu, index, TRUE, &menuItemInfo);

  if (hIcon != NULL)
    {
      IconTools::AddIconToMenuItem(hSubMenu,
                                   index,
                                   TRUE,
                                   hIcon,
                                   TRUE,
                                   NULL);
    }
}



//----------------------------------------------------------------------
// フォルダを作成する
//----------------------------------------------------------------------
static std::wstring createFolderPrefix(HWND hwnd, const wchar_t *pDirectory)
{
  std::wstring date = createDateString();
  std::wstring dirName(date);
  dirName += L"-";
  dirName += L"New Folder";

  return createFolder(hwnd, pDirectory, dirName.c_str());
}


static std::wstring createFolderPostfix(HWND hwnd, const wchar_t *pDirectory)
{
  std::wstring date = createDateString();
  std::wstring dirName(L"New Folder");
  dirName += L"-";
  dirName += date;

  return createFolder(hwnd, pDirectory, dirName.c_str());
}

static std::wstring createFolder(HWND hwnd, const wchar_t *pDirectory)
{
  std::wstring dirName = createDateString();

  return createFolder(hwnd, pDirectory, dirName.c_str());
}


static std::wstring createFolder(HWND hwnd, const wchar_t *pDirectory, const wchar_t *pDirName)
{
  std::wstring parentDir(pDirectory);

  // フォルダを作成
  for (int i = 0;; i++)
    {
      std::wstring dir(pDirName);

      if (i != 0)
        {
          dir += L"(";
          dir += std::to_wstring(i);
          dir += L")";
        }

      // ディレクトリを作る
      std::wstring fullPath = parentDir + L"\\" + dir;
      BOOL bSuccess = ::CreateDirectory(fullPath.c_str(), NULL);
      if (bSuccess == 0)
        {
          DWORD nLastError = ::GetLastError();
          if (nLastError == ERROR_ALREADY_EXISTS)
            {
              // 同名のディレクトリが既に存在する。
              continue;
            }

          // 予期しないエラーが発生した
          showWarmMessage(hwnd, nLastError);

          return std::wstring();
        }

      // ファイルは正常に作成できた
      return dir;
    }
}

//----------------------------------------------------------------------
// 新規ファイルを作成する
//----------------------------------------------------------------------
static std::wstring createNewFile(HWND hwnd,
                                  const wchar_t *pDirectory,
                                  const ShellNewInfo *pShellNewInfo)
{
  // レジストリから ShellNew 情報を取得する。
  std::wstring baseName = pShellNewInfo->getItemName();
  std::wstring date = createDateString();
  baseName += L"-";
  baseName += date;

  std::wstring parentDir(pDirectory);

  // ファイルを作成
  for (int i = 0;; i++)
    {
      std::wstring newFileName(baseName);

      if (i != 0)
        {
          newFileName += L"(";
          newFileName += std::to_wstring(i);
          newFileName += L")";
        }

      newFileName += pShellNewInfo->getExt();

      // 作成対象のファイル
      std::wstring fullPathName = parentDir + L"\\" + newFileName;

      BOOL bSuccess = FALSE;
      DWORD nLastError = 0;
      if (pShellNewInfo->existsNullFile())
        {
          // NullFile の指定があった
          HANDLE hr = ::CreateFileW(fullPathName.c_str(),
                                    GENERIC_WRITE,
                                    0,
                                    NULL,
                                    CREATE_NEW,
                                    FILE_ATTRIBUTE_NORMAL,
                                    NULL);

          // エラーコードをとっておく
          nLastError = ::GetLastError();

          if (hr != INVALID_HANDLE_VALUE)
            {
              // ファイル作成に成功した
              Handler handler(hr);
              return newFileName;
            }
        }
      else
        {
          // NullFile の指定がなかった

          if (pShellNewInfo->existsFileName())
            {
              // FileName の指定があった(FileName をコピーする)
              // %windir%\ShellNew からコピーする
              std::wstring fileName = pShellNewInfo->getFileName();
              std::wstring fullPathFileName = getShellNewFileName(fileName);

              bSuccess = ::CopyFile(fullPathFileName.c_str(),
                                    fullPathName.c_str(), TRUE);

              // エラーコードをとっておく
              nLastError = ::GetLastError();

              if (bSuccess)
                {
                  // ファイル作成に成功した
                  return newFileName;
                }
            }
          else
            {
              // FileFile の指定がなかった
              if (pShellNewInfo->existsData())
                {
                  // Data の指定があった
                  HANDLE hr = ::CreateFileW(fullPathName.c_str(),
                                            GENERIC_WRITE,
                                            0,
                                            NULL,
                                            CREATE_NEW,
                                            FILE_ATTRIBUTE_NORMAL,
                                            NULL);

                  // エラーコードをとっておく
                  nLastError = ::GetLastError();

                  if (hr != INVALID_HANDLE_VALUE)
                    {
                      // ファイル作成に成功した
                      Handler handler(hr);
                      std::vector<unsigned char> data = pShellNewInfo->getData();

                      // データを書き込む
                      BOOL bSuccess = ::WriteFile(handler.get(),
                                                  data.data(),
                                                  static_cast<DWORD>(data.size()),
                                                  NULL,
                                                  NULL);

                      // エラーコードをとっておく
                      nLastError = ::GetLastError();

                      if (bSuccess)
                        {
                          return newFileName;
                        }
                    }
                }
              else
                {
                  // NullFile, FileName, Data がない
                  // 予期していないエラーが発生した
                  showWarmMessage(hwnd, L"Unexpected registory value");
                  return std::wstring();
                }
            }
        }

      // エラーが発生した

      // エラーの内容をチェック
      if (nLastError == ERROR_FILE_EXISTS)
        {
          // ファイルはすでに存在している
          continue;
        }

      // 予期していないエラーが発生した
      showWarmMessage(hwnd, nLastError);
      return std::wstring();
    }
}


//----------------------------------------------------------------------
// 新規作成したファイルのPIDLISTを取得する
// (コール元で戻り値(PIDLIST_RELATIVE)を解放する必要がある)
//----------------------------------------------------------------------
PIDLIST_RELATIVE getNewFilePidList(HWND hwnd,
                                   const wchar_t *pFolder,
                                   const wchar_t *pFileName)
{
  // まずは Desktop からスタート
  ComPtr<IShellFolder*> desktopFolderPtr;
  HRESULT hr = ::SHGetDesktopFolder(&desktopFolderPtr);

  IdListRelativePtr currentFolderRelativePtr;
  hr = desktopFolderPtr->ParseDisplayName(hwnd,
                                          NULL,
                                          const_cast<wchar_t *>(pFolder),
                                          NULL,
                                          &currentFolderRelativePtr,
                                          NULL);
  if (hr != S_OK)
    {
      return NULL;
    }


  // 対象フォルダの ShellFolder を取得
  ComPtr<IShellFolder*> currentShellFolderPtr;
  hr = desktopFolderPtr->BindToObject(currentFolderRelativePtr.get(),
                                      NULL,
                                      IID_PPV_ARGS(&currentShellFolderPtr));

  if (hr != S_OK)
    {
      return NULL;
    }

  // ファイルのIDを取得
  PIDLIST_RELATIVE pNewFilePIDList = NULL;
  hr = currentShellFolderPtr->ParseDisplayName(hwnd,
                                               NULL,
                                               const_cast<wchar_t *>(pFileName),
                                               NULL,
                                               &pNewFilePIDList,
                                               NULL);

  if (hr != S_OK)
    {
      return NULL;
    }

  return pNewFilePIDList;
}

//------------------------------------------------------------------------
// ファイルを選択する
//------------------------------------------------------------------------
static bool selectFile(IUnknown *pUnknown,
                       CMINVOKECOMMANDINFOEX *pInvokeCommandInfoEx,
                       const std::wstring &fileName,
                       PCIDLIST_ABSOLUTE pIDFolder)
{
  HRESULT hr = 0;

  //------------------------------------------------------------------------
  // 対象ファイルの ITEMIDLIST を取得(基準はカレントフォルダ)
  //------------------------------------------------------------------------
  IdListRelativePtr
    newFilePidListPtr(getNewFilePidList(pInvokeCommandInfoEx->hwnd,
                                        pInvokeCommandInfoEx->lpDirectoryW,
                                        fileName.c_str()));

  if (newFilePidListPtr.isNull())
    {
      return FALSE;
    }

  //------------------------------------------------------------------------
  // ShellView の取得
  //------------------------------------------------------------------------
  ComPtr<IServiceProvider*> serviceProviderPtr;
  hr = pUnknown->QueryInterface(IID_PPV_ARGS(&serviceProviderPtr));
  if (hr != S_OK)
    {
      return FALSE;
    }

  ComPtr<IShellBrowser*> shellBrowserPtr;
  hr = serviceProviderPtr->QueryService(SID_SShellBrowser,
                                        IID_PPV_ARGS(&shellBrowserPtr));

  ComPtr<IShellView*> shellViewPtr;
  hr = shellBrowserPtr->QueryActiveShellView(&shellViewPtr);

  //------------------------------------------------------------------------
  // 通知(特に必要性を感じないのでコメントアウトする
  //------------------------------------------------------------------------
  // ComPtr<IFolderView*> folderViewPtr;
  // hr = shellViewPtr->QueryInterface(IID_PPV_ARGS(&folderViewPtr));
  // if (hr == S_OK)
  // {
  //     hr = shellViewPtr->Refresh();
  //     ::SHChangeNotify(SHCNE_UPDATEDIR,
  //                      SHCNF_FLUSH | SHCNF_IDLIST,
  //                      pIDFolder,
  //                      NULL);
  //
  //     hr = folderViewPtr->SelectItem(0, SVSI_EDIT);
  //
  //     return TRUE;
  // }
  //
  // hr = shellViewPtr->Refresh();
  // ::SHChangeNotify(SHCNE_UPDATEDIR,
  //                  SHCNF_FLUSH | SHCNF_IDLIST,
  //                  pIDFolder,
  //                  NULL);

  if (hr != S_OK)
    {
      return FALSE;
    }

  // (* Attention *)
  // This function does not clone the last item,
  // so you do not have to call ILFree to release the returned pointer.
  PUITEMID_CHILD pNewFileItem
    = ILFindLastID((PCUIDLIST_RELATIVE)newFilePidListPtr.get());

  hr = shellViewPtr->SelectItem(pNewFileItem, SVSI_EDIT);

  if (hr != S_OK)
    {
      return FALSE;
    }

  return TRUE;
}

//----------------------------------------------------------------------
// エラーメッセージを出力する
//----------------------------------------------------------------------
static void showWarmMessage(HWND hwnd, DWORD nLastError)
{
  ShxTools::showWarnMessage(hwnd,
                            L"DffShx",
                            L"Creating New Folder failed",
                            nLastError);
}

static void showWarmMessage(HWND hwnd, const wchar_t *pMsg)
{
  ShxTools::showWarnMessage(hwnd,
                            L"DffShx",
                            pMsg);
}

//----------------------------------------------------------------------
// 日付を作成する
//----------------------------------------------------------------------
static std::wstring createDateString()
{
  std::wstring dateFormat;
  if (! RegTools::findStringValue(HKEY_CURRENT_USER,
                                  L"Software\\DffShx",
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
// サポート対象の拡張子を取り出す
//----------------------------------------------------------------------
static std::vector<std::wstring> getSupportedExts()
{
  std::vector<std::wstring> supportedExts;
  std::wstring supportedExtStr;

  if (! RegTools::findStringValue(HKEY_CURRENT_USER,
                                  L"Software\\DffShx",
                                  L"supportedExts",
                                  supportedExtStr))
    {
      // レジストリが見つからなかった
      supportedExtStr = DEFAULT_SUPPORTED_EXT;
    }

  std::wregex regex(L"([.A-z]+),??");
  std::wsregex_token_iterator first(begin(supportedExtStr),
                                    end(supportedExtStr),
                                    regex);
  std::wsregex_token_iterator last;

  while (first != last)
    {
      std::wstring ext = first->str();

      if (ext[0] != L'.')
        {
          ext.insert(0, L".");
        }

      supportedExts.push_back(ext);
      first++;
    }

  return supportedExts;
}

//----------------------------------------------------------------------
// ShellNew\FileName からフルパスを生成する
// FileName はファイル名だけの時もあるしフルパスで格納されていることもある
//----------------------------------------------------------------------
static std::wstring getShellNewFileName(const std::wstring &fileName)
{
  if (fileName.find(L'\\') == std::string::npos)
    {
      // バックスラッシュは含まれていない
      wchar_t *pWinDir = NULL;
      HRESULT rc = ::SHGetKnownFolderPath(FOLDERID_Windows, 0, NULL, &pWinDir);
      if (rc != S_OK)
        {
          // Windows ディレクトリ名の取得に失敗した。
          return std::wstring();
        }

      std::wstring templateFileName(pWinDir);
      templateFileName += L"\\";
      templateFileName += L"ShellNew";
      templateFileName += L"\\";
      templateFileName += fileName;

      ::CoTaskMemFree(pWinDir);

      return templateFileName;
    }

  // パス(バックスラッシュ)を含んでいるのでそのまま返す
  return fileName;
}
