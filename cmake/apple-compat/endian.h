#ifndef BITMQ_APPLE_SYNTAX_ENDIAN_H
#define BITMQ_APPLE_SYNTAX_ENDIAN_H

// Only for compiling the Linux Muduo headers on macOS for syntax checking.
// This does not make the Muduo runtime itself portable to macOS.
#include <libkern/OSByteOrder.h>

#define htobe16(value) OSSwapHostToBigInt16(value)
#define htobe32(value) OSSwapHostToBigInt32(value)
#define htobe64(value) OSSwapHostToBigInt64(value)
#define be16toh(value) OSSwapBigToHostInt16(value)
#define be32toh(value) OSSwapBigToHostInt32(value)
#define be64toh(value) OSSwapBigToHostInt64(value)

#endif
