#include <Windows.h>
#include <Shlobj.h>

#include <string>
#include <regex>

#include "../common/ShxTools.h"
#include "../common/HINSTANCEHandler.h"
#include "../common/HKEYHandler.h"
#include "../common/RegTools.h"

#include "ShellNewInfo.h"

struct ResourceInfo
{
  ResourceInfo(const std::wstring aFileName, UINT aResourceId)
    :fileName(aFileName), resourceId(aResourceId)
  {
    // DO NOTHING
  };

  ResourceInfo()
    :resourceId(0)
  {
    // DO NOTHING
  };


  std::wstring fileName;
  UINT resourceId;
};

//----------------------------------------------------------------------
// ファイルスタティックな変数 & 定数
//----------------------------------------------------------------------
static std::wstring s_loadText(const std::wstring &menuText);
const wchar_t * const SHELL_NEW_SUBKEY = L"ShellNew";

//----------------------------------------------------------------------
// レジストリからShellNewの情報を取り出す。
//----------------------------------------------------------------------
ShellNewInfo *ShellNewInfo::create(const std::wstring &ext)
{
  //----------------------------------------------------------------------
  // 拡張子のレジストリをオープンする
  //----------------------------------------------------------------------
  HKEYHandler extKeyHandler;
  long rc = ::RegOpenKeyEx(HKEY_CLASSES_ROOT, ext.c_str(), 0, KEY_READ, extKeyHandler.getPtr());

  if (rc != ERROR_SUCCESS)
    {
      // 拡張子のレジストリのオープンに失敗した。
      return NULL;
    }

  //----------------------------------------------------------------------
  // 規定値を取り出す
  //----------------------------------------------------------------------
  std::wstring appName;
  if (RegTools::findStringValue(extKeyHandler.get(), NULL, NULL, appName))
    {
      // 規定値(名)に対応するキーがある場合はそのキーを探す
      HKEYHandler appHkeyHandler;
      rc = RegOpenKeyExW(extKeyHandler.get(), appName.c_str(), 0, KEY_READ, appHkeyHandler.getPtr());
      if (rc == ERROR_SUCCESS)
        {
          // アプリケーションのキーは見つかったのでそのキーをオープンして情報を取り出す
          return createShellNewInfo(appHkeyHandler.get(), ext.c_str(), appName.c_str());
        }
      else
        {
          // アプリケーションのキーは見つからなかったので拡張子配下のレジストリ
          // から ShellNew の情報を取り出すが, アプリケーションの情報も取得する。
          return createShellNewInfo(extKeyHandler.get(), ext.c_str(), appName.c_str());
        }
    }

  //----------------------------------------------------------------------
  // 規定値がなかった(拡張子配下のレジストリから ShellNew の情報を取り出す)
  //----------------------------------------------------------------------
  // こういう例が無いのでコメントにしておく
  // ShellNewInfo *pShellNewInfo = createShellNewInfo(extKeyHandler.get(), NULL);

  return NULL;
}


//----------------------------------------------------------------------
// ShellNewInfo を作成して情報をセットする
//----------------------------------------------------------------------
ShellNewInfo *ShellNewInfo::createShellNewInfo(HKEY parentHkey,
                                               const wchar_t *pExt,
                                               const wchar_t *pAppName)
{
  std::auto_ptr<ShellNewInfo> shellNewInfoPtr(new ShellNewInfo(pExt, pAppName));
  std::wstring value;
  std::vector<unsigned char> bytes;

  //----------------------------------------------------------------------
  // ShellNew の情報を取り出す
  //----------------------------------------------------------------------
  if (RegTools::findStringValue(parentHkey, SHELL_NEW_SUBKEY, L"ItemName", value))
    {
      shellNewInfoPtr->setItemName(value);
    }

  if (RegTools::findStringValue(parentHkey, SHELL_NEW_SUBKEY,  L"Command", value))
    {
      shellNewInfoPtr->setCommand(value);
    }

  if (RegTools::findStringValue(parentHkey, SHELL_NEW_SUBKEY, L"NullFile", value))
    {
      shellNewInfoPtr->setNullFile();
    }

  if (RegTools::findStringValue(parentHkey, SHELL_NEW_SUBKEY, L"FileName", value))
    {
      shellNewInfoPtr->setFileName(value);
    }

  if (RegTools::findBytesValue(parentHkey, SHELL_NEW_SUBKEY, L"Data", bytes))
    {
      shellNewInfoPtr->setData(bytes);
    }

  if (RegTools::findStringValue(parentHkey, SHELL_NEW_SUBKEY,  L"IconPath", value))
    {
      shellNewInfoPtr->setIconPath(value);
    }

  if (RegTools::findStringValue(parentHkey, SHELL_NEW_SUBKEY,  L"MenuText", value))
    {
      shellNewInfoPtr->setMenuText(value);
    }

  // 最低限必要なキー
  if (shellNewInfoPtr->existsNullFile() ||
      shellNewInfoPtr->existsFileName() ||
      shellNewInfoPtr->existsData())
    {
      return shellNewInfoPtr.release();
    }

  // キーが足りない
  return NULL;
}

//----------------------------------------------------------------------
// コンストラクタ
//----------------------------------------------------------------------
ShellNewInfo::ShellNewInfo(const wchar_t *pExt, const wchar_t *pAppNameId)
  :m_existsItemName(false),
   m_existsNullFile(false),
   m_existsCommand (false),
   m_existsIconPath(false),
   m_existsMenuText(false),
   m_existsFileName(false),
   m_existsData(false),
   m_ext(pExt),
   m_appName(L"UNKNOWN APP NAME")
{
  // アプリケーション固有の情報を取得する
  HKEYHandler appNamekeyHandler;
  long rc = ::RegOpenKeyEx(HKEY_CLASSES_ROOT,
                           pAppNameId,
                           0,
                           KEY_READ,
                           appNamekeyHandler.getPtr());
  if (rc != ERROR_SUCCESS)
    {
      // レジストリのオープンに失敗した。
      return;
    }

  // 規定値を取り出す
  RegTools::findStringValue(appNamekeyHandler.get(), NULL, NULL, m_appName);

  std::wstring value;
  if (RegTools::findStringValue(appNamekeyHandler.get(),
                                L"DefaultIcon",
                                NULL,
                                value))
    {
      setIconPath(value);
    }
}

void ShellNewInfo::setItemName(const std::wstring &itemName)
{
  m_existsItemName = true;
  m_itemName = itemName;
}

void ShellNewInfo::setNullFile()
{
  m_existsNullFile = true;
}

void ShellNewInfo::setFileName(const std::wstring &fileName)
{
  m_existsFileName = true;
  m_fileName = fileName;
}

void ShellNewInfo::setData(const std::vector<unsigned char> &data)
{
  m_existsData = true;
  m_data = data;
}

void ShellNewInfo::setCommand (const std::wstring &command)
{
  m_existsCommand = true;
  m_command = command;
}

void ShellNewInfo::setIconPath(const std::wstring &iconPath)
{
  m_existsIconPath = true;
  m_iconPath = iconPath;
}

void ShellNewInfo::setMenuText(const std::wstring &menuText)
{
  m_existsMenuText = true;
  m_menuText = menuText;
}

std::wstring ShellNewInfo::getFileName() const
{
  return m_fileName;
}

std::vector<unsigned char> ShellNewInfo::getData() const
{
  return m_data;
}

std::wstring ShellNewInfo::getMenuText() const
{
  if (m_existsMenuText)
    {
      if (m_menuText[0] == L'@')
        {
          // リソースファイルから文字列を取得
          return s_loadText(m_menuText);
        }

      return m_menuText;
    }
  else
    {
      if (m_existsItemName)
        {
          if (m_itemName[0] == L'@')
            {
              // リソースファイルから文字列を取得
              return s_loadText(m_itemName);
            }

          return m_itemName;
        }
    }

  return m_appName;
}

std::wstring ShellNewInfo::getItemName() const
{
  if (m_existsItemName)
    {
      if (m_itemName[0] == L'@')
        {
          // リソースファイルから文字列を取得
          return s_loadText(m_itemName);
        }

      return m_itemName;
    }

  return m_appName;
}

bool ShellNewInfo::existsIconPath() const
{
  return m_existsIconPath;
}

HICON ShellNewInfo::getIconHandle() const
{
  if (m_existsIconPath)
    {
      // リソースファイルからアイコンを取得
      return ShxTools::loadIcon(m_iconPath);
    }

  return NULL;
}

std::wstring ShellNewInfo::getExt() const
{
  return m_ext;
}

bool ShellNewInfo::existsNullFile() const
{
  return m_existsNullFile;
}

bool ShellNewInfo::existsFileName() const
{
  return m_existsFileName;
}

bool ShellNewInfo::existsData() const
{
  return m_existsData;
}


//
// リソースからテキストを取得する。
//
static std::wstring s_loadText(const std::wstring &menuText)
{
  std::wregex regex(L"^@\\\"?([^\"]*)\\\"?,(.*)$");
  std::match_results<std::wstring::const_iterator> mr;

  if (std::regex_match(menuText, mr, regex))
    {
      // 正規表現にマッチした
      std::wstring fileName = mr[1];
      std::wstring indexStr = mr[2];
      int value = _wtoi(indexStr.c_str());
      UINT resourceId = 0;

      if (value < 0)
        {
          resourceId = -1 * value;
        }
      else
        {
          // TODO:リソースの指定方法を変える必要があるのでは?
          resourceId = value;
        }

      HINSTANCEHandler hInstance(::LoadLibraryEx(fileName.c_str(),
                                                 NULL,
                                                 LOAD_LIBRARY_AS_DATAFILE));
      if (hInstance.get() == NULL)
        {
          return std::wstring(L"File open failed");
        }

      // TODO:文字列長を考慮して作るべき
      wchar_t buffer[1024+1];
      int rc = ::LoadStringW(hInstance.get(),
                             resourceId,
                             buffer,
                             sizeof(buffer)/sizeof(wchar_t)-1);
      if (rc == 0)
        {
          // リソースはなかった
          return std::wstring(L"NOT FOUND");
        }

      return std::wstring(buffer);
    }

  // パス名の形式が不正
  return std::wstring(L"BAD FORMAT");
}
