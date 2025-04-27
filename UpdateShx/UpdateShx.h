#pragma once

#include <windows.h>
#include <shlobj.h>     // For IShellExtInit and IContextMenu
#include <string>
#include <vector>

class UpdateShx : public IContextMenu, public IShellExtInit
{
public:
  UpdateShx();

  // IUnknown(IContextMenu の親クラス)
  IFACEMETHODIMP QueryInterface(REFIID riid, void **ppv);
  IFACEMETHODIMP_(ULONG) AddRef();
  IFACEMETHODIMP_(ULONG) Release();

  // IShellExtInit
  IFACEMETHODIMP Initialize(PCIDLIST_ABSOLUTE pidlFolder,
                            LPDATAOBJECT pDataObj,
                            HKEY hKeyProgID);

  // IContextMenu
  IFACEMETHODIMP QueryContextMenu(HMENU hMenu,
                                  UINT indexMenu,
                                  UINT idCmdFirst,
                                  UINT idCmdLast,
                                  UINT uFlags);

  IFACEMETHODIMP InvokeCommand(LPCMINVOKECOMMANDINFO lpcmi);
  IFACEMETHODIMP GetCommandString(UINT_PTR idCmd,
                                  UINT uFlags,
                                  UINT *pwReserved,
                                  LPSTR pszName,
                                  UINT cchMax);


protected:
  ~UpdateShx();

private:
  // Reference count of component.
  long m_cRef;

  // The name of the selected files.
  std::vector<std::wstring> m_selectedFiles;
};
