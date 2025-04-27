#ifndef _SHELL_NEW_INFO_
#define _SHELL_NEW_INFO_

#include <string>
#include <vector>

class ShellNewInfo
{
public:
  static ShellNewInfo *create(const std::wstring &ext);

  void setItemName(const std::wstring &itemName);
  void setCommand (const std::wstring &command);
  void setIconPath(const std::wstring &iconPath);
  void setMenuText(const std::wstring &menuText);
  void setNullFile();
  void setFileName(const std::wstring &fileName);
  void setData    (const std::vector<unsigned char> &data);

  std::wstring getMenuText() const;
  std::wstring getItemName() const;
  std::wstring getFileName() const;
  std::vector<unsigned char> getData() const;

  HICON getIconHandle() const;
  std::wstring getExt() const;

  bool existsIconPath() const;
  bool existsNullFile() const;
  bool existsFileName() const;
  bool existsData() const;

private:
  // コピー禁止
  ShellNewInfo(const ShellNewInfo &) = delete;
  ShellNewInfo &operator=(const ShellNewInfo &) = delete;

  ShellNewInfo(const wchar_t *pExt, const wchar_t *pAppName);
  static ShellNewInfo *createShellNewInfo(HKEY parentHkey,
                                          const wchar_t *pExt,
                                          const wchar_t *pAppName);

  std::wstring m_appName;

  std::wstring m_ext;

  bool m_existsItemName;
  std::wstring m_itemName;

  bool m_existsNullFile;

  bool m_existsCommand;
  std::wstring m_command;

  bool m_existsIconPath;
  std::wstring m_iconPath;

  bool m_existsMenuText;
  std::wstring m_menuText;

  bool m_existsFileName;
  std::wstring m_fileName;

  bool m_existsData;
  std::vector<unsigned char> m_data;
};

#endif // _SHELL_NEW_INFO_
