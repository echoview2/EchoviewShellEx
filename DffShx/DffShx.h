#pragma once

#include <Shobjidl.h>
#include <shlobj.h>     // For IShellExtInit and IContextMenu
#include <memory>
#include "ShellNewInfo.h"

class DffShx : public IContextMenu, public IShellExtInit, public IObjectWithSite
{
public:
  DffShx();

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

  //  IFACEMETHODIMP HandleMenuMsg(UINT uMsg, WPARAM wParam, LPARAM lParam);

  // IObjectWithSite
  IFACEMETHODIMP GetSite(REFIID ridd, void **ppvSite);
  IFACEMETHODIMP SetSite(IUnknown *pUnkSite);

protected:
  ~DffShx();

private:
  // Reference count of component.
  long m_cRef;
  
  PCIDLIST_ABSOLUTE m_pIDFolder;
  LPDATAOBJECT m_pDataObj;
  IUnknown *m_pUnkSite;

  std::vector<std::shared_ptr<ShellNewInfo>> m_cachedShellNewInfos;
};
