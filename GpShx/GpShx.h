#pragma once

#include <Shobjidl.h>
#include <shlobj.h>     // For IShellExtInit and IContextMenu

class GpShx : public IContextMenu, public IShellExtInit
{
public:
  GpShx();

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
  ~GpShx();

private:
  // Reference count of component.
  long m_cRef;

  LPDATAOBJECT m_pDataObj;
};
