#ifndef TEST_DEBUG_LIB_H
#define TEST_DEBUG_LIB_H
#define DEBUG_INFO  0x00000040
#define DEBUG_ERROR 0x80000000
VOID DebugPrint (UINTN ErrorLevel, CONST char *Format, ...);
#define DEBUG(Expression) DebugPrint Expression
#endif
