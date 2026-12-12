// This file is part of Open CASCADE Technology software library.
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in OCCT
// distribution for complete text of the license and disclaimer of any warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

#ifndef _Standard_NoThreads_HeaderFile
#define _Standard_NoThreads_HeaderFile

//! Single-threaded stand-ins for the std mutexes and locks OCCT uses,
//! for a libc++ built without thread support (wasm32-unknown-unknown).
//! Every lock succeeds at once, since no other thread can hold it.

#include <mutex>

#if defined(_LIBCPP_HAS_NO_THREADS) || (defined(_LIBCPP_HAS_THREADS) && !_LIBCPP_HAS_THREADS)

  #include <utility>

_LIBCPP_BEGIN_NAMESPACE_STD

class mutex
{
public:
  constexpr mutex() noexcept = default;
  mutex(const mutex&)            = delete;
  mutex& operator=(const mutex&) = delete;

  void lock() {}

  bool try_lock() noexcept { return true; }

  void unlock() noexcept {}
};

class recursive_mutex
{
public:
  recursive_mutex()                                  = default;
  recursive_mutex(const recursive_mutex&)            = delete;
  recursive_mutex& operator=(const recursive_mutex&) = delete;

  void lock() {}

  bool try_lock() noexcept { return true; }

  void unlock() noexcept {}
};

class shared_mutex
{
public:
  shared_mutex()                               = default;
  shared_mutex(const shared_mutex&)            = delete;
  shared_mutex& operator=(const shared_mutex&) = delete;

  void lock() {}

  bool try_lock() { return true; }

  void unlock() {}

  void lock_shared() {}

  bool try_lock_shared() { return true; }

  void unlock_shared() {}
};

template <class Mutex>
class unique_lock
{
public:
  typedef Mutex mutex_type;

  unique_lock() noexcept = default;

  explicit unique_lock(mutex_type& theMutex)
      : myMutex(&theMutex),
        myOwns(true)
  {
    theMutex.lock();
  }

  unique_lock(mutex_type& theMutex, defer_lock_t) noexcept
      : myMutex(&theMutex)
  {
  }

  unique_lock(mutex_type& theMutex, try_to_lock_t)
      : myMutex(&theMutex),
        myOwns(theMutex.try_lock())
  {
  }

  unique_lock(mutex_type& theMutex, adopt_lock_t)
      : myMutex(&theMutex),
        myOwns(true)
  {
  }

  unique_lock(unique_lock&& theOther) noexcept
      : myMutex(std::exchange(theOther.myMutex, nullptr)),
        myOwns(std::exchange(theOther.myOwns, false))
  {
  }

  unique_lock& operator=(unique_lock&& theOther) noexcept
  {
    if (myOwns)
    {
      myMutex->unlock();
    }
    myMutex = std::exchange(theOther.myMutex, nullptr);
    myOwns  = std::exchange(theOther.myOwns, false);
    return *this;
  }

  unique_lock(const unique_lock&)            = delete;
  unique_lock& operator=(const unique_lock&) = delete;

  ~unique_lock()
  {
    if (myOwns)
    {
      myMutex->unlock();
    }
  }

  void lock()
  {
    myMutex->lock();
    myOwns = true;
  }

  bool try_lock()
  {
    myOwns = myMutex->try_lock();
    return myOwns;
  }

  void unlock()
  {
    myMutex->unlock();
    myOwns = false;
  }

  void swap(unique_lock& theOther) noexcept
  {
    std::swap(myMutex, theOther.myMutex);
    std::swap(myOwns, theOther.myOwns);
  }

  mutex_type* release() noexcept
  {
    myOwns = false;
    return std::exchange(myMutex, nullptr);
  }

  bool owns_lock() const noexcept { return myOwns; }

  explicit operator bool() const noexcept { return myOwns; }

  mutex_type* mutex() const noexcept { return myMutex; }

private:
  mutex_type* myMutex = nullptr;
  bool        myOwns  = false;
};

template <class Mutex>
class shared_lock
{
public:
  typedef Mutex mutex_type;

  shared_lock() noexcept = default;

  explicit shared_lock(mutex_type& theMutex)
      : myMutex(&theMutex),
        myOwns(true)
  {
    theMutex.lock_shared();
  }

  shared_lock(mutex_type& theMutex, defer_lock_t) noexcept
      : myMutex(&theMutex)
  {
  }

  shared_lock(mutex_type& theMutex, try_to_lock_t)
      : myMutex(&theMutex),
        myOwns(theMutex.try_lock_shared())
  {
  }

  shared_lock(mutex_type& theMutex, adopt_lock_t)
      : myMutex(&theMutex),
        myOwns(true)
  {
  }

  shared_lock(shared_lock&& theOther) noexcept
      : myMutex(std::exchange(theOther.myMutex, nullptr)),
        myOwns(std::exchange(theOther.myOwns, false))
  {
  }

  shared_lock& operator=(shared_lock&& theOther) noexcept
  {
    if (myOwns)
    {
      myMutex->unlock_shared();
    }
    myMutex = std::exchange(theOther.myMutex, nullptr);
    myOwns  = std::exchange(theOther.myOwns, false);
    return *this;
  }

  shared_lock(const shared_lock&)            = delete;
  shared_lock& operator=(const shared_lock&) = delete;

  ~shared_lock()
  {
    if (myOwns)
    {
      myMutex->unlock_shared();
    }
  }

  void lock()
  {
    myMutex->lock_shared();
    myOwns = true;
  }

  bool try_lock()
  {
    myOwns = myMutex->try_lock_shared();
    return myOwns;
  }

  void unlock()
  {
    myMutex->unlock_shared();
    myOwns = false;
  }

  mutex_type* release() noexcept
  {
    myOwns = false;
    return std::exchange(myMutex, nullptr);
  }

  bool owns_lock() const noexcept { return myOwns; }

  explicit operator bool() const noexcept { return myOwns; }

  mutex_type* mutex() const noexcept { return myMutex; }

private:
  mutex_type* myMutex = nullptr;
  bool        myOwns  = false;
};

template <class Lockable1, class Lockable2, class... Lockables>
void lock(Lockable1& theLock1, Lockable2& theLock2, Lockables&... theLocks)
{
  theLock1.lock();
  theLock2.lock();
  (theLocks.lock(), ...);
}

_LIBCPP_END_NAMESPACE_STD

#endif

#endif // _Standard_NoThreads_HeaderFile
