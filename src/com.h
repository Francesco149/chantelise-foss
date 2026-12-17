/* com.h — calls through a COM object's vtable (retail: push args; call [vtbl + off]; stdcall). off = the byte offset in the
 * 32-bit vtable. rhost: the object is the real one or rh_dev.c's fake; called on the port's own stack. */
#pragma once
#include <stdint.h>

#ifdef __i386__
#define COM_STDCALL __attribute__((stdcall))
#else
#define COM_STDCALL
#endif
#define COM_FN(T, o, off) (*(T *)(*(uintptr_t *)(o) + (off)))

typedef uint32_t (COM_STDCALL *com_fn1)(void *);
typedef uint32_t (COM_STDCALL *com_fn2)(void *, uint32_t);
typedef uint32_t (COM_STDCALL *com_fn3)(void *, uint32_t, uint32_t);
typedef uint32_t (COM_STDCALL *com_fn4)(void *, uint32_t, uint32_t, uint32_t);
typedef uint32_t (COM_STDCALL *com_fn5)(void *, uint32_t, uint32_t, uint32_t, uint32_t);
typedef uint32_t (COM_STDCALL *com_fn10)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

static inline uint32_t com_release(void *o) { return COM_FN(com_fn1, o, 8)(o); }   /* IUnknown::Release */
