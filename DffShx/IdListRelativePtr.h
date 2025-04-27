#ifndef _ID_LIST_RELATIVE_PTR_
#define _ID_LIST_RELATIVE_PTR_

#include <Windows.h>
#include <shtypes.h>

class IdListRelativePtr
{
public:
  IdListRelativePtr():m_pidList(NULL) {};
  IdListRelativePtr(const PIDLIST_RELATIVE pidList):m_pidList(pidList) {};
  virtual ~IdListRelativePtr() { release(); };
  PIDLIST_RELATIVE get() { return m_pidList; };
  PIDLIST_RELATIVE *operator&() { return &m_pidList; };
  PIDLIST_RELATIVE operator->() { return m_pidList; };
  boolean isNull() { return m_pidList == NULL; };

private:
  // コピー防止
  IdListRelativePtr(const IdListRelativePtr&) = delete;
  IdListRelativePtr &operator=(const IdListRelativePtr&) = delete;

  PIDLIST_RELATIVE m_pidList;
  virtual void release()
  {
    if (m_pidList != NULL)
      {
        ::CoTaskMemFree(m_pidList);
      }
  }
};

#endif // _ID_LIST_RELATIVE_PTR_
