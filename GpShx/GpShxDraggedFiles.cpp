#include <Windows.h>

#include <string>

#include "GpShxDraggedFiles.h"


FORMATETC HDROP_FMTE = { CF_HDROP,
                         (DVTARGETDEVICE FAR *)NULL,
                         DVASPECT_CONTENT,
                         -1,
                         TYMED_HGLOBAL };


GpShxDraggedFiles::GpShxDraggedFiles(LPDATAOBJECT pDataObj)
{
  //
  // Storage medium 作成
  //
  HRESULT hres = pDataObj->GetData(&HDROP_FMTE, &m_medium);
  if (hres != S_OK)
    {
      // マイコンピュータの下のダイアルアップネットワーク等が
      // が S_OK 以外をリターンするようだ
      m_nFiles = 0;
    }

  // ファイルの数を求める
  m_nFiles = ::DragQueryFile((HDROP)m_medium.hGlobal,
                             0xFFFFFFFF,
                             NULL,
                             0);
}

GpShxDraggedFiles::~GpShxDraggedFiles()
{
  if (m_nFiles == 0)
    {
      return;
    }

  //
  // Storage medium 解放
  //
  ::ReleaseStgMedium(&m_medium);
}

UINT GpShxDraggedFiles::size() const
{
  return m_nFiles;
}

std::wstring GpShxDraggedFiles::getName(UINT nth) const
{
  if ((nth < 0) || (nth >= m_nFiles))
    {
      return std::wstring();
    }

  // パス名の長さを求める
  int nLen = ::DragQueryFile((HDROP)m_medium.hGlobal,
                             nth,
                             NULL,
                             0);

  // 必要な長さの配列を取得
  wchar_t *pPathName = new wchar_t[nLen + 1];

  // パス名を求める
  ::DragQueryFile((HDROP)m_medium.hGlobal,
                  nth,
                  pPathName,
                  nLen + 1);

  std::wstring retPathName(pPathName);

  delete pPathName;

  return retPathName;
}
