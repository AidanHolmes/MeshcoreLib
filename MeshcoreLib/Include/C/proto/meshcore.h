#ifndef _PROTO_MESHCORE_H
#define _PROTO_MESHCORE_H

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif
#if !defined(CLIB_MESHCORE_PROTOS_H) && !defined(__GNUC__)
#include <clib/meshcore_protos.h>
#endif

#ifndef __NOLIBBASE__
extern struct Library *MeshcoreBase;
#endif

#ifdef __GNUC__
#include <inline/meshcore.h>
#elif defined(__VBCC__)
#if defined(__MORPHOS__) || !defined(__PPC__)
#include <inline/meshcore_protos.h>
#endif
#else
#include <pragma/meshcore_lib.h>
#endif

#endif	/*  _PROTO_MESHCORE_H  */
