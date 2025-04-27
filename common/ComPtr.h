#ifndef _COM_PTR_
#define _COM_PTR_

template <class TComPtr> class ComPtr
{
public:
  ComPtr():m_pCom(NULL) {};
  ComPtr(const TComPtr pCom):m_pCom(pCom) {};
  virtual ~ComPtr() { release(); };
  TComPtr get() { return m_pCom; };
  TComPtr *operator&() { return &m_pCom; };
  TComPtr operator->() { return m_pCom; };

private:
  // コピー防止
  ComPtr(const TComPtr &) = delete;
  ComPtr &operator=(const ComPtr &) = delete;

  TComPtr m_pCom;
  virtual void release()
  {
    if (m_pCom != NULL)
      {
        m_pCom->Release();
      }
  }
};

#endif // _COM_PTR_
