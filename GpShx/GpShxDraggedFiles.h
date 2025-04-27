#ifndef _GP_SHX_DRAGGED_FILES_H_
#define _GP_SHX_DRAGGED_FILES_H_


class GpShxDraggedFiles
{
public:
  GpShxDraggedFiles(LPDATAOBJECT pDataObj);
  ~GpShxDraggedFiles();

  std::wstring getName(UINT nth) const;
  UINT         size()            const;

private:
  // コピー禁止
  GpShxDraggedFiles(const GpShxDraggedFiles &) = delete;
  GpShxDraggedFiles &operator=(const GpShxDraggedFiles &) = delete;


  STGMEDIUM    m_medium;
  UINT         m_nFiles;
};

#endif // _GP_SHX_DRAGGED_FILES_H_
