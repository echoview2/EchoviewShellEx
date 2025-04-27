#ifndef _ID_LIST_ABSOLUTE_PTR_
#define _ID_LIST_ABSOLUTE_PTR_

#include <Windows.h>
#include <shtypes.h>

class IdListAbsolutePtr
{
public:
  IdListAbsolutePtr():m_pidList(NULL) {};
  IdListAbsolutePtr(const PIDLIST_ABSOLUTE pidList):m_pidList(pidList) {};
  virtual ~IdListAbsolutePtr() { release(); };
  PIDLIST_ABSOLUTE get() { return m_pidList; };
  PIDLIST_ABSOLUTE *operator&() { return &m_pidList; };
  PIDLIST_ABSOLUTE operator->() { return m_pidList; };
  boolean isNull() { return m_pidList == NULL; };

private:
  // コピー防止
  IdListAbsolutePtr(const IdListAbsolutePtr&) = delete;
  IdListAbsolutePtr &operator=(const IdListAbsolutePtr&) = delete;

  PIDLIST_ABSOLUTE m_pidList;
  virtual void release()
  {
    if (m_pidList != NULL)
      {
        ::CoTaskMemFree(m_pidList);
      }
  }
};

#endif // _ID_LIST_ABSOLUTE_PTR_
